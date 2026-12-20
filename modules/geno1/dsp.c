// SPDX-License-Identifier: GPL-3.0-only
#include "dsp.h"
#define INL static inline __attribute__((always_inline))
#define RATE 44100.f
#define UNIT 4294967296.f
#define Q 64u
typedef struct {unsigned id,key,vel,b;} Msg;
static Msg queue[Q];
static volatile unsigned head,read_pos,panic_request;
volatile uint32_t activity,display_mask,busy_ticks,peak_ticks,events_lost,tail;
#ifndef PORTABLE
extern uint32_t (*clock_fn)(void);
#endif
void enqueue(unsigned id,unsigned key,unsigned vel,unsigned branch){
 unsigned w=head;
 if(w-read_pos>=Q){events_lost++;panic_request=1;return;}
 queue[w&(Q-1)]=(Msg){id,key,vel,branch};FENCE();head=w+1;
}
void silence(void){panic_request=1;}
typedef struct {float y; unsigned stage;} Env;
typedef struct {
 unsigned id,key,b,age,pa,pb,pn,rng;int gate;
 Env amp,filter;
 float gain,hz,prev,noise,burst,low,band,g[48];
 Seed start;
 float child[48],seconds,orbit,phase,drift_phase,lane;
 float rc[4],rs[4],re[4],im[4];
 float blend_now,fm_now,cut_now;
 unsigned sculpted,family,last_salt,fixed;float start_macro[2];
} Voice;
static Voice voice[6];
static float notes[128],wave[8][4*257],shape[1025],det[257];
static unsigned serial,write_at;
static float chorus[4096],lines[4][2048],shift[2048],damp[4],swell,lfo,clock_phase,wet_prev,fx[8],last_pitch;
#include "sine.h"
void engine_init(void){
 float hz=8.175799f;
 for(int i=0;i<128;i++){notes[i]=hz;hz*=1.0594631f;}
 // Mip levels cap partials at 1,2,...,128. Build in RAM once, outside render.
 for(int j=0;j<=256;j++){
  float tri=0,saw=0,square=0;
  int harmonic=1;
  for(int m=0;m<8;m++){
   for(;harmonic<=(1<<m);harmonic++){
    float s=sin256[(j*harmonic)&255],v=s/harmonic;
    saw+=.55f*v;
    if(harmonic&1){tri+=((harmonic&2)?-.81057f:.81057f)*v/harmonic;square+=1.12f*v;}
   }
   float *base=wave[m];base[j]=sin256[j&255];wave[m][1*257+j]=tri;wave[m][2*257+j]=saw;wave[m][3*257+j]=square;
  }
  det[j]=1.f+((float)j-128.f)*.00024f;
 }
 for(int i=0;i<=1024;i++){
  float x=3.f*i/1024.f;shape[i]=x*(27.f+x*x)/(27.f+9.f*x*x);
 }
 for(int i=0;i<6;i++){voice[i].gate=0;voice[i].amp.y=0;}
 head=read_pos=panic_request=0;activity=busy_ticks=peak_ticks=tail=events_lost=0;
}
INL float mag(float x){return x<0?-x:x;}
INL float sat(float x){float p=clip(mag(x)*341.33333f,0,1023.9999f);int i=(int)p;float y=lerp(shape[i],shape[i+1],p-i);return x<0?-y:y;}
INL float exp_time(float x,float a){ // approx. a*2^(10x)
 float t=10*x;unsigned i=(unsigned)t;t-=i;return (float)(1u<<i)*a*(1+t*(.665f+.335f*t));
}
INL float step_env(Env *e,int gate,float a,float d,float s,float r){
 float y=e->y;
 if(!gate)y-=r;
 else if(!e->stage){y+=a;if(y>=1){y=1;e->stage=1;}}
 else y+=(s-y)*d;
 e->y=clip(y,0,1);return e->y;
}
INL float lookup(const float *w,unsigned p,float blend){
 unsigned i=p>>24;float x=(float)((p>>8)&65535u)*(1.f/65536.f);
 return lerp(lerp(w[i],w[i+1],x),lerp(w[i+257],w[i+258],x),blend);
}
INL const float *osc(float hz,float *morph){
 int m=0,k=(int)(*morph*2.9999f);*morph=*morph*2.9999f-k;
 while(hz<9900.f&&m<7){hz+=hz;m++;}
 return wave[m]+k*257;
}
#include "motion.h"
INL void event(Msg e,unsigned limit,const Garden *p){
 // A held arpeggio can outlive Plant. Discard its stale Keys branch on attack.
 const PartSound *part=0;
 if(e.b>=12&&e.b<18){part=&part_sounds[(e.b-12)>>1][(e.b-12)&1];e.b=0;}
 const Seed *seed=part?&part->seed:&p->seed;
 if(!part&&seed->mode&&p->voice_seed!=seed->salt)e.b=seed->branch;
 unsigned pick=0;
 if(!e.vel){for(int i=0;i<6;i++)if(voice[i].id==e.id)voice[i].gate=0;return;}
 unsigned best=~0u;
 for(unsigned i=0;i<limit;i++){
  Voice *v=voice+i;
  unsigned score=v->gate?(v->id==e.id?0:0x40000000u+v->age):1+(unsigned)(v->amp.y*4096);
  if(score<best){best=score;pick=i;}
 }
 Voice *v=voice+pick;
 unsigned family=part?seed->salt:p->family;
 int legato=(v->gate&&v->id==e.id&&seed->glide&&family==v->family&&v->fixed==!!part);
 v->fixed=!!part;
 v->id=e.id;v->key=e.key;v->b=e.b;v->age=++serial;v->gate=1;
 v->amp.stage=v->filter.stage=0;
 v->hz=last_pitch?last_pitch:notes[e.key];last_pitch=notes[e.key];
 v->gain=e.vel*(1.f/127.f);v->burst=1;v->rng=serial|1u;
 v->family=family;v->last_salt=seed->salt;
 v->sculpted=seed->motion||seed->model;
 if(v->sculpted||part){
  // Explicit word loops avoid hidden flash memcpy calls inside the audio callback.
  const Seed *s=seed;
  for(unsigned j=0;j<sizeof(Seed);j++)((uint8_t*)&v->start)[j]=((const uint8_t*)s)[j];
  if(!part)for(unsigned j=0;j<48;j++)v->child[j]=p->child[e.b][j];
  const float *macro=part?part->macro:p->macro;
  v->start_macro[0]=macro[0];v->start_macro[1]=macro[1];
  if(v->sculpted)v->rng=((part?part->voice_seed:p->voice_seed)+e.b*31337u+e.key*691u)|1u;
  v->drift_phase=(rnd(&v->rng)>>8)*(1.f/16777216.f);
  v->seconds=v->orbit=v->lane=0;
  if(!legato){
   v->pa=v->pb=v->pn=0;v->phase=0;
   v->noise=0;v->low=v->band=0;
  }
  if(s->model)excite(v,s);
 }
}
INL float tap(float *buf,unsigned at,float delay,unsigned mask){
 unsigned i=(unsigned)delay;
 return lerp(buf[(at-i)&mask],buf[(at-i-1)&mask],delay-(float)i);
}
static float mix[256];
static RT __attribute__((noinline)) void voice_block(Voice *v,const Garden *p,float grow,float glide,unsigned count,float motion){
 const Seed *s=&p->seed;
 int held_patch=v->fixed||(v->sculpted&&(v->family!=p->family||v->start.motion!=s->motion||v->start.model!=s->model));
 if(held_patch){s=&v->start;grow=v->fixed?0.f:s->grow*.01f;glide=s->glide*.01f;}
 // Keep phase, envelope and live filtering running across Plant. Only move
 // the old branch reference after publication, on the audio thread.
 if(!held_patch&&v->family==p->family&&v->last_salt!=s->salt){
  v->b=s->branch;v->last_salt=s->salt;
 }
 const float *macro=held_patch?v->start_macro:p->macro;
 const float *a=s->g,*b=v->fixed?a:held_patch?v->child:p->child[v->b];float *g=v->g;
 float smooth=v->amp.y==0?1.f:.25f;
 for(int j=0;j<48;j++)g[j]=lerp(g[j],lerp(a[j],b[j],grow),smooth);
 float blend=g[2],index=g[3],cut=g[8],carrier=g[0];
 int swept=v->sculpted&&s->motion;
 int body=v->sculpted&&s->model;
 if(swept){
  float dt=(float)count/RATE;
  float fade=ease((v->seconds-.01f*s->lfodelay)/(.012f+.01f*s->lfofade));
  if(v->fixed||!s->free_run){
   v->phase+=exp_time(g[23],.02f)*dt;
   if(v->phase>=1.f)v->phase-=1.f;
   motion=lerp(unit_sine(v->phase),v->phase<.5f?1.f:-1.f,g[24]);
  }
  motion*=fade;
  float q=motion_level(v,s,dt);
  if(!locked(s,2))blend=route(blend,s->blend,q,.71f);
  if(!locked(s,3))index=route(index,s->fm,q,.73f);
  if(!locked(s,8))cut=route(cut,s->cut,q,.32f);
  if(!locked(s,0))carrier=route(carrier,s->wave,q,.78f);
 }else if(body){motion=0;v->seconds+=(float)count/RATE;}
 else if(v->fixed){
  v->phase+=exp_time(g[23],.02f)*((float)count/RATE);
  if(v->phase>=1.f)v->phase-=1.f;
  motion=lerp(unit_sine(v->phase),v->phase<.5f?1.f:-1.f,g[24]);
 }
 float note=notes[v->key];
 v->hz=glide<=0?note:v->hz+(note-v->hz)*(.0058f/(.0058f+glide*glide*.38f));
 float ha=v->hz*(1.f+motion*g[26]*.018f);
 ha*=1.f+(g[36]-.5f)*.06f;
 float ratio=g[4]*2.f;
 ratio=ratio<1?.5f+.5f*ratio:1+(ratio-1)*2;
 float hb=clip(ha*ratio*det[(int)(g[5]*256)],2,16700);
 float ma=clip(carrier+motion*(g[37]-.5f),0,1),mb=clip(g[1]+motion*(g[38]-.5f),0,1);
 float fm=index*index*(.45f+macro[0]*.2f);
 fm*=1.f+(g[39]-.5f)*(v->gain*2.f-1.f);
 float reverse=(.32f+(g[40]-.5f)*.55f),burst=.9979f+(g[41]-.5f)*.0038f;
 const float *wa=osc(ha*(1.f+fm),&ma),*wb=osc(hb*(1.f+fm*.4f),&mb);
 float ia=ha*(UNIT/RATE),ib=hb*(UNIT/RATE);
 unsigned in=(unsigned)(clip(ha*(1+g[7]*5),1,21000)*(UNIT/RATE));
 float attack=1.f/exp_time(g[15],60),decay=1.f/exp_time(g[16],150),release=1.f/exp_time(g[18],145);
 float fa=1.f/exp_time(g[19],52),fd=1.f/exp_time(g[20],145),fr=1.f/exp_time(g[22],155);
 float freq=exp_time(cut,.006f)*(1+.22f*macro[1]+.45f*motion*g[25]);
 freq*=clip(1.f+(g[42]-.5f)*((float)v->key-60.f)*.042f+(g[43]-.5f)*(v->gain*2-1),.25f,2.f);
 float mode=g[9]*2,lp=clip(1-mode,0,1),hp=clip(mode-1,0,1),bp=1-lp-hp;
 float resonance=1.34f-1.21f*g[10],drive=1+g[12]*3,asym=g[14]*.45f,offset=sat(asym);
 float fold=g[13],gn=v->gain*(.95f+g[27]*motion*.17f)*.125f;
 float d_blend=0,d_fm=0,d_cut=0;
 if(swept){
  if(v->seconds>1.01f*count/RATE){
   float n=1.f/count;
   d_blend=(blend-v->blend_now)*n;d_fm=(fm-v->fm_now)*n;d_cut=(freq-v->cut_now)*n;
   float a0=blend,b0=fm,c0=freq;blend=v->blend_now;fm=v->fm_now;freq=v->cut_now;
   v->blend_now=a0;v->fm_now=b0;v->cut_now=c0;
  }else {v->blend_now=blend;v->fm_now=fm;v->cut_now=freq;}
 }
 float f=0;
 for(unsigned i=0;i<count;i++){
  float amp=step_env(&v->amp,v->gate,attack,decay,g[17],release);
  float env=step_env(&v->filter,v->gate,fa,fd,g[21],fr);
  if(!(i&7))f=clip(freq*(.46f+env*g[11]*3.f),.003f,.71f);
  float dry;
  if(body)dry=ring_sample(v);
  else{
  float x=lookup(wa,v->pa,ma),y=lookup(wb,v->pb,mb);
  v->pa+=(unsigned)(ia*(1+y*fm));v->pb+=(unsigned)(ib*(1+x*fm*reverse));
  v->pn+=in;if(v->pn<in)v->noise=(float)(rnd(&v->rng)>>8)*(1.f/8388608.f)-1.f;
  dry=lerp(x,y,blend)+g[6]*v->noise*v->burst;v->burst*=burst;
  if(swept){blend+=d_blend;fm+=d_fm;freq+=d_cut;}
  }
  v->low+=f*v->band;float h=dry-v->low-resonance*v->band;
  v->band+=f*h;
  float t=(v->low*lp+v->band*bp+h*hp)*drive;
  float z=clip(t,-3,3);z=2*clip(z,-1,1)-z;
  mix[i]+=gn*amp*(sat(lerp(t,z,fold)+asym)-offset);
 }
}
static float tone[4],loL,loR,hiL,hiR;
static RT __attribute__((noinline)) void effect(int32_t *out,unsigned n,float space,int sounding){
 float width=tone[0],pan=tone[1],bass=tone[2],air=tone[3];
 unsigned j=write_at;
 float peak=0;
 for(unsigned i=0;i<n;i++,j++){
  float s=mix[i];mix[i]=0;
  clock_phase+=.000004f+fx[1]*.000025f;if(clock_phase>=1)clock_phase-=1;
  float mod=wave[0][(int)(clock_phase*256)]*fx[0]*85;
  chorus[j&4095]=s;
  float left=tap(chorus,j,780+mod,4095),right=tap(chorus,j,1100-mod,4095);
  // Four incommensurate lines, orthogonal scattering. Two cross-faded delay ramps
  // decrease by one sample per sample, providing an octave-up shimmer return.
  unsigned ph=j&1023u;
  float fade=mag((float)ph-512.f)*(1.f/512.f);
  float up=lerp(shift[(j+ph-1024)&2047],shift[(j+(ph^512u)-1024)&2047],fade);
  float k=.16f+fx[6]*.68f;
  damp[0]+=k*(lines[0][(j-1373)&2047]-damp[0]);damp[1]+=k*(lines[1][(j-1579)&2047]-damp[1]);
  damp[2]+=k*(lines[2][(j-1801)&2047]-damp[2]);damp[3]+=k*(lines[3][(j-2029)&2047]-damp[3]);
  float a=damp[0],b=damp[1],c=damp[2],d=damp[3];
  shift[j&2047]=(a+c)*.5f;
  float sum=(a+b+c+d)*.5f,fb=.45f+fx[5]*.39f;
  float src=.42f*(s+.2f*(left+right))+.12f*fx[7]*up;
  lines[0][j&2047]=src+(a-sum)*fb;lines[1][j&2047]=-src+(b-sum)*fb;
  lines[2][j&2047]=src+(c-sum)*fb;lines[3][j&2047]=src+(d-sum)*fb;
  swell+=((sounding?1.f:0.f)-swell)*(sounding?.000035f+.0015f*(1-fx[3])*(1-fx[3]):.000016f);
  float wet=space*(.18f+fx[4]*.78f)*(.28f+.72f*swell),chor=.45f*fx[2];
  float l=s+left*chor+(a-b)*wet,r=s+right*chor+(c+d)*wet;
  float side=(l-r)*width;
  l=(l+side)*(1-pan);r=(r-side)*(1+pan);
  loL+=.027f*(l-loL);loR+=.027f*(r-loR);
  hiL+=.47f*(l-hiL);hiR+=.47f*(r-hiR);
  l+=bass*loL+air*(l-hiL);r+=bass*loR+air*(r-hiR);
  float e=mag(l)+mag(r);if(e>peak)peak=e;
  out[2*i]+=(int32_t)(sat(l)*32767);out[2*i+1]+=(int32_t)(sat(r)*32767);
 }
 write_at=j;wet_prev=wet_prev*.95f;if(peak>wet_prev)wet_prev=peak;
 tail=wet_prev>.001f;
}
// Publish only post-allocation gates. The screen task owns panel I/O.
volatile unsigned panel_notes[2][6],panel_frame;
RT void render(int32_t *out,uint32_t n){
#ifndef PORTABLE
 uint32_t begin=clock_fn();
#endif
 const Garden *p=&plants[live];FENCE();const Seed *s=&p->seed;
 unsigned limit=s->poly;
 if(panic_request){read_pos=head;panic_request=0;for(int i=0;i<6;i++)voice[i].gate=0;}
 while(read_pos!=head){Msg e=queue[read_pos&(Q-1)];read_pos++;event(e,limit,p);}
 float grow=s->grow*.01f;
 const float *b=p->child[s->branch];
 for(int i=0;i<8;i++)fx[i]+=.18f*(lerp(s->g[i+28],b[i+28],grow)-fx[i]);
 for(int i=0;i<4;i++)tone[i]+=.2f*((lerp(s->g[44+i],b[44+i],grow)-.5f)-tone[i]);
 float rate=lerp(s->g[23],b[23],grow),form=lerp(s->g[24],b[24],grow);
 lfo+=exp_time(rate,.02f)*((float)n/RATE);if(lfo>=1)lfo-=1;
 float motion=lerp(wave[0][(int)(lfo*256)],lfo<.5f?1.f:-1.f,form);
 unsigned mask=0,lights=0,next=panel_frame^1u;
 for(unsigned k=0;k<6;k++){
  Voice *v=voice+k;
  if(k>=limit)v->gate=0;
  panel_notes[next][k]=v->gate?v->key+1u:0;
  if(v->gate||v->amp.y>0){voice_block(v,p,grow,s->glide*.01f,n,motion);mask|=1u<<k;lights|=1u<<(8+(s->mode?v->key%12:v->b));}
 }
 FENCE();panel_frame=next;
 display_mask=lights|mask;activity=mask;effect(out,n,clip(s->space*.01f+.1f*p->macro[2],0,1),mask!=0);
#ifndef PORTABLE
 uint32_t ticks=clock_fn()-begin;busy_ticks=ticks;if(ticks>peak_ticks)peak_ticks=ticks;
#endif
}


