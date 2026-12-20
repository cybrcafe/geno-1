// SPDX-License-Identifier: GPL-3.0-only
#define main earlier
#include "test_rhythm11.c"
#undef main
#include "rhythm.c"
static void preview_clock(int n,int bpm,int use_live){
 reset();plants[0].seed.poly=6;rhythm.bpm=bpm;
 form=REPLY;recipe=(Recipe){53,1,57,0,n,0};phrase_change(0,0);
 Phrase plan=*candidate();
 if(use_live){assert(phrase_commit(0));rhythm_play(8);}else assert(phrase_preview());
 unsigned active[2]={0},cursor=0,responses=0;
 for(int pass=0;pass<3;pass++){
  for(int i=0;i<n;i++){
   int call=(i/16)%2;
   while(rhythm.step!=i){tick();assert(now<20000000);}
   for(;cursor<ne;cursor++){
    Event e=events[cursor];unsigned part=CLOCK_ID-e.id;assert(part<=1);
    if(e.velocity){
     assert(part==(unsigned)call&&!active[0]&&!active[1]);
     assert(pitch_at(&plan,part,i)==(int)e.key);
     active[part]=e.key;
     double exact=(pass*n+i)*661500.0/bpm;
     assert(e.at>=exact&&e.at<exact+quantum);
     if(i%16==0&&part==1)responses++;
    }else {assert(active[part]);active[part]=0;}
   }
   if(i%16==0)assert(active[call]);
  }
 }
 assert(responses==3u*(unsigned)((n>16)+(n>48)));
 rhythm_play(8);tick();assert(!sounding&&!events_lost);
}
int main(void){
 setbuf(stdout,NULL);reset();
 for(int s=0;s<5;s++){
  int down=0,up=0,same=0,rebound=0,arch=0;
  for(int f=0;f<7;f++){
   int u=0,d=0;
   for(int j=1;j<=999;j++){
    recipe=(Recipe){j,s,s==0?38:50,0,64,0};form=f;phrase_change(0,0);
    Phrase p=*candidate();int m[4]={0},k=0;
    for(int i=0;i<16&&k<4;i++){int q=p.pitch[i];if(q)m[k++]=q;}
    assert(k>=2);
    if(m[1]<m[0]){d++;down++;if(k>=3&&m[0]-m[1]>=7&&m[2]>m[1])rebound++;}
    else if(m[1]==m[0])same++;
    else{u++;up++;if(k>=3&&m[2]<m[1])arch++;}
   }
   assert(u<430&&d>390);
  }
  printf("style %d x seven forms x 999 seeds. first interval down %d, pedal %d, up %d. Includes %d drop-rebounds and %d arches\n",s,down,same,up,rebound,arch);
  assert(rebound>250&&arch>250&&same>800);
 }
 for(int n=8;n<=64;n++)for(int s=0;s<5;s++)for(int rest=0;rest<4;rest++){
  form=REPLY;recipe=(Recipe){1+n*s,s,50,s,n,rest};phrase_change(0,0);
  Phrase p=*candidate();
  for(int i=0;i<n;i++){
   int l=(i/16)%2;
   assert(!pitch_at(&p,1-l,i)&&!pitch_at(&p,2,i));
   if(!(i%16))assert(pitch_at(&p,l,i));
   if(pitch_at(&p,l,i))assert(p.parts.dur[l][i]<=16-i%16&&p.parts.dur[l][i]<=n-i);
  }
 }
 puts("PASS 1140 lengths x style x density checks, all 8..64, starts and ends");
 int bpms[]={45,120,220};
 for(int n=16;n<=64;n+=16){
  for(quantum=128;quantum<=256;quantum*=2)for(int i=0;i<3;i++)for(int k=0;k<2;k++)preview_clock(n,bpms[i],k);
  printf("PASS %d steps, 128+256 frames x 45/120/220 BPM x preview/applied x 3 loops. One-based entries %s\n",n,n==16?"A1":n==32?"A1 B17":n==48?"A1 B17 A33":"A1 B17 A33 B49");
 }
 return 0;
}
