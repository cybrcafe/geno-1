// SPDX-License-Identifier: GPL-3.0-only
#define main old_suite
#include "test_rhythm11.c"
#undef main
#include "rhythm.c"
#include <stdlib.h>
static int cmp(const void *a,const void *b){return memcmp(a,b,sizeof(Phrase));}
static Phrase scores[999];
static int probes;
static void examine(void){
 Phrase p=*candidate();phrase_change(0,1);phrase_change(0,-1);
 assert(!memcmp(&p,candidate(),sizeof p));probes++;
 assert(p.length==recipe.length&&p.pitch[0]>=28&&p.pitch[0]<=95);
 for(int l=0;l<3;l++){
  int end=0,count=0;
  for(int i=0;i<64;i++){
   int k=pitch_at(&p,l,i);if(!k)continue;
   int n=p.parts.dur[l][i],v=velocity_at(&p,l,i);
   assert(i>=end&&k>=28&&k<=95&&v>=1&&v<=127&&n>0&&i+n<=p.length);
   if(form==HARMONY&&l==1)assert(p.pitch[i]&&p.parts.dur[0][i]==n);
   if(form==REPLY){int w=16;assert(l==(i/w)%2&&n<=w-i%w);}
   end=i+n;count++;
  }
  if(l==0||(l==1&&form!=SOLO&&form!=CANON&&(form!=REPLY||p.length>16))||(l==2&&(form==HARMONY||form==ORBIT)))assert(count>0);
 }
}
static void varied(void){
 reset();
 for(form=1;form<7;form++){
  printf("Distinct notes + holds / onset grids among 999 seeds, 64 steps, form %u, Bass Lead Pluck Keys Drift:",form);
  for(int s=0;s<5;s++){
   for(int j=1;j<=999;j++){
    recipe=(Recipe){j,s,32+j%40,j%5,8+j%57,j%4};phrase_change(0,0);examine();
    recipe=(Recipe){j,s,50,0,64,1};phrase_change(0,0);examine();scores[j-1]=*candidate();
    memset(scores[j-1].velocity,0,64);memset(scores[j-1].parts.vel,0,128);
   }
   qsort(scores,999,sizeof(Phrase),cmp);
   int n=1;for(int i=1;i<999;i++)n+=!!cmp(&scores[i-1],&scores[i]);
   for(int j=0;j<999;j++){
    Phrase *x=&scores[j];
    for(int k=0;k<64;k++){
     x->pitch[k]=!!x->pitch[k];for(int l=0;l<2;l++)x->parts.note[l][k]=!!x->parts.note[l][k];
    }
    memset(x->parts.dur,0,192);
   }
   qsort(scores,999,sizeof(Phrase),cmp);
   int r=1;for(int j=1;j<999;j++)r+=!!cmp(&scores[j-1],&scores[j]);
   printf(" %d/%d",n,r);assert(n>=700&&r>=50);
  }
  puts("");
 }
 printf("PASS %d deterministic complete score rebuilds, pitch, duration, bounds, parts, Reply turns\n",probes);
}
static void trio(int bpm,int gate){
 reset();plants[0].seed.poly=6;rhythm.bpm=bpm;rhythm.gate=gate;
 for(int i=1;i<8;i++)rhythm.notes[i]=0;
 seq_shift(5,7);
 seq_shift(4,1);rhythm_toggle();rhythm_knob(8,3,64-seq_note(1,0));seq_shift(5,4);
 seq_shift(4,1);rhythm_toggle();rhythm_knob(8,3,60-seq_note(2,0));seq_shift(5,2);
 assert(seq_note(0,0)==60&&seq_note(1,0)==64&&seq_note(2,0)==60);
 rhythm_play(8);
 unsigned times[3]={8,5,3},cnt[3]={0};
 unsigned e=44100u*15u;
 run_until((8*e*4+bpm-1)/bpm);tick();
 for(unsigned k=0;k<ne;k++){
  Event a=events[k];unsigned l=CLOCK_ID-a.id;assert(l<3);
  unsigned c=cnt[l]++,off=c%2;
  assert((!off)==!!a.velocity);
  unsigned t=8*(c/2)*100+(off?100*(times[l]-1)+gate:0);
  double target=(double)t*e/(100*bpm);
  assert(a.at>=target&&a.at<target+quantum);
 }
 for(int i=0;i<3;i++)assert(cnt[i]==9);
 assert(sounding==7);
 seq_shift(0,2);tick();assert(!sounding&&rhythm.step==2);
 seq_shift(0,-2);tick();assert(sounding==7&&rhythm.step==0);
 rhythm_play(8);tick();assert(!sounding&&!rhythm.running);
 rhythm_play(8);tick();assert(sounding==7);
 rhythm_stop();tick();assert(!sounding&&!rhythm.running&&panic);
 plants[0].seed.poly=2;rhythm_play(8);tick();assert(sounding==3);
 plants[0].seed.poly=1;while(rhythm.step==0)tick();assert(sounding==1);
 rhythm_play(7);tick();assert(!sounding);
}
static void edits(void){
 reset();plants[0].seed.poly=6;
 seq_shift(5,3);assert(seq_len(0,2)==4&&seq_origin(0,1)==0&&seq_note(0,1)==67);
 seq_shift(5,-3);assert(seq_origin(0,1)==1&&seq_note(0,1)==67);
 seq_shift(5,6);rhythm_cursor(3);rhythm_toggle();assert(seq_len(0,0)==3&&seq_note(0,3));
 seq_shift(4,1);rhythm_toggle();seq_shift(5,3);seq_shift(4,1);rhythm_rec();
 rhythm_note(1,73,98,1);rhythm_note(1,0,0,1);rhythm_rec();
 assert(seq_note(2,3)==73&&rhythm.cursor==4);
 Parts saved=parts; Rhythm r=rhythm;uint8_t b[2][64],a[64];memcpy(b,memory_bc,128);memcpy(a,step_velocity,64);
 recipe=(Recipe){116,2,58,3,64,0};form=HARMONY;phrase_change(0,0);
 assert(phrase_preview());tick();assert(sounding==7);
 phrase_change(0,9);tick();assert(!sounding);
 assert(!memcmp(&saved,&parts,sizeof parts));
 assert(phrase_commit(0));tick();assert(!sounding&&lane==0&&can_undo);
 assert(phrase_commit(1));tick();assert(!can_undo&&lane==2&&rhythm.cursor==4);
 assert(!memcmp(&r,(const void*)&rhythm,sizeof r)&&!memcmp(&saved,&parts,sizeof parts)&&!memcmp(b,memory_bc,128)&&!memcmp(a,step_velocity,64));
 rhythm_knob(8,1,56);rhythm_cursor(59);rhythm_toggle();seq_shift(5,63);assert(seq_len(lane,63)==1);
}
int main(void){
 setbuf(stdout,NULL);
 int b[]={45,120,220},g[]={10,70,95};
 for(quantum=128;quantum<=256;quantum*=2)for(int i=0;i<3;i++)for(int j=0;j<3;j++)trio(b[i],g[j]);
 puts("PASS 18 clock combinations x 4 loops x 3 parts, 8/5/3-step gates, same pitch, stop, panic, seek, arp, poly thinning");
 quantum=128;edits();puts("PASS masked step recovery, split, part C REC, preview change, entire undo, step 64 bound");
 varied();return 0;
}
