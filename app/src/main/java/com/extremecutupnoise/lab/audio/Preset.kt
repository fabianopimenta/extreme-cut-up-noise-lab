package com.extremecutupnoise.lab.audio

/**
 * Preset artístico: captura uma configuração completa do motor (todos os
 * parâmetros DSP) num único nome. Aplicar um preset redefine todos os
 * controles da interface para os valores do preset.
 *
 * Os valores de hardPanMode seguem o enum SignalChain::HardPanMode:
 *   0 = Dual Mono (L e R independentes)
 *   1 = Alternate (cada burst dispara 100 % L ou 100 % R)
 *   2 = Invert (inversão de fase L/R)
 */
data class Preset(
    val id: String,
    val name: String,
    val description: String,

    // --- Noise Plethora ---------------------------------------------------
    val noiseLevel: Float = 0.30f,
    val noiseColor: Int = NativeEngine.NOISE_WHITE,
    val noiseDensity: Float = 1f,
    val panNoise: Float = 0f,

    // --- Extreme Bass -----------------------------------------------------
    val bassHz: Float = 55f,
    val bassLevel: Float = 0.40f,
    val bassFm: Float = 0f,
    val bassHarmonics: Float = 0.2f,
    val panBass: Float = 0f,

    // --- Distortion -------------------------------------------------------
    val distType: Int = NativeEngine.DIST_CLEAN,
    val distDrive: Float = 0.35f,
    val distMix: Float = 0f,

    // --- Filter / formants ------------------------------------------------
    val filterMode: Int = NativeEngine.FILTER_LP,
    val cutoffHz: Float = 6000f,
    val resonance: Float = 0.707f,
    val formantMorph: Float = 0f,

    // --- Master -----------------------------------------------------------
    val masterDb: Float = -12f,
    val ceilingDb: Float = -1f,

    // --- Feedback ---------------------------------------------------------
    val feedbackGain: Float = 0f,

    // --- Hard Pan / Instability / Cut-Up ----------------------------------
    val hardPanMode: Int = 0, // kHardPanDualMono
    val instability: Float = 0f,
    val cutUpEnabled: Boolean = false,
    val cutUpDensity: Float = 0.5f,
    val cutUpProbability: Float = 0.5f,
) {
    /** Aplica este preset ao motor via controlador. */
    fun apply(controller: AudioController) {
        controller.setNoiseLevel(noiseLevel)
        controller.setNoiseColor(noiseColor)
        controller.setNoiseDensity(noiseDensity)
        controller.setPanNoise(panNoise)

        controller.setBassHz(bassHz)
        controller.setBassLevel(bassLevel)
        controller.setBassFm(bassFm)
        controller.setBassHarmonics(bassHarmonics)
        controller.setPanBass(panBass)

        controller.setDistType(distType)
        controller.setDistDrive(distDrive)
        controller.setDistMix(distMix)

        controller.setFilterMode(filterMode)
        controller.setCutoffHz(cutoffHz)
        controller.setResonance(resonance)
        controller.setFormantMorph(formantMorph)

        controller.setMasterDb(masterDb)
        controller.setCeilingDb(ceilingDb)

        controller.setFeedbackGain(feedbackGain)

        controller.setHardPanMode(hardPanMode)
        controller.setInstability(instability)

        controller.setCutUpEnabled(cutUpEnabled)
        controller.setCutUpDensity(cutUpDensity)
        controller.setCutUpProbability(cutUpProbability)
    }
}

/**
 * Coleção de presets artísticos calibrados com base na Seção 4 de
 * @docs/HARD_PANNING_SPEC.md (Compilação Hard Panning). Cada preset é um
 * ponto de partida sonoro distinto para exploração de ruído, cut-up e
 * hard pan.
 */
object Presets {
    private val presets = listOf(
        // ──────────────────────────────────────────────────────────────
        // 01. Sickness — cortes cirúrgicos ultrarrápidos, estática
        // saturada de alta densidade + vácuos de silêncio absoluto.
        // ──────────────────────────────────────────────────────────────
        Preset(
            id = "sickness",
            name = "Sickness",
            description = "Cortes cirúrgicos ultrarrápidos, estática saturada de alta densidade " +
                "+ vácuos de silêncio absoluto.",
            noiseLevel = 0.9f,
            noiseColor = NativeEngine.NOISE_WHITE,
            noiseDensity = 1f,
            bassHz = 60f,
            bassLevel = 0.2f,
            distType = NativeEngine.DIST_HARD,
            distDrive = 0.85f,
            distMix = 0.8f,
            filterMode = NativeEngine.FILTER_HP,
            cutoffHz = 1200f,
            resonance = 1.0f,
            masterDb = -8f,
            ceilingDb = -1f,
            feedbackGain = 0.4f,
            hardPanMode = 0, // dual mono
            instability = 0.1f,
            cutUpEnabled = true,
            cutUpDensity = 0.9f,
            cutUpProbability = 0.85f,
        ),
        // ──────────────────────────────────────────────────────────────
        // 02. Kazumoto Endo — velocidade extrema de corte (rajadas de
        // 10ms–40ms), transientes agudos cortantes e glitches.
        // ──────────────────────────────────────────────────────────────
        Preset(
            id = "kazumoto_endo",
            name = "Kazumoto Endo",
            description = "Velocidade extrema de corte (rajadas de 10 ms–40 ms), transientes " +
                "agudos cortantes e glitches.",
            noiseLevel = 0.8f,
            noiseColor = NativeEngine.NOISE_PINK,
            noiseDensity = 0.9f,
            bassHz = 80f,
            bassLevel = 0.25f,
            distType = NativeEngine.DIST_CRUSH,
            distDrive = 0.7f,
            distMix = 0.75f,
            filterMode = NativeEngine.FILTER_BP,
            cutoffHz = 3000f,
            resonance = 6.0f,
            masterDb = -10f,
            ceilingDb = -2f,
            feedbackGain = 0.2f,
            hardPanMode = 1, // alternate L/R
            instability = 0.7f,
            cutUpEnabled = true,
            cutUpDensity = 0.95f,
            cutUpProbability = 0.9f,
        ),
        // ──────────────────────────────────────────────────────────────
        // 03. Facialmess — paredão saturado (crest factor 1–3 dB),
        // médios-graves densos, feedback contínuo com rupturas brutais.
        // ──────────────────────────────────────────────────────────────
        Preset(
            id = "facialmess",
            name = "Facialmess",
            description = "Paredão saturado (crest factor 1–3 dB), médios-graves densos, " +
                "feedback contínuo com rupturas brutais.",
            noiseLevel = 1.0f,
            noiseColor = NativeEngine.NOISE_BROWN,
            noiseDensity = 1f,
            bassHz = 70f,
            bassLevel = 0.85f,
            distType = NativeEngine.DIST_ASYMMETRIC,
            distDrive = 0.95f,
            distMix = 0.9f,
            filterMode = NativeEngine.FILTER_LP,
            cutoffHz = 2500f,
            resonance = 2.0f,
            masterDb = -4f,
            ceilingDb = 0f,
            feedbackGain = 0.7f,
            hardPanMode = 0, // dual mono
            instability = 0.3f,
            cutUpEnabled = true,
            cutUpDensity = 0.6f,
            cutUpProbability = 0.5f,
        ),
        // ──────────────────────────────────────────────────────────────
        // 04. Xome — circuit bending, Instabilidade S&H no máximo,
        // ressonância metálica e conflito de fase.
        // ──────────────────────────────────────────────────────────────
        Preset(
            id = "xome",
            name = "Xome",
            description = "Circuit bending, Instabilidade S&H no máximo, ressonância metálica " +
                "e conflito de fase.",
            noiseLevel = 0.7f,
            noiseColor = NativeEngine.NOISE_WHITE,
            noiseDensity = 1f,
            bassHz = 50f,
            bassLevel = 0.3f,
            distType = NativeEngine.DIST_FOLD,
            distDrive = 0.8f,
            distMix = 0.85f,
            filterMode = NativeEngine.FILTER_BP,
            cutoffHz = 4000f,
            resonance = 12.0f,
            masterDb = -12f,
            ceilingDb = -3f,
            feedbackGain = 0.3f,
            hardPanMode = 2, // invert phase
            instability = 1.0f,
            cutUpEnabled = true,
            cutUpDensity = 0.5f,
            cutUpProbability = 0.6f,
        ),
        // ──────────────────────────────────────────────────────────────
        // 05. Developer — modo Alternado L/R frenético, alta frequência
        // granulada e deslocamentos bruscos de panorama.
        // ──────────────────────────────────────────────────────────────
        Preset(
            id = "developer",
            name = "Developer",
            description = "Modo Alternado L/R frenético, alta frequência granulada e " +
                "deslocamentos bruscos de panorama.",
            noiseLevel = 0.85f,
            noiseColor = NativeEngine.NOISE_PINK,
            noiseDensity = 0.8f,
            bassHz = 55f,
            bassLevel = 0.35f,
            distType = NativeEngine.DIST_SOFT,
            distDrive = 0.5f,
            distMix = 0.5f,
            filterMode = NativeEngine.FILTER_HP,
            cutoffHz = 5000f,
            resonance = 0.707f,
            masterDb = -14f,
            ceilingDb = -2f,
            feedbackGain = 0.25f,
            hardPanMode = 1, // alternate L/R
            instability = 0.5f,
            cutUpEnabled = true,
            cutUpDensity = 0.85f,
            cutUpProbability = 0.75f,
        ),
        // ──────────────────────────────────────────────────────────────
        // 06. Boar — pressão extrema nos médios-graves, ExtremeBass
        // empurrando a distorção e cortes rítmicos pesados.
        // ──────────────────────────────────────────────────────────────
        Preset(
            id = "boar",
            name = "Boar",
            description = "Pressão extrema nos médios-graves, ExtremeBass empurrando a " +
                "distorção e cortes rítmicos pesados.",
            noiseLevel = 0.4f,
            noiseColor = NativeEngine.NOISE_BROWN,
            noiseDensity = 1f,
            bassHz = 45f,
            bassLevel = 1.0f,
            bassFm = 0.4f,
            bassHarmonics = 0.9f,
            distType = NativeEngine.DIST_HARD,
            distDrive = 0.9f,
            distMix = 0.85f,
            filterMode = NativeEngine.FILTER_LP,
            cutoffHz = 800f,
            resonance = 1.5f,
            masterDb = -6f,
            ceilingDb = -1f,
            feedbackGain = 0.5f,
            hardPanMode = 0, // dual mono
            instability = 0.2f,
            cutUpEnabled = true,
            cutUpDensity = 0.7f,
            cutUpProbability = 0.7f,
        ),
    )

    /** Todos os presets disponíveis. */
    val all: List<Preset> get() = presets

    /** Busca um preset pelo id. Retorna null se não encontrar. */
    fun byId(id: String): Preset? = presets.find { it.id == id }

    /** Preset padrão (primeiro da lista). */
    val default: Preset get() = presets.first()
}
