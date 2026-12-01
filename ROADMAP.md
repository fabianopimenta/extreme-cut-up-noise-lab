# ROADMAP

Cada fase só avança quando a anterior cumprir o critério de aceitação e compilar no CI. O objetivo é um instrumento, não uma maquete.

## Fase 0 — Repositório e toolchain ✅

- Repo privado, licença, `.gitignore`, wrapper Gradle, versões fixadas.
- Git, GitHub CLI, JDK 17, NDK 27, CMake 3.22.1, SDK 36.
- CI com testes de host e build Android.

## Fase 1 — Fundação ✅ (validada no CI)

- Oboe/AAudio com fallback, 48 kHz/192 frames, float32 estéreo.
- SignalChain com fontes de teste, ganho, fade, limiter e medidores.
- Ponte JNI sem alocação no callback; mute e panic.
- Shell de interface industrial com transporte e leitura do motor.
- Testes DSP no host e teste Kotlin.

**Critério:** a app abre, inicia e encerra o motor; 60 s sem falhas; APK como artifact.

Confirmado no CI (run `46488281824`) e validado acusticamente no aparelho: fade no STOP, MUTE sem perda de volume, PANIC independente, áudio contínuo com o ecrã bloqueado e backend AAudio a 8,0 ms / burst 192 / XRUN 0.

## Fase 2 — Motor sonoro ✅ (validada no CI, falta confirmação no aparelho)

- Noise Plethora (branco/rosa/castanho, densidade por grãos).
- Extreme Bass (senoide 30–150 Hz, FM, harmónicos).
- Filtro SVF multimodo e banco de formantes A→E→I→O→U.
- Distorção de seis modelos (soft, hard, fold, assimétrico, crush).
- Pan por fonte, limiter final, gravação WAV 16/24/float.
- Analisador (RMS, pico, 12 bandas, correlação, transientes).

**Critério:** gerar e gravar áudio sem falhas audíveis em testes controlados.

## Fase 3 — Cut-up (prioridade absoluta)

- Buffer circular, slicing e micro-slicing (10 ms+).
- Repeat, stutter, reverse, reorder, colisões, sobreposição, silêncio.
- Seed reproduzível e timeline editável com eventos visuais.
- Persistência de projeto versionada e autosave/recovery.

**Critério:** compor, guardar, reabrir e exportar uma peça de fragmentos reproduzível.

## Fase 4 — Módulos avançados

- Granular/Morphagene, sampler 8 canais.
- Data Bender, Burst, Clock/Sequencer euclidiano, Modulação.
- Matriz de feedback com panic dedicado.

**Critério:** módulos funcionam isolados e em conjunto, dentro do orçamento de CPU/RAM.

## Fase 5 — Modos artísticos

- END CUT, COLLISION MATRIX, AMBIENT DECAY, SYSTEM FAILURE, HARSH NOISE WALL, EXTREME BASS/FINAL.
- Preset `SICKNESS — DENSE WALL REFERENCE` mensurável.
- Cada modo com parâmetros próprios e edição manual.

**Critério:** os seis modos produzem resultados distintos e controláveis.

## Fase 6 — Otimização

- Stress de 30/60 min, 8 canais, múltiplos efeitos.
- Perfis ECO/PERFORMANCE com aviso explícito.
- Controlo de underruns, térmica, recuperação de áudio.

**Critério:** 60 min sem crash, corrupção ou crescimento ilimitado de memória.

## Fase 7 — Documentação e release

- Manuais, relatórios de teste, limitações de hardware.
- Workflow final e artifact APK.
- Revisão de licenças e versões.

## Fora de âmbito

- Google Play Store.
- Contas, analytics, rede em runtime.
- Samples ou presets de artistas.
