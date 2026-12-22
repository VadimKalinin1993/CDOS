/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Copyright (C) 2026 diskOS contributors */
/* bootsong.c - "Loading..." until the player reports its track (bootsong.h). Main thread only. */
#include "bootsong.h"
#include "i18n.h"
#include <stdio.h>
#include <string.h>

static struct { int waiting, settling, changed; uint32_t t0, reported_at; } g;

void bootsong_start(void){
    memset(&g, 0, sizeof g);
    g.waiting = g.changed = 1;
    g.t0 = lv_tick_get();
}

int bootsong_tick(int reported){
    if(g.waiting && (reported || lv_tick_elaps(g.t0) >= BOOTSONG_MAX_MS)){
        g.waiting = 0; g.changed = 1;
        if(reported){ g.settling = 1; g.reported_at = lv_tick_get(); }
        fprintf(stderr, "bootsong: %s after %u ms\n", reported ? "track reported" : "no track", (unsigned)lv_tick_elaps(g.t0));
    }
    if(g.settling && lv_tick_elaps(g.reported_at) >= BOOTSONG_SETTLE_MS){ g.settling = 0; g.changed = 1; }
    int c = g.changed; g.changed = 0;
    return c;
}

int bootsong_waiting(void){ return g.waiting; }
int bootsong_key_wait(void){ return g.waiting || g.settling; }
void bootsong_key_pressed(void){ if(g.settling) g.reported_at = lv_tick_get(); }
const char *bootsong_title(void){ return g.waiting ? tr("Loading...") : NULL; }
