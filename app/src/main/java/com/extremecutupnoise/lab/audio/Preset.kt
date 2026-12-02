package com.extremecutupnoise.lab.audio

/**
 * Preset artístico: captura uma configuração completa do motor (todos os
 * parâmetros DSP) num único nome. Aplicar um preset redefine todos os
 * controles da interface para os valores do preset.
 *
 * Os parâmetros de lane seguem o esquema Params.h (IDs 3–26):
 *   Lane 0: IDs 3=active, 4=panRoute, 5=destruction, 6=cutRate, 7=silenceRatio, 8=level
 *   Lane 1: IDs 9=active, 10=panRoute, 11=destruction, 12=cutRate, 13=silenceRatio, 14=level
 *   Lane 2: IDs 15=active, 16=panRoute, 17=destruction, 18=cutRate, 19=silenceRatio, 20=level
 *   Lane 3: IDs 21=active, 22=panRoute, 23=destruction, 24=cutRate, 25=silenceRatio, 26=level
 * Master: IDs 0=masterDb, 1=ceilingDb, 2=feedbackGain
 *
 * Hard pan mode segue o enum SignalChain::HardPanMode:
 *   0 = Dual Mono (L e R independentes)
 *   1 = Alternate (cada burst dispara 100 % L ou 100 % R)
 *   2 = Invert (inversão de fase L/R)
 */
data class Preset(
    // Master params (IDs 0–2)
    val masterDb: Float = -12f,
    val ceilingDb: Float = -1f,
    val feedbackGain: Float = 0f,

    // Lane params (IDs 3–26, 6 por lane × 4 lanes)
    // Lane 0
    val lane0Active: Boolean = false,
    val lane0PanRoute: Int = 0,   // 0=L, 1=R, 2=L<->R
    val lane0Destruction: Float = 0f,
    val lane0CutRate: Float = 0.5f,
    val lane0SilenceRatio: Float = 0.5f,
    val lane0Level: Float = 0.5f,

    // Lane 1
    val lane1Active: Boolean = false,
    val lane1PanRoute: Int = 0,
    val lane1Destruction: Float = 0f,
    val lane1CutRate: Float = 0.5f,
    val lane1SilenceRatio: Float = 0.5f,
    val lane1Level: Float = 0.5f,

    // Lane 2
    val lane2Active: Boolean = false,
    val lane2PanRoute: Int = 0,
    val lane2Destruction: Float = 0f,
    val lane2CutRate: Float = 0.5f,
    val lane2SilenceRatio: Float = 0.5f,
    val lane2Level: Float = 0.5f,

    // Lane 3
    val lane3Active: Boolean = false,
    val lane3PanRoute: Int = 0,
    val lane3Destruction: Float = 0f,
    val lane3CutRate: Float = 0.5f,
    val lane3SilenceRatio: Float = 0.5f,
    val lane3Level: Float = 0.5f,

    // Hard Pan / Instability / Cut-Up
    val hardPanMode: Int = 0, // kHardPanDualMono
    val instability: Float = 0f,
    val cutUpEnabled: Boolean = false,
    val cutUpDensity: Float = 0.5f,
    val cutUpProbability: Float = 0.5f,
) {
    /** Aplica este preset ao motor via controlador. */
    fun apply(controller: AudioController) {
        // Master params
        controller.setMasterDb(masterDb)
        controller.setCeilingDb(ceilingDb)
        controller.setFeedbackGain(feedbackGain)

        // Lane params
        controller.setLaneActive(0, lane0Active)
        controller.setLanePanRoute(0, lane0PanRoute)
        controller.setLaneDestruction(0, lane0Destruction)
        controller.setLaneCutRate(0, lane0CutRate)
        controller.setLaneSilenceRatio(0, lane0SilenceRatio)
        controller.setLaneLevel(0, lane0Level)

        controller.setLaneActive(1, lane1Active)
        controller.setLanePanRoute(1, lane1PanRoute)
        controller.setLaneDestruction(1, lane1Destruction)
        controller.setLaneCutRate(1, lane1CutRate)
        controller.setLaneSilenceRatio(1, lane1SilenceRatio)
        controller.setLaneLevel(1, lane1Level)

        controller.setLaneActive(2, lane2Active)
        controller.setLanePanRoute(2, lane2PanRoute)
        controller.setLaneDestruction(2, lane2Destruction)
        controller.setLaneCutRate(2, lane2CutRate)
        controller.setLaneSilenceRatio(2, lane2SilenceRatio)
        controller.setLaneLevel(2, lane2Level)

        controller.setLaneActive(3, lane3Active)
        controller.setLanePanRoute(3, lane3PanRoute)
        controller.setLaneDestruction(3, lane3Destruction)
        controller.setLaneCutRate(3, lane3CutRate)
        controller.setLaneSilenceRatio(3, lane3SilenceRatio)
        controller.setLaneLevel(3, lane3Level)

        // Hard Pan / Instability / Cut-Up
        controller.setHardPanMode(hardPanMode)
        controller.setInstability(instability)
        controller.setCutUpEnabled(cutUpEnabled)
        controller.setCutUpDensity(cutUpDensity)
        controller.setCutUpProbability(cutUpProbability)
    }
}

/**
 * Coleção de presets artísticos calibrados com base na arquitetura de 4 lanes
 * Cut-Up Harsh Noise. Cada preset é um ponto de partida sonoro distinto para
 * exploração de ruído, cut-up e hard pan.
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
            masterDb = -8f,
            ceilingDb = -1f,
            feedbackGain = 0.4f,
            hardPanMode = 0, // dual mono
            instability = 0.1f,
            cutUpEnabled = true,
            cutUpDensity = 0.9f,
            cutUpProbability = 0.85f,
            // Lane 0: No-Input Feedback ativa
            lane0Active = true,
            lane0PanRoute = 2, // L<->R
            lane0Destruction = 0.9f,
            lane0CutRate = 0.9f,
            lane0SilenceRatio = 0.1f,
            lane0Level = 1.0f,
            // Lane 1: Piezo/Metal & CD Skip
            lane1Active = true,
            lane1PanRoute = 1, // R
            lane1Destruction = 0.8f,
            lane1CutRate = 0.8f,
            lane1SilenceRatio = 0.2f,
            lane1Level = 0.9f,
            // Lane 2: Tape/Sub-Mass & Tape Stall
            lane2Active = true,
            lane2PanRoute = 0, // L
            lane2Destruction = 0.7f,
            lane2CutRate = 0.7f,
            lane2SilenceRatio = 0.3f,
            lane2Level = 0.8f,
            // Lane 3: Circuit Bend/Glitch Formant
            lane3Active = true,
            lane3PanRoute = 0, // L
            lane3Destruction = 0.6f,
            lane3CutRate = 0.6f,
            lane3SilenceRatio = 0.4f,
            lane3Level = 0.7f,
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
            masterDb = -10f,
            ceilingDb = -2f,
            feedbackGain = 0.2f,
            hardPanMode = 1, // alternate L/R
            instability = 0.7f,
            cutUpEnabled = true,
            cutUpDensity = 0.95f,
            cutUpProbability = 0.9f,
            // Lane 0
            lane0Active = true,
            lane0PanRoute = 2, // L<->R
            lane0Destruction = 0.9f,
            lane0CutRate = 0.95f,
            lane0SilenceRatio = 0.05f,
            lane0Level = 1.0f,
            // Lane 1
            lane1Active = true,
            lane1PanRoute = 0, // L
            lane1Destruction = 0.85f,
            lane1CutRate = 0.9f,
            lane1SilenceRatio = 0.1f,
            lane1Level = 0.95f,
            // Lane 2
            lane2Active = true,
            lane2PanRoute = 1, // R
            lane2Destruction = 0.75f,
            lane2CutRate = 0.8f,
            lane2SilenceRatio = 0.2f,
            lane2Level = 0.9f,
            // Lane 3
            lane3Active = true,
            lane3PanRoute = 2, // L<->R
            lane3Destruction = 0.7f,
            lane3CutRate = 0.7f,
            lane3SilenceRatio = 0.3f,
            lane3Level = 0.85f,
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
            masterDb = -4f,
            ceilingDb = 0f,
            feedbackGain = 0.7f,
            hardPanMode = 0, // dual mono
            instability = 0.3f,
            cutUpEnabled = true,
            cutUpDensity = 0.6f,
            cutUpProbability = 0.5f,
            // Lane 0
            lane0Active = true,
            lane0PanRoute = 0, // L
            lane0Destruction = 0.95f,
            lane0CutRate = 0.9f,
            lane0SilenceRatio = 0.1f,
            lane0Level = 1.0f,
            // Lane 1
            lane1Active = true,
            lane1PanRoute = 2, // L<->R
            lane1Destruction = 0.9f,
            lane1CutRate = 0.85f,
            lane1SilenceRatio = 0.15f,
            lane1Level = 0.95f,
            // Lane 2
            lane2Active = true,
            lane2PanRoute = 1, // R
            lane2Destruction = 0.8f,
            lane2CutRate = 0.75f,
            lane2SilenceRatio = 0.25f,
            lane2Level = 0.9f,
            // Lane 3
            lane3Active = true,
            lane3PanRoute = 0, // L
            lane3Destruction = 0.7f,
            lane3CutRate = 0.65f,
            lane3SilenceRatio = 0.35f,
            lane3Level = 0.85f,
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
            masterDb = -12f,
            ceilingDb = -3f,
            feedbackGain = 0.3f,
            hardPanMode = 2, // invert phase
            instability = 1.0f,
            cutUpEnabled = true,
            cutUpDensity = 0.5f,
            cutUpProbability = 0.6f,
            // Lane 0
            lane0Active = true,
            lane0PanRoute = 1, // R
            lane0Destruction = 0.8f,
            lane0CutRate = 0.7f,
            lane0SilenceRatio = 0.3f,
            lane0Level = 0.9f,
            // Lane 1
            lane1Active = true,
            lane1PanRoute = 2, // L<->R
            lane1Destruction = 0.9f,
            lane1CutRate = 0.85f,
            lane1SilenceRatio = 0.15f,
            lane1Level = 0.95f,
            // Lane 2
            lane2Active = true,
            lane2PanRoute = 0, // L
            lane2Destruction = 0.7f,
            lane2CutRate = 0.6f,
            lane2SilenceRatio = 0.4f,
            lane2Level = 0.8f,
            // Lane 3
            lane3Active = true,
            lane3PanRoute = 1, // R
            lane3Destruction = 0.6f,
            lane3CutRate = 0.5f,
            lane3SilenceRatio = 0.5f,
            lane3Level = 0.7f,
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
            masterDb = -14f,
            ceilingDb = -2f,
            feedbackGain = 0.25f,
            hardPanMode = 1, // alternate L/R
            instability = 0.5f,
            cutUpEnabled = true,
            cutUpDensity = 0.85f,
            cutUpProbability = 0.75f,
            // Lane 0
            lane0Active = true,
            lane0PanRoute = 2, // L<->R
            lane0Destruction = 0.5f,
            lane0CutRate = 0.6f,
            lane0SilenceRatio = 0.4f,
            lane0Level = 0.8f,
            // Lane 1
            lane1Active = true,
            lane1PanRoute = 0, // L
            lane1Destruction = 0.6f,
            lane1CutRate = 0.5f,
            lane1SilenceRatio = 0.5f,
            lane1Level = 0.7f,
            // Lane 2
            lane2Active = true,
            lane2PanRoute = 1, // R
            lane2Destruction = 0.55f,
            lane2CutRate = 0.5f,
            lane2SilenceRatio = 0.45f,
            lane2Level = 0.75f,
            // Lane 3
            lane3Active = true,
            lane3PanRoute = 2, // L<->R
            lane3Destruction = 0.5f,
            lane3CutRate = 0.45f,
            lane3SilenceRatio = 0.55f,
            lane3Level = 0.8f,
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
            masterDb = -6f,
            ceilingDb = -1f,
            feedbackGain = 0.5f,
            hardPanMode = 0, // dual mono
            instability = 0.2f,
            cutUpEnabled = true,
            cutUpDensity = 0.7f,
            cutUpProbability = 0.7f,
            // Lane 0
            lane0Active = true,
            lane0PanRoute = 0, // L
            lane0Destruction = 0.9f,
            lane0CutRate = 0.85f,
            lane0SilenceRatio = 0.15f,
            lane0Level = 1.0f,
            // Lane 1: sem atividade principal (foco no grave)
            lane1Active = false,
            lane1PanRoute = 0,
            lane1Destruction = 0f,
            lane1CutRate = 0.5f,
            lane1SilenceRatio = 0.5f,
            lane1Level = 0.5f,
            // Lane 2: sem atividade principal
            lane2Active = false,
            lane2PanRoute = 0,
            lane2Destruction = 0f,
            lane2CutRate = 0.5f,
            lane2SilenceRatio = 0.5f,
            lane2Level = 0.5f,
            // Lane 3: sem atividade principal
            lane3Active = false,
            lane3PanRoute = 0,
            lane3Destruction = 0f,
            lane3CutRate = 0.5f,
            lane3SilenceRatio = 0.5f,
            lane3Level = 0.5f,
        ),
    )

    /** Todos os presets disponíveis. */
    val all: List<Preset> get() = presets

    /** Busca um preset pelo id. Retorna null se não encontrar. */
    fun byId(id: String): Preset? = presets.find { it.id == id }

    /** Preset padrão (primeiro da lista). */
    val default: Preset get() = presets.first()
}