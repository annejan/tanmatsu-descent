// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-3.0-or-later
// Counts late refreshes of the panel (refresh_watch.c). Only in builds with
// unattended runs (autorun.h), whose result file gets the counts.
#pragma once
#include <stdint.h>
#include <stdio.h>

/// The refreshes since the start that were late enough for a light-blue blink.
uint32_t refresh_watch_blinks(void);

/// Writes the counts, and who held up each of the last late ones.
void refresh_watch_report(FILE* f);
