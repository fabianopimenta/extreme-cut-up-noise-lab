# EXTREME CUT-UP NOISE LAB

Instrumento virtual autónomo de **Cut-up Harsh Noise** para Android. Não é uma coleção de efeitos: é um motor de síntese, processamento, fragmentação e composição, offline, com DSP nativo em C++ e interface em Kotlin/Compose.

**Estado atual: Fase 2 — motor sonoro.** O motor de áudio abre, sintetiza noise e subgrave, processa-os com distorção e filtro/formantes, limita a saída, grava WAV e fecha com fade. O cut-up ainda **não** existe e não está simulado.

| Item | Estado |
|---|---|
| Motor Oboe/AAudio, 48 kHz, float32 estéreo | implementado |
| Noise Plethora (branco/rosa/castanho, densidade) | implementado |
| Extreme Bass (30–150 Hz, FM, harmónicos) | implementado |
| Distorção de seis modelos | implementado |
| Filtro SVF + banco de formantes | implementado |
| Pan por fonte, limiter brickwall + ceiling | implementado |
| Analisador de 12 bandas, correlação e transientes | implementado |
| Gravação WAV 16/24/float | implementado |
| Testes DSP no host (25 verificações) | implementado |
| Teste unitário Kotlin | implementado |
| Cut-up engine / timeline | Fase 3 |
| Sampler 8 canais, granular, glitch, sequenciador | Fase 4 |
| Matriz de feedback | Fase 4 |
| Seis modos artísticos | Fase 5 |
| Validação da Fase 2 em dispositivo físico | pendente |
| CI GitHub Actions | verde: testes DSP + APK como artifact |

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
