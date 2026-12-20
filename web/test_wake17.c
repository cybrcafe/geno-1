// SPDX-License-Identifier: GPL-3.0-only
// Mirror partial LCD transfers and compare with each fully rendered surface.
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "screen.h"
static uint16_t glass[240*240],fixed[240*240];
int main(void){
 unsigned count=0,partial=0,skipped=0;
 for(unsigned stride=1;stride<=319;stride+=3){
  memset(glass,0xab,sizeof glass);
  unsigned prev=0;
  for(unsigned t=stride%51;t<WAKE_END;t+=stride){
   int i=wake_frame(t,prev);
   assert(i>=0&&i<120&&wake_next(t)>t);
   if(t==stride%51)i=0;
   if(prev<635&&t>=738){assert(i==0);skipped++;}
   if(i>0)partial++;
   memcpy(glass+240*i,screen+240*i,2*240*(240-2*i));
   assert(!memcmp(glass,screen,sizeof screen));
   prev=t;count++;
  }
 }
 wake_frame(1650,1500);
 memcpy(fixed,screen,sizeof screen);
 wake_frame(35,0);wake_frame(1650,35);
 assert(!memcmp(fixed,screen,sizeof screen));
 assert(skipped&&partial);
 printf("PASS %u timed frames, %u partial transfers, %u jumps over cut. Exact final pixels and deterministic mark.\n",count,partial,skipped);
}
