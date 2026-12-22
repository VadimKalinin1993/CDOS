/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Copyright (C) 2026 diskOS contributors */
/* bootsong.c - the song about to resume, until the player reports it (bootsong.h). Main thread only. */
#include "bootsong.h"
#include "musicdb.h"
#include "i18n.h"
#include <stdio.h>
#include <string.h>

static struct { int waiting, settling, changed; uint32_t t0, reported_at; char title[MDB_STR], artist[MDB_STR]; } g;

void bootsong_start(void){
    static mdb_song_t s;                      /* static: it is large for the stack */
    int pos, playing;
    memset(&g, 0, sizeof g);
    if(mdb_current_play(&s, &pos, &playing) && s.title[0]){
        snprintf(g.title, sizeof g.title, "%s", s.title);
        snprintf(g.artist, sizeof g.artist, "%s", s.artist);
    }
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
const char *bootsong_title(void){ return !g.waiting ? NULL : g.title[0] ? g.title : tr("Loading..."); }
const char *bootsong_artist(void){ return g.waiting ? g.artist : NULL; }
