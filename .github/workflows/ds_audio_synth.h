#ifndef DS_AUDIO_SYNTH_H
#define DS_AUDIO_SYNTH_H

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <SDL/SDL.h>

typedef struct {
    int ready;
    float shot_env;
    int shot_silent;
    float impact_env;
    float ui_env;
    float ui_freq;
    float engine_phase;
    float engine_rpm; /* 0.0f idle .. 1.0f redline */
    int driving;
    float noise_lp;
} DsAudioState;

static DsAudioState g_ds_audio;

static void ds_audio_callback(void *userdata, Uint8 *stream, int len) {
    DsAudioState *a = (DsAudioState *)userdata;
    Sint16 *out = (Sint16 *)stream;
    int samples = len / 2;
    const float sr = 22050.0f;

    for (int i = 0; i < samples; i++) {
        float sig = 0.0f;
        float wn = ((float)(rand() & 0x7FFF) / 16384.0f) - 1.0f;

        if (a->shot_env > 0.001f) {
            if (a->shot_silent) {
                a->noise_lp += 0.14f * (wn - a->noise_lp);
                sig += a->noise_lp * a->shot_env * 0.65f;
                a->shot_env *= 0.9962f;
            } else {
                sig += wn * a->shot_env * 0.90f;
                a->shot_env *= 0.9945f;
            }
        }

        if (a->impact_env > 0.001f) {
            a->noise_lp += 0.08f * (wn - a->noise_lp);
            sig += a->noise_lp * a->impact_env * 0.85f;
            a->impact_env *= 0.9938f;
        }

        if (a->ui_env > 0.001f) {
            sig += sinf(a->engine_phase * (a->ui_freq / 55.0f)) * a->ui_env * 0.25f;
            a->ui_env *= 0.9980f;
        }

        if (a->driving) {
            float hz = 42.0f + a->engine_rpm * 115.0f;
            a->engine_phase += (6.2831853f * hz) / sr;
            if (a->engine_phase > 6.2831853f) a->engine_phase -= 6.2831853f;
            float eng = sinf(a->engine_phase) * 0.55f + sinf(a->engine_phase * 2.0f) * 0.25f;
            sig += eng * (0.12f + 0.12f * a->engine_rpm);
        } else {
            a->engine_phase += (6.2831853f * 55.0f) / sr;
            if (a->engine_phase > 6.2831853f) a->engine_phase -= 6.2831853f;
        }

        if (sig > 1.0f) sig = 1.0f;
        if (sig < -1.0f) sig = -1.0f;
        out[i] = (Sint16)(sig * 26000.0f);
    }
}

static void ds_audio_init(void) {
    memset(&g_ds_audio, 0, sizeof(g_ds_audio));
    SDL_AudioSpec want, have;
    memset(&want, 0, sizeof(want));
    want.freq = 22050;
    want.format = AUDIO_S16SYS;
    want.channels = 1;
    want.samples = 512;
    want.callback = ds_audio_callback;
    want.userdata = &g_ds_audio;
    if (SDL_OpenAudio(&want, &have) == 0) {
        g_ds_audio.ready = 1;
        SDL_PauseAudio(0);
    }
}

static void ds_audio_shutdown(void) {
    if (g_ds_audio.ready) {
        SDL_CloseAudio();
        g_ds_audio.ready = 0;
    }
}

static void ds_audio_shot(int silent) {
    g_ds_audio.shot_silent = silent;
    g_ds_audio.shot_env = silent ? 0.55f : 1.0f;
}

static void ds_audio_impact(void) { g_ds_audio.impact_env = 0.95f; }
static void ds_audio_chime(float freq) { g_ds_audio.ui_freq = freq; g_ds_audio.ui_env = 0.7f; }
static void ds_audio_set_engine(int driving, float speed_norm) {
    g_ds_audio.driving = driving;
    if (speed_norm < 0.0f) speed_norm = 0.0f;
    if (speed_norm > 1.0f) speed_norm = 1.0f;
    g_ds_audio.engine_rpm = speed_norm;
}

#endif
