# DSP MODULES

Estado honesto por módulo. "Implementado" significa que processa áudio e tem teste no host; "planeado" significa que não existe código de produção.

## Fase 2 — implementado

| Módulo | Ficheiro | Função | Teste |
|---|---|---|---|
| NoisePlethora | `core/NoisePlethora.h` | branco, rosa (Kellet) e castanho; gate de densidade com grãos de 2–18 ms; xorshift32 determinístico | limites/RMS por cor, inclinação espectral por cruzamentos, gate |
| ExtremeBass | `core/ExtremeBass.h` | senoide 30–150 Hz com FM a 1,5× e 2.º/3.º harmónicos, saturada em `tanh` | frequência por cruzamentos, saída limitada a ±1 |
| Svf | `core/Filters.h` | filtro de variável de estado TPT: LP/BP/HP, Q 0,5–24 | atenuação LP/HP e ganho BP no centro |
| OnePole | `core/Filters.h` | um pólo para tilt e remoção de DC | (usado por módulos futuros) |
| FormantBank | `core/Filters.h` | três passa-banda em paralelo, morfose A→E→I→O→U | estabilidade em 1 s de varrimento |
| Distortion | `core/Distortion.h` | seis modelos: clean, soft, hard, fold, assimétrico, crush (bits + taxa) | finitude e limites, compressão de picos |
| Analyzer | `core/Analyzer.h` | RMS/pico L/R, envelope, correlação, densidade de transientes, 12 bandas log 40 Hz–16 kHz | banda dominante a 800 Hz, correlação ±1 |
| Limiter | `core/Limiter.h` | brickwall, ataque instantâneo, release 80 ms | saída ≤ ceiling |
| Recorder | `core/Recorder.h/.cpp` | WAV PCM 16/24/float32, anel sem locks, escrita em thread própria | contagem de amostras perdidas exposta na UI |
| SignalChain | `core/SignalChain.cpp` | noise + bass → pan → distorção → filtro/formantes → gain → limiter, fade 150 ms, mute, panic | 25 testes no host |

### Caminho de sinal

```
Noise Plethora ──┐
                 ├─► pan (potência constante) ─► distorção ─► filtro / formantes ─► gain ─► limiter ─► out
Extreme Bass   ──┘
```

O ganho de cada fonte é suavizado (one-pole, 20 ms); o cutoff é suavizado a 30 ms; o fade de transporte é uma rampa linear de 150 ms que chega a zero exato.

## Fase 1 — mantido como utilitário

| Módulo | Ficheiro | Estado |
|---|---|---|
| SineOscillator | `core/SineOscillator.h` | já não está no grafo; continua testado e serve de referência |
| WhiteNoise | `core/WhiteNoise.h` | substituído por `NoisePlethora`; continua testado |
| SmoothedValue | `core/SmoothedValue.h` | em uso por todos os ganhos e pelo cutoff |

O sinal de teste da Fase 1 saiu da UI. Não há botão que finja gerar som.

## Planeado

| Módulo | Fase | Notas de implementação |
|---|---|---|
| Veils / VCA Matrix | 3 | 4 canais, CV virtual, mistura |
| Hexmix / Performance Mixer | 3 | gain, pan, mute, solo, aux, VU |
| Cut-up Engine | 3 | slice 10 ms+, microloops, reorder, repeat, reverse, colisões, seed |
| Data Bender | 4 | buffer repeat, stutter, corrupção, freeze, reverse, clock instável |
| Black Hole / Spatial | 4 | delay, reverb, pitch, feedback delay, freeze, degradação |
| Morphagene / Granular | 4 | buffer circular, gene size, vari-speed, splices, overdub |
| Squid Salmple / Sampler | 4 | 8 canais, one-shot/loop, choke groups, streaming de WAV |
| Burst | 4 | ratchets, probabilidade, densidade, espaçamento |
| Clock / Sequencer | 4 | BPM, divisões, euclidiano, microtiming, gates aleatórios |
| Batumi / Modulation | 4 | LFO, S&H, slew, envelopes, 0,1 s a minutos |
| Feedback Matrix | 4 | origem/destino, ganho, atraso, filtro, saturação, mute de emergência |
| Sickness reference preset | 5 | aproxima métricas documentadas, todos os parâmetros editáveis |

## Regras

1. Nenhum módulo entra na UI antes de processar áudio.
2. Cada módulo tem teste de host quando o DSP é independente de Android.
3. O feedback nasce desligado e com limite de ganho; o panic corta o retorno.
4. Modelos são funcionais, não cópias de firmware ou circuitos proprietários.
5. Nenhum sample de terceiros é incluído no APK.
