/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Copyright (C) 2026 diskOS contributors */
/* bootsong.h - what Home and Now Playing show between power-on and the player's first track report.
 *
 * The stock player starts 2 s after the interface and then opens the card, so for the first seconds nobody reports a
 * track. The song it is about to resume is already known (MEMORY_PLAY, the row the player itself resumes from), so its
 * name is shown at once with a turning ring in place of the play key. Display only: the playback state is never touched,
 * and the player's own report always replaces this. */
#ifndef BOOTSONG_H
#define BOOTSONG_H
#include "lvgl/lvgl.h"

#define BOOTSONG_SETTLE_MS 1800              /* after the report: playing is only inferred from a moving position (playstate.c, 1600 ms) */
#define BOOTSONG_MAX_MS 25000                 /* no report by then: nothing is coming, back to "Not Playing" */

void        bootsong_start(void);             /* once, at a cold start (the player's queue does not exist yet) */
int         bootsong_tick(int reported);      /* every loop; reported = the player named a track (or something else plays). 1 = changed */
int         bootsong_waiting(void);           /* no report yet: the player cannot take a command */
int         bootsong_key_wait(void);          /* the ring stands in for the play key: until the report, and while play / pause is still a guess */
void        bootsong_key_pressed(void);       /* the key was pressed during that guess: the ring stays until the result is known */
const char *bootsong_title(void);             /* the song about to resume, or "Loading..."; NULL when not waiting */
const char *bootsong_artist(void);            /* "" when unknown; NULL when not waiting */

/* a turning ring (a quarter over a faint track), centred in its parent; it stops with the object (splash.c) */
lv_obj_t   *load_ring_create(lv_obj_t *parent, int size, int width, lv_color_t color);
void        load_ring_show(lv_obj_t *ring, int on);   /* hidden rings do not turn */
#endif
