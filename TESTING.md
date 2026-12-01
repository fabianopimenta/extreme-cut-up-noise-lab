# TESTING

## O que já é testado

### DSP no host (CTest, sem Android)

| Teste | Verifica |
|---|---|
| `testSineFrequency` | 1 kHz gera ~2000 zero-crossings por segundo |
| `testWhiteNoiseBounds` | amostras em [−1, 1], RMS ≈ 0,577 |
| `testSmoothedValueConverges` | suavização converge e estabiliza |
| `testLimiterCeiling` | limiter nunca excede o ceiling (−6 dB) |
| `testMutedOutputIsSilent` | mute produz zeros exatos |
| `testChainFadeAndStereo` | fade sobe, canais L/R idênticos com fonte mono |
| `testChainRespectsCeiling` | cadeia completa respeita −9 dB e usa a headroom |
| `testFadeTargetReachesZero` | fade de paragem assenta em zero |
| `testFadeOutIsRampNotCut` | rampa de 150 ms ± 1 bloco, monótona e a terminar em zero exato (regressão do STOP a cortar a seco) |
| `testPanicIsSilent` | `panic()` zera a saída no bloco seguinte |

### Kotlin

`LevelMathTest`: dB a partir de linear, posição do medidor, clamp, silêncio.

### CI

- Job `host-tests`: configura, compila e corre `ctest`.
- Job `android`: `testDebugUnitTest`, `assembleDebug`, publica APK e relatórios.
- O workflow falha se o APK não existir.

## O que ainda não é testado

- Som real, latência e underruns num aparelho físico.
- Qualidade artística do cut-up (só existe na Fase 3).
- Gravação/exportação WAV (Fase 2).
- Persistência de projeto e recuperação de crash (Fase 3).
- Stress de 30/60 minutos, 8 canais, 8 efeitos simultâneos (Fase 6).
- Térmica e throttling.

**Nenhuma estabilidade é declarada com base apenas em compilação.**

## Validação no dispositivo (checklist)

1. Instalar o APK; abrir em landscape.
2. Premir PLAY; confirmar áudio e medidores.
3. Mexer gain, ceiling e níveis com áudio a correr: sem cliques nem cortes.
4. Premir STOP; confirmar fade e ausência de estouro.
5. Bloquear/desbloquear o ecrã e mudar de saída (alto-falante ↔ auscultadores ↔ Bluetooth): o stream deve recuperar ou mostrar erro legível.
6. Verificar `XRUN` após 10 minutos de reprodução.
7. Confirmar que o volume máximo nunca excede o ceiling.

Registar: modelo, versão Android, taxa, burst, latência, XRUN, comportamento térmico.

## Stress planeado (Fase 6)

- 30 e 60 minutos contínuos.
- 8 canais de sampler + granular + glitch + feedback.
- Alterações rápidas de parâmetros.
- Interrupções de áudio e mudança de rota.
- Medir CPU, RAM, underruns, temperatura e falhas.
- Critério: sem crash, sem corrupção de projeto, sem crescimento ilimitado de memória.
