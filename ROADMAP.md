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

## Fase 3 — Cut-up ✅ (validada no CI)

- Buffer circular, slicing e micro-slicing (10 ms+).
- Repeat, stutter, reverse, reorder, colisões, sobreposição, silêncio.
- Seed reproduzível e timeline editável com eventos visuais.
- Persistência de projeto versionada e autosave/recovery.

**Critério:** compor, guardar, reabrir e exportar uma peça de fragmentos reproduzível.

## Fase 4 — Modos artísticos e controles de Cut-Up na UI ✅ (em implementação)

- Painel Cut-Up & Hard Panning no `RackScreen.kt`: densidade, silêncio/probabilidade, instabilidade (Wow & Flutter S&H) e seletor de 3 modos (Dual-Mono, Alternado L/R, Inversão de Fase).
- Medidor de correlação de fase no Analyzer (-1.0 a +1.0, destaque na zona negativa).
- Seis presets artísticos calibrados (Sickness, Kazumoto Endo, Facialmess, Xome, Developer, Boar) em `Preset.kt`.
- Barra de seleção rápida de presets no `RackScreen.kt` (PT-BR).
- Todos os parâmetros da Fase 3 expostos na UI e ligados ao `AudioController` / `NativeEngine`.

**Critério:** seis modos produzem resultados distintos e controláveis; UI em PT-BR; CI verde.

## Fase 5 — Módulos avançados (reagendado)

- **4-lane Cut-Up Harsh Noise architecture** (concluída nesta fase):
  - 4 lanes independentes (`lanes_[4]`), cada uma com PRNG próprio, filtros, distorção, clock de corte.
  - Lane 0 (No-Input Feedback): BPF auto-oscilante 800 Hz–7.5 kHz, soft-clipper, 60 Hz hum injection.
  - Lane 1 (Piezo/Metal & CD Skip): high-freq impulses, saturated static 2–8 kHz, 5–35 ms micro-loop/CD skip.
  - Lane 2 (Tape/Sub-Mass & Tape Stall): 45–80 Hz sine + filtered noise, Wow & Flutter S&H, heavy saturation.
  - Lane 3 (Circuit Bend/Glitch Formant): chaotic FM, unstable formant filter, sample-rate reduction/aliasing, wavefolding.
  - Hybrid press/hold "soltar" buttons por lane (tap <220ms = latched open/closed, hold ≥220ms = momentâneo).
  - Rotação L/R/L↔R por lane, bus collision saturation (tanh) por L/R, 4ª ordem HPF ~30 Hz, limitadores independentes −0.3 dBFS, PANIC hard mute.
- Granular/Morphagene, sampler 8 canais.
- Data Bender, Burst, Clock/Sequencer euclidiano, Modulação.
- Matriz de feedback com panic dedicado.

**Critério:** módulos funcionam isolados e em conjunto, dentro do orçamento de CPU/RAM; CI verde.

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
