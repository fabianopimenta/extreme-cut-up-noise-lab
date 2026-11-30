# DSP MODULES

Estado honesto por módulo. "Implementado" significa que processa áudio e tem teste ou verificação prevista; "planeado" significa que não existe código de produção.

## Fase 1 — implementado

| Módulo | Ficheiro | Função | Teste |
|---|---|---|---|
| SineOscillator | `core/SineOscillator.h` | seno 20–2000 Hz, fase contínua | frequência por zero-crossings |
| WhiteNoise | `core/WhiteNoise.h` | ruído uniforme xorshift32, determinístico | limites e RMS |
| SmoothedValue | `core/SmoothedValue.h` | suavização one-pole de parâmetros | convergência |
| Limiter | `core/Limiter.h` | brickwall, ataque instantâneo, release 80 ms | saída ≤ ceiling |
| SignalChain | `core/SignalChain.cpp` | soma, ganho, fade, mute, medidores | mute, fade, estéreo, ceiling |

O sinal de teste existe para provar o caminho de áudio. Não é um módulo artístico e desaparece da UI quando as fontes reais entrarem.

## Planeado

| Módulo | Fase | Notas de implementação |
|---|---|---|
| Noise Plethora | 2 | branco/rosa/castanho, camadas, filtros de banda, densidade |
| Basimilus / Extreme Bass | 2 | sub senoidal, FM, harmónicos, afinação 30–150 Hz, presets 36/43/60/65/76 Hz |
| Three Sisters / Formant | 2 | multimodo, ressonância, formantes, cutoff modulado |
| A-136 / Distortion | 2 | hard/soft, waveshaping, assimétrico, foldback, bit-depth |
| Veils / VCA Matrix | 2 | 4 canais, CV virtual, mistura |
| Hexmix / Performance Mixer | 2 | gain, pan, mute, solo, aux, VU |
| Recorder | 2 | WAV PCM 16/24/float, escrita em streaming |
| Data Bender | 4 | buffer repeat, stutter, corrupção, freeze, reverse, clock instável |
| Black Hole / Spatial | 4 | delay, reverb, pitch, feedback delay, freeze, degradação |
| Morphagene / Granular | 4 | buffer circular, gene size, vari-speed, splices, overdub |
| Squid Salmple / Sampler | 4 | 8 canais, one-shot/loop, choke groups, streaming de WAV |
| Burst | 4 | ratchets, probabilidade, densidade, espaçamento |
| Clock / Sequencer | 4 | BPM, divisões, euclidiano, microtiming, gates aleatórios |
| Batumi / Modulation | 4 | LFO, S&H, slew, envelopes, 0,1 s a minutos |
| Feedback Matrix | 4 | origem/destino, ganho, atraso, filtro, saturação, mute de emergência |
| Cut-up Engine | 3 | slice 10 ms+, microloops, reorder, repeat, reverse, colisões, seed |
| Analyzer | 2 | RMS, espectro, envelope, correlação estéreo, densidade de transientes |
| Sickness reference preset | 5 | aproxima métricas documentadas, todos os parâmetros editáveis |

## Regras

1. Nenhum módulo entra na UI antes de processar áudio.
2. Cada módulo tem teste de host quando o DSP é independente de Android.
3. O feedback nasce desligado e com limite de ganho; o panic corta o retorno.
4. Modelos são funcionais, não cópias de firmware ou circuitos proprietários.
5. Nenhum sample de terceiros é incluído no APK.
