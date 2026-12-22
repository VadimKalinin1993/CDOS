/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Copyright (C) 2026 diskOS contributors */
/* shutdown_anim.h - what the screen does while the Disc shuts down: it goes dark (owner 2026-12-22).
 *
 * It is a passenger of the SD-safe shutdown in power.c: it never starts, delays or ends any phase. The caller feeds it the
 * real phase (power_shutdown_phase()) and whether the panel is lit, every main-loop pass. */
#ifndef DISKOS_SHUTDOWN_ANIM_H
#define DISKOS_SHUTDOWN_ANIM_H
#include "power.h"

/* Right after power_shutdown_request() returned 0. A panel that is already dark is never woken: returns 0, creates nothing. */
int  shutdown_anim_start(int screen_lit);

/* Every main-loop pass while active, after power_tick(). PW_OFF or PW_PROTECTED (the shutdown failed) lights the screen
 * again; a panel put to sleep meanwhile stays dark. */
void shutdown_anim_update(int phase, int screen_lit);

int  shutdown_anim_active(void);   /* 1 while the screen is dark for a shutdown: it swallows taps */
#endif
