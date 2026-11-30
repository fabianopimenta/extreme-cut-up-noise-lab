# EXTREME CUT-UP NOISE LAB

Instrumento virtual autónomo de **Cut-up Harsh Noise** para Android. Não é uma coleção de efeitos: é um motor de síntese, processamento, fragmentação e composição, offline, com DSP nativo em C++ e interface em Kotlin/Compose.

**Estado atual: Fase 1 — fundação.** O motor de áudio abre, sintetiza um sinal de teste, limita a saída e fecha com fade. A interface é o shell do rack; os módulos artísticos ainda **não** existem e não estão simulados.

| Item | Estado |
|---|---|
| Motor Oboe/AAudio, 48 kHz, float32 estéreo | implementado |
| Limiter brickwall + ceiling + fades | implementado |
| Medidores RMS/peak reais (JNI) | implementado |
| Shell de interface industrial (rack, transporte, modo) | implementado |
| Testes DSP no host (CTest) | implementado |
| Teste unitário Kotlin | implementado |
| Cut-up engine / timeline | Fase 3 |
| Sampler 8 canais, granular, glitch, sequenciador | Fase 4 |
| Matriz de feedback | Fase 4 |
| Seis modos artísticos | Fase 5 |
| Gravação/exportação WAV | Fase 2 |
| Validação em dispositivo físico | pendente |
| CI GitHub Actions | verde: testes DSP + APK como artifact |

## O que a Fase 1 prova

- O caminho completo Kotlin → JNI → C++ → Oboe → saída funciona.
- O callback de áudio não aloca, não bloqueia e não toca em ficheiros.
- Os parâmetros chegam por atómicos e são suavizados (sem zipper noise).
- A saída nunca excede o ceiling configurado.
- A aplicação arranca e encerra o stream sem deixar o motor pendurado.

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
