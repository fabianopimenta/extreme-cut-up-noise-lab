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
 *
 * Cenas de Assinatura de Hard Panning — 6 configurações pré-definidas
 * que definem atomicamente o estado ativo, level, destruction, cutRate,
 * silenceRatio e panRoute (0=L, 1=R, 2=L↔R) dos 4 canais usando IDs 3–26.
 * São úteis para criar texturas de ruído características rapidamente.
 */

data class Preset(
    val id: String = "",
    val name: String = "",
    val description: String = "",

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

    // Granular Engine
    val granularSizeMs: Float = 80f,
    val granularDensity: Float = 12f,
    val granularPitchSpread: Float = 0.2f,
    val granularPositionSpray: Float = 0.3f,
    val granularMix: Float = 0f,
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

        // Granular Engine
        controller.setGrainSizeMs(granularSizeMs)
        controller.setGrainDensity(granularDensity)
        controller.setGrainPitchSpread(granularPitchSpread)
        controller.setGrainPositionSpray(granularPositionSpray)
        controller.setGrainMix(granularMix)
    }
}

/** 
 * Coleção de cenas de assinatura de hard panning (Hard Panning Scenes).
 * Cada cena define atomicamente o estado dos 4 lanes para criar
 * texturas de ruído características. IDs 3–26 obedecem o contrato
 * Params.h / NativeEngine.kt.
 */
object HardPanningScenes {

    /** 
     * 01. Sickness — Canal 1 travado em L, Canal 2 travado em R,
     * Canais 3 e 4 fechados (pré-calibrados para toque longo momentâneo).
     * Referência: Lettera 22 – Tolerance (Desktop\BandcampDownloader.Net)
     */
    val sickness: Preset get() = Preset(
        id = "sickness_hp",
        masterDb = -8f,
        ceilingDb = -1f,
        feedbackGain = 0.4f,
        hardPanMode = 0, // dual mono

        // Lane 0: Travado em L, alta destruição, corte rápido, pouco silêncio
        lane0Active = true,
        lane0PanRoute = 0, // L
        lane0Destruction = 0.85f,
        lane0CutRate = 0.85f,
        lane0SilenceRatio = 0.65f,
        lane0Level = 1.0f,

        // Lane 1: Travado em R, destruição extrema, corte rápido, pouco silêncio
        lane1Active = true,
        lane1PanRoute = 1, // R
        lane1Destruction = 0.90f,
        lane1CutRate = 0.90f,
        lane1SilenceRatio = 0.70f,
        lane1Level = 0.95f,

        // Lane 2: Fechado (Active = 0), pré-calibrado para toque longo momentâneo
        lane2Active = false,
        lane2PanRoute = 0,
        lane2Destruction = 0f,
        lane2CutRate = 0.5f,
        lane2SilenceRatio = 0.5f,
        lane2Level = 0.5f,

        // Lane 3: Fechado (Active = 0), pré-calibrado para toque longo momentâneo
        lane3Active = false,
        lane3PanRoute = 0,
        lane3Destruction = 0f,
        lane3CutRate = 0.5f,
        lane3SilenceRatio = 0.5f,
        lane3Level = 0.5f,

        // Hard Pan / Instability / Cut-Up
        instability = 0.1f,
        cutUpEnabled = true,
        cutUpDensity = 0.9f,
        cutUpProbability = 0.85f,
    )

    /** 
     * 02. Kazumoto Endo — Canais 2 e 4 travados em L↔R,
     * Canais 1 e 3 fechados prontos para disparos manuais.
     * Referência: Kazumoto Endo – Uszkodzony Falownik (Desktop\BandcampDownloader.Net)
     */
    val kazumoto_endo: Preset get() = Preset(
        id = "kazumoto_endo_hp",
        masterDb = -10f,
        ceilingDb = -2f,
        feedbackGain = 0.2f,
        hardPanMode = 1, // alternate L/R

        // Lane 0: Fechado, pronto para disparo manual
        lane0Active = false,
        lane0PanRoute = 0,
        lane0Destruction = 0f,
        lane0CutRate = 0.5f,
        lane0SilenceRatio = 0.5f,
        lane0Level = 0.5f,

        // Lane 1: Travado em L↔R, destruição alta, corte extremo, silêncio moderado
        lane1Active = true,
        lane1PanRoute = 2, // L<->R
        lane1Destruction = 0.92f,
        lane1CutRate = 0.98f,
        lane1SilenceRatio = 0.55f,
        lane1Level = 1.0f,

        // Lane 2: Fechado, pronto para disparo manual
        lane2Active = false,
        lane2PanRoute = 0,
        lane2Destruction = 0f,
        lane2CutRate = 0.5f,
        lane2SilenceRatio = 0.5f,
        lane2Level = 0.5f,

        // Lane 3: Travado em L↔R, destruição muito alta, corte alto, silêncio moderado
        lane3Active = true,
        lane3PanRoute = 2, // L<->R
        lane3Destruction = 0.95f,
        lane3CutRate = 0.95f,
        lane3SilenceRatio = 0.60f,
        lane3Level = 0.95f,

        // Hard Pan / Instability / Cut-Up
        instability = 0.7f,
        cutUpEnabled = true,
        cutUpDensity = 0.95f,
        cutUpProbability = 0.9f,
    )

    /** 
     * 03. Facialmess — Canais 1 (L), 2 (R) e 3 (L↔R) travados 
     * simultaneamente com destruição máxima, cortes médios e pouco silêncio.
     * Referência: Facialmess – Original Solider (Desktop\BandcampDownloader.Net)
     */
    val facialmess: Preset get() = Preset(
        id = "facialmess_hp",
        masterDb = -4f,
        ceilingDb = 0f,
        feedbackGain = 0.7f,
        hardPanMode = 0, // dual mono

        // Lane 0: Travado em L, destruição máxima, corte médio
        lane0Active = true,
        lane0PanRoute = 0, // L
        lane0Destruction = 0.95f,
        lane0CutRate = 0.30f,
        lane0SilenceRatio = 0.10f,
        lane0Level = 1.0f,

        // Lane 1: Travado em R, destruição máxima, corte médio-alto
        lane1Active = true,
        lane1PanRoute = 1, // R
        lane1Destruction = 0.95f,
        lane1CutRate = 0.35f,
        lane1SilenceRatio = 0.15f,
        lane1Level = 0.95f,

        // Lane 2: Travado em L↔R, destruição máxima, corte médio
        lane2Active = true,
        lane2PanRoute = 2, // L<->R
        lane2Destruction = 0.95f,
        lane2CutRate = 0.35f,
        lane2SilenceRatio = 0.15f,
        lane2Level = 0.90f,

        // Lane 3: Fechado (Active = 0) - pode ser aberto manualmente
        lane3Active = false,
        lane3PanRoute = 0,
        lane3Destruction = 0f,
        lane3CutRate = 0.5f,
        lane3SilenceRatio = 0.5f,
        lane3Level = 0.5f,

        // Hard Pan / Instability / Cut-Up
        instability = 0.3f,
        cutUpEnabled = true,
        cutUpDensity = 0.6f,
        cutUpProbability = 0.5f,
    )

    /** 
     * 04. Developer — Canal 1 travado em L, Canal 4 travado em R,
     * para máxima descorrelação estéreo.
     * Referência: Developer – Untitled (Desktop\BandcampDownloader.Net)
     */
    val developer: Preset get() = Preset(
        id = "developer_hp",
        masterDb = -14f,
        ceilingDb = -2f,
        feedbackGain = 0.25f,
        hardPanMode = 1, // alternate L/R

        // Lane 0: Travado em L, destruição alta, corte alto, silêncio moderado
        lane0Active = true,
        lane0PanRoute = 0, // L
        lane0Destruction = 0.85f,
        lane0CutRate = 0.88f,
        lane0SilenceRatio = 0.50f,
        lane0Level = 0.8f,

        // Lane 1: Fechado, pronto para disparo manual
        lane1Active = false,
        lane1PanRoute = 0,
        lane1Destruction = 0f,
        lane1CutRate = 0.5f,
        lane1SilenceRatio = 0.5f,
        lane1Level = 0.5f,

        // Lane 2: Fechado, pronto para disparo manual
        lane2Active = false,
        lane2PanRoute = 0,
        lane2Destruction = 0f,
        lane2CutRate = 0.5f,
        lane2SilenceRatio = 0.5f,
        lane2Level = 0.5f,

        // Lane 3: Travado em R, destruição alta, corte muito alto, silêncio baixo
        lane3Active = true,
        lane3PanRoute = 1, // R
        lane3Destruction = 0.90f,
        lane3CutRate = 0.92f,
        lane3SilenceRatio = 0.45f,
        lane3Level = 0.8f,

        // Hard Pan / Instability / Cut-Up
        instability = 0.5f,
        cutUpEnabled = true,
        cutUpDensity = 0.85f,
        cutUpProbability = 0.75f,
    )

    /** 
     * 05. Boar — Canal 3 (Fita/Sub) travado em L, Canal 2 (Piezo/CD Skip) travado em R.
     * Referência: K2 – Untitled (Desktop\BandcampDownloader.Net)
     */
    val boar: Preset get() = Preset(
        id = "boar_hp",
        masterDb = -6f,
        ceilingDb = -1f,
        feedbackGain = 0.5f,
        hardPanMode = 0, // dual mono

        // Lane 0: Fechado, pronto para disparo manual
        lane0Active = false,
        lane0PanRoute = 0,
        lane0Destruction = 0f,
        lane0CutRate = 0.5f,
        lane0SilenceRatio = 0.5f,
        lane0Level = 0.5f,

        // Lane 1: Travado em R (Piezo/CD Skip), destruição alta, corte moderado-alto, silêncio moderado
        lane1Active = true,
        lane1PanRoute = 1, // R
        lane1Destruction = 0.90f,
        lane1CutRate = 0.45f,
        lane1SilenceRatio = 0.30f,
        lane1Level = 0.95f,

        // Lane 2: Travado em L (Fita/Sub-Massa), destruição máxima, corte leve, silêncio moderado
        lane2Active = true,
        lane2PanRoute = 0, // L
        lane2Destruction = 0.95f,
        lane2CutRate = 0.30f,
        lane2SilenceRatio = 0.25f,
        lane2Level = 1.0f,

        // Lane 3: Fechado, pronto para disparo manual
        lane3Active = false,
        lane3PanRoute = 0,
        lane3Destruction = 0f,
        lane3CutRate = 0.5f,
        lane3SilenceRatio = 0.5f,
        lane3Level = 0.5f,

        // Hard Pan / Instability / Cut-Up
        instability = 0.2f,
        cutUpEnabled = true,
        cutUpDensity = 0.7f,
        cutUpProbability = 0.7f,
    )

    /** 
     * 06. Xome — Canal 3 (drone pesado contínuo em L), Canal 4 
     * (circuit bend errático em R), Canal 1 travado em L↔R.
     * Referência: TEF – Untitled (Desktop\BandcampDownloader.Net)
     */
    val xome: Preset get() = Preset(
        id = "xome_hp",
        masterDb = -12f,
        ceilingDb = -3f,
        feedbackGain = 0.3f,
        hardPanMode = 2, // invert phase

        // Lane 0: Travado em L↔R, corte moderado, silêncio moderado
        lane0Active = true,
        lane0PanRoute = 2, // L<->R
        lane0Destruction = 0.5f,
        lane0CutRate = 0.60f,
        lane0SilenceRatio = 0.40f,
        lane0Level = 0.8f,

        // Lane 1: Fechado, pronto para disparo manual
        lane1Active = false,
        lane1PanRoute = 0,
        lane1Destruction = 0f,
        lane1CutRate = 0.5f,
        lane1SilenceRatio = 0.5f,
        lane1Level = 0.5f,

        // Lane 2: Travado em L (drone pesado contínuo), silêncio quase nulo
        lane2Active = true,
        lane2PanRoute = 0, // L
        lane2Destruction = 0.7f,
        lane2CutRate = 0.10f,
        lane2SilenceRatio = 0.05f,
        lane2Level = 0.9f,

        // Lane 3: Travado em R (circuit bend errático), corte alto, silêncio alto
        lane3Active = true,
        lane3PanRoute = 1, // R
        lane3Destruction = 0.6f,
        lane3CutRate = 0.80f,
        lane3SilenceRatio = 0.65f,
        lane3Level = 0.7f,

        // Hard Pan / Instability / Cut-Up
        instability = 1.0f,
        cutUpEnabled = true,
        cutUpDensity = 0.5f,
        cutUpProbability = 0.6f,
    )

    /** Todas as cenas disponíveis. */
    val all: List<Preset> get() = listOf(
        sickness,
        kazumoto_endo,
        facialmess,
        developer,
        boar,
        xome,
    )

    /** Busca uma cena pelo id. Retorna null se não encontrar. */
    fun byId(id: String): Preset? = all.find { it.id == id }

    /** Cena padrão (primeira da lista). */
    val default: Preset get() = sickness
}

/** Todos os presets disponíveis (incluindo cenas de hard panning). */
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
        // 06. Boa — pressão extrema nos médios-graves, ExtremeBass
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
    val all: List<Preset> get() = presets + HardPanningScenes.all

    /** Busca um preset pelo id. Retorna null se não encontrar. */
    fun byId(id: String): Preset? = all.find { it.id == id }

    /** Preset padrão (primeiro da lista). */
    val default: Preset get() = all.first()
}