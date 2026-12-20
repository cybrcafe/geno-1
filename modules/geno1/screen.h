// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "genome.h"
extern uint16_t screen[240*240];
enum { PLAY_VIEW=0,GROW_VIEW=1,GENES_VIEW=2,SPACE_VIEW=3,PRESET_VIEW=4,ENV_VIEW=5,LFO_VIEW=6,ARP_VIEW=7,SEQ_VIEW=8 };
int gene_id(int row);
void display(const Seed *s,int page,int focus,unsigned voices,unsigned frame,unsigned occupied,unsigned oldmask,int audition,const char *msg);

enum { WAKE_END=1920,WAKE_FLOW=WAKE_END };
int wake_frame(unsigned t,unsigned prev);
unsigned wake_next(unsigned t);
void patch_text(char *buf,const Seed *s,int changed);
