// SPDX-License-Identifier: GPL-3.0-only
#include "rhythm.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void){
 unsigned peak=0,clip=0,blocks=0,mask=0;int32_t out[512];
 for(int q=128;q<=256;q*=2)for(int p=0;p<100;p++){
  genetics();engine_init();rhythm_init();factory(p);
  rhythm_knob(8,0,1000);rhythm_knob(8,2,1000);
  form=HARMONY;recipe=(Recipe){1+p,p%5,48+p%16,p%5,64,0};
  phrase_change(0,0);assert(phrase_preview());
  for(unsigned i=0;i<6;i++)rhythm_note(i,48+3*i,115,i);
  for(int k=0;k<1536;k++){
   if(k==512)phrase_change(6,3);
   if(k==850)for(unsigned i=0;i<6;i++)rhythm_note(i,0,0,0);
   if(k==1200)rhythm_play(0);
   memset(out,0,sizeof out);rhythm_render(out,q);
   blocks++;mask|=display_mask&63;
   for(int i=0;i<2*q;i++){
    unsigned x=out[i]<0?-out[i]:out[i];if(x>peak)peak=x;clip+=(x>=32767);
   }
  }
  assert(!events_lost&&!rhythm.running&&!previewing);
 }
 printf("100 presets, 128/256 frames, 220 BPM/95%%, 6 keys plus Harmony -> Orbit, release and stop. %u blocks, mask %u, Q15 max %u, clips %u\n",blocks,mask,peak,clip);
 assert(peak>0&&!clip&&mask==63);
}
