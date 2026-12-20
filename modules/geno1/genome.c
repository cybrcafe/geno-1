// SPDX-License-Identifier: GPL-3.0-only
#include "genome.h"
Garden plants[2];
Seed draft;
volatile unsigned live;
unsigned generation;
// Voice, filter, envelope, movement and space. All mutations remain normalized.
static const Legacy first={{
 .13f,.42f,.37f,.12f,.49f,.46f,.12f,.42f,
 .53f,.20f,.24f,.41f,.29f,.12f,.44f,
 .24f,.45f,.61f,.48f,.18f,.34f,.24f,.53f,
 .37f,.14f,.12f,.07f,.16f,
 .36f,.31f,.48f,.29f,.28f,.55f,.59f,.24f},
 0x4ae31dbu,72,18,6,0,44,2,0,0,0x314f4e47u};
int valid(const Seed *s){
 if(s->version!=3||s->tag!=0x334f4e47u||s->motion>3||s->model>3||s->free_run>1||(s->motion&&s->model)||!s->salt||s->grow>100||s->mutate<2||s->mutate>45||!s->poly||s->poly>6||s->glide>100||s->space>100||s->branch>=12||s->mode>1||s->slot>=TOTAL)return 0;
 for(int k=0;k<48;k++)if(!(s->g[k]>=0&&s->g[k]<=1))return 0;
 return 1;
}
// Motion and modal banks are mutually exclusive. Their inactive 3 bytes
// carry the three independent, lock-aware Grow depths and a 1..7 generation
// number. v3 factories and their descendants through v10 have zeros there.
// Leaving the 232-byte record and reserved byte intact preserves all slots.
static uint8_t *offsets(Seed *s){
 return ((uint8_t*)s)+(s->model?221:229);
}
static unsigned epoch_of(Seed *s){
 uint8_t *p=offsets(s);
 return (p[0]>>7)|((p[1]>>6)&2)|((p[2]>>5)&4);
}
static unsigned voice_seed(Seed *s){return s->salt-epoch_of(s)*0x9e3779b9u;}
static unsigned depth(Seed *s,unsigned lane){
 static const unsigned controls[]={3,8,32};
 unsigned old=epoch_of(s)?offsets(s)[lane]&127:0;
 unsigned sum=old+(locked(s,controls[lane])?0:s->grow);
 return sum>100?100:sum;
}
PartSound part_sounds[3][2];
static void make_children(Garden *p,const Seed *seed){
 unsigned r=seed->salt;
 for(int b=0;b<12;b++)for(int i=0;i<36;i++){
  float t=(float)(rnd(&r)>>8)*(2.f/16777216.f)-1.f;
  // Preserve the register and attacks. Wider radii unlock interval and FM variations.
  float radius=seed->mutate*.01f,wild=clip((radius-.20f)*4,0,1);
  float weight=1.f;
  if(i==4)weight=0;
  if(i==5||i==26||i==6)weight=.15f+.3f*wild;
  if(i==8||i==10||i==15||i==18||i==23)weight=.27f+.22f*wild;
  if(i==3||i==13)weight=.48f+.7f*wild;
  float v=clip(seed->g[i]+radius*t*weight,0,1);
  if(i==4&&wild>.5f&&(t>.55f||t<-.55f))v=t>0?.75f:0.f;
  if(i==8)v=clip(v,.28f,.65f);
  if(i==10)v=clip(v,0,.85f);
  p->child[b][i]=locked(seed,i)?seed->g[i]:v;
 }
 unsigned extra=seed->salt^0x4a1c373u;
 for(int b=0;b<12;b++)for(int i=36;i<48;i++){
  float x=seed->g[i],j=(float)(rnd(&extra)>>8)/8388608.f-1.f;
  p->child[b][i]=locked(seed,i)||x==.5f?x:clip(x+j*seed->mutate*.003f,0,1);
 }
 // The new bank breeds in families. Distant children have a common
 // brightness, contour, movement and space direction, with reduced scatter.
 if(seed->motion||seed->model){
  static const uint8_t family[48]={0,0,0,0,4,4,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,2,2,2,2,2,3,3,3,3,3,3,3,3,4,2,2,0,0,1,0,0,3,4,3,3};
  unsigned t=seed->salt^0x7b5d9241u;
  for(int k=0;k<12;k++){
   float shape[4];
   for(int d=0;d<4;d++)shape[d]=((float)(rnd(&t)>>8)/8388608.f-1.f)*seed->mutate*.01f;
   for(int j=0;j<48;j++){
    int f=family[j];float val=seed->g[j];
    if(locked(seed,j)||f==4||(j>=36&&val==.5f)){p->child[k][j]=val;continue;}
    float weight=(j==8||j==10||j==33||j==15||j==26)?.25f:.66f;
    if(j==16||j==20||j==34)weight=-weight;
    float v=lerp(val,p->child[k][j],.42f)+weight*shape[f];
    if(j==10||j==33)v=clip(v,0,.86f);
    if(j==8)v=clip(v,.24f,.73f);
    p->child[k][j]=clip(v,0,1);
   }
  }
 }
}
void part_sound_prepare(unsigned lane,unsigned bank,const Seed *seed){
 PartSound *p=&part_sounds[lane][bank];
 Seed cooked=*seed;
 for(unsigned i=0;i<2;i++)p->macro[i]=(float)depth(&cooked,i)*.01f;
 p->voice_seed=voice_seed(&cooked);
 // UI is the only publisher; the audio interrupt only reads the live Garden.
 if(cooked.grow){
  Garden *temp=&plants[live^1u];
  make_children(temp,&cooked);
  float grow=cooked.grow*.01f;
  for(unsigned i=0;i<GENES;i++) cooked.g[i]=lerp(cooked.g[i],temp->child[cooked.branch][i],grow);
 }
 p->seed=cooked;
}
static void publish_as(int graft){
 unsigned next=live^1u;Garden *p=&plants[next];
 p->seed=draft;
 // Only a real patch switch detaches a sounding evolving voice from its tree.
 const Garden *prev=plants+live;
 p->family=graft||prev->seed.salt==draft.salt?prev->family:draft.salt;
 p->voice_seed=voice_seed(&draft);
 for(unsigned i=0;i<3;i++)p->macro[i]=(float)depth(&draft,i)*.01f;
 make_children(p,&draft);
 FENCE();live=next;generation++;
}
void publish(void){publish_as(0);}
static const Legacy sounds[10]={
/* Prism Rain */ {{0.04f,0.09f,0.21f,0.37f,0.75f,0.51f,0.03f,0.62f,0.55f,0.05f,0.19f,0.58f,0.15f,0.03f,0.12f,0.14f,0.49f,0.16f,0.59f,0.06f,0.42f,0.08f,0.47f,0.59f,0.03f,0.13f,0.04f,0.09f,0.22f,0.26f,0.47f,0.17f,0.63f,0.59f,0.71f,0.32f},489231u,0,22,6,0,46,4,1,24,0x314f4e47u},
/* Velvet Orbit */ {{0.27f,0.62f,0.46f,0.09f,0.50f,0.57f,0.01f,0.43f,0.45f,0.09f,0.33f,0.48f,0.19f,0.08f,0.22f,0.74f,0.66f,0.78f,0.78f,0.75f,0.66f,0.56f,0.65f,0.43f,0.00f,0.54f,0.09f,0.24f,0.64f,0.18f,0.67f,0.60f,0.42f,0.63f,0.41f,0.21f},507068u,0,24,6,0,48,8,1,25,0x314f4e47u},
/* Reed Choir */ {{0.64f,0.25f,0.41f,0.37f,0.50f,0.53f,0.06f,0.46f,0.42f,0.43f,0.72f,0.84f,0.18f,0.11f,0.19f,0.45f,0.56f,0.67f,0.59f,0.49f,0.55f,0.20f,0.55f,0.55f,0.08f,0.68f,0.11f,0.31f,0.32f,0.41f,0.46f,0.31f,0.27f,0.53f,0.52f,0.22f},524905u,0,30,6,0,35,5,1,26,0x314f4e47u},
/* Oort Larva */ {{0.09f,0.36f,0.21f,0.84f,0.87f,0.50f,0.07f,0.77f,0.49f,0.26f,0.55f,0.79f,0.16f,0.46f,0.27f,0.27f,0.48f,0.37f,0.51f,0.34f,0.49f,0.11f,0.38f,0.69f,0.19f,0.72f,0.18f,0.48f,0.57f,0.59f,0.54f,0.32f,0.34f,0.51f,0.53f,0.48f},542742u,0,39,6,0,39,9,1,27,0x314f4e47u},
/* Solar Thread */ {{0.67f,0.87f,0.32f,0.13f,0.50f,0.56f,0.03f,0.30f,0.50f,0.07f,0.34f,0.68f,0.19f,0.17f,0.25f,0.24f,0.41f,0.69f,0.36f,0.11f,0.41f,0.35f,0.35f,0.79f,0.04f,0.11f,0.15f,0.13f,0.26f,0.32f,0.34f,0.17f,0.26f,0.46f,0.48f,0.12f},560579u,0,24,6,12,30,1,1,28,0x314f4e47u},
/* Honeywire */ {{0.84f,0.41f,0.44f,0.28f,0.00f,0.53f,0.03f,0.47f,0.47f,0.14f,0.52f,0.67f,0.24f,0.15f,0.14f,0.22f,0.44f,0.58f,0.46f,0.19f,0.44f,0.22f,0.43f,0.73f,0.07f,0.31f,0.12f,0.16f,0.37f,0.24f,0.39f,0.13f,0.27f,0.46f,0.47f,0.14f},578416u,0,26,6,12,32,3,1,29,0x314f4e47u},
/* Veil Choir */ {{0.550f,0.330f,0.280f,0.150f,0.750f,0.490f,0.020f,0.560f,0.380f,0.390f,0.760f,0.570f,0.130f,0.060f,0.230f,0.670f,0.690f,0.800f,0.710f,0.730f,0.810f,0.330f,0.680f,0.410f,0.030f,0.840f,0.095f,0.480f,0.430f,0.160f,0.530f,0.550f,0.440f,0.570f,0.380f,0.160f},397321u,0,26,6,0,39,2,1,30,0x314f4e47u},
/* Twin Ice */ {{0.010f,0.140f,0.480f,0.290f,0.500f,0.680f,0.010f,0.380f,0.620f,0.080f,0.280f,0.720f,0.050f,0.010f,0.090f,0.070f,0.590f,0.080f,0.640f,0.030f,0.500f,0.190f,0.550f,0.520f,0.030f,0.150f,0.020f,0.130f,0.150f,0.360f,0.230f,0.200f,0.350f,0.490f,0.730f,0.440f},397448u,0,17,6,0,32,7,1,31,0x314f4e47u},
/* Pale Vapor */ {{0.180f,0.750f,0.280f,0.210f,0.000f,0.460f,0.090f,0.330f,0.340f,0.190f,0.560f,0.660f,0.160f,0.130f,0.060f,0.800f,0.710f,0.890f,0.810f,0.840f,0.680f,0.430f,0.750f,0.360f,0.090f,0.950f,0.140f,0.540f,0.790f,0.230f,0.710f,0.730f,0.420f,0.660f,0.240f,0.370f},397575u,0,29,6,0,46,1,1,32,0x314f4e47u},
/* Ion Fang */ {{0.240f,0.070f,0.170f,0.940f,0.750f,0.510f,0.010f,0.780f,0.480f,0.070f,0.450f,0.760f,0.330f,0.560f,0.190f,0.130f,0.430f,0.610f,0.380f,0.080f,0.350f,0.280f,0.380f,0.620f,0.130f,0.380f,0.050f,0.220f,0.250f,0.330f,0.210f,0.110f,0.180f,0.300f,0.670f,0.090f},397702u,0,28,6,7,21,9,1,33,0x314f4e47u}
};
int migrate(Seed *out,const Legacy *old){
 if(old->slot>=42||old->tag!=first.tag)return 0;
 Seed s;for(unsigned j=0;j<sizeof s;j++)((uint8_t*)&s)[j]=0;
 for(int i=0;i<48;i++)s.g[i]=i<36?old->g[i]:.5f;
 s.salt=old->salt;s.grow=old->grow;s.mutate=old->mutate;s.poly=old->poly;s.glide=old->glide;
 s.space=old->space;s.branch=old->branch;s.mode=old->mode;s.slot=old->slot;
 s.version=3;s.tag=0x334f4e47u;
 if(!valid(&s))return 0;
 *out=s;return 1;
}
int migrate2(Seed *out,const Aether *old){
 Seed s;for(unsigned i=0;i<sizeof s;i++)((uint8_t*)&s)[i]=0;
 for(unsigned i=0;i<216;i++)((uint8_t*)&s)[i]=old->bytes[i];
 if(s.version!=2||s.tag!=0x324f4e47u||s.slot>=42||s.reserved)return 0;
 s.tag=0x334f4e47u;s.version=3;
 if(!valid(&s))return 0;
 *out=s;return 1;
}
static const Seed aether[8]={
 /* Silk Halo */ {
  {0.080f,0.360f,0.240f,0.120f,0.625f,0.520f,0.030f,0.270f,
   0.460f,0.140f,0.210f,0.320f,0.050f,0.040f,0.100f,
   0.800f,0.720f,0.810f,0.760f,0.680f,0.840f,0.540f,0.740f,
   0.400f,0.000f,0.360f,0.040f,0.210f,
   0.560f,0.260f,0.740f,0.610f,0.560f,0.690f,0.460f,0.460f,
   0.500f,0.670f,0.350f,0.530f,0.330f,0.680f,0.550f,0.660f,
   0.840f,0.500f,0.400f,0.690f},
  820423u,0,19,6,0,52,2,1,34,0x334f4e47u,{0},3,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
 /* Lumen Harp */ {
  {0.360f,0.020f,0.270f,0.570f,1.000f,0.510f,0.080f,0.880f,
   0.490f,0.080f,0.360f,0.810f,0.120f,0.140f,0.110f,
   0.010f,0.560f,0.060f,0.690f,0.010f,0.340f,0.100f,0.350f,
   0.480f,0.020f,0.110f,0.030f,0.080f,
   0.220f,0.270f,0.260f,0.360f,0.480f,0.480f,0.670f,0.150f,
   0.500f,0.560f,0.420f,0.850f,0.250f,0.220f,0.870f,0.830f,
   0.670f,0.500f,0.530f,0.760f},
  821804u,0,26,6,0,29,6,1,35,0x334f4e47u,{0},3,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
 /* Vowel Mist */ {
  {0.820f,0.440f,0.360f,0.350f,0.500f,0.450f,0.120f,0.270f,
   0.340f,0.470f,0.830f,0.700f,0.260f,0.070f,0.050f,
   0.540f,0.570f,0.750f,0.600f,0.700f,0.520f,0.430f,0.370f,
   0.560f,0.020f,0.940f,0.080f,0.370f,
   0.340f,0.360f,0.630f,0.410f,0.430f,0.590f,0.260f,0.240f,
   0.500f,0.340f,0.830f,0.620f,0.600f,0.850f,0.770f,0.430f,
   0.800f,0.500f,0.490f,0.540f},
  823185u,0,32,6,2,36,10,1,36,0x334f4e47u,{0},3,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
 /* Quasar Reed */ {
  {0.110f,0.260f,0.340f,0.810f,0.830f,0.520f,0.090f,0.500f,
   0.550f,0.270f,0.530f,0.360f,0.220f,0.430f,0.180f,
   0.310f,0.560f,0.630f,0.440f,0.270f,0.440f,0.120f,0.290f,
   0.760f,0.230f,0.520f,0.150f,0.360f,
   0.490f,0.340f,0.460f,0.600f,0.290f,0.460f,0.570f,0.160f,
   0.500f,0.780f,0.690f,0.570f,0.810f,0.700f,0.420f,0.640f,
   0.750f,0.500f,0.460f,0.650f},
  824566u,0,30,6,6,31,9,1,37,0x334f4e47u,{0},3,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
 /* Alloy Wing */ {
  {0.460f,0.540f,0.170f,0.900f,0.910f,0.490f,0.060f,0.740f,
   0.600f,0.170f,0.380f,0.570f,0.290f,0.380f,0.210f,
   0.080f,0.390f,0.510f,0.450f,0.010f,0.390f,0.240f,0.280f,
   0.630f,0.160f,0.270f,0.030f,0.160f,
   0.190f,0.460f,0.320f,0.440f,0.390f,0.510f,0.640f,0.130f,
   0.500f,0.530f,0.710f,0.730f,0.640f,0.310f,0.800f,0.710f,
   0.610f,0.500f,0.470f,0.850f},
  825947u,0,22,6,4,26,4,1,38,0x334f4e47u,{0},3,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
 /* Razor Bloom */ {
  {0.900f,0.720f,0.380f,0.460f,0.750f,0.570f,0.040f,0.740f,
   0.480f,0.040f,0.530f,0.800f,0.530f,0.540f,0.150f,
   0.100f,0.450f,0.700f,0.310f,0.110f,0.480f,0.160f,0.310f,
   0.810f,0.110f,0.170f,0.090f,0.200f,
   0.280f,0.400f,0.310f,0.280f,0.280f,0.410f,0.580f,0.060f,
   0.500f,0.450f,0.600f,0.740f,0.360f,0.620f,0.640f,0.850f,
   0.550f,0.500f,0.420f,0.780f},
  827328u,0,28,6,13,18,11,1,39,0x334f4e47u,{0},3,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
 /* Coil Bass */ {
  {0.680f,0.040f,0.560f,0.180f,0.000f,0.500f,0.045f,0.510f,
   0.310f,0.030f,0.610f,0.880f,0.230f,0.180f,0.120f,
   0.040f,0.400f,0.700f,0.240f,0.020f,0.420f,0.100f,0.180f,
   0.570f,0.060f,0.280f,0.010f,0.040f,
   0.140f,0.320f,0.160f,0.160f,0.100f,0.270f,0.350f,0.000f,
   0.500f,0.370f,0.520f,0.850f,0.710f,0.510f,0.720f,0.950f,
   0.310f,0.500f,0.700f,0.390f},
  828709u,0,21,6,18,10,1,1,40,0x334f4e47u,{0},3,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
 /* Night Tide */ {
  {0.390f,0.900f,0.290f,0.230f,0.500f,0.420f,0.010f,0.240f,
   0.410f,0.210f,0.410f,0.670f,0.160f,0.210f,0.040f,
   0.590f,0.580f,0.760f,0.730f,0.570f,0.690f,0.240f,0.420f,
   0.700f,0.400f,0.880f,0.055f,0.870f,
   0.630f,0.250f,0.690f,0.440f,0.330f,0.670f,0.470f,0.170f,
   0.500f,0.820f,0.200f,0.340f,0.730f,0.550f,0.290f,0.430f,
   0.930f,0.500f,0.400f,0.390f},
  830090u,0,25,6,0,40,0,1,41,0x334f4e47u,{0},3,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
};
#include "drift.h"
#include "atlas.h"
int factory_seed(Seed *out,unsigned index){
 if(index>=18){
  if(index>=FACTORIES)return 0;
  const uint8_t *row=atlas[index-18];
  Seed t;for(unsigned i=0;i<sizeof t;i++)((uint8_t*)&t)[i]=0;
  for(unsigned i=0;i<48;i++)t.g[i]=(float)row[i]*.01f;
  for(unsigned i=0;i<16;i++)((uint8_t *)&t)[216+i]=row[i+48];
  t.salt=0x11344ab1u+0x9e3779b9u*index;
  t.mutate=row[64];t.glide=row[65];t.space=row[66];t.poly=6;
  t.mode=1;t.branch=index%12;t.slot=index+SLOTS;t.tag=0x334f4e47u;t.version=3;
  *out=t;return 1;
 }
#ifdef DRIFT_BANK
 // Factory variants use the matching Aether sound families, with exactly
 // the same bank size, names and UI. The original edition omits this define.
 static const uint8_t variants[]={0,2,9,7,11,14};
 for(unsigned i=0;i<6;i++)if(index==variants[i]){index=18+i;break;}
#endif
 if(index<10)return migrate(out,sounds+index);
 else if(index<18)*out=aether[index-10];
 else if(index<24)*out=drift_bank[index-18];
 else return 0;
 return 1;
}
void factory(unsigned index){if(factory_seed(&draft,index))publish();}
void edit_gene(unsigned i,int v){
 if(i>=48)return;
 if(v<0)draft.locks[i>>3]^=1u<<(i&7);
 else draft.g[i]=clip(v*.001f,0,1);
 publish();
}
void genetics(void){factory(0);}
void reroll(void){rnd(&draft.salt);publish();}
void plant(void){
 if(!draft.grow)return;
 const float *child=plants[live].child[draft.branch];
 const float t=draft.grow*.01f;
 for(int i=0;i<48;i++)if(!locked(&draft,i))draft.g[i]=lerp(draft.g[i],child[i],t);
 // Keep the audible branch's motion/noise phase for future attacks. Reseed
 // mutation separately. Skip zero, which is an invalid xorshift state.
 unsigned key=voice_seed(&draft)+draft.branch*31337u;
 unsigned e=epoch_of(&draft),salt;
 do{e=e==7?1:e+1;salt=key+e*0x9e3779b9u;}while(!salt||salt==draft.salt);
 uint8_t d[3];for(unsigned i=0;i<3;i++)d[i]=depth(&draft,i);
 for(unsigned i=0;i<3;i++)offsets(&draft)[i]=d[i]|(((e>>i)&1)<<7);
 draft.salt=salt;draft.grow=0;draft.branch=0;
 publish_as(1);
}


