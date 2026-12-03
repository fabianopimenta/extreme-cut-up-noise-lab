# Relatório de Erros — CI Android Debug APK (Run 47002653396)

**Commit:** `3cbd6ced4611694487a0587123f74b5f59dba2d9`
**Workflow:** `Android Debug APK` (`.github/workflows/android-debug.yml`)
**Job falho:** `dsp-tests` (Host DSP tests) — passo "Run" (`ctest`)
**Job pulado:** `android-debug` (Debug APK) — depende de `dsp-tests`
**Status:** Build compilou com sucesso; falha em tempo de execução dos testes

---

## 1. Resumo

O workflow foi disparado pelo push para `main`. O job `dsp-tests` executou:
1. Checkout ✅
2. Configure (cmake) ✅
3. Build (cmake --build) ✅ — código compila e linka
4. **Run (ctest) ❌** — um ou mais testes falharam
5. Post Checkout ✅

Como o `dsp-tests` falhou com `conclusion: failure`, o job `android-debug` foi pulado e **nenhum APK foi gerado**.

Os logs do job não estão acessíveis via API GitHub (403). Este relatório documenta todos os problemas potenciais encontrados por análise estática do código, com números de linha, para auxiliar o Gemini a identificar a causa exata.

---

## 2. Arquivos Analisados

| Arquivo | Caminho |
|---------|---------|
| Testes host | `tests/host/dsp_tests.cpp` |
| CMake testes | `tests/host/CMakeLists.txt` |
| Parâmetros | `app/src/main/cpp/core/Params.h` |
| SignalChain (header) | `app/src/main/cpp/core/SignalChain.h` |
| SignalChain (impl) | `app/src/main/cpp/core/SignalChain.cpp` |
| Workflow CI | `.github/workflows/android-debug.yml` |

---

## 3. Erros e Problemas Encontrados (com Linhas)

### 3.1. `tests/host/dsp_tests.cpp`

#### ⚠️ Linha 240–259: `testHardPanningScenes` definida FORA do namespace anônimo

```cpp
}  // namespace        // linha 237 — fecha namespace anônimo

void testHardPanningScenes() {   // linha 240 — FORA do namespace
    ...
    check(false, "NaN/Inf in sickness_hp output", __LINE__);  // linha 256
}
```

Embora `check` esteja visível (namespace anônimo torna membros acessíveis no escopo global do TU), a função está fora do namespace `ecunl` e não usa qualificação. Não é erro de compilação, mas é uma inconsistência estrutural. Mais importante: a função **não chama `chain.setRunning(true)`**, então `fade = 0` e o output é sempre zero — o teste não valida hard panning de fato.

#### ⚠️ Linha 117: Comparação exata de ponto flutuante

```cpp
CHECK(value == 0.0f);   // linha 117 — testPanicZerosOutput
```

Após `panic()` com corte seco (minha alteração), `hardMuted_ = true` e `fadeGain_ = 0`. No render, `hardMuted` zera `left` e `right` explicitamente (linhas 356–359 de SignalChain.cpp). Valores devem ser exatamente `0.0f`. Esse teste **deveria passar** com corte seco. Se falhar, pode ser problema de `sanitize()` ou de ordem de operações no render.

#### ⚠️ Linha 186–193: `testLimitersIndependentLr` testa limiting que não existe no render

```cpp
chain.render(buf, 512, 2);   // linha 186

const float ceiling = std::pow(10.0f, -6.0f * 0.05f);  // linha 188
bool lLimited = true;
for (int i = 0; i < 512; ++i) {
    if (std::fabs(buf[i * 2]) > ceiling + 1.0e-4f) lLimited = false;  // linha 191
}
check(lLimited, "L channel limited by ceiling", __LINE__);  // linha 193
```

**Problema:** O `render()` em `SignalChain.cpp` (linhas 294–378) **não chama nunca `lanes_[i].limiter[channel].process()`**. Os limiters são preparados (linha 18 de SignalChain.cpp `prepare`) mas nunca processados no loop de render. O teste injeta `buf[i*2] = 10.0f` antes do render, mas o render **sobrescreve** o buffer com o output da chain (não processa entrada). Se o output gerado (noise+bass com defaults) exceder -6 dB (~0.501 linear), o teste falhará porque não há limiting aplicado.

#### ⚠️ Linha 261–271: `main()` chama testes em sequência; primeira falha não interrompe

```cpp
int main() {
    ...
    testAllLanesSilent();
    testLaneDecorrelation();
    testPanicZerosOutput();
    testNoNaNInfUnderExtremeParams();
    testHpfRemovesDc();
    testLimitersIndependentLr();
    testParamIdContract();
    testHardPanningScenes();
    std::printf("Test complete. Failures: %d\n", failures);
    return failures > 0 ? 1 : 0;
}
```

Todos os testes rodam mesmo após falhas. O contador `failures` acumula. Não é possível saber qual teste falhou sem os logs.

---

### 3.2. `app/src/main/cpp/core/SignalChain.cpp` (minhas alterações)

#### ⚠️ Linha 308–309: `fade` lido de `fadeTarget_` (atômico), não de `fadeGain_`

```cpp
const bool hardMuted = hardMuted_.load(std::memory_order_relaxed);  // linha 307
const float fade = fadeTarget_.load(std::memory_order_relaxed);      // linha 308
const float gainMaster = masterGain_.next() * fade;                  // linha 309
```

Em `setRunning()` (linha 206–210), tanto `fadeTarget_` quanto `fadeGain_` são definidos imediatamente (corte seco). Em `panic()` (linha 229–237), ambos são zerados. Isso está consistente. Não parece ser a causa da falha.

#### ⚠️ Linha 229–237: `panic()` não zera buffers de estado internos

```cpp
void SignalChain::panic() {
    hardMuted_.store(true, ...);
    fadeTarget_.store(0.0f, ...);
    fadeGain_.store(0.0f, ...);
    // Output zerado pelo hardMuted check no render().
}
```

O panic não reseta filtros, distorção, cut-up, etc. Se um teste depender de estado limpo após panic, pode haver resíduo. Mas `testPanicZerosOutput` apenas verifica output zero no próximo bloco, o que `hardMuted` garante.

#### ⚠️ Linha 337: `cutup.process()` multiplica o sinal

```cpp
laneOut *= lanes_[i].cutup.process();   // linha 337
```

Com `cutRate = 1.0` e `silenceRatio = 0.0` (teste `testNoNaNInfUnderExtremeParams`, linha 129–130), a cut-up engine pode retornar 0 (silêncio) ou valores amplificados. Se `process()` retornar valores > 1.0 ou NaN/Inf, o teste de isfinite (linhas 141–144) falharia.

---

### 3.3. `app/src/main/cpp/core/SignalChain.h`

#### ⚠️ Linha 202: `setRunning` declarado mas comportamento alterado (corte seco)

```cpp
void setRunning(bool running);   // linha 202
// Comentário na linha 201: "Fade de transporte: rampa linear de 150 ms."
```

O comentário da linha 201 ainda fala em "rampa linear de 150 ms" mas a implementação (linha 206–210 do .cpp) é corte seco. Não afeta testes, mas é inconsistente.

#### ⚠️ Linha 259: `hardPanAltCounter_` inicializado em prepare/reset, mas não há validação de `sampleRate_`

```cpp
int hardPanAltCounter_ = 0;   // linha 270
```

Em `prepare()` (linha 36 do .cpp): `hardPanAltCounter_ = static_cast<int>((ms * 0.001f) * sampleRate_)`. Se `sampleRate_` for inválido, pode gerar contador 0 ou negativo. No `render()` (linha 269 do .cpp): `--hardPanAltCounter_ <= 0` inverte imediatamente. Com `sampleRate = 48000` (teste), `ms = 20–200`, contador = 960–9600. OK.

---

### 3.4. `app/src/main/cpp/core/Params.h`

#### ✅ Linha 7–51: Contrato de IDs de parâmetro

Os IDs estão alinhados com o teste `testParamIdContract` (linhas 197–235 do dsp_tests.cpp):
- Master: 0, 1, 2 ✅
- Lane 0–3: 3–26 ✅
- Cut-up/HardPan/Instability: 27–31 ✅

Não há erro aqui.

---

### 3.5. `tests/host/CMakeLists.txt`

#### ⚠️ Linha 9–12: Apenas `SignalChain.cpp` é compilado

```cmake
add_executable(dsp_tests
    dsp_tests.cpp
    ${CORE_DIR}/SignalChain.cpp
)
```

Se `SignalChain.h` incluir headers com implementações não-inline (ex: `Distortion.h`, `Filters.h`, `CutUpEngine.h`) cujos `.cpp` correspondentes não estejam na compilação, o linker falharia. Como o build passou, as implementações devem estar inline nos headers ou o linker resolveu de outra forma. Não é erro atual, mas é frágil.

---

## 4. Hipóteses de Causa Raiz (ordem de probabilidade)

| Hipótese | Por quê | Arquivo / Linha |
|----------|---------|-----------------|
| **H1: `testLimitersIndependentLr` falha** — limiter nunca chamado no render | Output não limitado excede -6 dB ceiling | `SignalChain.cpp` linhas 294–378 (ausência de `limiter.process()`) |
| **H2: `testNoNaNInfUnderExtremeParams` falha** — destruição máxima causa NaN/Inf | Distorção drive 1.0 + ressonância SVF 22.707 + cut-up density 1.0 | `SignalChain.cpp` linhas 168–179, 337; `dsp_tests.cpp` linhas 122–146 |
| **H3: `testLaneDecorrelation` falha** — correlation > 0.2 ou RMS <= 0.05 | Cut-up engine silencia ou sinal muito fraco com defaults | `SignalChain.cpp` linha 337; `dsp_tests.cpp` linhas 79–98 |
| **H4: `testPanicZerosOutput` falha** — valor não é exatamente 0.0f | Comparação exata `== 0.0f` com float; `sanitize()` pode não zerar | `dsp_tests.cpp` linha 117; `SignalChain.cpp` linhas 356–359, 361–362 |

---

## 5. Recomendações para o Gemini

1. **Reproduzir localmente:** Compilar e rodar `tests/host/dsp_tests.cpp` com `ctest` para ver qual teste falha e a mensagem exata.
2. **Verificar `testLimitersIndependentLr`:** Confirmar se `limiter[channel].process()` está sendo chamado no `render()`. Se não, adicionar chamada ao limiter no loop de frames (após cut-up, antes do hard pan).
3. **Verificar `testNoNaNInfUnderExtremeParams`:** Com destruction=1.0, verificar se `Distortion::setDrive(1.0)` e `Svf::setResonance(22.707f)` produzem valores finitos. Adicionar `sanitize()` ou clamping se necessário.
4. **Verificar `testLaneDecorrelation`:** Confirmar que lanes ativas produzem sinal suficiente (RMS > 0.05) e que cut-up não silencia tudo com defaults.
5. **Acessar logs do CI:** Usar `gh api` com autenticação ou acessar a URL do job para ler o output do `ctest --output-on-failure`:
   - `https://github.com/fabianopimenta/extreme-cut-up-noise-lab/actions/runs/47002653396/job/143899195611`

---

## 6. Status do APK

Como o job `dsp-tests` falhou, o job `android-debug` foi **pulado** (`conclusion: skipped`). Nenhum artefato `app-debug.apk` foi gerado. O build antigo permanece em `C:\Users\PONTO\Desktop\app-debug.apk` (01/12/2026 02:30).

Após corrigir os testes e fazer um novo push para `main`, o CI será re-disparado e, se passar, o APK poderá ser baixado como artefato `extreme-cut-up-noise-lab-debug`.

---