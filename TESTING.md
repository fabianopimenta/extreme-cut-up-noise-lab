# TESTING

## O que já é testado

### DSP no host (CTest, sem Android)

| Teste | Verifica |
|---|---|
| `testSineFrequency` | 1 kHz gera ~2000 zero-crossings por segundo |
| `testWhiteNoiseBounds` | amostras em [−1, 1], RMS ≈ 0,577 |
| `testSmoothedValueConverges` | suavização converge e estabiliza |
| `testLimiterCeiling` | limiter nunca excede o ceiling (−6 dB) |
| `testNoiseColorsAreBounded` | as três cores de ruído são finitas e têm RMS útil |
| `testNoiseSpectralTilt` | cruzamentos branco > rosa > castanho |
| `testNoiseDensityGate` | densidade 0 % é silêncio, 5 % é esparso, 100 % é contínuo |
| `testBassFrequency` | 60 Hz gera 120 cruzamentos por segundo |
| `testBassStaysBounded` | FM e harmónicos no máximo continuam em ±1 |
| `testSvfLowpass` | passa-baixo atenua 10× acima do corte |
| `testSvfHighpass` | passa-alto atenua 25× abaixo do corte |
| `testSvfBandpass` | passa-banda tem ganho > 0,4 no centro |
| `testFormantBankIsStable` | varrimento A→E→I→O→U em 1 s mantém-se finito |
| `testDistortionIsBoundedAndFinite` | os seis modelos são finitos e ≤ ±4 |
| `testDistortionSoftCompressesPeaks` | soft clip comprime picos abaixo de 0,5 |
| `testChainFadeAndStereo` | fade sobe, canais L/R idênticos com fonte mono |
| `testChainRespectsCeiling` | cadeia completa respeita −9 dB e usa a headroom |
| `testChainPanIsolation` | pan a −1 deixa o canal direito em zero exato |
| `testFadeTargetReachesZero` | fade de paragem assenta em zero |
| `testFadeOutIsRampNotCut` | rampa de 150 ms ± 1 bloco, monótona e a terminar em zero exato (regressão do STOP a cortar a seco) |
| `testPanicIsSilent` | `panic()` zera a saída no bloco seguinte |
| `testAnalyzerBands` | 800 Hz cai na sexta banda (centro ~800 Hz) |
| `testAnalyzerCorrelation` | sinais iguais dão +1, opostos dão −1 |
| `testKillswitchSilencesLane` | killswitch zera só a lane alvo |
| `testKillswitchOneLaneOthersContinue` | cortar uma lane não silencia as outras |
| `testLaneSampleReverseMicroLoop` | sample carregado toca em reverse e faz micro-loop |
| `testCutUpNeverSilencesMaster` | Cut-Up ativo (density/probability a 1) não silencia o master |
| `testNoAutomaticSilence` | 5 s contínuos sem gate automático no barramento |
| `testGranularEngine` | grão dispara na rising edge e mantém-se finito |

### Kotlin

`LevelMathTest`: dB a partir de linear, posição do medidor, clamp, silêncio.

### CI

- Job `dsp-tests`: configura, compila e corre `ctest`.
- Job `android-debug`: `testDebugUnitTest`, `assembleDebug`, publica APK e relatórios.
- O workflow falha se o APK não existir.

## O que ainda não é testado

- Som real, latência e underruns num aparelho físico.
- Qualidade artística do cut-up (os testes verificam apenas invariantes de sinal).
- Conteúdo do WAV gravado (o teste de host não escreve ficheiros; verifica-se no aparelho).
- Persistência de projeto e recuperação de crash (Fase 3).
- Stress de 30/60 minutos, 8 canais, 8 efeitos simultâneos (Fase 6).
- Térmica e throttling.

**Nenhuma estabilidade é declarada com base apenas em compilação.**

## Validação no dispositivo (checklist)

1. Instalar o APK; abrir em landscape.
2. Premir PLAY; confirmar áudio e medidores.
3. Mexer gain, ceiling e níveis com áudio a correr: sem cliques nem cortes.
4. Premir STOP; confirmar fade e ausência de estouro.
5. Percorrer os painéis: WHITE/PINK/BROWN, DENSITY, FREQ 30–150 Hz, FM, HARM, os seis modelos de distorção, LP/BP/HP/VOCAL/BYPASS e o VOWEL MORPH.
6. Em VOCAL, arrastar o morph e confirmar que as vogais mudam sem estalo.
7. Gravar 30 s em 24 bit, parar, e abrir o WAV por USB: deve abrir e tocar. Confirmar que `AMOSTRAS PERDIDAS` fica em 0.
8. Bloquear/desbloquear o ecrã e mudar de saída (alto-falante ↔ auscultadores ↔ Bluetooth): o stream deve recuperar ou mostrar erro legível.
9. Verificar `XRUN` após 10 minutos de reprodução.
10. Confirmar que o volume máximo nunca excede o ceiling.

Registar: modelo, versão Android, taxa, burst, latência, XRUN, comportamento térmico.

## Stress planeado (Fase 6)

- 30 e 60 minutos contínuos.
- 8 canais de sampler + granular + glitch + feedback.
- Alterações rápidas de parâmetros.
- Interrupções de áudio e mudança de rota.
- Medir CPU, RAM, underruns, temperatura e falhas.
- Critério: sem crash, sem corrupção de projeto, sem crescimento ilimitado de memória.
