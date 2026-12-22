/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Copyright (C) 2026 diskOS contributors */
/* splash.c - the boot screen (owner 2026-12-22): black, one quiet loading ring, then Home fades in. No name, no logo:
 * FiiO's own Snowsky screen has already been shown before the interface starts.
 *
 * 1.2 s, once per boot, on lv_layer_top; it swallows taps and deletes itself.
 * Cost on the GPU-less renderer: while the ring turns only its 52 px box is repainted; the whole screen is repainted
 * only for the short fade, where the black cover's own opacity changes (no layers, no images). */
#include "screens.h"
#include "bootsong.h"   /* load_ring_create */
#include "theme.h"
#include "theme_kit.h"
#include <stdio.h>
#include <string.h>

#define SP_MS     1200         /* the whole splash */
#define SP_IN      180         /* the ring appears 0..180 */
#define SP_OUT     820         /* the ring leaves 820..940 */
#define SP_FADE    940         /* the black cover fades 940..1200 */
#define SP_SIZE     52
#define SP_WIDTH     4
#define SP_TURN    900         /* ms per turn */

static struct { lv_obj_t *root, *ring; int frames; uint32_t t0; } g_sp;

/* the ring itself: here, and in place of the play key while the first song is awaited (bootsong.h) */
static lv_obj_t *ring_new(lv_obj_t *parent, int size, int width, lv_color_t color){
    lv_obj_t *r = lv_arc_create(parent);
    lv_obj_remove_style_all(r);
    kit_keep(r);
    lv_obj_remove_flag(r, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(r, size, size);
    lv_obj_center(r);
    lv_arc_set_bg_angles(r, 0, 360);                                /* the faint track ... */
    lv_arc_set_angles(r, 0, 90);                                    /* ... and the quarter that turns */
    static const lv_part_t PART[2] = { LV_PART_MAIN, LV_PART_INDICATOR };
    for(int i = 0; i < 2; i++){
        lv_obj_set_style_arc_width(r, width, PART[i]);
        lv_obj_set_style_arc_rounded(r, true, PART[i]);
        lv_obj_set_style_arc_color(r, color, PART[i]);
    }
    lv_obj_set_style_arc_opa(r, LV_OPA_20, LV_PART_MAIN);
    return r;
}
static void ring_turn_cb(void *r, int32_t v){ lv_arc_set_rotation(r, v % 360); }
void load_ring_show(lv_obj_t *r, int on){
    if(!r || on == !lv_obj_has_flag(r, LV_OBJ_FLAG_HIDDEN)) return;
    if(!on){ lv_anim_delete(r, ring_turn_cb); lv_obj_add_flag(r, LV_OBJ_FLAG_HIDDEN); return; }
    lv_obj_remove_flag(r, LV_OBJ_FLAG_HIDDEN);
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, r);
    lv_anim_set_values(&a, 270, 270 + 360);
    lv_anim_set_duration(&a, SP_TURN);
    lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
    lv_anim_set_exec_cb(&a, ring_turn_cb);
    lv_anim_start(&a);
}
lv_obj_t *load_ring_create(lv_obj_t *parent, int size, int width, lv_color_t color){
    lv_obj_t *r = ring_new(parent, size, width, color);
    lv_obj_add_flag(r, LV_OBJ_FLAG_HIDDEN);
    return r;
}

static int win255(int t, int a, int b){ return t <= a ? 0 : t >= b ? 255 : (t - a) * 255 / (b - a); }

static void splash_frame(int t){
    lv_obj_move_foreground(g_sp.root);   /* a toast or the scan pill that appears meanwhile waits under the black */
    int ring = t < SP_OUT ? win255(t, 0, SP_IN) : 255 - win255(t, SP_OUT, SP_FADE);
    if(t < SP_FADE){   /* from t = 0 on: the very first frame is black, not a full ring that then fades in */
        lv_obj_set_style_arc_opa(g_sp.ring, (lv_opa_t)(ring * 40 / 255), LV_PART_MAIN);
        lv_obj_set_style_arc_opa(g_sp.ring, (lv_opa_t)ring, LV_PART_INDICATOR);
        lv_arc_set_rotation(g_sp.ring, (270 + t * 360 / SP_TURN) % 360);
    } else if(!lv_obj_has_flag(g_sp.ring, LV_OBJ_FLAG_HIDDEN)) lv_obj_add_flag(g_sp.ring, LV_OBJ_FLAG_HIDDEN);
    if(t >= SP_FADE) lv_obj_set_style_bg_opa(g_sp.root, (lv_opa_t)(255 - win255(t, SP_FADE, SP_MS)), 0);
}

static void splash_anim_cb(void *var, int32_t v){ (void)var; if(g_sp.root) splash_frame((int)v); }
static void splash_drawn_cb(lv_event_t *e){ (void)e; g_sp.frames++; }   /* a frame actually drawn to the screen */
static void splash_done(lv_anim_t *a){
    (void)a;
    /* one line in the boot log: how smoothly this Disc drew it */
    lv_display_remove_event_cb_with_user_data(lv_display_get_default(), splash_drawn_cb, NULL);
    fprintf(stderr, "splash: %d frames drawn in %u ms\n", g_sp.frames, (unsigned)lv_tick_elaps(g_sp.t0));
    if(g_sp.root) lv_obj_delete(g_sp.root);
    memset(&g_sp, 0, sizeof g_sp);
}

void splash_start(void){
    if(g_sp.root) return;                                           /* one splash at a time */
    /* kit_keep: these live on the top layer, where a theme's styling pass would otherwise restyle them as a popup */
    g_sp.root = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(g_sp.root);
    kit_keep(g_sp.root);
    lv_obj_remove_flag(g_sp.root, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(g_sp.root, LV_OBJ_FLAG_CLICKABLE);              /* swallow taps during the splash */
    lv_obj_set_size(g_sp.root, 360, 360);
    lv_obj_set_style_bg_color(g_sp.root, TC(CANVAS), 0);
    lv_obj_set_style_bg_opa(g_sp.root, LV_OPA_COVER, 0);

    g_sp.ring = ring_new(g_sp.root, SP_SIZE, SP_WIDTH, TC(FIXED_SPLASH_3));

    g_sp.t0 = lv_tick_get();
    lv_display_add_event_cb(lv_display_get_default(), splash_drawn_cb, LV_EVENT_RENDER_READY, NULL);
    splash_frame(0);
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, g_sp.root);
    lv_anim_set_values(&a, 0, SP_MS);
    lv_anim_set_duration(&a, SP_MS);
    lv_anim_set_exec_cb(&a, splash_anim_cb);
    lv_anim_set_completed_cb(&a, splash_done);
    lv_anim_start(&a);
}
