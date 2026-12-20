// SPDX-License-Identifier: GPL-3.0-only
// No sample or floating-point library reads. Wave[0] is created in RAM by engine_init.
// A pulse excites four complex pole pairs. Their radii stay strictly inside 1.
// The envelope and tone controls remain downstream of the resonant body.
INL float unit_sine(float turn){
 float f=turn*256.f;unsigned i=(unsigned)f;
 return lerp(wave[0][i&255u],wave[0][(i+1)&255u],f-i);
}
INL void excite(Voice *v,const Seed *s){
 float t=s->rise*(1.f/255.f),brightness=s->strike*(1.f/255.f);
 float material=s->material*(1.f/255.f),d=s->damping*(1.f/255.f);
 float base=notes[v->key]*(1.f+(s->g[36]-.5f)*.06f);
 for(unsigned j=0;j<4;j++){
  float r=1.f;
  if(s->model==1){ // A thin glass shell, nearly harmonic at the bottom.
   if(j==1)r=2.05f+.22f*t;
   if(j==2)r=3.77f+.79f*t;
   if(j==3)r=6.02f+1.05f*t;
  }else if(s->model==2){ // Stiff wire
   r=(1+j)*(1.f+.0028f*t*j*j);
  }else{ // Struck plate, with two coupled close partials.
   if(j==1)r=1.012f+.038f*t;
   if(j==2)r=2.38f+.6f*t;
   if(j==3)r=4.91f+1.1f*t;
  }
  float h=base*r,cycles=clip(h/RATE,.0001f,.448f);
  float cs=unit_sine(.25f+cycles),sn=unit_sine(cycles);
  // First-order inverse norm correction for linear interpolation loss.
  // The shortest decay time is still hundreds of audio samples.
  float loss=(.000028f+.00059f*d*d)*(1.f+j*(.10f+.85f*(1-material)))*(1.f+h*.000035f);
  float q=(1.5f-.5f*(cs*cs+sn*sn))*(1.f-clip(loss,.000028f,.009f));
  v->rc[j]=cs*q;v->rs[j]=sn*q;v->re[j]=0;
  float a=j?(.12f+.79f*brightness*(.25f+.75f*v->gain))/(1.f+.6f*j):.83f;
  if(j==1&&s->model==3)a*=.81f;
  if(j>0)a*=.26f+.86f*material;
  // Roll out upper modes rather than reflecting them across Nyquist.
  v->im[j]=a*clip((19800.f-h)/2400.f,0,1);
 }
}
INL float ring_sample(Voice *v){
 float value=0;
 for(unsigned j=0;j<4;j++){
  float x=v->re[j],y=v->im[j];
  v->re[j]=v->rc[j]*x+v->rs[j]*y;
  v->im[j]=v->rc[j]*y-v->rs[j]*x;
  value+=v->re[j];
 }
 return value;
}
INL float ease(float x){x=clip(x,0,1);return x*x*(3-2*x);}
// Non-repeating start transient, held orbit or a single opening sweep.
// State is clocked in seconds, independent of rendering quantum and key order.
INL float motion_level(Voice *v,const Seed *s,float dt){
 float age=v->seconds;v->seconds+=dt;
 if(!v->gate){
  v->lane*=1.f-clip(6.f*dt,0,1);
  return v->lane;
 }
 float t=age-.01f*s->delay,up=.025f+.02f*s->rise,down=.025f+.02f*s->settle;
 float shape=0;
 if(t>0){
  if(s->motion==2){
   v->orbit+=dt;if(v->orbit>=up+down)v->orbit-=up+down;
   t=v->orbit;
  }
  shape=t<up?ease(t/up):s->motion==1?1.f:1.f-ease((t-up)/down);
 }
 float drift=unit_sine(v->drift_phase);
 v->drift_phase+=dt*.193f;if(v->drift_phase>=1)v->drift_phase-=1;
 float key=clip(1.f-((float)v->key-60.f)*.0055f,.70f,1.17f);
 v->lane=clip((shape+shape*drift*(s->drift*.0017f))*key*(.24f+.83f*v->gain),0,1);
 return v->lane;
}
INL float route(float x,unsigned amount,float depth,float span){
 return clip(x+((float)amount-128.f)*(1.f/127.f)*depth*span,0,1);
}
