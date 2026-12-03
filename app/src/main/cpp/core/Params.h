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
