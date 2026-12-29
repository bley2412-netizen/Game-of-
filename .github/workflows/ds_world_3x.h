#ifndef DS_WORLD_3X_H
#define DS_WORLD_3X_H

#include <stdio.h>
#include <math.h>
#include "ds_gta_roam.h"
#include "ds_visual_polish.h"
#include "ds_audio_synth.h"

#define DS_WORLD_3X_SIZE       512
#define DS_WORLD_3X_LANDMARKS  9
#define DS_WORLD_3X_LOOT_NODES 36

typedef struct {
    const char *name;
    float x, y;
    int safe_zone;
} DsLandmark3x;

typedef enum {
    LOOT_TIER_1 = 0,
    LOOT_TIER_2,
    LOOT_TIER_3
} DsLootTier;

typedef struct {
    int active;
    DsLootTier tier;
    float x, y;
    int cash;
    int ammo;
    int med_boost;
    int respawn_timer;
} DsLootNode3x;

typedef struct {
    DsLandmark3x landmarks[DS_WORLD_3X_LANDMARKS];
    DsLootNode3x loot[DS_WORLD_3X_LOOT_NODES];
    int collected_total;
    int nearest_landmark;
} DsWorld3xState;

static void ds_world3x_init(DsWorld3xState *w) {
    static const DsLandmark3x lm[DS_WORLD_3X_LANDMARKS] = {
        { "ATLANTA HQ",      140.0f, 140.0f, 1 },
        { "HIGHWAY 85",      256.0f, 128.0f, 0 },
        { "WOODBURY GATE",   392.0f, 165.0f, 1 },
        { "FORT BENNING",    110.0f, 360.0f, 0 },
        { "MACON RAILYARD",  256.0f, 270.0f, 0 },
        { "SAVANNAH DOCKS",  430.0f, 390.0f, 0 },
        { "BLUE RIDGE OUT",  190.0f,  72.0f, 0 },
        { "VALDOSTA DEPOT",  340.0f, 440.0f, 0 },
        { "CLINIC SAFEHOUSE", 68.0f, 220.0f, 1 }
    };
    for (int i = 0; i < DS_WORLD_3X_LANDMARKS; i++) w->landmarks[i] = lm[i];

    w->collected_total = 0;
    w->nearest_landmark = 0;

    for (int i = 0; i < DS_WORLD_3X_LOOT_NODES; i++) {
        DsLootNode3x *n = &w->loot[i];
        n->active = 1;
        n->tier = (DsLootTier)(i % 3);
        const DsLandmark3x *anchor = &w->landmarks[i % DS_WORLD_3X_LANDMARKS];
        float ang = (float)(i * 73 % 360) * 0.01745329f;
        float rad = 14.0f + (float)((i * 19) % 34);
        n->x = anchor->x + cosf(ang) * rad;
        n->y = anchor->y + sinf(ang) * rad;
        n->cash = (n->tier == LOOT_TIER_3) ? 260 : (n->tier == LOOT_TIER_2 ? 140 : 70);
        n->ammo = (n->tier == LOOT_TIER_3) ? 30  : (n->tier == LOOT_TIER_2 ? 18  : 10);
        n->med_boost = (n->tier == LOOT_TIER_3) ? 20 : 10;
        n->respawn_timer = 0;
    }
}

static void ds_world3x_step(
    DsWorld3xState *w, DsGtaState *gta, DsVisualState *vis,
    float px, float py, int *ammo_reserve, int *blood
) {
    float best_d2 = 1e18f;
    int best_idx = 0;
    for (int i = 0; i < DS_WORLD_3X_LANDMARKS; i++) {
        float dx = w->landmarks[i].x - px;
        float dy = w->landmarks[i].y - py;
        float d2 = dx * dx + dy * dy;
        if (d2 < best_d2) { best_d2 = d2; best_idx = i; }
    }
    w->nearest_landmark = best_idx;

    for (int i = 0; i < DS_WORLD_3X_LOOT_NODES; i++) {
        DsLootNode3x *n = &w->loot[i];
        if (!n->active) {
            if (n->respawn_timer > 0 && --n->respawn_timer == 0) n->active = 1;
            continue;
        }
        float dx = n->x - px;
        float dy = n->y - py;
        if (dx * dx + dy * dy < 7.5f * 7.5f) {
            n->active = 0;
            n->respawn_timer = 2400;
            w->collected_total++;
            if (gta) gta->cash += n->cash;
            if (ammo_reserve) *ammo_reserve += n->ammo;
            if (blood && *blood < 100) {
                *blood += n->med_boost;
                if (*blood > 100) *blood = 100;
            }
            ds_audio_chime(n->tier == LOOT_TIER_3 ? 880.0f : 580.0f);
            if (vis) {
                char msg[48];
                snprintf(msg, sizeof(msg), "T%d SCAVENGE +%d", (int)n->tier + 1, n->cash);
                ds_vis_trigger_hit(vis, n->cash, msg);
            }
        }
    }
}

static void ds_world3x_render_hud(
    SDL_Surface *s, const DsWorld3xState *w, float px, float py,
    void (*rect_fn)(SDL_Surface *, int, int, int, int, Uint32),
    Uint32 (*rgb_fn)(SDL_Surface *, int, int, int)
) {
    const DsLandmark3x *lm = &w->landmarks[w->nearest_landmark];
    float dist = sqrtf((lm->x - px) * (lm->x - px) + (lm->y - py) * (lm->y - py));
    char buf[64];
    snprintf(buf, sizeof(buf), "NEAR:%s %dM  LOOT:%d",
             lm->name, (int)dist, w->collected_total);
    ds_draw_text8x8(s, 36, 108, buf, 1,
                    lm->safe_zone ? rgb_fn(s, 120, 235, 190) : rgb_fn(s, 235, 165, 110),
                    rgb_fn(s, 8, 10, 14),
                    rect_fn);
}

#endif
