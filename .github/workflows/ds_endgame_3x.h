#ifndef DS_ENDGAME_3X_H
#define DS_ENDGAME_3X_H

#include <stdio.h>
#include "ds_gta_roam.h"
#include "ds_visual_polish.h"
#include "ds_audio_synth.h"

#define DS_MAX_FORTS 24

typedef enum {
    SURV_RICK = 0,
    SURV_DARYL,
    SURV_MICHONNE,
    SURV_COUNT
} DsSurvivorId;

typedef enum {
    FORT_BARRICADE = 0,
    FORT_WATCHTOWER,
    FORT_CAMPFIRE
} DsFortKind;

typedef enum {
    WAVE_CALM = 0,
    WAVE_SCOUTS,
    WAVE_SWARM,
    WAVE_SIEGE
} DsWaveTier;

typedef struct {
    int active;
    DsFortKind kind;
    float x, y;
    int hp;
} DsFortNode;

typedef struct {
    DsSurvivorId active_survivor;
    int survivor_hp[SURV_COUNT];
    DsWaveTier wave_tier;
    int wave_progress;
    int wave_target;
    int fort_count;
    DsFortNode forts[DS_MAX_FORTS];
} DsEndgame3xState;

static const char *ds_survivor_name(DsSurvivorId id) {
    switch (id) {
        case SURV_DARYL:    return "DARYL";
        case SURV_MICHONNE: return "MICHONNE";
        default:            return "RICK";
    }
}

static void ds_endgame_init(DsEndgame3xState *e) {
    e->active_survivor = SURV_RICK;
    for (int i = 0; i < SURV_COUNT; i++) e->survivor_hp[i] = 100;
    e->wave_tier = WAVE_CALM;
    e->wave_progress = 0;
    e->wave_target = 15;
    e->fort_count = 0;
    for (int i = 0; i < DS_MAX_FORTS; i++) e->forts[i].active = 0;
}

static void ds_endgame_cycle_survivor(DsEndgame3xState *e, DsVisualState *vis) {
    e->active_survivor = (DsSurvivorId)((e->active_survivor + 1) % SURV_COUNT);
    ds_audio_chime(520.0f);
    if (vis) ds_vis_trigger_hit(vis, 0, ds_survivor_name(e->active_survivor));
}

static int ds_endgame_place_fort(
    DsEndgame3xState *e, DsGtaState *gta, DsVisualState *vis,
    DsFortKind kind, float x, float y
) {
    int cost = (kind == FORT_WATCHTOWER) ? 180 : (kind == FORT_CAMPFIRE ? 120 : 80);
    if (!gta || gta->cash < cost) return 0;

    int slot = -1;
    for (int i = 0; i < DS_MAX_FORTS; i++) {
        if (!e->forts[i].active) { slot = i; break; }
    }
    if (slot < 0) return 0;

    gta->cash -= cost;
    e->forts[slot].active = 1;
    e->forts[slot].kind = kind;
    e->forts[slot].x = x;
    e->forts[slot].y = y;
    e->forts[slot].hp = (kind == FORT_WATCHTOWER) ? 300 : 180;
    if (slot + 1 > e->fort_count) e->fort_count = slot + 1;

    ds_audio_chime(440.0f);
    if (vis) ds_vis_trigger_hit(vis, -cost, "FORT BUILT");
    return 1;
}

static void ds_endgame_step_wave(
    DsEndgame3xState *e, DsGtaState *gta, DsVisualState *vis,
    int kills_delta, int *blood, int *hunger
) {
    if (kills_delta > 0) e->wave_progress += kills_delta;

    if (gta->horde_level >= 5)      e->wave_tier = WAVE_SIEGE;
    else if (gta->horde_level >= 3) e->wave_tier = WAVE_SWARM;
    else if (gta->horde_level >= 1) e->wave_tier = WAVE_SCOUTS;
    else                            e->wave_tier = WAVE_CALM;

    if (e->wave_progress >= e->wave_target) {
        int bonus = 200 + ((int)e->wave_tier * 125);
        e->wave_progress = 0;
        e->wave_target += 10;
        gta->cash += bonus;
        if (blood && *blood < 100) *blood = (*blood + 15 > 100) ? 100 : *blood + 15;
        if (hunger && *hunger < 100) *hunger = (*hunger + 10 > 100) ? 100 : *hunger + 10;
        ds_audio_chime(780.0f);
        if (vis) ds_vis_trigger_hit(vis, bonus, "WAVE CLEARED");
    }
}

static void ds_endgame_render_hud(
    SDL_Surface *s, const DsEndgame3xState *e,
    void (*rect_fn)(SDL_Surface *, int, int, int, int, Uint32),
    Uint32 (*rgb_fn)(SDL_Surface *, int, int, int)
) {
    const char *wname = (e->wave_tier == WAVE_SIEGE) ? "SIEGE"
                      : (e->wave_tier == WAVE_SWARM) ? "SWARM"
                      : (e->wave_tier == WAVE_SCOUTS) ? "SCOUTS" : "CALM";
    char buf[64];
    snprintf(buf, sizeof(buf), "%s  WAVE:%s %d/%d",
             ds_survivor_name(e->active_survivor), wname,
             e->wave_progress, e->wave_target);
    ds_draw_text8x8(s, 36, 90, buf, 1,
                    rgb_fn(s, 235, 205, 110),
                    rgb_fn(s, 8, 10, 14),
                    rect_fn);
}

#endif
