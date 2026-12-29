#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SDL/SDL.h>

#include "weapons.h"
#include "weapons_generated_meta.h"
#include "ds_weapons.h"
#include "ds_gta_roam.h"
#include "ds_font8x8.h"
#include "ds_visual_polish.h"
#include "ds_combat_roam.h"
#include "ds_save.h"
#include "ds_audio_synth.h"
#include "ds_world_events.h"
#include "ds_endgame_3x.h"
#include "ds_world_3x.h"
#include "ds_release_3x.h"

#define SCREEN_W 1280
#define SCREEN_H 720

static Uint32 ds_rgb(SDL_Surface *s, int r, int g, int b) {
    return SDL_MapRGB(s->format, (Uint8)r, (Uint8)g, (Uint8)b);
}

static void ds_rect(SDL_Surface *s, int x, int y, int w, int h, Uint32 color) {
    if (!s || w <= 0 || h <= 0) return;
    SDL_Rect rc = { (Sint16)x, (Sint16)y, (Uint16)w, (Uint16)h };
    SDL_FillRect(s, &rc, color);
}

/* Fallback silhouette hook referenced by sprite/weapon layers */
static void draw_weapon_hd_fallback(SDL_Surface *s, int weapon_id, int bob_x, int bob_y) {
    Uint32 c = ds_rgb(s, 95, 105, 118);
    int cx = (s->w / 2) + 120 + bob_x;
    int cy = s->h - 190 + bob_y;
    int len = 140 + ((weapon_id * 13) % 90);
    ds_rect(s, cx, cy, len, 36, c);
    ds_rect(s, cx + 18, cy + 36, 48, 72, ds_rgb(s, 65, 52, 42));
}

int main(int argc, char **argv) {
    (void)argc;
    (void)argv;

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0) {
        return 1;
    }

    SDL_Surface *screen = SDL_SetVideoMode(SCREEN_W, SCREEN_H, 32, SDL_SWSURFACE);
    if (!screen) {
        SDL_Quit();
        return 1;
    }

    ds_audio_init();

    DsGtaState gta;
    memset(&gta, 0, sizeof(gta));
    gta.px = 140.0f;
    gta.py = 140.0f;
    gta.cash = 500;

    DsVisualState vis;
    memset(&vis, 0, sizeof(vis));

    DsWorldEvents ev;
    ds_events_init(&ev);

    DsEndgame3xState end3x;
    ds_endgame_init(&end3x);

    DsWorld3xState world3x;
    ds_world3x_init(&world3x);

    DsRelease3xState rel3x;
    ds_release_init(&rel3x);

    int weapon_id = 0;
    int ammo_in_mag = 15;
    int ammo_reserve = 90;
    int blood = 100;
    int hunger = 100;
    int thirst = 100;
    int running = 1;
    int frame = 0;

    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) {
                running = 0;
            } else if (e.type == SDL_KEYDOWN) {
                switch (e.key.keysym.sym) {
                    case SDLK_ESCAPE:
                        running = 0;
                        break;
                    case SDLK_TAB:
                        ds_endgame_cycle_survivor(&end3x, &vis);
                        break;
                    case SDLK_f:
                        ds_endgame_place_fort(&end3x, &gta, &vis, FORT_BARRICADE, gta.px + 4.0f, gta.py);
                        break;
                    case SDLK_g:
                        ds_release_toggle_diag(&rel3x, &vis);
                        break;
                    case SDLK_SPACE:
                        if (ammo_in_mag > 0) {
                            ammo_in_mag--;
                            ds_audio_shot(0);
                            ds_endgame_step_wave(&end3x, &gta, &vis, 1, &blood, &hunger);
                        } else if (ammo_reserve > 0) {
                            int take = (ammo_reserve < 15) ? ammo_reserve : 15;
                            ammo_in_mag = take;
                            ammo_reserve -= take;
                            ds_audio_chime(340.0f);
                        }
                        break;
                    case SDLK_F5: {
                        DsSavePacket pkt;
                        memset(&pkt, 0, sizeof(pkt));
                        pkt.px = gta.px;
                        pkt.py = gta.py;
                        pkt.pangle = gta.pangle;
                        pkt.weapon = weapon_id;
                        pkt.ammo_in_mag = ammo_in_mag;
                        pkt.ammo_reserve = ammo_reserve;
                        pkt.blood = blood;
                        pkt.hunger = hunger;
                        pkt.thirst = thirst;
                        pkt.cash = gta.cash;
                        pkt.horde_noise = gta.horde_noise;
                        pkt.waypoint_idx = gta.waypoint_idx;
                        pkt.ram_kills = gta.ram_kills;
                        pkt.vehicle_idx = gta.vehicle_idx;
                        pkt.in_vehicle = gta.in_vehicle;
                        rel3x.total_saves++;
                        rel3x.last_save_ok = ds_save_write(0, &pkt);
                        ds_vis_trigger_hit(&vis, 0, rel3x.last_save_ok ? "SAVED SLOT 0" : "SAVE FAIL");
                        break;
                    }
                    case SDLK_F9: {
                        DsSavePacket pkt;
                        rel3x.total_loads++;
                        rel3x.last_load_ok = ds_save_read(0, &pkt);
                        if (rel3x.last_load_ok) {
                            gta.px = pkt.px;
                            gta.py = pkt.py;
                            gta.pangle = pkt.pangle;
                            weapon_id = pkt.weapon;
                            ammo_in_mag = pkt.ammo_in_mag;
                            ammo_reserve = pkt.ammo_reserve;
                            blood = pkt.blood;
                            hunger = pkt.hunger;
                            thirst = pkt.thirst;
                            gta.cash = pkt.cash;
                            gta.horde_noise = pkt.horde_noise;
                            gta.waypoint_idx = pkt.waypoint_idx;
                            gta.ram_kills = pkt.ram_kills;
                            gta.vehicle_idx = pkt.vehicle_idx;
                            gta.in_vehicle = pkt.in_vehicle;
                            ds_vis_trigger_hit(&vis, 0, "LOADED SLOT 0");
                        } else {
                            ds_vis_trigger_hit(&vis, 0, "LOAD FAIL");
                        }
                        break;
                    }
                    default:
                        break;
                }
            }
        }

        ds_events_step(&ev, &gta, &vis, gta.px, gta.py, &ammo_reserve);
        ds_world3x_step(&world3x, &gta, &vis, gta.px, gta.py, &ammo_reserve, &blood);
        ds_audio_set_engine(gta.in_vehicle, 0.35f);

        /* Base 720p horizon + ground */
        ds_rect(screen, 0, 0, SCREEN_W, SCREEN_H / 2, ds_rgb(screen, 28, 34, 44));
        ds_rect(screen, 0, SCREEN_H / 2, SCREEN_W, SCREEN_H / 2, ds_rgb(screen, 22, 25, 22));

        draw_weapon_hd_fallback(screen, weapon_id, (frame / 12) % 4, (frame / 8) % 3);
        ds_events_render_fx(screen, &ev, gta.px, gta.py, ds_rect, ds_rgb);
        ds_endgame_render_hud(screen, &end3x, ds_rect, ds_rgb);
        ds_world3x_render_hud(screen, &world3x, gta.px, gta.py, ds_rect, ds_rgb);
        ds_release_render_diag(screen, &rel3x, &world3x, &end3x, &ev, ds_rect, ds_rgb);

        char hud[96];
        snprintf(hud, sizeof(hud), "CASH:$%d  MAG:%d/%d  HP:%d",
                 gta.cash, ammo_in_mag, ammo_reserve, blood);
        ds_draw_text8x8(screen, 36, 44, hud, 1,
                        ds_rgb(screen, 245, 245, 245),
                        ds_rgb(screen, 8, 10, 14),
                        ds_rect);

        SDL_Flip(screen);
        SDL_Delay(16);
        frame++;
    }

    ds_audio_shutdown();
    SDL_Quit();
    return 0;
}
