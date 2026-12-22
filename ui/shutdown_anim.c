/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Copyright (C) 2026 diskOS contributors */
/* shutdown_anim.c - the screen goes dark and stays dark until the Disc is off (shutdown_anim.h).
 *
 * The fade is the backlight itself, not drawing: smooth on a CPU that is busy closing the card, and the picture is then
 * replaced by black, so nothing can flash when the player ends the interface and powers off. */
#include "screens.h"
#include "theme.h"
#include "theme_kit.h"
#include "shutdown_anim.h"

#define SD_FADE_MS 280

static struct { lv_obj_t *root; lv_timer_t *tm; uint32_t t0; int from, last; } g;

static void dispose(void){
    if(g.tm) lv_timer_delete(g.tm);
    if(g.root) lv_obj_delete(g.root);
    g.tm = NULL; g.root = NULL;
}
static void tm_cb(lv_timer_t *t){
    (void)t;
    uint32_t ms = lv_tick_elaps(g.t0);
    int v = ms >= SD_FADE_MS ? 0 : g.from - (int)(g.from * ms / SD_FADE_MS);
    if(v != g.last){ g.last = v; ui_backlight(v); }
    if(v > 0) return;
    lv_obj_set_style_bg_opa(g.root, LV_OPA_COVER, 0);
    lv_timer_delete(g.tm); g.tm = NULL;
}

int shutdown_anim_start(int screen_lit){
    dispose();
    if(!screen_lit) return 0;
    g.root = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(g.root);
    kit_keep(g.root);
    lv_obj_remove_flag(g.root, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(g.root, LV_OBJ_FLAG_CLICKABLE);      /* swallow taps for the rest of this power cycle */
    lv_obj_set_size(g.root, 360, 360);
    lv_obj_set_style_bg_color(g.root, TC(CANVAS), 0);
    g.from = ui_backlight_written();                     /* the level now: the user's, or the saver's dim one */
    if(g.from <= 0) g.from = ui_effective_brightness();
    g.last = g.from; g.t0 = lv_tick_get();
    g.tm = lv_timer_create(tm_cb, 16, NULL);
    ui_toast_dismiss();                                  /* the dark screen says it */
    return 1;
}

void shutdown_anim_update(int phase, int screen_lit){
    if(!g.root || (phase != PW_OFF && phase != PW_PROTECTED)) return;
    dispose();                                           /* failed: back to the screen, where power.c's toast says why */
    if(screen_lit) ui_backlight(ui_effective_brightness());
}

int shutdown_anim_active(void){ return g.root != NULL; }
