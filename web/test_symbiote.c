// SPDX-License-Identifier: GPL-3.0-only
// Run from the project root with the standalone host compiler, no peripherals.
// cc -std=c11 -O2 -DPORTABLE -DDRIFT_BANK -ffunction-sections -fdata-sections
// -Imodules/geno1 -Idock/firmware/dock web/test_symbiote.c -Wl,--gc-sections -o out/coverage
#include <stdio.h>
#include <assert.h>
#include <string.h>
#include "screen.c"
static uint16_t prior[240*240];
static int coverage(void){
 int max=0;
 for(int y=0;y<240;y++)for(int x=0;x<240;x++)if(screen[y*240+x]){
  int a=2*x-239,b=2*y-245,d=a*a+b*b;
  if(d>max)max=d;
 }
 assert(max<=121*121);return max;
}
int main(void){
 int low=0,high=0;
 for(unsigned m=2;m<=45;m++){
  for(unsigned g=0;g<=100;g++){
   memset(screen,0,sizeof screen);
   vessels((g*512+50)/100,m);
   int r=coverage();
   if(!g)assert(!r);
   if(g==100){
    assert(r>=119*119);
    for(int i=0;i<240*240;i++){
     if(m==2)low+=!!screen[i];
     if(m==45)high+=!!screen[i];
    }
   }
   memset(screen,0,sizeof screen);symbiote(g,m,0);coverage();
   memcpy(prior,screen,sizeof screen);
   symbiote(100-g,47-m,0);
   memset(screen,0,sizeof screen);symbiote(g,m,0);
   assert(!memcmp(screen,prior,sizeof screen));
   memset(screen,0,sizeof screen);symbiote(g,2,0);
   for(int y=119;y<127;y++)for(int x=116;x<124;x++)
    assert(screen[y*240+x]==prior[y*240+x]);
  }
 }
 assert(high>low);
 printf("PASS 4,444 settings. Identical redraw after intervening controls, covered 8x8 center. Radius <=60.5 px and >=59.5 at maximum. Vein ink %d to %d pixels.\n",low,high);
 for(unsigned g=1;g<=100;g++){
  memset(screen,0,sizeof screen);symbiote(g,45,0);memcpy(prior,screen,sizeof screen);
  memset(screen,0,sizeof screen);symbiote(0,45,(g<<16)|1);
  assert(!memcmp(screen,prior,sizeof screen));
  for(unsigned ms=0;ms<630;ms+=17){
   memset(screen,0,sizeof screen);symbiote(0,45,(g<<16)|(ms+1));coverage();
  }
  memset(screen,0,sizeof screen);symbiote(0,45,0);memcpy(prior,screen,sizeof screen);
  memset(screen,0,sizeof screen);symbiote(0,45,(g<<16)|631);
  assert(!memcmp(screen,prior,sizeof screen));
 }
 puts("PASS Plant initial and settled frames, and bounds throughout, at every starting Grow detent.");
 return 0;
}
