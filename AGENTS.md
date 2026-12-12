# AGENTS.md

Instrucoes para sessoes OpenCode neste repositorio. Fontes de verdade:
`BUILD.md`, `ARCHITECTURE.md`, `TESTING.md`, `DSP-MODULES.md`. Os relatorios na
raiz (`HANDOFF.md`, `GEMINI_ANALYSIS_REPORT*`, `report_dsp_errors.md`,
`CORRELATION_FIX_SUMMARY.md`, ...) sao historico gerado, nao especificacao.

## Projeto

Instrumento Android de harsh noise: Kotlin/Compose + DSP C++ com Oboe, 4 lanes
com sampler. `SignalChain` e C++ puro para correr tambem nos testes de host.

## Comandos (Windows: usar `gradlew.bat`)

```powershell
.\gradlew.bat :app:assembleDebug --no-daemon      # APK: app/build/outputs/apk/debug/app-debug.apk
.\gradlew.bat :app:testDebugUnitTest --no-daemon  # testes Kotlin
```

Testes DSP de host (o que o CI corre):

```bash
cmake -S tests/host -B build-host -DCMAKE_BUILD_TYPE=Release
cmake --build build-host --parallel
ctest --test-dir build-host --output-on-failure
```

- Usar `build-host/` (ignorado pelo git). `build-cmake/`, `build-msys/`,
  `build-host-check/` sao restos de tentativas; nao versionar.
- Neste host Windows o CMake de host pode falhar (sem MSVC/Windows SDK: erro
  `CMAKE_RC_COMPILER` ou falta de `<cstdio>`). Validar so a compilacao com o
  clang do NDK 27:
  `<sdk>/ndk/27.0.12077973/toolchains/llvm/prebuilt/windows-x86_64/bin/clang++.exe
  --target=x86_64-linux-android29 -std=c++20 -O2 -Wall -Wextra
  -Iapp/src/main/cpp/core -c <file>.cpp`
- Compilar nao e executar. O `ctest` real corre no CI (Ubuntu e Windows).
  Sem dispositivo `adb` ligado, nao afirmar validacao de audio, latencia ou UI.

## Regras do DSP (quebrar isto e regressao)

- `SignalChain::render` corre na thread de audio: zero alocacao, I/O, locks ou
  logging. Buffers e vectores sao alocados apenas em `prepare()`.
- `struct Lane` so pode ter campos mutaveis `std::atomic`; `render` faz snapshot
  por bloco (`memory_order_relaxed`) antes do loop de amostras. Nao ler atomics
  novos dentro do loop.
- Configuracao euclidiana, `cutup` e destruicao->drive/mix sao aplicados no
  inicio do bloco, nunca nos setters (que correm na thread JNI/UI).
- O killswitch manual e o unico mecanismo que pode zerar uma lane. Nao existe
  gate automatico no master; o Cut-Up so modula alternancia/retrigger/pan.
- Limiter master sempre com ceiling <= -1 dBFS.
- Carga de samples so fora da thread de audio: `loadLaneSample`/
  `clearLaneSample` publicam `sampleLoading` e drenam 15 ms; `readLaneSample`
  devolve 0.0f durante a carga.
- `core/*` nao pode incluir headers Android/Oboe nem introduzir caracteres
  nao-ASCII: estes ficheiros sao compilados pelos testes de host.

## Contrato de parametros

- IDs em `app/src/main/cpp/core/Params.h` sao append-only. Ao adicionar um ID,
  atualizar os tres lados: `Params.h`, `AudioEngine::setParam` e
  `NativeEngine.kt` (`PARAM_*`). Para controlo de UI, tambem
  `AudioController.kt` e `Preset.kt`.
- A Fase 6 ocupa 37-80 (4 lanes consecutivas por parametro).
- Simbolos JNI em `JniBridge.cpp` tem de corresponder exatamente as
  `external fun` de `NativeEngine`.

## Mapa

| Caminho | Papel |
|---|---|
| `app/src/main/cpp/core/` | DSP puro e testavel (SignalChain, filtros, limiter, granular, Params) |
| `app/src/main/cpp/AudioEngine.*`, `JniBridge.cpp` | Oboe, fades, recuperacao, ponte JNI |
| `app/src/main/java/.../audio/` | NativeEngine, AudioController (StateFlow), SampleDecoder, Preset |
| `app/src/main/java/.../ui/RackScreen.kt` | unica tela Compose (top bar, deck 2x2, inspector) |
| `tests/host/dsp_tests.cpp` | testes DSP sem Android |
| `.github/workflows/` | CI: host DSP (Ubuntu+Windows) e APK |

`AudioController` vive em `EcunlApp` (Application), nao na Activity, para o audio
sobreviver a mudancas de configuracao.

## Armadilhas

- ABI so 64-bit (`arm64-v8a`, `x86_64`); nao adicionar `armeabi-v7a`.
- Nao subir o BOM Compose acima de 2025.06.01 enquanto AGP for 8.13/compileSdk
  36; as versoes de 2026 exigem AGP 9.1+/compileSdk 37 (ver `BUILD.md`).
- Nunca versionar keystores, passwords ou tokens. `.gitignore` cobre `*.ps1`,
  `*.jks`, `*.keystore`, `ci_check.ps1` e `findstr`; o antigo `ci_check.ps1`
  (token em texto simples) foi apagado e nunca esteve rastreado.
- `assembleRelease` sem `KEYSTORE_FILE`/`KEYSTORE_PASSWORD`/`KEY_ALIAS`/
  `KEY_PASSWORD` cai na debug keystore: serve para testar, nao para publicar.
