// SPDX-License-Identifier: GPL-3.0-only
// The UI builds small independent phrase buffers. The audio interrupt reads
// a published buffer without allocating, sorting or reading any ROM tables.
Recipe recipe;
MotionOptions arp_opts;
unsigned generator_page,shape_page,can_undo,form,lane;
static Parts parts;
static uint8_t memory_bc[2][64],prior_bc[2][64],owner[3][64],prior_lane;
static volatile unsigned cut[3],jump;
static unsigned observed[3],jump_seen,remaining[3],held_tone[3];
volatile unsigned previewing;
static Phrase proposals[2],prior_phrase;
static uint8_t prior_cursor,prior_memory[64],step_velocity[64];
static volatile unsigned offer;
static void commit_chord(void);
static int fit(int x,int lo,int hi){return x<lo?lo:x>hi?hi:x;}
static int cycle(int x,int n){return (x%n+n)%n;}
static int tone_at(int d,int scale){
 static const uint8_t modes[][7]={{0,2,3,5,7,8,10},{0,2,3,5,7,9,10},{0,2,4,5,7,9,11},{0,1,3,5,7,8,10},{0,2,3,5,7,8,11}};
 int i=cycle(d,7);
 return 12*((d-i)/7)+modes[scale][i];
}
const Phrase *candidate(void){return &proposals[offer];}
#include "arrange.inc"
static void index_parts(void){
 for(unsigned l=0;l<3;l++){
  unsigned end=0,begin=0;
  for(unsigned i=0;i<64;i++){
   if(i>=end){
    begin=i;
    int p=l?parts.note[l-1][i]:rhythm.notes[i];
    end=i+(p&&parts.dur[l][i]?parts.dur[l][i]:1);
   }
   owner[l][i]=begin;
  }
 }
}
int seq_note(unsigned l,int i){return l?parts.note[l-1][i]:rhythm.notes[i];}
int seq_origin(unsigned l,int i){return owner[l][i];}
int seq_len(unsigned l,int i){
 i=owner[l][i];
 return seq_note(l,i)?fit(parts.dur[l][i],1,rhythm.length-i):0;
}
static void store_note(unsigned l,int i,int pitch){
 if(l)parts.note[l-1][i]=pitch;
 else rhythm.notes[i]=pitch;
}
static uint8_t *memory_of(unsigned l){return l?memory_bc[l-1]:last_pitch;}
void seq_shift(int id,int delta){
 if(id==4){lane=cycle((int)lane+delta,3);return;}
 if(id==0){
  rhythm_cursor(delta);
  if(rhythm.running==R_SEQ&&!previewing){FENCE();jump=((jump+256u)&~255u)|rhythm.cursor;}
  return;
 }
 if(id!=5)return;
 int i=owner[lane][rhythm.cursor],d=seq_len(lane,i);
 if(!d)return;
 int r=fit(d+delta,1,rhythm.length-i);
 if(r!=d){can_undo=0;parts.dur[lane][i]=r;index_parts();FENCE();cut[lane]++;}
}
static void compose(void){
 // Scale degrees, with rests. The lead's 0 4 7 9 8 6 4 and pluck's
 // 0 4 8 9 11 13 14 11 9 8 4 mirror the Atlas demo intervals in minor.
 static const int8_t lines[5][16]={
  {0,-1,-1,7,-1,-1,0,-1,2,-1,3,-1,-1,9,0,-1},
  {0,-1,4,-1,7,-1,-1,9,-1,8,-1,6,-1,4,-1,-1},
  {0,4,8,9,11,13,14,11,9,8,4,-1,8,4,-1,0},
  {0,4,-1,9,11,-1,15,13,5,-1,9,11,7,-1,9,-1},
  {0,-1,-1,4,-1,-1,8,-1,11,-1,-1,8,-1,4,-1,-1}};
 static const int8_t turns[5][4]={{0,4,2,0},{4,6,8,7},{9,8,4,0},{11,9,8,7},{8,6,4,0}};
 unsigned alt=offer^1u;
 Phrase *p=&proposals[alt];
 int n=recipe.length,s=recipe.style;
 p->length=n;
 for(int i=0;i<64;i++){
  p->pitch[i]=p->velocity[i]=0;
  for(int l=0;l<3;l++){
   p->parts.dur[l][i]=1;
   if(l)p->parts.note[l-1][i]=p->parts.vel[l-1][i]=0;
  }
 }
 if(form){arrange(p);FENCE();offer=alt;return;}
 unsigned seed=(recipe.seed+1u)*0x4175439bu;
 unsigned dna=rnd(&seed);
 int lead=opening(),hit=0,classic=s==2&&recipe.seed==1;
 for(int i=0;i<n;i++){
  int bar=i/16,j=i%16,role=bar==2&&j<8?0:bar;
  unsigned bits=dna^((unsigned)role*0x59d3f52du);
  // Preserve the opening gesture. Answer it at another chord degree, then
  // reprise the first eight steps and change the second half.
  int d=lines[s][j];
  if(j&&recipe.seed!=1){
   if((bits&2)&&j==2&&d<0)d=4;
   if((bits&4)&&j==5)d=lines[s][4]<0?2:lines[s][4]+1;
   if((bits&8)&&j==7)d=6;
   if((bits&32)&&j==10)d=4;
   if((bits&64)&&j==12)d=2;
   if(d>=0&&((bits>>(8+j))&1)&&j%4!=0)d+=((bits>>j)&1)?1:-1;
  }
  if(d==-1)d=-99;
  if(role==1&&d>=0)d+=s==0?-2:2;
  if(role==2&&d>=0&&j>=8)d+=2;
  if(role==3&&d>=0)d-=3;
  if(d>=0&&j%4&&((bits>>(j+4))&7u)<recipe.space*2u)d=-99;
  if(j==0)d=role==1?-2:role==3?-3:0;
  if(!j)hit=0;
  if(!role&&!classic&&i<n-3){
   if(j&&lead==PEDAL_NOTE&&j<4)d=-99;
   if(j==(lead==PEDAL_NOTE?4:3)&&hit==1)d=0;
   if(d!=-99&&hit<4){
    d=intro_degree(lead,hit++);
    if(!j&&lead==PEDAL_NOTE)p->parts.dur[0][i]=4;
   }
  }
  if(i>=n-3&&n>=8){
   int end=i-n+4;
   if(i==n-1)d=-99;
   else if(i==n-2)d=(s==1||s==3)?7:0;
   else d=turns[s][(recipe.seed+end)%3];
  }
  // Negative scale degrees are real pickups. The sentinel -99 marks a rest.
  int rest=d==-99;
  int mid=recipe.root+tone_at(d,recipe.scale);
  while(mid<28)mid+=12;
  while(mid>95)mid-=12;
  p->pitch[i]=rest?0:mid;
  p->velocity[i]=rest?0:fit((j%4==0?114:j%2?90:103)+(int)((bits>>(j+1))&7u)-3,72,125);
 }
 FENCE();offer=alt;
}
static void music_init(void){
 form=lane=jump=jump_seen=0;
 for(int l=0;l<3;l++){
  cut[l]=observed[l]=remaining[l]=held_tone[l]=0;
  for(int i=0;i<64;i++){
   parts.dur[l][i]=1;
   if(l){parts.note[l-1][i]=0;parts.vel[l-1][i]=96;memory_bc[l-1][i]=l==1?64:48;}
  }
 }
 can_undo=generator_page=shape_page=previewing=offer=0;
 recipe=(Recipe){1,1,50,0,16,0};
 arp_opts=(MotionOptions){1,0,1,0};
 for(unsigned i=0;i<64;i++)step_velocity[i]=106;
 compose();
}
void phrase_change(int id,int delta){
 switch(id){
 case 0:recipe.seed=cycle(recipe.seed-1+delta,999)+1;break;
 case 1:recipe.style=cycle(recipe.style+delta,5);break;
 case 2:recipe.root=fit(recipe.root+delta,32,71);break;
 case 3:recipe.scale=cycle(recipe.scale+delta,5);break;
 case 4:recipe.length=fit(recipe.length+delta,8,64);break;
 case 6:form=cycle((int)form+delta,FORM_COUNT);break;
 case 5:recipe.space=fit(recipe.space+delta,0,3);break;
 }
 compose();
 if(previewing)for(int i=0;i<3;i++)cut[i]++;
}
int phrase_preview(void){
 if(previewing){rhythm_play(0);return 1;}
 if(rhythm.recording||rhythm.running)return 0;
 previewing=1;FENCE();rhythm_play(R_SEQ);return 1;
}
int phrase_commit(int restore){
 if(rhythm.recording||(rhythm.running&&!previewing)||(restore&&!can_undo))return 0;
 if(previewing)rhythm_play(0);
 const Phrase *p=candidate();
 if(restore){
  lane=prior_lane;
  for(int i=0;i<64;i++){
   for(int l=0;l<3;l++){
    parts.dur[l][i]=prior_phrase.parts.dur[l][i];
    if(l){
     parts.note[l-1][i]=prior_phrase.parts.note[l-1][i];parts.vel[l-1][i]=prior_phrase.parts.vel[l-1][i];memory_bc[l-1][i]=prior_bc[l-1][i];
    }
   }
   rhythm.notes[i]=prior_phrase.pitch[i];last_pitch[i]=prior_memory[i];step_velocity[i]=prior_phrase.velocity[i];
  }
  rhythm.length=prior_phrase.length;rhythm.cursor=prior_cursor;can_undo=0;
 }else{
  prior_lane=lane;lane=0;
  prior_phrase.length=rhythm.length;prior_cursor=rhythm.cursor;
  for(int i=0;i<64;i++){
   prior_phrase.pitch[i]=rhythm.notes[i];prior_memory[i]=last_pitch[i];prior_phrase.velocity[i]=step_velocity[i];
   for(int l=0;l<3;l++){
    prior_phrase.parts.dur[l][i]=parts.dur[l][i];
    if(l){
     prior_phrase.parts.note[l-1][i]=parts.note[l-1][i];prior_phrase.parts.vel[l-1][i]=parts.vel[l-1][i];prior_bc[l-1][i]=memory_bc[l-1][i];
    }
    if(i<p->length){
     parts.dur[l][i]=p->parts.dur[l][i];
     if(l){
      int q=p->parts.note[l-1][i];
      parts.note[l-1][i]=q;parts.vel[l-1][i]=q?p->parts.vel[l-1][i]:96;memory_bc[l-1][i]=q?q:recipe.root;
     }
    }
   }
   if(i<p->length){
    rhythm.notes[i]=p->pitch[i];last_pitch[i]=p->pitch[i]?p->pitch[i]:recipe.root;
    step_velocity[i]=p->velocity[i]?p->velocity[i]:106;
   }
  }
  rhythm.length=p->length;rhythm.cursor=0;can_undo=1;
 }
 index_parts();return 1;
}
void shape_change(int id,int delta){
 switch(id){
 case 0:arp_opts.seed=cycle(arp_opts.seed-1+delta,99)+1;break;
 case 1:case 5:rhythm.order=cycle(rhythm.order+delta,ORDER_COUNT);break;
 case 2:arp_opts.pin=cycle(arp_opts.pin+delta,3);break;
 case 3:arp_opts.reach=cycle(arp_opts.reach+delta,3);break;
 case 4:arp_opts.path=cycle(arp_opts.path+delta,4);break;
 }
 commit_chord();
}
// Independently voiced chord-tone walk. Signed distances are measured
// from the pin, so the moving notes can cross without retuning that pin.
static void score_arp(Chord *c){
 if(!c->n||c->order<PIN_RUSH)return;
 static const int8_t shift[3][4]={{0,-4,-2,0},{0,5,-3,7},{0,1,5,-5}};
 static const uint8_t classes[3][4]={{0,3,7,10},{0,4,7,11},{0,2,7,10}};
 static const uint8_t jumps[]={0,7,12};
 static const int8_t hook[]={0,1,3,2,0,-1,2,1,0,2,4,-1,3,2,1,0};
 int base=c->k[0].key,pin=base+jumps[arp_opts.pin],max=3+arp_opts.reach;
 if(pin>127)pin-=12;
 unsigned rand_state=(unsigned)(arp_opts.seed+27)*0x7a3d52b1u;
 for(int bar=0;bar<4;bar++){
  unsigned mask=0;
  if(!arp_opts.path){
   for(unsigned j=0;j<c->n;j++)mask|=1u<<(c->k[j].key%12);
   if(c->n==1)mask|=1u<<((base+7)%12);
  }else{
   int path=arp_opts.path-1,root=base+shift[path][bar]+12;
   for(int j=0;j<4;j++)mask|=1u<<((root+classes[(path+bar)%3][j])%12);
  }
  int pitch[2][6]={{0}};
  for(int side=0;side<2;side++){
   int p=pin;
   for(int i=1;i<=max;i++){
    do{p+=side?-1:1;}while(!(mask&(1u<<((p+120)%12))));
    int k=p;while(k>127)k-=12;while(k<0)k+=12;
    pitch[side][i]=k;
   }
  }
  int left=0,d=1,dir=1,run=0,side=0;
  for(int k=0;k<8;k++){
   int n=bar*8+k,off=0,gap=0;
   if(c->order==PIN_RUSH||c->order==CROSSOVER){
    if(!left){
     unsigned w=rnd(&rand_state);left=1+w%3;
     if(k==0)left=bar==0?3:1+(bar+arp_opts.seed)%3;
     if(k==5||k==6)left=7-k;
     if(k==4&&left==2)left=3;
     if(k==3&&left==3)left=2;
     dir=((run+bar+arp_opts.seed)&1)?1:-1;
     side=c->order==CROSSOVER?((bar+run)&1):0;
     d=dir>0?1:max;run++;
    }else{off=d;left--;d+=dir;}
   }else if(c->order==PEDAL){if(k&1)off=1+(int)(rnd(&rand_state)%max);}
   else if(c->order==OFFBEAT){gap=!(k%4);if(k%4>1)off=1+cycle(k+bar+arp_opts.seed,max);}
   else {off=hook[n%16];gap=off<0;if(off>0)off=1+cycle(off-1+bar/2+arp_opts.seed-1,max);}
   int key=off>0?pitch[side][off]:pin;
   unsigned src=0;
   for(unsigned j=0;j<c->n;j++)if(key%12==c->k[j].key%12){src=j;break;}
   c->plan[n][0]=gap?255:key;c->plan[n][1]=src;
  }
 }
}
int arp_point(unsigned i){
 const Chord *c=&snapshots[selected];
 if(i>=32||!c->n||c->order<PIN_RUSH)return -1;
 return c->plan[i][0]==255?-1:c->plan[i][0];
}
