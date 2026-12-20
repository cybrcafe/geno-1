// SPDX-License-Identifier: GPL-3.0-only
#define main catalogue_suite
#include "test_rhythm11.c"
#undef main
int main(void){
 for(quantum=128;quantum<=256;quantum*=2){
  for(int fast=0;fast<=1;fast++){
   const unsigned beats=fast?1:4,steps=fast?13:1,tempo=fast?220:45;
   const unsigned period=2646000u*beats,den=tempo*steps;
   reset(); rhythm_knob(7,0,(int)tempo-120);rhythm_knob(7,1,fast?21:3);rhythm_knob(7,2,25);
   rhythm_play(7);
   for(int j=0;j<3;j++)rhythm_note(j,60+(j==1?4:j==2?7:0),100,j);
   tick();assert(ne==1&&events[0].key==60&&rhythm.pitch==60);
   rhythm_note(0,60,0,0);tick();
   assert(ne==2&&!events[1].velocity&&events[1].at==quantum&&!rhythm.pitch&&rhythm.held==2);
   run_until(period/den);assert(ne==2);
   tick();assert(ne==3&&events[2].key==64&&events[2].at*den>=period&&events[2].at*den<period+quantum*den);
   rhythm_note(2,67,0,0);rhythm_note(4,72,103,4);
   tick();assert(ne==3&&rhythm.pitch==64);
   rhythm_revoice(1,9);tick();assert(ne==3);
   while(ne<5&&now<2*period/den+2*quantum)tick();
   assert(ne==5&&!events[3].velocity&&events[4].key==72&&events[4].branch==9);
   assert(events[4].at*den>=2*period&&events[4].at*den<2*period+quantum*den);
   rhythm_play(7);tick();assert(ne==6&&!events[5].velocity&&!rhythm.running&&!rhythm.pitch);
   for(int j=0;j<32;j++)tick();
   assert(ne==6);
   rhythm_play(7);tick();assert(ne==9&&events[8].key==64&&events[8].velocity);
   rhythm_note(1,64,0,0);rhythm_note(4,72,0,0);tick();assert(ne==10&&!events[9].velocity&&!rhythm.held);
   run_until(now+20000);assert(ne==10&&!events_lost);
   printf("PASS %u frames, %u BPM, %u:%u, gate off at %u, next pulses %u/%u, revoice, chord edit, transport, silent after final release\n",quantum,tempo,steps,beats,events[1].at,events[2].at,events[4].at);
  }
 }
 return 0;
}
