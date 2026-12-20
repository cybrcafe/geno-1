// SPDX-License-Identifier: GPL-3.0-only
// Add -DTEST_DSP -DDRIFT_BANK -ffp-contract=off -Wno-missing-field-initializers
// and link the real genome.c and dsp.c for the optional integration stress run.
#ifdef TEST_DSP
#include "rhythm.h"
#include <assert.h>
#include <stdio.h>
int main(void){
 genetics();engine_init();rhythm_init();
 int32_t out[512];unsigned peak=0,clipped=0,steps=0,activity_mask=0;
 for(unsigned q=128;q<=256;q*=2)for(unsigned p=0;p<18;p++){
  factory(p);
  rhythm_knob(8,0,1000);
  rhythm_knob(8,2,1000);
  rhythm_knob(7,1,22-rhythm.rate); // 13 per beat
  rhythm_knob(8,1,4096);
  for(unsigned i=0;i<64;i++){
   unsigned pos=rhythm.cursor;
   rhythm_knob(8,3,48+(int)(i%17)-rhythm.notes[pos]);
   rhythm_cursor(1);
  }
  rhythm_knob(7,3,(int)(p%4)-rhythm.order);
  for(int mode=7;mode<=8;mode++){
   rhythm_play(mode);
   for(int i=0;i<6;i++)rhythm_note(i,48+3*i,115,i);
   int last=255;
   for(unsigned j=0;j<512;j++){
    if(j==400)for(int i=0;i<6;i++)rhythm_note(i,0,0,0);
    for(unsigned k=0;k<2*q;k++)out[k]=0;
    rhythm_render(out,q);
    activity_mask|=display_mask&63;
    if(rhythm.step!=last){last=rhythm.step;steps++;}
    for(unsigned k=0;k<2*q;k++){unsigned v=out[k]<0?-out[k]:out[k];if(v>peak)peak=v;if(v>=32767)clipped++;}
   }
   rhythm_stop();
   for(unsigned k=0;k<2*q;k++)out[k]=0;
   rhythm_render(out,q);
  }
 }
 printf("Actual C DSP 18 patches, 36864 playback blocks, 220 BPM gate 95, 13:1 arp and 64-step sequence, %u step changes, voice mask %u, peak %u, clips %u, lost %u\n",steps,activity_mask,peak,clipped,events_lost);
 assert(steps>1000&&peak&&activity_mask==63&&!clipped&&!events_lost);
}
#else
// gcc -DPORTABLE -O2 -Wall -Wextra -Werror -fsanitize=undefined,bounds -Ifm1-dock/modules/geno1 test_rhythm11.c fm1-dock/modules/geno1/rhythm.c -o test_rhythm
// Transport boundary harness. The real synth renders are tested separately.
#include "rhythm.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
Garden plants[2];
volatile unsigned live;
volatile uint32_t events_lost;
typedef struct {unsigned at,id,key,velocity,branch;} Event;
static Event events[4096];
static unsigned ne,now,panic,quantum;
void enqueue(unsigned id,unsigned key,unsigned vel,unsigned branch){
 assert(ne<sizeof events/sizeof events[0]&&key<=127&&vel<=127&&branch<12);
 events[ne++]=(Event){now,id,key,vel,branch};
}
void silence(void){panic++;}
void render(int32_t *out,uint32_t count){
 (void)out;
 assert(count==quantum);
 now+=count;
}
static void tick(void){rhythm_render(0,quantum);}
static void run_until(unsigned n){while(now<n)tick();}
static void reset(void){
 ne=now=panic=events_lost=0;rhythm_init();
 plants[0].seed.branch=7;plants[0].seed.mode=1;
 assert(rhythm_state()==&rhythm&&rhythm.step==255&&rhythm.running==0&&rhythm.length==8);
}
static void test_arp(void){
 const unsigned keys[]={67,60,64};
 const unsigned expected[][6]={{60,64,67,60,64,67},{67,64,60,67,64,60},{60,64,67,64,60,64},{67,60,64,67,60,64}};
 const int rates[]={1,2,4,3};
 for(unsigned order=0;order<4;order++)for(unsigned rate=0;rate<4;rate++){
  reset();
  rhythm_knob(7,1,(int)rate-1);rhythm_knob(7,3,order);
  rhythm_play(7);tick();assert(!ne);
  for(int j=0;j<3;j++)rhythm_note(j,keys[j],90+j,j);
  unsigned start=now;
  for(unsigned i=0;i<6;i++){
   while(ne<=2*i&&now<500000)tick();
   assert(ne==2*i+1);
   Event on=events[2*i];
   unsigned t=i*22050u/rates[rate];
   assert(on.at>=start+t&&on.at<start+t+quantum+1);
   assert(on.key==expected[order][i]&&on.key==keys[on.branch]&&on.velocity==90+on.branch);
   assert(rhythm.held==3&&rhythm.pitch==on.key);
   while(ne<=2*i+1&&now<500000)tick();
   assert(ne==2*i+2);
   Event off=events[2*i+1];
   t=(10*i+7)*2205u/rates[rate];
   assert(off.at>=start+t&&off.at<start+t+quantum+1);
   assert(!off.velocity&&off.id==on.id);
  }
  for(int j=0;j<3;j++)rhythm_note(j,0,0,0);
  tick();assert(rhythm.step==255&&!rhythm.held&&!rhythm.pitch);
  rhythm_play(7);assert(!rhythm.running);
 }
 reset();rhythm_note(0,70,86,4);tick();rhythm_play(7);tick();
 assert(ne==3&&events[1].id==0&&!events[1].velocity&&events[2].key==70);
 rhythm_note(0,0,0,0);tick();assert(ne==4&&!events[3].velocity);
 // Direct browser previews don't get captured or held.
 rhythm_direct(42,66,80,3);tick();assert(events[4].id==42&&rhythm.held==0);
 rhythm_direct(42,0,0,0);tick();
}
static void test_seq(void){
 reset();rhythm_knob(8,1,-4);rhythm_rec();
 assert(rhythm.recording&&rhythm.length==4);
 rhythm_direct(42,66,80,3);rhythm_direct(42,0,0,0);
 assert(rhythm.cursor==0);
 rhythm_note(0,48,77,7);rhythm_note(0,0,0,0);rhythm_rest();
 rhythm_note(1,71,80,3);rhythm_note(1,0,0,0);
 rhythm_note(2,63,72,2);rhythm_note(2,0,0,0);
 assert(rhythm.cursor==0&&rhythm.notes[1]==0);
 rhythm_cursor(-1);rhythm_knob(8,3,1);
 assert(rhythm.cursor==3&&rhythm.notes[3]==64);
 rhythm_rec();assert(!rhythm.recording);
 tick();assert(ne==8);
 ne=0;unsigned start=now;
 rhythm_play(8);tick();
 assert(ne==1&&events[0].key==48&&events[0].branch==7&&rhythm.step==0);
 run_until(start+5900);assert(ne==2&&rhythm.step==1&&rhythm.pitch==0);
 plants[0].seed.mode=0;
 run_until(start+11400);assert(ne==3&&events[2].key==71&&events[2].branch==11);
 run_until(start+16900);assert(ne==5&&events[4].key==64);
 run_until(start+22500);assert(ne==7&&events[6].key==48&&rhythm.step==0);
 rhythm_play(8);tick();assert(ne==8&&events[7].velocity==0&&!rhythm.running&&rhythm.step==255);
 rhythm_rec();rhythm_play(8);assert(!rhythm.recording&&rhythm.running==8);
 rhythm_knob(8,1,-9999);rhythm_knob(8,0,9999);rhythm_knob(8,2,9999);rhythm_knob(8,3,9999);
 assert(rhythm.length==1&&rhythm.bpm==220&&rhythm.gate==95&&rhythm.notes[0]==127);
 rhythm_knob(8,0,-9999);rhythm_knob(8,2,-9999);rhythm_knob(8,3,-9999);
 assert(rhythm.bpm==45&&rhythm.gate==10&&!rhythm.notes[0]);
 rhythm_knob(8,1,9999);assert(rhythm.length==64);
}
static void test_clock(void){
 // 192 sixteenths at a non-integer interval. Timing residue must survive wrap.
 reset();rhythm_knob(8,0,17);rhythm_knob(8,1,-7);rhythm_play(8);
 unsigned maxerror=0;
 for(unsigned i=0;i<192;i++){
  double exact=i*(44100.0*60/(137*4));
  while(ne<=i*2&&now<1000000)tick();
  assert(ne==i*2+1);
  double error=events[i*2].at-exact;
  assert(error>=-0.0001&&error<quantum);
  if(error>maxerror)maxerror=(unsigned)error;
 }
 printf("PASS 192-step clock at 137 BPM, %u frames per block, maximum late onset under %u frames\n",quantum,maxerror+1);
}
static void test_overflow(void){
 reset();
 for(unsigned i=0;i<65;i++)rhythm_note(i,60,40,0);
 tick();assert(panic==1&&events_lost==1&&ne==0);
 rhythm_note(84,67,102,7);tick();assert(ne==1&&events[0].key==67&&events[0].branch==7);
 rhythm_stop();rhythm_note(90,60,110,5);tick();tick();
 assert(ne==2&&events[1].id==90&&panic==2);
 reset();rhythm_ui();rhythm_sync(0x400503);assert(rhythm_meter()==0x400503);
 for(int i=0;i<500;i++)rhythm_note(i,63,110,0);
 assert(!events_lost);
}

// Test-only independent arithmetic. 64-bit division never enters the module.
#include <stdint.h>
static uint64_t onsets,gates,late,shortened;
static unsigned ceil_block(uint64_t num,uint64_t den){
 uint64_t base=den*quantum;
 return (unsigned)(((num+base-1)/base)*quantum);
}
static void check_edges(unsigned count,unsigned beats,unsigned steps,unsigned bpm,unsigned gate){
 const uint64_t span=2646000ull*beats,unit=bpm*steps;
 const unsigned limit=ceil_block(span*(count+2),unit);
 while(ne<2*count&&now<limit)tick();
 assert(ne>=2*count&&events_lost==0);
 for(unsigned i=0;i<count;i++){
  Event on=events[2*i],off=events[2*i+1];
  unsigned start=ceil_block(span*i,unit);
  unsigned end=ceil_block(span*(100*i+gate),100*unit);
  if(end<=start){end=start+quantum;shortened++;}
  assert(on.velocity&&off.velocity==0&&on.id==off.id);
  assert(on.at==start&&off.at==end);
  assert(off.at<=ceil_block(span*(i+1),unit));
  unsigned error=(unsigned)(on.at*unit-span*i);
  assert(error<quantum*unit);
  if(error*1000/unit>late)late=error*1000/unit;
  onsets++;gates++;
 }
}
static void catalogue(void){
 reset();rhythm_knob(7,1,-4096);
 assert(ARP_RATE_COUNT==40&&ARP_FIRST_ODD==18&&ARP_DEFAULT_RATE==1);
 for(int k=0;k<ARP_RATE_COUNT;k++){
  assert(rhythm.rate==k);
  unsigned b=arp_ratios[k][0],s=arp_ratios[k][1];
  assert(b>=1&&b<=15&&s&&s<=16&&s<=13*b);
  assert(strlen(arp_labels[k])<=6);
  for(int j=0;j<k;j++){
   assert(b*arp_ratios[j][1]!=s*arp_ratios[j][0]);
   assert(strcmp(arp_labels[j],arp_labels[k]));
  }
  unsigned n,d;char suffix=0,op=0;
  int fields=sscanf(arp_labels[k],"%u%c%u%c",&n,&op,&d,&suffix);
  assert(fields>=3);
  if(op==':')assert(fields==3&&n*b==s*d);
  else{
   assert(op=='/');
   n*=4;
   if(suffix=='.'){n*=3;d*=2;}
   else if(suffix=='T'){n*=2;d*=3;}
   else assert(!suffix);
   assert(n*s==b*d);
  }
  rhythm_knob(7,1,1);
 }
 assert(rhythm.rate==39);
 rhythm_knob(7,1,4096);assert(rhythm.rate==39);
 rhythm_knob(7,1,-4096);assert(!rhythm.rate);
}
static void clock_matrix(void){
 onsets=gates=late=shortened=0;
 const unsigned gate_values[]={10,70,95};
 for(int k=0;k<ARP_RATE_COUNT;k++){
  unsigned b=arp_ratios[k][0],s=arp_ratios[k][1];
  for(int bpm=45;bpm<=220;bpm++)for(unsigned g=0;g<3;g++){
   unsigned gate=gate_values[g];
   reset();
   rhythm_knob(7,0,bpm-120);rhythm_knob(7,1,k-1);rhythm_knob(7,2,(int)gate-70);
   rhythm_play(7);rhythm_note(7,64,111,3);
   check_edges(bpm==137&&gate==70?1024:24,b,s,bpm,gate);
  }
 }
 printf("PASS %u-frame blocks, 40 rates, 176 BPM values, 3 gates, %llu onsets, %llu offs, max onset lag %llu.%03llu frames, %llu one-block gate floors\n",quantum,(unsigned long long)onsets,(unsigned long long)gates,(unsigned long long)late/1000,(unsigned long long)late%1000,(unsigned long long)shortened);
}
static void rate_changes(void){
 // Switch from a 15-beat denominator to 13 per beat just after a crossing,
 // then back. The next call must consume exactly one event, never a burst.
 reset();rhythm_knob(7,0,100);rhythm_knob(7,1,36);
 assert(rhythm.rate==37);
 rhythm_play(7);rhythm_note(1,60,100,1);rhythm_note(2,67,101,2);
 run_until(ceil_block(2646000ull*15,220*8));assert(ne==2);
 rhythm_knob(7,1,-15);assert(rhythm.rate==22);
 tick();assert(ne==3&&events[2].key==67);
 rhythm_knob(7,1,15);tick();assert(ne==3);
 // Exercise every pair of ratios with phase residue, including very slow
 // to fast edits. A clocked gate always closes before its successor.
 int last_on=1;
 for(int a=0;a<40;a++)for(int b=0;b<40;b++){
  for(int j=0;j<2;j++){
   rhythm_knob(7,1,(j?b:a)-rhythm.rate);
   for(int t=0;t<12;t++){
    ne=0;tick();assert(ne<=2);
    for(unsigned k=0;k<ne;k++){
     assert(!!events[k].velocity!=last_on);
     last_on=!!events[k].velocity;
    }
   }
  }
 }
 assert(!events_lost);
}
static void long_pattern(void){
 reset();assert(sizeof(Rhythm)==75&&SEQ_CAPACITY==64&&rhythm.length==8);
 rhythm_knob(8,1,4096);assert(rhythm.length==64);
 rhythm_cursor(-1);assert(rhythm.cursor==63&&rhythm.notes[63]==0);
 rhythm_toggle();assert(rhythm.notes[63]==60&&rhythm.cursor==63);
 rhythm_knob(8,3,24);rhythm_toggle();assert(!rhythm.notes[63]);
 assert(rhythm_history()[63]==84);rhythm_toggle();assert(rhythm.notes[63]==84);
 rhythm_rest();assert(!rhythm.cursor&&!rhythm.notes[63]);
 rhythm_cursor(-1);rhythm_toggle();assert(rhythm.notes[63]==84);
 rhythm_cursor(1);rhythm_rec();
 for(unsigned i=0;i<64;i++){
  assert(rhythm.cursor==i);rhythm_note(i,33+i,100,0);rhythm_note(i,0,0,0);tick();
 }
 assert(!rhythm.cursor);rhythm_rec();
 for(unsigned i=0;i<64;i++)assert(rhythm.notes[i]==33+i&&rhythm_history()[i]==33+i);
 rhythm_cursor(-1);rhythm_toggle();rhythm_knob(8,1,-4096);
 assert(!rhythm.cursor&&rhythm.length==1);
 rhythm_cursor(-8);assert(!rhythm.cursor);
 rhythm_knob(8,1,8);rhythm_cursor(-8);assert(rhythm.cursor==1&&rhythm.length==9);
 rhythm_knob(8,1,55);rhythm_cursor(-2);assert(rhythm.cursor==63);
 rhythm_toggle();assert(rhythm.notes[63]==96);
 rhythm_knob(8,0,100);rhythm_knob(8,2,25);rhythm_knob(7,1,21);
 rhythm_play(8);ne=now=0;
 check_edges(192,1,4,220,95);
 for(unsigned i=0;i<192;i++)assert(events[i*2].key==33+i%64);
 rhythm_knob(8,1,-63);assert(rhythm.length==1&&rhythm.cursor==0);
 unsigned first=ne;while(ne<first+8)tick();
 for(unsigned i=first;i<ne;i++)if(events[i].velocity)assert(events[i].key==33);
 assert(rhythm.step==0);
 puts("PASS 64-step REC, last-pitch restoration, wrap, shrink, expand, three full 220 BPM loops and live length change");
}
int main(void){
 for(quantum=128;quantum<=256;quantum*=2){
  catalogue();clock_matrix();rate_changes();long_pattern();
  test_arp();test_seq();test_clock();test_overflow();
 }
 puts("PASS 4 arp orders x 4 rates, held changes, velocity, gate, direct preview, step capture, rest, edit, branch lookup, panic, mirror and stop");
 return 0;
}
#endif

