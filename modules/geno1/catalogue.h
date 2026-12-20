// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "genome.h"
#include "sections.h"
extern int section13;
static inline int section_size(void){
 return section13<2?(section13?USERS:FACTORIES):offsets13[section13-1]-offsets13[section13-2];
}
static inline int at_row(int i){
 if(section13==1)return user_slot(i);
 return SLOTS+(section13==0?i:by_group[offsets13[section13-2]+i]);
}
static inline int row_of(int slot){
 if(section13==1)return user_id(slot);
 if(!section13)return slot-SLOTS;
 for(int j=0;j<section_size();j++)if(at_row(j)==slot)return j;
 return 0;
}
