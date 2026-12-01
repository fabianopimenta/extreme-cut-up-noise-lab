# ARCHITECTURE

## Camadas

```text
┌──────────────────────────────────────────────────────────┐
│ Compose (Kotlin)                                          │
│  RackScreen · AudioController · NativeEngine              │
├──────────────────────────────────────────────────────────┤
│ JNI (JniBridge.cpp)                                       │
│  handle opaco · setParam · start/stop · meters            │
├──────────────────────────────────────────────────────────┤
│ AudioEngine (C++/Oboe)                                    │
│  stream AAudio → shared → OpenSL · recuperação · fades    │
├──────────────────────────────────────────────────────────┤
│ SignalChain (C++ puro, testável no host)                  │
│  NoisePlethora · ExtremeBass · Distortion · Svf/Formant   │
│  Analyzer · Limiter · Recorder                            │
└──────────────────────────────────────────────────────────┘
```

`SignalChain` é deliberadamente independente de Android e Oboe. É o mesmo código que corre no aparelho e nos testes de host, o que impede a separação entre "o que o teste cobre" e "o que o app usa".

## Grafo da Fase 2

```text
Noise Plethora ──► pan (potência constante) ──┐
                                              ├──► distorção ──► filtro/formantes ──► gain ──► limiter ──► out
Extreme Bass   ──► pan (potência constante) ──┘
```

- As duas fontes são somadas por canal depois do pan; não há VCA por fonte nesta fase (entra na Fase 3 com o mixer).
- A distorção é aplicada por canal, depois da soma, para que os batimentos entre noise e bass também sejam moldados.
- O filtro escolhe entre passa-baixo, passa-banda, passa-alto, banco de formantes e bypass. Em modo formante o cutoff e a ressonância ficam inativos na UI e no DSP.
- O `Analyzer` lê o buffer final, depois do limiter, para que os medidores mostrem o que sai.

## Threads

| Thread | Responsabilidade | Regras |
|---|---|---|
| UI (main) | Compose, gestos, estado | Pode alocar, bloquear e fazer JNI |
| Controlo (chamada JNI) | abrir/fechar stream, aplicar parâmetros | Pode bloquear; nunca corre no callback |
| Áudio (Oboe) | `onAudioReady` → `SignalChain::render` | Sem alocação, locks, ficheiros, rede ou logging |
| Recuperação (Oboe) | `onErrorAfterClose` | Reabre o stream fora da thread de áudio |
| Escrita WAV | `Recorder::writerLoop` | Único sítio com I/O de disco; drena um anel sem locks |

### Contrato do callback

- Buffers de saída vêm do Oboe e são escritos in-place.
- Todos os parâmetros são `std::atomic` com `memory_order_relaxed`; a suavização é feita no domínio do áudio.
- Nenhum objeto é criado por bloco. `render` usa apenas estado pré-alocado.
- `sanitize()` garante que NaN/Inf não chegam à saída.
- O medidor é calculado no próprio bloco e publicado em atómicos separados.
- A gravação só copia para um anel SPSC de 512 k floats (~5,4 s estéreo). Se o disco atrasar, os blocos são descartados e contados em `droppedFrames`; o áudio nunca espera pelo disco.

## Arranque e paragem

1. `start()` tenta, por ordem: AAudio shared 48 kHz → AAudio exclusive 48 kHz → AAudio shared na taxa nativa → AAudio shared 48 kHz em modo de performance normal (alguns efeitos de marca recusam o caminho de baixa latência) → API por omissão com conversão de formato. Cada tentativa falhada fica registada com backend, taxa, modo e erro, e é mostrada no diálogo INFO.
2. A taxa real do stream é lida e o `SignalChain` é preparado com ela.
3. O fade sobe numa rampa linear de 150 ms. `stop()` desce a mesma rampa até zero exato, espera 190 ms e só então pede paragem e fecha o stream — nunca se corta o sinal a meio.
4. `setMuted(true)` usa a rampa (sem clique). O panic tem caminho próprio: zera o ganho e o envelope do limiter no bloco seguinte e não altera o GAIN do utilizador.

## Ciclo de vida

O `AudioController` pertence a `EcunlApp` (a `Application`), não à Activity: o motor sobrevive a mudanças de configuração e continua a tocar com o ecrã bloqueado. Enquanto há áudio, `AudioKeepAliveService` corre em primeiro plano (`mediaPlayback`) com uma notificação persistente e um wakelock parcial; `stop()` encerra o serviço e liberta o wakelock. A Activity já não para o motor em `onPause` — antes disso, o sistema suspendia a saída no bloqueio do ecrã e o instrumento ficava mudo até ser reiniciado.

## Recuperação de rota

`onErrorAfterClose` verifica se o utilizador ainda quer áudio (`desired_`), descarta o stream antigo e chama `start()` fora da thread de áudio. Se falhar, a UI recebe a mensagem em `lastError()`.

## Limites de tempo real

- `framesPerDataCallback = 192` (4 ms a 48 kHz).
- Nenhuma operação com duração não determinística no callback.
- `getXRunCount()` é uma leitura atómica e alimenta o contador de underruns.
- O limitador é brickwall (ataque instantâneo, release 80 ms) para garantir o ceiling.

## Contrato JNI

| Método | Efeito |
|---|---|
| `nativeCreate` | cria `AudioEngine`, devolve handle |
| `nativeStart` / `nativeStop` | abrir/fechar stream com fade |
| `nativeSetParam(id, value)` | atómico, seguro com áudio a correr |
| `nativeSetMuted` | mute com rampa de 150 ms |
| `nativePanic` | corte imediato (zera ganho e envelope do limiter) |
| `nativeRms` / `nativePeak` | leitura de medidores |
| `nativeCorrelation` / `nativeEnvelope` / `nativeTransientDensity` | analisador |
| `nativeBand(index)` | magnitude de uma das 12 bandas |
| `nativeSampleRate` / `nativeFramesPerBurst` | informação do stream |
| `nativeBackend` | valor de `oboe::AudioApi`: 1 = OpenSL ES, 2 = AAudio (a enumeração não é a intuitiva) |
| `nativeLatencyMs` | estimativa 2 × burst / taxa |
| `nativeLastError` | última falha legível |
| `nativeOpenLog` | registo das tentativas de abertura do stream |
| `nativeStartRecording` / `nativeStopRecording` | abre/fecha o WAV e arranca o thread de escrita |
| `nativeIsRecording` / `nativeRecordedFrames` / `nativeDroppedFrames` | estado da gravação |
| `nativeRecordingPath` / `nativeRecordingError` | ficheiro e erro da gravação |

IDs de parâmetro (`core/Params.h`, espelhados em `NativeEngine.kt`). A ordem é um contrato: só se acrescenta no fim.

| ID | Parâmetro | ID | Parâmetro |
|---|---|---|---|
| 0 | noise level | 9 | distortion mix |
| 1 | noise color | 10 | filter mode |
| 2 | noise density | 11 | filter cutoff |
| 3 | bass Hz | 12 | filter resonance |
| 4 | bass level | 13 | formant morph |
| 5 | bass FM | 14 | pan noise |
| 6 | bass harmonics | 15 | pan bass |
| 7 | distortion type | 16 | master dB |
| 8 | distortion drive | 17 | ceiling dB |

## Direção para as fases seguintes

- **AudioGraph**: nós e arestas com máximo fixo, ordem topológica calculada fora da thread de áudio e publicada por ponteiro atómico; buffers de um pool pré-alocado.
- **Comandos**: ring buffer SPSC para eventos discretos (triggers, slices, transporte), separado dos parâmetros contínuos.
- **Projeto**: JSON versionado + WAVs; ids estáveis, autosave atómico (ficheiro temporário + rename), recuperação após crash.
- **Cut-up**: lista de eventos sample-accurate com seed por camada; o scheduler vive no callback apenas para disparar, sem alocar.
- **Memória**: samples em streaming com cache limitado; nunca carregar a biblioteca inteira em RAM.
- **Perfis**: ECO e PERFORMANCE com redução explícita e aviso na UI quando entra em vigor.

## Decisões e limites

- O motor é estéreo desde o início, mesmo com fontes mono, para evitar migração dolorosa na Fase 4.
- 48 kHz é referência; a taxa nativa é aceite quando o dispositivo a impõe.
- Oboe é Apache-2.0 e está fixo por tag; não há dependências GPL.
- Não se afirma emulação de circuitos Eurorack: os módulos são modelos funcionais próprios.
