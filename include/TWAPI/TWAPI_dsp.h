#ifndef TWAPI_DSP_H
#define TWAPI_DSP_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef TWAPI_AUDIO_TYPE_DEFINED
#define TWAPI_AUDIO_TYPE_DEFINED
typedef struct TWAPI_Audio TWAPI_Audio;
#endif

typedef struct TWAPI_DSP TWAPI_DSP;
typedef struct TWAPI_DSPChain TWAPI_DSPChain;
typedef struct TWAPI_DSPState TWAPI_DSPState;

/* ---------------------------------------------------------
   Effect types
   --------------------------------------------------------- */

typedef enum TWAPI_DSPType
{
    TWAPI_DSP_NONE = 0,

    TWAPI_DSP_LOWPASS,
    TWAPI_DSP_HIGHPASS,
    TWAPI_DSP_BANDPASS,
    TWAPI_DSP_NOTCH,
    TWAPI_DSP_EQUALIZER,

    TWAPI_DSP_DELAY,
    TWAPI_DSP_REVERB,

    TWAPI_DSP_COMPRESSOR,
    TWAPI_DSP_LIMITER,
    TWAPI_DSP_DISTORTION,

    TWAPI_DSP_CHORUS,
    TWAPI_DSP_FLANGER,

    TWAPI_DSP_CUSTOM

} TWAPI_DSPType;


/* ---------------------------------------------------------
   Effect parameters
   --------------------------------------------------------- */

typedef enum TWAPI_DSPParameter
{
    TWAPI_DSP_PARAM_FREQUENCY = 0,
    TWAPI_DSP_PARAM_RESONANCE,
    TWAPI_DSP_PARAM_GAIN,
    TWAPI_DSP_PARAM_MIX,

    TWAPI_DSP_PARAM_DELAY,
    TWAPI_DSP_PARAM_FEEDBACK,
    TWAPI_DSP_PARAM_DECAY,

    TWAPI_DSP_PARAM_THRESHOLD,
    TWAPI_DSP_PARAM_RATIO,
    TWAPI_DSP_PARAM_ATTACK,
    TWAPI_DSP_PARAM_RELEASE,

    TWAPI_DSP_PARAM_DEPTH,
    TWAPI_DSP_PARAM_RATE,

    TWAPI_DSP_PARAM_COUNT

} TWAPI_DSPParameter;


/* ---------------------------------------------------------
   Effect management
   --------------------------------------------------------- */

TWAPI_DSP* TWAPI_CreateDSP(TWAPI_DSPType type);
void TWAPI_FreeDSP(TWAPI_DSP* dsp);

TWAPI_DSPType TWAPI_GetDSPType(const TWAPI_DSP* dsp);

void TWAPI_SetDSPEnabled(TWAPI_DSP* dsp, int enabled);
int TWAPI_IsDSPEnabled(const TWAPI_DSP* dsp);

void TWAPI_SetDSPWet(TWAPI_DSP* dsp, float wet);
float TWAPI_GetDSPWet(const TWAPI_DSP* dsp);

void TWAPI_SetDSPDry(TWAPI_DSP* dsp, float dry);
float TWAPI_GetDSPDry(const TWAPI_DSP* dsp);

void TWAPI_SetDSPParameter(
    TWAPI_DSP* dsp,
    TWAPI_DSPParameter parameter,
    float value
);

float TWAPI_GetDSPParameter(
    const TWAPI_DSP* dsp,
    TWAPI_DSPParameter parameter
);


/* ---------------------------------------------------------
   DSP chains

   Chains do not own their effects.
   Free effects only after removing them from every chain.
   --------------------------------------------------------- */

TWAPI_DSPChain* TWAPI_CreateDSPChain(void);
void TWAPI_FreeDSPChain(TWAPI_DSPChain* chain);

int TWAPI_DSPChainAdd(
    TWAPI_DSPChain* chain,
    TWAPI_DSP* dsp
);

int TWAPI_DSPChainRemove(
    TWAPI_DSPChain* chain,
    unsigned int index
);

int TWAPI_DSPChainMove(
    TWAPI_DSPChain* chain,
    unsigned int from,
    unsigned int to
);

unsigned int TWAPI_DSPChainCount(
    const TWAPI_DSPChain* chain
);

TWAPI_DSP* TWAPI_DSPChainGet(
    const TWAPI_DSPChain* chain,
    unsigned int index
);


/* ---------------------------------------------------------
   Audio attachment

   The chain is borrowed, not owned, by TWAPI_Audio.
   Passing NULL detaches the current chain.
   --------------------------------------------------------- */

TWAPI_DSPChain* TWAPI_GetAudioDSPChain(
    TWAPI_Audio* audio
);

int TWAPI_SetAudioDSPChain(
    TWAPI_Audio* audio,
    TWAPI_DSPChain* chain
);

void TWAPI_DetachAudioDSPChain(
    TWAPI_Audio* audio
);


/* ---------------------------------------------------------
   Listener DSP presets
   --------------------------------------------------------- */

typedef enum TWAPI_DSPPreset
{
    TWAPI_DSP_PRESET_DEFAULT = 0,
    TWAPI_DSP_PRESET_GENERIC,
    TWAPI_DSP_PRESET_ENCLOSED,
    TWAPI_DSP_PRESET_OPEN,
    TWAPI_DSP_PRESET_TUNNEL,
    TWAPI_DSP_PRESET_UNDERWATER,
    TWAPI_DSP_PRESET_RADIO,
    TWAPI_DSP_PRESET_CUSTOM,

    TWAPI_DSP_PRESET_COUNT

} TWAPI_DSPPreset;


typedef struct TWAPI_DSPPresetData
{
    float LowPass;
    float HighPass;

    float ReverbAmount;
    float ReverbDecay;
    float ReverbWet;

    float ReflectionAmount;
    float ReflectionDelay;

    float Occlusion;

} TWAPI_DSPPresetData;


void TWAPI_SetListenerDSPPreset(TWAPI_DSPPreset preset);

TWAPI_DSPPreset TWAPI_GetListenerDSPPreset(void);

void TWAPI_SetListenerDSPCustomPreset(
    const TWAPI_DSPPresetData* preset
);

void TWAPI_GetListenerDSPPresetDefinition(
    TWAPI_DSPPreset preset,
    TWAPI_DSPPresetData* output
);

void TWAPI_SetDSPTransitionTime(float seconds);
float TWAPI_GetDSPTransitionTime(void);

void TWAPI_UpdateDSP(float deltaTime);

void TWAPI_GetListenerDSPData(
    TWAPI_DSPPresetData* output
);


/* ---------------------------------------------------------
   Per-sound processing state

   Create one state per audio object.
   Do not share a state between sounds.

   The processing function accepts interleaved floating-point
   PCM samples.

   samples:
       Interleaved audio buffer.

   frameCount:
       Number of audio frames, not number of samples.

   channels:
       Number of channels.

   sampleRate:
       Sample rate in Hz.

   The state must be initialized before processing and freed
   when its owning audio object is destroyed.
   --------------------------------------------------------- */

TWAPI_DSPState* TWAPI_CreateDSPState(void);
void TWAPI_FreeDSPState(TWAPI_DSPState* state);

void TWAPI_ResetDSPState(TWAPI_DSPState* state);

int TWAPI_ProcessDSP(
    TWAPI_DSPState* state,
    const TWAPI_DSPChain* chain,
    float* samples,
    unsigned int frameCount,
    unsigned int channels,
    unsigned int sampleRate
);

#ifdef __cplusplus
}
#endif

#endif