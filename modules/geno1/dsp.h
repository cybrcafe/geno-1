// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "genome.h"
#ifdef PORTABLE
#define RT
#else
#define RT __attribute__((section(".ram_text")))
#endif
extern volatile uint32_t activity,display_mask,busy_ticks,peak_ticks,events_lost,tail;
void engine_init(void);
RT void enqueue(unsigned id,unsigned note,unsigned velocity,unsigned branch);
RT void silence(void);
RT void render(int32_t *out,uint32_t n);


extern volatile unsigned panel_notes[2][6],panel_frame;

