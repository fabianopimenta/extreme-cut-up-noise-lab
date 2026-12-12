# BUILD

## Versões fixadas

| Ferramenta | Versão |
|---|---|
| JDK | 17 (Temurin) |
| Gradle | 8.14.3 (wrapper) |
| Android Gradle Plugin | 8.13.2 |
| Kotlin | 2.2.21 |
| Compose BOM | 2025.06.01 |
| Activity Compose | 1.10.1 |
| Lifecycle | 2.9.1 |
| compileSdk / targetSdk | 36 |
| minSdk | 29 |
| NDK | 27.0.12077973 |
| CMake | 3.22.1 |
| Oboe | 1.11.2 (FetchContent, tag fixa) |

Todas as dependências estão em `gradle/libs.versions.toml`. Não usar versões flutuantes.

> **Nota:** as versões de Compose de 2026 exigem AGP 9.1+ e `compileSdk 37`. Enquanto o projeto estiver em AGP 8.13/compileSdk 36, o BOM fica em 2025.06.01. A migração para AGP 9 será feita numa fase própria, com o CI verde antes e depois.

## Requisitos

1. JDK 17 (`JAVA_HOME`).
2. Android SDK com `platforms;android-36`, `build-tools;36.0.0`, `platform-tools`.
3. NDK e CMake instalados via `sdkmanager`:
   ```bash
   sdkmanager "ndk;27.0.12077973" "cmake;3.22.1"
   ```
4. Licenças aceites:
   ```bash
   sdkmanager --licenses
   ```
5. `local.properties` com `sdk.dir=...` (não versionado).

## Compilar o APK

```bash
./gradlew :app:assembleDebug
```

O primeiro build descarrega AGP/Kotlin/Compose e clona o Oboe (tag 1.11.2). O APK fica em `app/build/outputs/apk/debug/app-debug.apk`.

ABIs incluídas: `arm64-v8a` e `x86_64` (dispositivos reais e emulador 64-bit). Reduzir ABIs acelera o CI; não adicionar `armeabi-v7a` sem necessidade.

## Compilar o APK de release

```bash
./gradlew :app:assembleRelease
```

O release compila o DSP nativo com `-O3 -DNDEBUG` e o APK fica em
`app/build/outputs/apk/release/app-release.apk`.

Assinatura (variáveis de ambiente, lidas por `app/build.gradle.kts`):

| Variável | Conteúdo |
|---|---|
| `KEYSTORE_FILE` | caminho para a keystore |
| `KEYSTORE_PASSWORD` | password da keystore |
| `KEY_ALIAS` | alias da chave |
| `KEY_PASSWORD` | password da chave |

Se alguma faltar, ou o ficheiro não existir, o build usa a debug keystore
(fallback seguro: `assembleRelease` local não falha, mas o APK não serve para
distribuição). Nenhuma keystore nem password é versionada; `.gitignore` cobre
`*.jks` e `*.keystore`.

## Testes

Testes DSP puros (sem Android/Oboe):

```bash
cmake -S tests/host -B build-host -DCMAKE_BUILD_TYPE=Release
cmake --build build-host --parallel
ctest --test-dir build-host --output-on-failure
```

Testes Kotlin:

```bash
./gradlew :app:testDebugUnitTest
```

## Executar no aparelho

```bash
adb install -r app/build/outputs/apk/debug/app-debug.apk
```

Recomendado: Android 15+ com 8 GB RAM. Abrir em landscape, baixar o volume antes de premir PLAY.

## CI

`.github/workflows/android-debug.yml` corre em cada push para `main`:

1. Testes DSP no host (Ubuntu + CMake).
2. Instala SDK/NDK/CMake e aceita licenças.
3. `testDebugUnitTest` + `assembleDebug`.
4. Publica o APK e os relatórios de teste como artifacts.

Nenhum segredo é necessário. O workflow falha se o APK não for gerado.

`.github/workflows/release.yml` corre em tags `v*` (ou manualmente):

1. Job `test-dsp`: `ctest` no host Ubuntu; bloqueia o release se falhar.
2. Job `build-release`: JDK 17, Android SDK 36, NDK 27 e CMake 3.22.1;
   keystore PKCS12 a partir de `secrets.KEYSTORE_BASE64` (ou efémera, se o
   segredo não existir); `assembleRelease` com `-O3`.
3. Publica o APK como artifact e, em tags, anexa-o ao GitHub Release.
