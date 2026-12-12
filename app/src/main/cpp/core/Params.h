#pragma once

namespace ecunl {

// Identificadores de parâmetro partilhados com o Kotlin (NativeEngine.kt).
// A ordem é um contrato: não reutilizar números, só acrescentar no fim.
enum ParamId : int {
    // Global master parameters
    kParamMasterDb = 0,
    kParamCeilingDb = 1,
    kParamFeedbackGain = 2,

    // Lane 0 (No-Input Feedback)
    kParamLane0Active = 3,
    kParamLane0PanRoute = 4,
    kParamLane0Destruction = 5,
    kParamLane0CutRate = 6,
    kParamLane0SilenceRatio = 7,
    kParamLane0Level = 8,

    // Lane 1 (Piezo / Sucata Metálica)
    kParamLane1Active = 9,
    kParamLane1PanRoute = 10,
    kParamLane1Destruction = 11,
    kParamLane1CutRate = 12,
    kParamLane1SilenceRatio = 13,
    kParamLane1Level = 14,

    // Lane 2 (Fita Cassete / Sub-Massa)
    kParamLane2Active = 15,
    kParamLane2PanRoute = 16,
    kParamLane2Destruction = 17,
    kParamLane2CutRate = 18,
    kParamLane2SilenceRatio = 19,
    kParamLane2Level = 20,

    // Lane 3 (Circuit Bend / Glitch)
    kParamLane3Active = 21,
    kParamLane3PanRoute = 22,
    kParamLane3Destruction = 23,
    kParamLane3CutRate = 24,
    kParamLane3SilenceRatio = 25,
    kParamLane3Level = 26,

    // Cut-Up / Hard Pan / Instability (parâmetros 27-31)
    kParamCutUpEnabled = 27,
    kParamCutUpDensity = 28,
    kParamCutUpProbability = 29,
    kParamHardPanMode = 30,
    kParamInstability = 31,

    // Granular Engine (parâmetros 32-36)
    kParamGranularSizeMs = 32,
    kParamGranularDensity = 33,
    kParamGranularPitchSpread = 34,
    kParamGranularPositionSpray = 35,
    kParamGranularMix = 36,

    // --- Fase 6: Killswitch / clock / sampler por lane --------------------
    // 4 lanes x 11 parametros. Ordem: por parametro, 4 lanes consecutivas.
    kParamLaneKillswitch0 = 37,
    kParamLaneKillswitch1 = 38,
    kParamLaneKillswitch2 = 39,
    kParamLaneKillswitch3 = 40,

    kParamLaneClock0 = 41,
    kParamLaneClock1 = 42,
    kParamLaneClock2 = 43,
    kParamLaneClock3 = 44,

    kParamLaneSourceMode0 = 45,
    kParamLaneSourceMode1 = 46,
    kParamLaneSourceMode2 = 47,
    kParamLaneSourceMode3 = 48,

    kParamLaneSampleSpeed0 = 49,
    kParamLaneSampleSpeed1 = 50,
    kParamLaneSampleSpeed2 = 51,
    kParamLaneSampleSpeed3 = 52,

    kParamLaneLoopStart0 = 53,
    kParamLaneLoopStart1 = 54,
    kParamLaneLoopStart2 = 55,
    kParamLaneLoopStart3 = 56,

    kParamLaneLoopLength0 = 57,
    kParamLaneLoopLength1 = 58,
    kParamLaneLoopLength2 = 59,
    kParamLaneLoopLength3 = 60,

    kParamLaneRetrigger0 = 61,
    kParamLaneRetrigger1 = 62,
    kParamLaneRetrigger2 = 63,
    kParamLaneRetrigger3 = 64,

    kParamLaneEuclideanSteps0 = 65,
    kParamLaneEuclideanSteps1 = 66,
    kParamLaneEuclideanSteps2 = 67,
    kParamLaneEuclideanSteps3 = 68,

    kParamLaneEuclideanEvents0 = 69,
    kParamLaneEuclideanEvents1 = 70,
    kParamLaneEuclideanEvents2 = 71,
    kParamLaneEuclideanEvents3 = 72,

    kParamLaneCutoff0 = 73,
    kParamLaneCutoff1 = 74,
    kParamLaneCutoff2 = 75,
    kParamLaneCutoff3 = 76,

    kParamLaneResonance0 = 77,
    kParamLaneResonance1 = 78,
    kParamLaneResonance2 = 79,
    kParamLaneResonance3 = 80,
};

// Modos de fonte por lane (Fase 6).
enum SourceModeId : int {
    kSourceNativeSynth = 0,
    kSourceExternalSample = 1,
    kSourceHybridMix = 2,
};

enum FilterModeId : int {
    kFilterLowpass = 0,
    kFilterBandpass = 1,
    kFilterHighpass = 2,
    kFilterFormant = 3,
    kFilterBypass = 4,
};

enum DistortionTypeId : int {
    kDistortionClean = 0,
    kDistortionSoft = 1,
    kDistortionHard = 2,
    kDistortionFold = 3,
    kDistortionAsymmetric = 4,
    kDistortionCrush = 5,
};

enum NoiseColorId : int {
    kNoiseWhite = 0,
    kNoisePink = 1,
    kNoiseBrown = 2,
};

}  // namespace ecunl
