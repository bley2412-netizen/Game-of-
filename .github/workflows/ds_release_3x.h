#ifndef DS_RELEASE_3X_H
#define DS_RELEASE_3X_H

#include <stdio.h>
#include <SDL/SDL.h>
#include "ds_font8x8.h"
#include "ds_world_3x.h"
#include "ds_endgame_3x.h"
#include "ds_world_events.h"
#include "ds_save.h"

typedef struct {
    int show_diag;
    int total_saves;
    int total_loads;
    int last_save_ok;
    int last_load_ok;
    int weapon_sprite_target;
} DsRelease3xState;

static void ds_release_init(DsRelease3xState *r) {
    r->show_diag = 0;
    r->total_saves = 0;
    r->total_loads = 0;
    r->last_save_ok = 0;
    r->last_load_ok = 0;
    r->weapon_sprite_target = 216;
}

static void ds_release_toggle_diag(DsRelease3xState *r, DsVisualState *vis) {
    if (!r) return;
    r->show_diag = !r->show_diag;
    ds_audio_chime(r->show_diag ? 620.0f : 380.0f);
    if (vis) ds_vis_trigger_hit(vis, 0, r->show_diag ? "DIAG ON" : "DIAG OFF");
}

static void ds_release_render_diag(
    SDL_Surface *s,
    const DsRelease3xState *r,
    const DsWorld3xState *w,
    const DsEndgame3xState *e,
    const DsWorldEvents *ev,
    void (*rect_fn)(SDL_Surface *, int, int, int, int, Uint32),
    Uint32 (*rgb_fn)(SDL_Surface *, int, int, int)
) {
    if (!r || !r->show_diag) return;

    int box_w = 430;
    int box_h = 112;
    int x = (s->w - box_w) / 2;
    int y = 132;

    rect_fn(s, x - 2, y - 2, box_w + 4, box_h + 4, rgb_fn(s, 235, 195, 70));
    rect_fn(s, x, y, box_w, box_h, rgb_fn(s, 10, 14, 20));

    char line1[80];
    snprintf(line1, sizeof(line1), "3X RELEASE  SAVES:%d/%d  LOADS:%d/%d",
             r->last_save_ok, r->total_saves, r->last_load_ok, r->total_loads);
    ds_draw_text8x8(s, x + 12, y + 12, line1, 1,
                    rgb_fn(s, 240, 244, 250), rgb_fn(s, 10, 14, 20), rect_fn);

    char line2[80];
    snprintf(line2, sizeof(line2), "WORLD:%dx%d  LOOT:%d  FORTS:%d",
             DS_WORLD_3X_SIZE, DS_WORLD_3X_SIZE,
             w ? w->collected_total : 0, e ? e->fort_count : 0);
    ds_draw_text8x8(s, x + 12, y + 36, line2, 1,
                    rgb_fn(s, 140, 225, 180), rgb_fn(s, 10, 14, 20), rect_fn);

    char line3[80];
    snprintf(line3, sizeof(line3), "WEATHER:%d  DROPS:%d  SPRITES:%d",
             ev ? (int)ev->weather : 0, ev ? ev->missions_done : 0,
             r->weapon_sprite_target);
    ds_draw_text8x8(s, x + 12, y + 60, line3, 1,
                    rgb_fn(s, 235, 205, 110), rgb_fn(s, 10, 14, 20), rect_fn);

    ds_draw_text8x8(s, x + 12, y + 86, "L2:FORT  R2+START:SAVE  SELECT:DIAG", 1,
                    rgb_fn(s, 185, 195, 210), rgb_fn(s, 10, 14, 20), rect_fn);
}

#endif
