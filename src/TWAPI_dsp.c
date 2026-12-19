#include <TWAPI/TWAPI_dsp.h>

#include <stdlib.h>
#include <string.h>
#include <math.h>

#define TWAPI_DSP_MAX_STATE_SLOTS 32
#define TWAPI_DSP_MAX_DELAY_SECONDS 2.0f
#define TWAPI_DSP_PI 3.14159265358979323846f

struct TWAPI_DSP
{
    TWAPI_DSPType type;
    int enabled;
    float wet;
    float dry;
    float parameters[TWAPI_DSP_PARAM_COUNT];
};

struct TWAPI_DSPChain
{
    TWAPI_DSP** effects;
    unsigned int count;
    unsigned int capacity;
};

typedef struct TWAPI_DSPRuntime
{
    const TWAPI_DSP* owner;
    unsigned int sampleRate;
    unsigned int channels;
    unsigned int delayFrames;
    unsigned int writeFrame;
    float* delayBuffer;
    float filterState[8];
    float filterState2[8];
    float phase;
    float envelope;
} TWAPI_DSPRuntime;

struct TWAPI_DSPState
{
    TWAPI_DSPRuntime slots[TWAPI_DSP_MAX_STATE_SLOTS];
};

static TWAPI_DSPPresetData g_listenerCurrent;
static TWAPI_DSPPresetData g_listenerStart;
static TWAPI_DSPPresetData g_listenerTarget;
static TWAPI_DSPPresetData g_listenerCustom;
static TWAPI_DSPPreset g_listenerPreset = TWAPI_DSP_PRESET_DEFAULT;
static float g_transitionTime = 0.25f;
static float g_transitionElapsed = 0.0f;
static int g_transitionActive = 0;
static int g_listenerInitialized = 0;

static float twapi_clampf(float value, float minimum, float maximum)
{
    if (value < minimum) return minimum;
    if (value > maximum) return maximum;
    return value;
}

static float twapi_lerp(float a, float b, float t)
{
    return a + ((b - a) * t);
}

static void twapi_copy_preset(TWAPI_DSPPresetData* dst,
                              const TWAPI_DSPPresetData* src)
{
    if (dst == NULL || src == NULL) return;
    dst->LowPass = src->LowPass;
    dst->HighPass = src->HighPass;
    dst->ReverbAmount = src->ReverbAmount;
    dst->ReverbDecay = src->ReverbDecay;
    dst->ReverbWet = src->ReverbWet;
    dst->ReflectionAmount = src->ReflectionAmount;
    dst->ReflectionDelay = src->ReflectionDelay;
    dst->Occlusion = src->Occlusion;
}

static void twapi_default_preset(TWAPI_DSPPreset preset,
                                 TWAPI_DSPPresetData* output)
{
    TWAPI_DSPPresetData data;

    data.LowPass = 20000.0f;
    data.HighPass = 20.0f;
    data.ReverbAmount = 0.0f;
    data.ReverbDecay = 0.35f;
    data.ReverbWet = 0.0f;
    data.ReflectionAmount = 0.0f;
    data.ReflectionDelay = 0.08f;
    data.Occlusion = 0.0f;

    switch (preset)
    {
        case TWAPI_DSP_PRESET_GENERIC:
            data.LowPass = 18000.0f;
            data.ReverbAmount = 0.08f;
            data.ReverbDecay = 0.45f;
            data.ReverbWet = 0.08f;
            break;
        case TWAPI_DSP_PRESET_ENCLOSED:
            data.LowPass = 10500.0f;
            data.ReverbAmount = 0.22f;
            data.ReverbDecay = 0.8f;
            data.ReverbWet = 0.18f;
            data.ReflectionAmount = 0.2f;
            data.ReflectionDelay = 0.045f;
            break;
        case TWAPI_DSP_PRESET_OPEN:
            data.LowPass = 20000.0f;
            data.ReverbAmount = 0.025f;
            data.ReverbDecay = 0.25f;
            data.ReverbWet = 0.025f;
            break;
        case TWAPI_DSP_PRESET_TUNNEL:
            data.LowPass = 7200.0f;
            data.ReverbAmount = 0.48f;
            data.ReverbDecay = 1.45f;
            data.ReverbWet = 0.32f;
            data.ReflectionAmount = 0.38f;
            data.ReflectionDelay = 0.075f;
            break;
        case TWAPI_DSP_PRESET_UNDERWATER:
            data.LowPass = 850.0f;
            data.HighPass = 35.0f;
            data.ReverbAmount = 0.18f;
            data.ReverbDecay = 1.0f;
            data.ReverbWet = 0.2f;
            data.Occlusion = 0.72f;
            break;
        case TWAPI_DSP_PRESET_RADIO:
            data.LowPass = 3400.0f;
            data.HighPass = 300.0f;
            data.ReverbAmount = 0.0f;
            data.ReverbWet = 0.0f;
            data.Occlusion = 0.15f;
            break;
        case TWAPI_DSP_PRESET_CUSTOM:
            data = g_listenerCustom;
            break;
        case TWAPI_DSP_PRESET_DEFAULT:
        default:
            break;
    }

    twapi_copy_preset(output, &data);
}

static void twapi_init_listener(void)
{
    if (g_listenerInitialized) return;
    twapi_default_preset(TWAPI_DSP_PRESET_DEFAULT, &g_listenerCurrent);
    twapi_copy_preset(&g_listenerStart, &g_listenerCurrent);
    twapi_copy_preset(&g_listenerTarget, &g_listenerCurrent);
    twapi_copy_preset(&g_listenerCustom, &g_listenerCurrent);
    g_listenerInitialized = 1;
}

static void twapi_set_target_preset(const TWAPI_DSPPresetData* preset)
{
    twapi_init_listener();
    twapi_copy_preset(&g_listenerStart, &g_listenerCurrent);
    twapi_copy_preset(&g_listenerTarget, preset);
    g_transitionElapsed = 0.0f;
    g_transitionActive = (g_transitionTime > 0.0f) ? 1 : 0;
    if (!g_transitionActive)
        twapi_copy_preset(&g_listenerCurrent, &g_listenerTarget);
}

TWAPI_DSP* TWAPI_CreateDSP(TWAPI_DSPType type)
{
    TWAPI_DSP* dsp;
    unsigned int i;

    if (type < TWAPI_DSP_NONE || type > TWAPI_DSP_CUSTOM)
        return NULL;

    dsp = (TWAPI_DSP*)malloc(sizeof(TWAPI_DSP));
    if (dsp == NULL) return NULL;

    memset(dsp, 0, sizeof(*dsp));
    dsp->type = type;
    dsp->enabled = (type == TWAPI_DSP_NONE) ? 0 : 1;
    dsp->wet = 1.0f;
    dsp->dry = 0.0f;

    for (i = 0; i < TWAPI_DSP_PARAM_COUNT; ++i)
        dsp->parameters[i] = 0.0f;

    dsp->parameters[TWAPI_DSP_PARAM_FREQUENCY] = 1000.0f;
    dsp->parameters[TWAPI_DSP_PARAM_RESONANCE] = 0.707f;
    dsp->parameters[TWAPI_DSP_PARAM_MIX] = 0.5f;
    dsp->parameters[TWAPI_DSP_PARAM_DELAY] = 0.25f;
    dsp->parameters[TWAPI_DSP_PARAM_FEEDBACK] = 0.35f;
    dsp->parameters[TWAPI_DSP_PARAM_DECAY] = 1.0f;
    dsp->parameters[TWAPI_DSP_PARAM_THRESHOLD] = 0.5f;
    dsp->parameters[TWAPI_DSP_PARAM_RATIO] = 4.0f;
    dsp->parameters[TWAPI_DSP_PARAM_ATTACK] = 0.01f;
    dsp->parameters[TWAPI_DSP_PARAM_RELEASE] = 0.1f;
    dsp->parameters[TWAPI_DSP_PARAM_DEPTH] = 0.003f;
    dsp->parameters[TWAPI_DSP_PARAM_RATE] = 0.25f;

    if (type == TWAPI_DSP_DELAY || type == TWAPI_DSP_REVERB ||
        type == TWAPI_DSP_CHORUS || type == TWAPI_DSP_FLANGER)
    {
        dsp->wet = 0.35f;
        dsp->dry = 0.65f;
    }

    return dsp;
}

void TWAPI_FreeDSP(TWAPI_DSP* dsp)
{
    if (dsp == NULL) return;
    free(dsp);
}

TWAPI_DSPType TWAPI_GetDSPType(const TWAPI_DSP* dsp)
{
    return (dsp != NULL) ? dsp->type : TWAPI_DSP_NONE;
}

void TWAPI_SetDSPEnabled(TWAPI_DSP* dsp, int enabled)
{
    if (dsp != NULL) dsp->enabled = enabled ? 1 : 0;
}

int TWAPI_IsDSPEnabled(const TWAPI_DSP* dsp)
{
    return (dsp != NULL) ? dsp->enabled : 0;
}

void TWAPI_SetDSPWet(TWAPI_DSP* dsp, float wet)
{
    if (dsp != NULL) dsp->wet = twapi_clampf(wet, 0.0f, 1.0f);
}

float TWAPI_GetDSPWet(const TWAPI_DSP* dsp)
{
    return (dsp != NULL) ? dsp->wet : 0.0f;
}

void TWAPI_SetDSPDry(TWAPI_DSP* dsp, float dry)
{
    if (dsp != NULL) dsp->dry = twapi_clampf(dry, 0.0f, 1.0f);
}

float TWAPI_GetDSPDry(const TWAPI_DSP* dsp)
{
    return (dsp != NULL) ? dsp->dry : 0.0f;
}

void TWAPI_SetDSPParameter(TWAPI_DSP* dsp,
                           TWAPI_DSPParameter parameter,
                           float value)
{
    if (dsp == NULL || parameter < 0 || parameter >= TWAPI_DSP_PARAM_COUNT)
        return;
    dsp->parameters[parameter] = value;
}

float TWAPI_GetDSPParameter(const TWAPI_DSP* dsp,
                            TWAPI_DSPParameter parameter)
{
    if (dsp == NULL || parameter < 0 || parameter >= TWAPI_DSP_PARAM_COUNT)
        return 0.0f;
    return dsp->parameters[parameter];
}

TWAPI_DSPChain* TWAPI_CreateDSPChain(void)
{
    TWAPI_DSPChain* chain;
    chain = (TWAPI_DSPChain*)malloc(sizeof(TWAPI_DSPChain));
    if (chain == NULL) return NULL;
    chain->effects = NULL;
    chain->count = 0;
    chain->capacity = 0;
    return chain;
}

void TWAPI_FreeDSPChain(TWAPI_DSPChain* chain)
{
    if (chain == NULL) return;
    free(chain->effects);
    free(chain);
}

int TWAPI_DSPChainAdd(TWAPI_DSPChain* chain, TWAPI_DSP* dsp)
{
    TWAPI_DSP** newEffects;
    unsigned int newCapacity;
    unsigned int i;

    if (chain == NULL || dsp == NULL) return 0;
    for (i = 0; i < chain->count; ++i)
        if (chain->effects[i] == dsp) return 0;

    if (chain->count == chain->capacity)
    {
        newCapacity = (chain->capacity == 0) ? 4 : chain->capacity * 2;
        newEffects = (TWAPI_DSP**)realloc(chain->effects,
                                          sizeof(TWAPI_DSP*) * newCapacity);
        if (newEffects == NULL) return 0;
        chain->effects = newEffects;
        chain->capacity = newCapacity;
    }

    chain->effects[chain->count++] = dsp;
    return 1;
}

int TWAPI_DSPChainRemove(TWAPI_DSPChain* chain, unsigned int index)
{
    unsigned int i;
    if (chain == NULL || index >= chain->count) return 0;
    for (i = index; i + 1 < chain->count; ++i)
        chain->effects[i] = chain->effects[i + 1];
    --chain->count;
    return 1;
}

int TWAPI_DSPChainMove(TWAPI_DSPChain* chain,
                       unsigned int from,
                       unsigned int to)
{
    TWAPI_DSP* dsp;
    unsigned int i;
    if (chain == NULL || from >= chain->count || to >= chain->count)
        return 0;
    if (from == to) return 1;
    dsp = chain->effects[from];
    if (from < to)
        for (i = from; i < to; ++i) chain->effects[i] = chain->effects[i + 1];
    else
        for (i = from; i > to; --i) chain->effects[i] = chain->effects[i - 1];
    chain->effects[to] = dsp;
    return 1;
}

unsigned int TWAPI_DSPChainCount(const TWAPI_DSPChain* chain)
{
    return (chain != NULL) ? chain->count : 0;
}

TWAPI_DSP* TWAPI_DSPChainGet(const TWAPI_DSPChain* chain,
                             unsigned int index)
{
    if (chain == NULL || index >= chain->count) return NULL;
    return chain->effects[index];
}

/* Audio attachment functions belong in TWAPI_audio.c because that file
   owns the private TWAPI_Audio structure. */

void TWAPI_SetListenerDSPPreset(TWAPI_DSPPreset preset)
{
    TWAPI_DSPPresetData data;
    if (preset < TWAPI_DSP_PRESET_DEFAULT || preset >= TWAPI_DSP_PRESET_COUNT)
        return;
    twapi_init_listener();
    g_listenerPreset = preset;
    twapi_default_preset(preset, &data);
    twapi_set_target_preset(&data);
}

TWAPI_DSPPreset TWAPI_GetListenerDSPPreset(void)
{
    return g_listenerPreset;
}

void TWAPI_SetListenerDSPCustomPreset(const TWAPI_DSPPresetData* preset)
{
    if (preset == NULL) return;
    twapi_init_listener();
    twapi_copy_preset(&g_listenerCustom, preset);
    g_listenerPreset = TWAPI_DSP_PRESET_CUSTOM;
    twapi_set_target_preset(&g_listenerCustom);
}

void TWAPI_GetListenerDSPPresetDefinition(TWAPI_DSPPreset preset,
                                          TWAPI_DSPPresetData* output)
{
    if (output == NULL) return;
    twapi_init_listener();
    if (preset < TWAPI_DSP_PRESET_DEFAULT || preset >= TWAPI_DSP_PRESET_COUNT)
    {
        twapi_copy_preset(output, &g_listenerCurrent);
        return;
    }
    twapi_default_preset(preset, output);
}

void TWAPI_SetDSPTransitionTime(float seconds)
{
    g_transitionTime = (seconds < 0.0f) ? 0.0f : seconds;
    if (g_transitionTime == 0.0f && g_transitionActive)
    {
        twapi_copy_preset(&g_listenerCurrent, &g_listenerTarget);
        g_transitionActive = 0;
    }
}

float TWAPI_GetDSPTransitionTime(void)
{
    return g_transitionTime;
}

void TWAPI_UpdateDSP(float deltaTime)
{
    float t;
    twapi_init_listener();
    if (!g_transitionActive) return;
    if (deltaTime < 0.0f) deltaTime = 0.0f;
    g_transitionElapsed += deltaTime;
    if (g_transitionTime <= 0.0f || g_transitionElapsed >= g_transitionTime)
    {
        twapi_copy_preset(&g_listenerCurrent, &g_listenerTarget);
        g_transitionActive = 0;
        return;
    }
    t = g_transitionElapsed / g_transitionTime;
    t = t * t * (3.0f - (2.0f * t));
    g_listenerCurrent.LowPass = twapi_lerp(g_listenerStart.LowPass, g_listenerTarget.LowPass, t);
    g_listenerCurrent.HighPass = twapi_lerp(g_listenerStart.HighPass, g_listenerTarget.HighPass, t);
    g_listenerCurrent.ReverbAmount = twapi_lerp(g_listenerStart.ReverbAmount, g_listenerTarget.ReverbAmount, t);
    g_listenerCurrent.ReverbDecay = twapi_lerp(g_listenerStart.ReverbDecay, g_listenerTarget.ReverbDecay, t);
    g_listenerCurrent.ReverbWet = twapi_lerp(g_listenerStart.ReverbWet, g_listenerTarget.ReverbWet, t);
    g_listenerCurrent.ReflectionAmount = twapi_lerp(g_listenerStart.ReflectionAmount, g_listenerTarget.ReflectionAmount, t);
    g_listenerCurrent.ReflectionDelay = twapi_lerp(g_listenerStart.ReflectionDelay, g_listenerTarget.ReflectionDelay, t);
    g_listenerCurrent.Occlusion = twapi_lerp(g_listenerStart.Occlusion, g_listenerTarget.Occlusion, t);
}

void TWAPI_GetListenerDSPData(TWAPI_DSPPresetData* output)
{
    if (output == NULL) return;
    twapi_init_listener();
    twapi_copy_preset(output, &g_listenerCurrent);
}

TWAPI_DSPState* TWAPI_CreateDSPState(void)
{
    TWAPI_DSPState* state;
    state = (TWAPI_DSPState*)malloc(sizeof(TWAPI_DSPState));
    if (state == NULL) return NULL;
    memset(state, 0, sizeof(*state));
    return state;
}

static void twapi_clear_runtime(TWAPI_DSPRuntime* runtime)
{
    if (runtime == NULL) return;
    free(runtime->delayBuffer);
    memset(runtime, 0, sizeof(*runtime));
}

void TWAPI_FreeDSPState(TWAPI_DSPState* state)
{
    unsigned int i;
    if (state == NULL) return;
    for (i = 0; i < TWAPI_DSP_MAX_STATE_SLOTS; ++i)
        twapi_clear_runtime(&state->slots[i]);
    free(state);
}

void TWAPI_ResetDSPState(TWAPI_DSPState* state)
{
    unsigned int i;
    if (state == NULL) return;
    for (i = 0; i < TWAPI_DSP_MAX_STATE_SLOTS; ++i)
    {
        TWAPI_DSPRuntime* runtime = &state->slots[i];
        if (runtime->delayBuffer != NULL)
            memset(runtime->delayBuffer, 0,
                   sizeof(float) * runtime->delayFrames * runtime->channels);
        memset(runtime->filterState, 0, sizeof(runtime->filterState));
        memset(runtime->filterState2, 0, sizeof(runtime->filterState2));
        runtime->writeFrame = 0;
        runtime->phase = 0.0f;
        runtime->envelope = 0.0f;
    }
}

static TWAPI_DSPRuntime* twapi_get_runtime(TWAPI_DSPState* state,
                                           const TWAPI_DSP* dsp,
                                           unsigned int sampleRate,
                                           unsigned int channels)
{
    unsigned int i;
    TWAPI_DSPRuntime* emptySlot = NULL;

    for (i = 0; i < TWAPI_DSP_MAX_STATE_SLOTS; ++i)
    {
        TWAPI_DSPRuntime* runtime = &state->slots[i];
        if (runtime->owner == dsp)
        {
            if (runtime->sampleRate != sampleRate || runtime->channels != channels)
            {
                twapi_clear_runtime(runtime);
                runtime->owner = dsp;
                runtime->sampleRate = sampleRate;
                runtime->channels = channels;
            }
            return runtime;
        }
        if (runtime->owner == NULL && emptySlot == NULL)
            emptySlot = runtime;
    }

    if (emptySlot == NULL) return NULL;
    emptySlot->owner = dsp;
    emptySlot->sampleRate = sampleRate;
    emptySlot->channels = channels;
    return emptySlot;
}

static int twapi_ensure_delay(TWAPI_DSPRuntime* runtime,
                              unsigned int frames,
                              unsigned int channels)
{
    float* buffer;
    size_t count;
    if (frames < 1) frames = 1;
    if (runtime->delayBuffer != NULL && runtime->delayFrames == frames &&
        runtime->channels == channels)
        return 1;
    count = (size_t)frames * (size_t)channels;
    buffer = (float*)calloc(count, sizeof(float));
    if (buffer == NULL) return 0;
    free(runtime->delayBuffer);
    runtime->delayBuffer = buffer;
    runtime->delayFrames = frames;
    runtime->writeFrame = 0;
    return 1;
}

static float twapi_one_pole_alpha(float frequency, unsigned int sampleRate)
{
    float x;
    frequency = twapi_clampf(frequency, 1.0f, (float)sampleRate * 0.49f);
    x = -2.0f * TWAPI_DSP_PI * frequency / (float)sampleRate;
    return 1.0f - (float)exp((double)x);
}

static void twapi_process_effect(TWAPI_DSPRuntime* runtime,
                                 const TWAPI_DSP* dsp,
                                 float* samples,
                                 unsigned int frames,
                                 unsigned int channels,
                                 unsigned int sampleRate)
{
    unsigned int frame;
    unsigned int channel;
    float wet = dsp->wet;
    float dry = dsp->dry;
    float frequency = dsp->parameters[TWAPI_DSP_PARAM_FREQUENCY];
    float feedback = twapi_clampf(dsp->parameters[TWAPI_DSP_PARAM_FEEDBACK], -0.95f, 0.95f);
    float mix = twapi_clampf(dsp->parameters[TWAPI_DSP_PARAM_MIX], 0.0f, 1.0f);
    float delaySeconds;
    unsigned int delayFrames;
    float alpha;
    float threshold;
    float ratio;
    float attack;
    float release;
    float input;
    float output;
    float previous;
    float phase;
    float lfo;
    float modDelay;
    unsigned int readFrame;
    float delayed;
    float peak;

    if (dsp->type == TWAPI_DSP_LOWPASS || dsp->type == TWAPI_DSP_EQUALIZER)
    {
        alpha = twapi_one_pole_alpha(frequency, sampleRate);
        for (frame = 0; frame < frames; ++frame)
            for (channel = 0; channel < channels && channel < 8; ++channel)
            {
                input = samples[frame * channels + channel];
                runtime->filterState[channel] += alpha * (input - runtime->filterState[channel]);
                output = runtime->filterState[channel];
                samples[frame * channels + channel] = (dry * input) + (wet * output);
            }
        return;
    }

    if (dsp->type == TWAPI_DSP_HIGHPASS)
    {
        alpha = twapi_one_pole_alpha(frequency, sampleRate);
        for (frame = 0; frame < frames; ++frame)
            for (channel = 0; channel < channels && channel < 8; ++channel)
            {
                input = samples[frame * channels + channel];
                previous = runtime->filterState[channel];
                output = (1.0f - alpha) * (runtime->filterState2[channel] + input - previous);
                runtime->filterState[channel] = input;
                runtime->filterState2[channel] = output;
                samples[frame * channels + channel] = (dry * input) + (wet * output);
            }
        return;
    }

    if (dsp->type == TWAPI_DSP_BANDPASS || dsp->type == TWAPI_DSP_NOTCH)
    {
        alpha = twapi_one_pole_alpha(frequency, sampleRate);
        for (frame = 0; frame < frames; ++frame)
            for (channel = 0; channel < channels && channel < 8; ++channel)
            {
                input = samples[frame * channels + channel];
                runtime->filterState[channel] += alpha * (input - runtime->filterState[channel]);
                output = input - runtime->filterState[channel];
                if (dsp->type == TWAPI_DSP_NOTCH) output = runtime->filterState[channel];
                samples[frame * channels + channel] = (dry * input) + (wet * output);
            }
        return;
    }

    if (dsp->type == TWAPI_DSP_DELAY || dsp->type == TWAPI_DSP_REVERB)
    {
        delaySeconds = dsp->parameters[TWAPI_DSP_PARAM_DELAY];
        if (dsp->type == TWAPI_DSP_REVERB)
            delaySeconds = 0.035f + (dsp->parameters[TWAPI_DSP_PARAM_DECAY] * 0.045f);
        delaySeconds = twapi_clampf(delaySeconds, 0.001f, TWAPI_DSP_MAX_DELAY_SECONDS);
        delayFrames = (unsigned int)(delaySeconds * (float)sampleRate);
        if (delayFrames < 1) delayFrames = 1;
        if (!twapi_ensure_delay(runtime, delayFrames + 1, channels)) return;
        for (frame = 0; frame < frames; ++frame)
        {
            readFrame = (runtime->writeFrame + runtime->delayFrames - delayFrames) % runtime->delayFrames;
            for (channel = 0; channel < channels; ++channel)
            {
                input = samples[frame * channels + channel];
                delayed = runtime->delayBuffer[readFrame * channels + channel];
                if (dsp->type == TWAPI_DSP_REVERB)
                    feedback = twapi_clampf(0.25f + dsp->parameters[TWAPI_DSP_PARAM_DECAY] * 0.22f, 0.0f, 0.88f);
                runtime->delayBuffer[runtime->writeFrame * channels + channel] = input + delayed * feedback;
                samples[frame * channels + channel] = (dry * input) + (wet * delayed);
            }
            runtime->writeFrame = (runtime->writeFrame + 1) % runtime->delayFrames;
        }
        return;
    }

    if (dsp->type == TWAPI_DSP_COMPRESSOR || dsp->type == TWAPI_DSP_LIMITER)
    {
        threshold = twapi_clampf(dsp->parameters[TWAPI_DSP_PARAM_THRESHOLD], 0.001f, 1.0f);
        ratio = (dsp->type == TWAPI_DSP_LIMITER) ? 20.0f :
                twapi_clampf(dsp->parameters[TWAPI_DSP_PARAM_RATIO], 1.0f, 20.0f);
        attack = twapi_clampf(dsp->parameters[TWAPI_DSP_PARAM_ATTACK], 0.0001f, 2.0f);
        release = twapi_clampf(dsp->parameters[TWAPI_DSP_PARAM_RELEASE], 0.001f, 5.0f);
        for (frame = 0; frame < frames; ++frame)
        {
            peak = 0.0f;
            for (channel = 0; channel < channels; ++channel)
            {
                input = (float)fabs((double)samples[frame * channels + channel]);
                if (input > peak) peak = input;
            }
            alpha = (peak > runtime->envelope) ?
                (float)exp(-1.0 / ((double)attack * sampleRate)) :
                (float)exp(-1.0 / ((double)release * sampleRate));
            runtime->envelope = alpha * runtime->envelope + (1.0f - alpha) * peak;
            output = 1.0f;
            if (runtime->envelope > threshold)
                output = (threshold + ((runtime->envelope - threshold) / ratio)) /
                         runtime->envelope;
            for (channel = 0; channel < channels; ++channel)
            {
                input = samples[frame * channels + channel];
                samples[frame * channels + channel] = input * output;
            }
        }
        return;
    }

    if (dsp->type == TWAPI_DSP_DISTORTION)
    {
        float drive = twapi_clampf(frequency / 1000.0f, 0.1f, 30.0f);
        for (frame = 0; frame < frames; ++frame)
            for (channel = 0; channel < channels; ++channel)
            {
                input = samples[frame * channels + channel];
                output = (float)tanh((double)(input * drive));
                samples[frame * channels + channel] = dry * input + wet * output;
            }
        return;
    }

    if (dsp->type == TWAPI_DSP_CHORUS || dsp->type == TWAPI_DSP_FLANGER)
    {
        delaySeconds = (dsp->type == TWAPI_DSP_FLANGER) ? 0.004f : 0.018f;
        delaySeconds += twapi_clampf(dsp->parameters[TWAPI_DSP_PARAM_DEPTH], 0.0f, 0.02f);
        delayFrames = (unsigned int)(delaySeconds * (float)sampleRate) + 2;
        if (!twapi_ensure_delay(runtime, delayFrames + 2, channels)) return;
        for (frame = 0; frame < frames; ++frame)
        {
            phase = runtime->phase;
            lfo = (float)sin((double)(phase * 2.0f * TWAPI_DSP_PI));
            modDelay = (float)delayFrames * (0.5f + 0.5f * lfo);
            if (modDelay < 1.0f) modDelay = 1.0f;
            for (channel = 0; channel < channels; ++channel)
            {
                input = samples[frame * channels + channel];
                readFrame = (runtime->writeFrame + runtime->delayFrames -
                             ((unsigned int)modDelay % runtime->delayFrames)) % runtime->delayFrames;
                delayed = runtime->delayBuffer[readFrame * channels + channel];
                runtime->delayBuffer[runtime->writeFrame * channels + channel] = input;
                samples[frame * channels + channel] = (1.0f - mix) * input + mix * delayed;
            }
            runtime->writeFrame = (runtime->writeFrame + 1) % runtime->delayFrames;
            runtime->phase += twapi_clampf(dsp->parameters[TWAPI_DSP_PARAM_RATE], 0.01f, 10.0f) /
                              (float)sampleRate;
            if (runtime->phase >= 1.0f) runtime->phase -= 1.0f;
        }
        return;
    }
}

int TWAPI_ProcessDSP(TWAPI_DSPState* state,
                     const TWAPI_DSPChain* chain,
                     float* samples,
                     unsigned int frameCount,
                     unsigned int channels,
                     unsigned int sampleRate)
{
    unsigned int i;
    TWAPI_DSP* dsp;
    TWAPI_DSPRuntime* runtime;

    if (state == NULL || samples == NULL || channels == 0 || sampleRate == 0)
        return 0;
    if (frameCount == 0 || chain == NULL) return 1;

    /* Release state belonging to effects no longer present in this chain. */
    for (i = 0; i < TWAPI_DSP_MAX_STATE_SLOTS; ++i)
    {
        unsigned int j;
        int found;
        TWAPI_DSPRuntime* oldRuntime;

        oldRuntime = &state->slots[i];
        if (oldRuntime->owner == NULL) continue;
        found = 0;
        for (j = 0; j < chain->count; ++j)
        {
            if (chain->effects[j] == oldRuntime->owner)
            {
                found = 1;
                break;
            }
        }
        if (!found) twapi_clear_runtime(oldRuntime);
    }

    for (i = 0; i < chain->count; ++i)
    {
        dsp = chain->effects[i];
        if (dsp == NULL || !dsp->enabled || dsp->type == TWAPI_DSP_NONE)
            continue;
        runtime = twapi_get_runtime(state, dsp, sampleRate, channels);
        if (runtime == NULL) return 0;
        twapi_process_effect(runtime, dsp, samples, frameCount, channels, sampleRate);
    }

    return 1;
}