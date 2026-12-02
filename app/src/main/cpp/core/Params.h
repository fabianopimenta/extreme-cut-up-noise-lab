#pragma once

namespace ecunl {

// Identificadores de parâmetro partilhados com o Kotlin (NativeEngine.kt).
// A ordem é um contrato: não reutilizar números, só acrescentar no fim.
enum ParamId : int {
    kParamNoiseLevel = 0,
    kParamNoiseColor = 1,
    kParamNoiseDensity = 2,

    kParamBassHz = 3,
    kParamBassLevel = 4,
    kParamBassFm = 5,
    kParamBassHarmonics = 6,

    kParamDistortionType = 7,
    kParamDistortionDrive = 8,
    kParamDistortionMix = 9,

    kParamFilterMode = 10,
    kParamFilterCutoff = 11,
    kParamFilterResonance = 12,
    kParamFormantMorph = 13,

    kParamPanNoise = 14,
    kParamPanBass = 15,

    kParamMasterDb = 16,
    kParamCeilingDb = 17,
    kParamFeedbackGain = 18,
    kParamCutUpEnabled = 19,
    kParamCutUpDensity = 20,
    kParamCutUpProbability = 21,

    kParamHardPanMode = 22,
    kParamInstability = 23,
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
