#ifndef DS_WORLD_EVENTS_H
#define DS_WORLD_EVENTS_H

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <SDL/SDL.h>
#include "ds_gta_roam.h"
#include "ds_visual_polish.h"
#include "ds_audio_synth.h"

typedef enum {
    WX_CLEAR = 0,
    WX_OVERCAST,
    WX_RAIN,
    WX_FOG
} DsWeatherKind;

typedef struct {
    DsWeatherKind weather;
    int wx_timer;
    int drop_active;
    float drop_x, drop_y;
    int drop_cash;
    int drop_ammo;
    int missions_done;
    int rain_seed;
} DsWorldEvents;

static void ds_events_init(DsWorldEvents *ev) {
    ev->weather = WX_CLEAR;
    ev->wx_timer = 1800;
    ev->drop_active = 1;
    ev->drop_x = 240.0f;
    ev->drop_y = 200.0f;
    ev->drop_cash = 250;
    ev->drop_ammo = 24;
    ev->missions_done = 0;
    ev->rain_seed = 1;
}

static void ds_events_spawn_drop(DsWorldEvents *ev) {
    int idx = rand() % 6;
    ev->drop_x = DS_COMPOUND_WAYPOINTS[idx].x + (float)((rand() % 24) - 12);
    ev->drop_y = DS_COMPOUND_WAYPOINTS[idx].y + (float)((rand() % 24) - 12);
    ev->drop_cash = 200 + (rand() % 300);
    ev->drop_ammo = 18 + (rand() % 30);
    ev->drop_active = 1;
}

static void ds_events_step(
    DsWorldEvents *ev,
    DsGtaState *gta,
    DsVisualState *vis,
    float px, float py,
    int *ammo_reserve
) {
    if (--ev->wx_timer <= 0) {
        ev->weather = (DsWeatherKind)(rand() % 4);
        ev->wx_timer = 1500 + (rand() % 1800);
        const char *name = (ev->weather == WX_RAIN) ? "WEATHER: RAIN"
                         : (ev->weather == WX_FOG)  ? "WEATHER: FOG"
                         : (ev->weather == WX_OVERCAST) ? "WEATHER: OVERCAST"
                         : "WEATHER: CLEAR";
        ds_vis_trigger_hit(vis, 0, name);
    }

    ev->rain_seed += 17;

    if (ev->drop_active) {
        float dx = ev->drop_x - px;
        float dy = ev->drop_y - py;
        if (dx * dx + dy * dy < 10.0f * 10.0f) {
            gta->cash += ev->drop_cash;
            if (ammo_reserve) *ammo_reserve += ev->drop_ammo;
            ev->missions_done++;
            char msg[48];
            snprintf(msg, sizeof(msg), "SUPPLY DROP #%d", ev->missions_done);
            ds_vis_trigger_hit(vis, ev->drop_cash, msg);
            ds_audio_chime(660.0f);
            ds_events_spawn_drop(ev);
        }
    }
}

static void ds_events_render_fx(
    SDL_Surface *s,
    const DsWorldEvents *ev,
    float px, float py,
    void (*rect_fn)(SDL_Surface *, int, int, int, int, Uint32),
    Uint32 (*rgb_fn)(SDL_Surface *, int, int, int)
) {
    int w = s->w, h = s->h;

    if (ev->weather == WX_RAIN) {
        Uint32 rc = rgb_fn(s, 175, 195, 220);
        for (int i = 0; i < 48; i++) {
            int rx = (ev->rain_seed * 37 + i * 97) % w;
            int ry = (ev->rain_seed * 23 + i * 61) % h;
            rect_fn(s, rx, ry, 2, 16, rc);
        }
    } else if (ev->weather == WX_FOG) {
        Uint32 fc = rgb_fn(s, 128, 134, 140);
        rect_fn(s, 0, (h / 2) - 42, w, 12, fc);
        rect_fn(s, 0, (h / 2) - 18, w, 18, fc);
    }

    if (ev->drop_active) {
        float dist = sqrtf((ev->drop_x - px) * (ev->drop_x - px) +
                           (ev->drop_y - py) * (ev->drop_y - py));
        char buf[48];
        snprintf(buf, sizeof(buf), "DROP: %dM  DONE:%d", (int)dist, ev->missions_done);
        ds_draw_text8x8(s, 36, 72, buf, 1,
                        rgb_fn(s, 120, 235, 145),
                        rgb_fn(s, 8, 10, 14),
                        rect_fn);
    }
}

#endif
