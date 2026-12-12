# EXTREME CUT-UP NOISE LAB

Instrumento virtual autónomo de **Cut-up Harsh Noise** para Android. Não é uma coleção de efeitos: é um motor de síntese, processamento, fragmentação e composição, offline, com DSP nativo em C++ e interface em Kotlin/Compose.

**Estado atual: Fase 6 — 4-Lane Cut-Up Harsh Noise + Sampler MP3/WAV.** Cada lane arranca ativa e só o **Killswitch** manual a silencia; o áudio flui continuamente até o utilizador o cortar. O motor aceita samples externos por lane (MP3/WAV/OGG/FLAC descodificados para mono 48 kHz), com speed/reverse, micro-loops, retrigger euclidiano e mistura SYNTH/SAMPLE/MIX. A UI mobile organiza-se num deck tátil 2×2 com inspector de canal.

| Item | Estado |
|---|---|
| Motor Oboe/AAudio, 48 kHz, float32 estéreo | implementado |
| 4 lanes híbridas (Synth nativo + sample MP3/WAV) | implementado |
| Killswitch individual por lane + clock por lane | implementado |
| Sampler por lane: speed ±2.0x, reverse, loop start/length, retrigger | implementado |
| Timbre por lane (feedback, piezo, sub-massa, circuit bend) | implementado |
| Sequenciador euclidiano com rising edge por lane | implementado |
| Hard pan L/R/Alternate sincronizado ao sequenciador | implementado |
| Granular Engine 8 vozes, envelope retangular (fade 5 samples) | implementado |
| Clipper assimétrico + limiter brickwall −1 dBFS | implementado |
| UI mobile: deck tátil 2×2 + inspector inferior | implementado |
| Gravação WAV 16/24/float | implementado |
| Testes DSP no host (killswitch, sampler reverse, silêncio) | implementado |
| Validação em dispositivo físico | pendente |
| CI GitHub Actions | testes DSP + APK como artifact |

## Fase 6 — o que mudou

- **Zero silêncio automático:** removido o vacuum gate do barramento master. O som de cada lane só para no killswitch manual.
- **Killswitch por lane:** corte seco para `0.0f` após a distorção/filtro/feedback e antes da soma; as outras lanes continuam.
- **Clock por lane:** pausar o sequenciador mantém o drone; o hard pan e o granular deixam de receber rising edges dessa lane.
- **Sampler por lane:** buffer mono pré-alocado de 720 000 frames (15 s @ 48 kHz), interpolação linear, speed −2.0x…+2.0x, reverse, loop start/length (micro-loops ≥ 0.005), retrigger na rising edge.
- **Timbre especializado:** Lane 0 feedback curto saturado, Lane 1 crackle + ring mod, Lane 2 sub-massa com envelope de pitch 400→35 Hz, Lane 3 redução de taxa modulada por S&H.
- **Granular:** envelope retangular com fade linear de 5 samples (~0.1 ms).
- **Saída:** clipper assimétrico (−0.92/+0.95) seguido de limiter brickwall −1 dBFS em L e R.

## O que a Fase 2 prova

- Duas fontes reais somadas, com pan de potência constante.
- Processamento por distorção e filtro sem estalar quando os parâmetros são arrastados.
- Formantes A→E→I→O→U estáveis a 48 kHz.
- Gravação contínua sem bloquear o callback (anel SPSC + thread de escrita).
- Medidores e analisador lidos por atómicos, sem locks.

## Arquitetura em uma linha

```text
Compose UI → AudioController → JNI → AudioEngine (Oboe) → SignalChain (DSP puro) → saída
```

`SignalChain` não depende de Android nem de Oboe, por isso os mesmos fontes correm nos testes de host do CI.

## Compilar

```bash
# Requisitos: JDK 17, Android SDK 36, NDK 27.0.12077973, CMake 3.22.1
./gradlew :app:assembleDebug

# Testes DSP no host
cmake -S tests/host -B build-host
cmake --build build-host --parallel
ctest --test-dir build-host --output-on-failure
```

Detalhes em [BUILD.md](BUILD.md).

## Documentação

- [BUILD.md](BUILD.md) — toolchain e compilação
- [ARCHITECTURE.md](ARCHITECTURE.md) — camadas, threading, contrato JNI
- [DSP-MODULES.md](DSP-MODULES.md) — módulos implementados e planeados
- [USER-MANUAL.md](USER-MANUAL.md) — controlos disponíveis
- [TESTING.md](TESTING.md) — testes e critérios
- [ROADMAP.md](ROADMAP.md) — fases
- [docs/REFERENCE.md](docs/REFERENCE.md) — métricas do áudio *Sickness* e limitações
- [docs/VISUAL.md](docs/VISUAL.md) — sistema visual
- [docs/reference/](docs/reference/) — origem e estado dos PDFs de referência

## Segurança

O áudio inicia a −12 dB, com fade de 150 ms, limiter brickwall e ceiling de −1 dBFS por defeito. O botão **PANIC / MUTE** silencia e fecha o stream. Use auscultadores em volume baixo: ruído e subgrave em níveis altos podem danificar equipamento e audição.

## Âmbito e honestidade

- Nenhum áudio de terceiros é distribuído. As referências artísticas são técnicas, não material para copiar.
- Os modelos DSP são funcionais e próprios; não se afirma emulação eletrónica bit a bit de módulos Eurorack.
- A análise de *Sickness* foi feita sobre um MP3 de 48 kbps (~8 kHz de banda); os números são referência, não descrição completa do original.
- Compilar não é testar som. A validação de latência, underruns e qualidade sonora exige instalação num aparelho real.

## Licença

MIT — ver [LICENSE](LICENSE).
