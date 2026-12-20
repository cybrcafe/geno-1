// SPDX-License-Identifier: GPL-3.0-only
#include "rhythm.h"
#include <stdio.h>
int main(void){int32_t block[512];
 for(unsigned p=0;p<100;p++)for(int g=0;g<=100;g+=50){
  genetics();engine_init();rhythm_init();factory(p);draft.grow=g;publish();
  fwrite(&draft,1,sizeof draft,stdout);
  for(int i=0;i<6;i++)rhythm_note(i,44+4*i,88+i*5,i);
  for(int b=0;b<256;b++){
   if(b==180)for(int i=0;i<6;i++)rhythm_note(i,0,0,i);
   for(int j=0;j<512;j++)block[j]=0;
   rhythm_render(block,256);fwrite(block,1,sizeof block,stdout);
  }
 }
 return 0;
}

