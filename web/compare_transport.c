// SPDX-License-Identifier: GPL-3.0-only
#include "rhythm.h"
#include <assert.h>
#include <stdio.h>
int main(void){
 for(int run=0;run<100;run++)for(int order=0;order<5;order++){
  genetics();engine_init();rhythm_init();factory(run);
  draft.grow=(run%3)*50;publish();
  int page=order==4?8:7;
  rhythm_knob(page,0,run*17%176-75);
  rhythm_knob(7,1,run%40-1);rhythm_knob(7,3,order%4);
  rhythm_knob(7,2,run%86-60);
  rhythm_play(page);
  for(int b=0;b<320;b++){
   if(!b)for(int i=0;i<4;i++)rhythm_note(i,53+5*i,93+6*i,i);
   if(b==64)rhythm_note(1,58,0,1);
   if(b==70)rhythm_note(1,60,99,1);
   if(b==80)rhythm_knob(7,1,2);
   if(b==95)rhythm_knob(8,3,3);
   if(b==119)rhythm_toggle();
   if(b==171)for(int i=0;i<4;i++)rhythm_note(i,0,0,i);
   if(b==230)rhythm_play(page);
   int32_t out[512]={0};rhythm_render(out,256);
   fwrite((const void*)&rhythm,1,sizeof rhythm,stdout);
   fwrite(out,4,512,stdout);
  }
  assert(!events_lost);
 }
 return 0;
}
