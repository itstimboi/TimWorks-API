#include <TWAPI/TWAPI_audio.h>

#include <stdlib.h>
#include <string.h>
#include <math.h>

/*
    Enable OGG Vorbis decoding through stb_vorbis.
    Keep this include order.
*/
#define STB_VORBIS_HEADER_ONLY
#include "stb_vorbis_c89_comments.c"

#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

#undef STB_VORBIS_HEADER_ONLY
#include "stb_vorbis_c89_comments.c"


/* ---------------------------------------------------------
   Internal audio object
   --------------------------------------------------------- */

typedef struct TWAPI_DSPDataSource
{
    ma_data_source_base base; /* Must remain the first member. */
    ma_data_source* child;
    TWAPI_DSPState* state;
    TWAPI_DSPChain* chain; /* Borrowed from the owning TWAPI_Audio. */
    ma_format format;
    ma_uint32 channels;
    ma_uint32 sampleRate;
    ma_channel channelMap[MA_MAX_CHANNELS];
    int initialized;
} TWAPI_DSPDataSource;

struct TWAPI_Audio
{
    ma_sound sound;
    ma_decoder decoder;
    TWAPI_DSPDataSource dspSource;
    TWAPI_DSPState* dspState;

    int initialized;
    int decoderInitialized;
    int dspSourceInitialized;
    int paused;

    ma_uint64 pausedFrame;

    unsigned char* ownedData;
    size_t ownedDataSize;

    float volume;
    float pan;
    int looping;

    int spatialEnabled;
    int spatialPositionInitialized;

    TWOM_Vector3 targetPosition;
    TWOM_Vector3 currentPosition;
    TWOM_Vector3 velocity;

    float minDistance;
    float maxDistance;
    float dopplerFactor;

    struct TWAPI_Audio* next;

    TWAPI_DSPChain* dspChain;
};


/* ---------------------------------------------------------
   Global engine state
   --------------------------------------------------------- */

static ma_engine g_audioEngine;
static int g_audioInitialized = 0;

static TWAPI_Audio* g_audioList = NULL;

static TWOM_Vector3 g_listenerPosition =
    { 0.0f, 0.0f, 0.0f };

static TWOM_Vector3 g_listenerForward =
    { 0.0f, 0.0f, -1.0f };

static TWOM_Vector3 g_listenerUp =
    { 0.0f, 1.0f, 0.0f };


/* ---------------------------------------------------------
   DSP data-source adapter

   Decoders produce floating-point PCM. This adapter runs the
   per-sound DSP chain before miniaudio mixes the sound.
   --------------------------------------------------------- */

static ma_result tw_dsp_source_on_read(
    ma_data_source* dataSource,
    void* framesOut,
    ma_uint64 frameCount,
    ma_uint64* framesRead)
{
    TWAPI_DSPDataSource* source;
    ma_result result;
    ma_uint64 totalRead;
    ma_uint64 chunkRead;
    ma_uint64 maxChunk;

    source = (TWAPI_DSPDataSource*)dataSource;
    if (framesRead != NULL)
        *framesRead = 0;

    if (source == NULL || source->child == NULL)
        return MA_INVALID_ARGS;

    /* A NULL output buffer is a data-source seek/skip operation. */
    if (framesOut == NULL)
        return ma_data_source_read_pcm_frames(
            source->child, NULL, frameCount, framesRead);

    if (source->format != ma_format_f32 || source->channels == 0 ||
        source->sampleRate == 0 || source->state == NULL)
    {
        return ma_data_source_read_pcm_frames(
            source->child, framesOut, frameCount, framesRead);
    }

    totalRead = 0;
    maxChunk = (ma_uint64)0xFFFFFFFFUL;

    while (totalRead < frameCount)
    {
        chunkRead = 0;
        if (frameCount - totalRead > maxChunk)
            chunkRead = maxChunk;
        else
            chunkRead = frameCount - totalRead;

        result = ma_data_source_read_pcm_frames(
            source->child,
            (float*)framesOut + (size_t)totalRead * source->channels,
            chunkRead,
            &chunkRead);

        if (chunkRead > 0)
        {
            if (source->chain != NULL)
            {
                TWAPI_ProcessDSP(
                    source->state,
                    source->chain,
                    (float*)framesOut + (size_t)totalRead * source->channels,
                    (unsigned int)chunkRead,
                    (unsigned int)source->channels,
                    (unsigned int)source->sampleRate);
            }
            totalRead += chunkRead;
        }

        if (result != MA_SUCCESS || chunkRead == 0)
        {
            if (framesRead != NULL)
                *framesRead = totalRead;
            return result;
        }
    }

    if (framesRead != NULL)
        *framesRead = totalRead;
    return MA_SUCCESS;
}

static ma_result tw_dsp_source_on_seek(
    ma_data_source* dataSource,
    ma_uint64 frameIndex)
{
    TWAPI_DSPDataSource* source;
    source = (TWAPI_DSPDataSource*)dataSource;
    if (source == NULL || source->child == NULL)
        return MA_INVALID_ARGS;
    TWAPI_ResetDSPState(source->state);
    return ma_data_source_seek_to_pcm_frame(source->child, frameIndex);
}

static ma_result tw_dsp_source_on_get_data_format(
    ma_data_source* dataSource,
    ma_format* format,
    ma_uint32* channels,
    ma_uint32* sampleRate,
    ma_channel* channelMap,
    size_t channelMapCap)
{
    TWAPI_DSPDataSource* source;
    source = (TWAPI_DSPDataSource*)dataSource;
    if (source == NULL || source->child == NULL)
        return MA_INVALID_ARGS;
    return ma_data_source_get_data_format(
        source->child, format, channels, sampleRate,
        channelMap, channelMapCap);
}

static ma_result tw_dsp_source_on_get_cursor(
    ma_data_source* dataSource,
    ma_uint64* cursor)
{
    TWAPI_DSPDataSource* source;
    source = (TWAPI_DSPDataSource*)dataSource;
    if (source == NULL || source->child == NULL)
        return MA_INVALID_ARGS;
    return ma_data_source_get_cursor_in_pcm_frames(source->child, cursor);
}

static ma_result tw_dsp_source_on_get_length(
    ma_data_source* dataSource,
    ma_uint64* length)
{
    TWAPI_DSPDataSource* source;
    source = (TWAPI_DSPDataSource*)dataSource;
    if (source == NULL || source->child == NULL)
        return MA_INVALID_ARGS;
    return ma_data_source_get_length_in_pcm_frames(source->child, length);
}

static ma_result tw_dsp_source_on_set_looping(
    ma_data_source* dataSource,
    ma_bool32 looping)
{
    TWAPI_DSPDataSource* source;
    source = (TWAPI_DSPDataSource*)dataSource;
    if (source == NULL || source->child == NULL)
        return MA_INVALID_ARGS;
    return ma_data_source_set_looping(source->child, looping);
}

static const ma_data_source_vtable g_twapiDSPDataSourceVTable =
{
    tw_dsp_source_on_read,
    tw_dsp_source_on_seek,
    tw_dsp_source_on_get_data_format,
    tw_dsp_source_on_get_cursor,
    tw_dsp_source_on_get_length,
    tw_dsp_source_on_set_looping,
    0
};

static ma_result tw_init_dsp_source(TWAPI_Audio* audio)
{
    ma_data_source_config config;
    ma_result result;

    if (audio == NULL || !audio->decoderInitialized ||
        audio->dspState == NULL)
        return MA_INVALID_ARGS;

    memset(&audio->dspSource, 0, sizeof(audio->dspSource));
    audio->dspSource.child = (ma_data_source*)&audio->decoder;
    audio->dspSource.state = audio->dspState;
    audio->dspSource.chain = audio->dspChain;

    result = ma_data_source_get_data_format(
        audio->dspSource.child,
        &audio->dspSource.format,
        &audio->dspSource.channels,
        &audio->dspSource.sampleRate,
        audio->dspSource.channelMap,
        MA_MAX_CHANNELS);
    if (result != MA_SUCCESS)
        return result;

    config = ma_data_source_config_init();
    config.vtable = &g_twapiDSPDataSourceVTable;
    result = ma_data_source_init(&config, &audio->dspSource.base);
    if (result != MA_SUCCESS)
        return result;

    audio->dspSource.initialized = 1;
    audio->dspSourceInitialized = 1;
    return MA_SUCCESS;
}



/* static float tw_length(TWAPI_Vector3 v)
{
    return (float)sqrt((double)tw_dot(v, v));
}*/

static int tw_normalize(TWOM_Vector3* v)
{
    float length;

    length = TWOM_Vector3Length(*v);

    if (length < 0.00001f)
        return 0;

    *v = TWOM_Vector3Scale(*v, 1.0f / length);

    return 1;
}

/*static TWAPI_Vector3 tw_lerp(
    TWAPI_Vector3 a,
    TWAPI_Vector3 b,
    float amount)
{
    return tw_add(
        a,
        tw_scale(tw_sub(b, a), amount)
    );
} */


/* ---------------------------------------------------------
   Object tracking
   --------------------------------------------------------- */

static void tw_register_audio(TWAPI_Audio* audio)
{
    audio->next = g_audioList;
    g_audioList = audio;
}

static void tw_unregister_audio(TWAPI_Audio* audio)
{
    TWAPI_Audio** current;

    current = &g_audioList;

    while (*current)
    {
        if (*current == audio)
        {
            *current = audio->next;
            return;
        }

        current = &(*current)->next;
    }
}


/* ---------------------------------------------------------
   Defaults and sound properties
   --------------------------------------------------------- */

static TWAPI_Audio* tw_allocate_audio(void)
{
    TWAPI_Audio* audio;

    audio = (TWAPI_Audio*)calloc(
        1,
        sizeof(TWAPI_Audio)
    );

    if (!audio)
        return NULL;

    audio->dspState = TWAPI_CreateDSPState();
    if (audio->dspState == NULL)
    {
        free(audio);
        return NULL;
    }

    audio->volume = 1.0f;
    audio->pan = 0.0f;
    audio->looping = 0;

    audio->spatialEnabled = 0;
    audio->spatialPositionInitialized = 0;

    audio->targetPosition.x = 0.0f;
    audio->targetPosition.y = 0.0f;
    audio->targetPosition.z = 0.0f;

    audio->currentPosition.x = 0.0f;
    audio->currentPosition.y = 0.0f;
    audio->currentPosition.z = 0.0f;

    audio->velocity.x = 0.0f;
    audio->velocity.y = 0.0f;
    audio->velocity.z = 0.0f;

    audio->minDistance = 1.0f;
    audio->maxDistance = 20.0f;
    audio->dopplerFactor = 1.0f;

    return audio;
}

static void tw_apply_basic_properties(TWAPI_Audio* audio)
{
    if (!audio || !audio->initialized)
        return;

    ma_sound_set_volume(
        &audio->sound,
        audio->volume
    );

    ma_sound_set_pan(
        &audio->sound,
        audio->pan
    );

    ma_sound_set_looping(
        &audio->sound,
        audio->looping ? MA_TRUE : MA_FALSE
    );
}

static void tw_apply_spatial_properties(TWAPI_Audio* audio)
{
    if (!audio || !audio->initialized)
        return;

    ma_sound_set_spatialization_enabled(
        &audio->sound,
        audio->spatialEnabled ? MA_TRUE : MA_FALSE
    );

    if (!audio->spatialEnabled)
        return;

    ma_sound_set_position(
        &audio->sound,
        audio->currentPosition.x,
        audio->currentPosition.y,
        audio->currentPosition.z
    );

    ma_sound_set_velocity(
        &audio->sound,
        audio->velocity.x,
        audio->velocity.y,
        audio->velocity.z
    );

    ma_sound_set_min_distance(
        &audio->sound,
        audio->minDistance
    );

    ma_sound_set_max_distance(
        &audio->sound,
        audio->maxDistance
    );

    ma_sound_set_attenuation_model(
        &audio->sound,
        ma_attenuation_model_linear
    );

    ma_sound_set_doppler_factor(
        &audio->sound,
        audio->dopplerFactor
    );
}


/* ---------------------------------------------------------
   Initialization and shutdown
   --------------------------------------------------------- */

int TWAPI_AudioInit(void)
{
    ma_engine_config config;
    ma_result result;

    if (g_audioInitialized)
        return 1;

    config = ma_engine_config_init();

    result = ma_engine_init(
        &config,
        &g_audioEngine
    );

    if (result != MA_SUCCESS)
        return 0;

    g_audioInitialized = 1;

    ma_engine_listener_set_position(
        &g_audioEngine,
        0,
        g_listenerPosition.x,
        g_listenerPosition.y,
        g_listenerPosition.z
    );

    ma_engine_listener_set_direction(
        &g_audioEngine,
        0,
        g_listenerForward.x,
        g_listenerForward.y,
        g_listenerForward.z
    );

    ma_engine_listener_set_world_up(
        &g_audioEngine,
        0,
        g_listenerUp.x,
        g_listenerUp.y,
        g_listenerUp.z
    );

    return 1;
}

void TWAPI_AudioShutdown(void)
{
    if (!g_audioInitialized)
        return;

    while (g_audioList)
        TWAPI_FreeAudio(g_audioList);

    ma_engine_uninit(&g_audioEngine);

    g_audioInitialized = 0;
}


TWAPI_DSPChain* TWAPI_GetAudioDSPChain(TWAPI_Audio* audio)
{
    if (!g_audioInitialized || audio == NULL)
        return NULL;

    return audio->dspChain;
}

int TWAPI_SetAudioDSPChain(TWAPI_Audio* audio, TWAPI_DSPChain* chain)
{
    float silence[MA_MAX_CHANNELS];

    if (!g_audioInitialized || audio == NULL || !audio->initialized)
        return 0;

    audio->dspChain = chain;
    audio->dspSource.chain = chain;

    /*
        Prime stateful effects on the calling thread. This allocates
        their delay buffers before the real-time audio callback uses them.
    */
    if (chain != NULL && audio->dspSource.channels > 0 &&
        audio->dspSource.channels <= MA_MAX_CHANNELS &&
        audio->dspSource.sampleRate > 0)
    {
        memset(silence, 0, sizeof(silence));
        if (!TWAPI_ProcessDSP(
                audio->dspState,
                chain,
                silence,
                1,
                (unsigned int)audio->dspSource.channels,
                (unsigned int)audio->dspSource.sampleRate))
        {
            audio->dspChain = NULL;
            audio->dspSource.chain = NULL;
            TWAPI_ResetDSPState(audio->dspState);
            return 0;
        }
    }

    TWAPI_ResetDSPState(audio->dspState);
    return 1;
}

void TWAPI_DetachAudioDSPChain(TWAPI_Audio* audio)
{
    if (audio == NULL)
        return;
    audio->dspChain = NULL;
    audio->dspSource.chain = NULL;
    TWAPI_ResetDSPState(audio->dspState);
}

/* ---------------------------------------------------------
   Loading from files
   --------------------------------------------------------- */

TWAPI_Audio* TWAPI_LoadAudio(const char* filename)
{
    TWAPI_Audio* audio;
    ma_decoder_config decoderConfig;
    ma_result result;

    if (!g_audioInitialized || !filename || !filename[0])
        return NULL;

    audio = tw_allocate_audio();
    if (audio == NULL)
        return NULL;

    decoderConfig = ma_decoder_config_init(ma_format_f32, 0, 0);
    result = ma_decoder_init_file(filename, &decoderConfig, &audio->decoder);
    if (result != MA_SUCCESS)
    {
        TWAPI_FreeDSPState(audio->dspState);
        free(audio);
        return NULL;
    }
    audio->decoderInitialized = 1;

    result = tw_init_dsp_source(audio);
    if (result == MA_SUCCESS)
    {
        result = ma_sound_init_from_data_source(
            &g_audioEngine,
            &audio->dspSource.base,
            0,
            NULL,
            &audio->sound);
    }

    if (result != MA_SUCCESS)
    {
        if (audio->dspSourceInitialized)
            ma_data_source_uninit(&audio->dspSource.base);
        ma_decoder_uninit(&audio->decoder);
        TWAPI_FreeDSPState(audio->dspState);
        free(audio);
        return NULL;
    }

    audio->initialized = 1;
    ma_sound_set_spatialization_enabled(&audio->sound, MA_FALSE);
    tw_apply_basic_properties(audio);
    tw_register_audio(audio);
    return audio;
}


/* ---------------------------------------------------------
   Loading from encoded memory
   --------------------------------------------------------- */

TWAPI_Audio* TWAPI_LoadAudioFromMemory(
    const void* bytes,
    size_t size)
{
    TWAPI_Audio* audio;
    ma_decoder_config decoderConfig;
    ma_result result;

    if (!g_audioInitialized || bytes == NULL || size == 0)
        return NULL;

    audio = tw_allocate_audio();
    if (audio == NULL)
        return NULL;

    audio->ownedData = (unsigned char*)malloc(size);
    if (audio->ownedData == NULL)
    {
        TWAPI_FreeDSPState(audio->dspState);
        free(audio);
        return NULL;
    }

    memcpy(audio->ownedData, bytes, size);
    audio->ownedDataSize = size;

    decoderConfig = ma_decoder_config_init(ma_format_f32, 0, 0);
    result = ma_decoder_init_memory(
        audio->ownedData,
        audio->ownedDataSize,
        &decoderConfig,
        &audio->decoder);
    if (result != MA_SUCCESS)
    {
        free(audio->ownedData);
        TWAPI_FreeDSPState(audio->dspState);
        free(audio);
        return NULL;
    }
    audio->decoderInitialized = 1;

    result = tw_init_dsp_source(audio);
    if (result == MA_SUCCESS)
    {
        result = ma_sound_init_from_data_source(
            &g_audioEngine,
            &audio->dspSource.base,
            0,
            NULL,
            &audio->sound);
    }

    if (result != MA_SUCCESS)
    {
        if (audio->dspSourceInitialized)
            ma_data_source_uninit(&audio->dspSource.base);
        ma_decoder_uninit(&audio->decoder);
        free(audio->ownedData);
        TWAPI_FreeDSPState(audio->dspState);
        free(audio);
        return NULL;
    }

    audio->initialized = 1;
    ma_sound_set_spatialization_enabled(&audio->sound, MA_FALSE);
    tw_apply_basic_properties(audio);
    tw_register_audio(audio);
    return audio;
}


/* ---------------------------------------------------------
   Base64 decoder
   --------------------------------------------------------- */

static int tw_base64_value(unsigned char c)
{
    if (c >= 'A' && c <= 'Z')
        return c - 'A';

    if (c >= 'a' && c <= 'z')
        return c - 'a' + 26;

    if (c >= '0' && c <= '9')
        return c - '0' + 52;

    if (c == '+')
        return 62;

    if (c == '/')
        return 63;

    return -1;
}

static int tw_is_base64_space(unsigned char c)
{
    return c == ' ' ||
           c == '\t' ||
           c == '\r' ||
           c == '\n';
}

static unsigned char* tw_decode_base64(
    const char* input,
    size_t* outputSize)
{
    size_t inputLength;
    size_t capacity;
    size_t out;
    size_t i;

    unsigned char* output;
    unsigned char quartet[4];

    int quartetCount;
    int paddingSeen;
    int decodedValue;

    unsigned char c;
    unsigned long value;

    if (!input || !outputSize)
        return NULL;

    *outputSize = 0;

    inputLength = strlen(input);

    if (inputLength == 0)
        return NULL;

    if (inputLength > (size_t)-1 - 3)
        return NULL;

    capacity = ((inputLength + 3) / 4);

    if (capacity > (size_t)-1 / 3)
        return NULL;

    capacity *= 3;

    if (capacity == 0)
        return NULL;

    output = (unsigned char*)malloc(capacity);

    if (!output)
        return NULL;

    quartetCount = 0;
    paddingSeen = 0;
    out = 0;

    for (i = 0; i < inputLength; ++i)
    {
        c = (unsigned char)input[i];

        if (tw_is_base64_space(c))
            continue;

        if (paddingSeen && c != '=')
        {
            free(output);
            return NULL;
        }

        if (c == '=')
        {
            quartet[quartetCount++] = 64;
            paddingSeen = 1;
        }
        else
        {
            decodedValue = tw_base64_value(c);

            if (decodedValue < 0)
            {
                free(output);
                return NULL;
            }

            quartet[quartetCount++] =
                (unsigned char)decodedValue;
        }

        if (quartetCount == 4)
        {
            if (quartet[0] == 64 ||
                quartet[1] == 64)
            {
                free(output);
                return NULL;
            }

            if (quartet[2] == 64 &&
                quartet[3] != 64)
            {
                free(output);
                return NULL;
            }

            value =
                ((unsigned long)quartet[0] << 18) |
                ((unsigned long)quartet[1] << 12) |
                ((unsigned long)(quartet[2] & 63) << 6) |
                (unsigned long)(quartet[3] & 63);

            output[out++] =
                (unsigned char)(value >> 16);

            if (quartet[2] != 64)
            {
                output[out++] =
                    (unsigned char)(value >> 8);
            }

            if (quartet[3] != 64)
            {
                output[out++] =
                    (unsigned char)value;
            }

            quartetCount = 0;
        }
    }

    if (quartetCount != 0)
    {
        free(output);
        return NULL;
    }

    if (out == 0)
    {
        free(output);
        return NULL;
    }

    *outputSize = out;

    return output;
}

TWAPI_Audio* TWAPI_LoadAudioFromBase64(const char* base64)
{
    size_t decodedSize;
    unsigned char* decoded;
    TWAPI_Audio* audio;

    decodedSize = 0;

    decoded = tw_decode_base64(
        base64,
        &decodedSize
    );

    if (!decoded)
        return NULL;

    audio = TWAPI_LoadAudioFromMemory(
        decoded,
        decodedSize
    );

    free(decoded);

    return audio;
}


/* ---------------------------------------------------------
   Releasing an audio object
   --------------------------------------------------------- */

void TWAPI_FreeAudio(TWAPI_Audio* audio)
{
    if (!audio)
        return;

    tw_unregister_audio(audio);

    if (audio->initialized)
    {
        ma_sound_stop(&audio->sound);
        ma_sound_uninit(&audio->sound);

        audio->initialized = 0;
    }

    if (audio->dspSourceInitialized)
    {
        ma_data_source_uninit(&audio->dspSource.base);
        audio->dspSourceInitialized = 0;
    }

    if (audio->decoderInitialized)
    {
        ma_decoder_uninit(&audio->decoder);
        audio->decoderInitialized = 0;
    }

    audio->dspChain = NULL;
    audio->dspSource.chain = NULL;
    TWAPI_FreeDSPState(audio->dspState);
    audio->dspState = NULL;

    free(audio->ownedData);

    audio->ownedData = NULL;

    free(audio);
}


/* ---------------------------------------------------------
   Playback controls
   --------------------------------------------------------- */

int TWAPI_PlayAudio(TWAPI_Audio* audio)
{
    if (!audio || !audio->initialized)
        return 0;

    ma_sound_stop(&audio->sound);

    if (ma_sound_seek_to_pcm_frame(
            &audio->sound,
            0) != MA_SUCCESS)
    {
        return 0;
    }

    audio->paused = 0;
    audio->pausedFrame = 0;
    TWAPI_ResetDSPState(audio->dspState);

    return ma_sound_start(&audio->sound) == MA_SUCCESS;
}

void TWAPI_StopAudio(TWAPI_Audio* audio)
{
    if (!audio || !audio->initialized)
        return;

    ma_sound_stop(&audio->sound);

    ma_sound_seek_to_pcm_frame(
        &audio->sound,
        0
    );

    audio->paused = 0;
    audio->pausedFrame = 0;
    TWAPI_ResetDSPState(audio->dspState);
}

void TWAPI_PauseAudio(TWAPI_Audio* audio)
{
    ma_uint64 cursor;

    if (!audio || !audio->initialized || audio->paused)
        return;

    if (!ma_sound_is_playing(&audio->sound))
        return;

    cursor = 0;

    if (ma_sound_get_cursor_in_pcm_frames(
            &audio->sound,
            &cursor) != MA_SUCCESS)
    {
        return;
    }

    audio->pausedFrame = cursor;

    ma_sound_stop(&audio->sound);

    audio->paused = 1;
}

void TWAPI_ResumeAudio(TWAPI_Audio* audio)
{
    if (!audio || !audio->initialized || !audio->paused)
        return;

    if (ma_sound_seek_to_pcm_frame(
            &audio->sound,
            audio->pausedFrame) != MA_SUCCESS)
    {
        return;
    }

    audio->paused = 0;

    if (ma_sound_start(&audio->sound) != MA_SUCCESS)
        audio->paused = 1;
}

int TWAPI_IsAudioPlaying(const TWAPI_Audio* audio)
{
    if (!audio || !audio->initialized || audio->paused)
        return 0;

    return ma_sound_is_playing(
        (ma_sound*)&audio->sound) ? 1 : 0;
}

int TWAPI_RewindAudio(TWAPI_Audio* audio)
{
    if (!audio || !audio->initialized)
        return 0;

    audio->paused = 0;
    audio->pausedFrame = 0;
    TWAPI_ResetDSPState(audio->dspState);

    return ma_sound_seek_to_pcm_frame(
        &audio->sound,
        0) == MA_SUCCESS;
}


/* ---------------------------------------------------------
   Basic sound properties
   --------------------------------------------------------- */

void TWAPI_SetAudioLooping(
    TWAPI_Audio* audio,
    int looping)
{
    if (!audio || !audio->initialized)
        return;

    audio->looping = looping != 0;

    ma_sound_set_looping(
        &audio->sound,
        audio->looping ? MA_TRUE : MA_FALSE
    );
}

void TWAPI_SetAudioVolume(
    TWAPI_Audio* audio,
    float volume)
{
    if (!audio || !audio->initialized)
        return;

    audio->volume = TWOM_Clampf(
        volume,
        0.0f,
        1.0f
    );

    ma_sound_set_volume(
        &audio->sound,
        audio->volume
    );
}

float TWAPI_GetAudioVolume(const TWAPI_Audio* audio)
{
    return audio ? audio->volume : 0.0f;
}

void TWAPI_SetAudioPan(
    TWAPI_Audio* audio,
    float pan)
{
    if (!audio || !audio->initialized)
        return;

    audio->pan = TWOM_Clampf(
        pan,
        -1.0f,
        1.0f
    );

    ma_sound_set_pan(
        &audio->sound,
        audio->pan
    );
}

float TWAPI_GetAudioPan(const TWAPI_Audio* audio)
{
    return audio ? audio->pan : 0.0f;
}


/* ---------------------------------------------------------
   Listener position and orientation
   --------------------------------------------------------- */

void TWAPI_SetAudioListener(
    TWOM_Vector3 position,
    TWOM_Vector3 forward,
    TWOM_Vector3 up)
{
    if (!g_audioInitialized)
        return;

    if (!tw_normalize(&forward))
        return;

    /*
        Make up perpendicular to forward.
    */
    up = TWOM_Vector3Sub(
        up,
        TWOM_Vector3Scale(forward, TWOM_Vector3Dot(up, forward))
    );

    if (!tw_normalize(&up))
        return;

    g_listenerPosition = position;
    g_listenerForward = forward;
    g_listenerUp = up;

    ma_engine_listener_set_position(
        &g_audioEngine,
        0,
        position.x,
        position.y,
        position.z
    );

    ma_engine_listener_set_direction(
        &g_audioEngine,
        0,
        forward.x,
        forward.y,
        forward.z
    );

    ma_engine_listener_set_world_up(
        &g_audioEngine,
        0,
        up.x,
        up.y,
        up.z
    );
}


/* ---------------------------------------------------------
   3D sound properties
   --------------------------------------------------------- */

void TWAPI_SetAudioPosition(
    TWAPI_Audio* audio,
    TWOM_Vector3 position)
{
    if (!audio || !audio->initialized)
        return;

    audio->targetPosition = position;

    /*
        Avoid a sudden glide from the origin the first
        time the sound is assigned a world position.
    */
    if (!audio->spatialPositionInitialized)
    {
        audio->currentPosition = position;
        audio->spatialPositionInitialized = 1;
    }

    audio->spatialEnabled = 1;

    tw_apply_spatial_properties(audio);
}

void TWAPI_SetAudioDistance(
    TWAPI_Audio* audio,
    float minDistance,
    float maxDistance)
{
    if (!audio || !audio->initialized)
        return;

    if (minDistance < 0.0f)
        minDistance = 0.0f;

    if (maxDistance <= minDistance)
        return;

    audio->minDistance = minDistance;
    audio->maxDistance = maxDistance;

    if (audio->spatialEnabled)
        tw_apply_spatial_properties(audio);
}

void TWAPI_SetAudioVelocity(
    TWAPI_Audio* audio,
    TWOM_Vector3 velocity)
{
    if (!audio || !audio->initialized)
        return;

    audio->velocity = velocity;

    if (audio->spatialEnabled)
    {
        ma_sound_set_velocity(
            &audio->sound,
            velocity.x,
            velocity.y,
            velocity.z
        );
    }
}

void TWAPI_SetAudioDopplerFactor(
    TWAPI_Audio* audio,
    float factor)
{
    if (!audio || !audio->initialized)
        return;

    audio->dopplerFactor = TWOM_Clampf(
        factor,
        0.0f,
        10.0f
    );

    if (audio->spatialEnabled)
    {
        ma_sound_set_doppler_factor(
            &audio->sound,
            audio->dopplerFactor
        );
    }
}

void TWAPI_DisableAudio3D(TWAPI_Audio* audio)
{
    if (!audio || !audio->initialized)
        return;

    audio->spatialEnabled = 0;

    ma_sound_set_spatialization_enabled(
        &audio->sound,
        MA_FALSE
    );

    /*
        Restore the ordinary 2D volume and pan.
    */
    tw_apply_basic_properties(audio);
}


/* ---------------------------------------------------------
   Smooth spatial updates
   --------------------------------------------------------- */

void TWAPI_UpdateAudio(float deltaTime)
{
    const float smoothingSpeed = 14.0f;

    float blend;
    TWAPI_Audio* audio;

    if (!g_audioInitialized || deltaTime <= 0.0f)
        return;

    TWAPI_UpdateDSP(deltaTime);

    /*
        Exponential smoothing:
        higher speed = faster response.
    */
    if (deltaTime > 0.25f)
        deltaTime = 0.25f;

    blend = (float)(
        1.0 - exp(
            -(double)smoothingSpeed * (double)deltaTime
        )
    );

    blend = TWOM_Clampf(
        blend,
        0.0f,
        1.0f
    );

    for (audio = g_audioList;
         audio != NULL;
         audio = audio->next)
    {
        if (!audio->initialized ||
            !audio->spatialEnabled ||
            !audio->spatialPositionInitialized)
        {
            continue;
        }

        audio->currentPosition = TWOM_Vector3Lerp(
            audio->currentPosition,
            audio->targetPosition,
            blend
        );

        ma_sound_set_position(
            &audio->sound,
            audio->currentPosition.x,
            audio->currentPosition.y,
            audio->currentPosition.z
        );
    }
}


/* ---------------------------------------------------------
   Streaming audio
   --------------------------------------------------------- */

TWAPI_Audio* TWAPI_LoadAudioStream(const char* filename)
{
    TWAPI_Audio* audio;
    ma_decoder_config decoderConfig;
    ma_result result;

    if (!g_audioInitialized || filename == NULL || filename[0] == '\0')
        return NULL;

    audio = tw_allocate_audio();
    if (audio == NULL)
        return NULL;

    /* ma_decoder reads the file on demand; no full-file decode is requested. */
    decoderConfig = ma_decoder_config_init(ma_format_f32, 0, 0);
    result = ma_decoder_init_file(filename, &decoderConfig, &audio->decoder);
    if (result != MA_SUCCESS)
    {
        TWAPI_FreeDSPState(audio->dspState);
        free(audio);
        return NULL;
    }
    audio->decoderInitialized = 1;

    result = tw_init_dsp_source(audio);
    if (result == MA_SUCCESS)
    {
        result = ma_sound_init_from_data_source(
            &g_audioEngine,
            &audio->dspSource.base,
            0,
            NULL,
            &audio->sound);
    }

    if (result != MA_SUCCESS)
    {
        if (audio->dspSourceInitialized)
            ma_data_source_uninit(&audio->dspSource.base);
        ma_decoder_uninit(&audio->decoder);
        TWAPI_FreeDSPState(audio->dspState);
        free(audio);
        return NULL;
    }

    audio->initialized = 1;
    ma_sound_set_spatialization_enabled(&audio->sound, MA_FALSE);
    tw_apply_basic_properties(audio);
    tw_register_audio(audio);
    return audio;
}
