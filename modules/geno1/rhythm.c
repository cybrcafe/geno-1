// SPDX-License-Identifier: GPL-3.0-only
#include "rhythm.h"

enum { R_ARP=7, R_SEQ=8, NKEYS=16, NQUEUE=64, QUARTER=44100*60 };
#define CLOCK_ID 0xfffffffeu
volatile Rhythm rhythm;
unsigned arp_armed;
volatile unsigned seq_sound[3];
// Retain the last nonzero pitch of each muted step independent of length.
static uint8_t last_pitch[SEQ_CAPACITY];
typedef struct {unsigned id;uint8_t key,vel,branch;} Key;
typedef struct {unsigned n,revision,order;Key k[NKEYS];uint8_t plan[32][2];} Chord;
static Key keys[NKEYS],queue[NQUEUE];
static Chord snapshots[2];
static unsigned nkeys,ui_only,revision;
static unsigned seen_chord,last_id,last_order,last_key,last_index,last_desc;
static volatile unsigned selected,head,read_index,epoch,cancel_at,cancel;
// Only rhythm_render owns the clock and gate state.
static unsigned mode,seen,phase,advance,sounding,next_step,span;
// The interrupt never dereferences the flash-resident catalogue.
static uint8_t ratios[ARP_RATE_COUNT][2];

#include "composer.inc"
void rhythm_init(void){
 music_init();
 for(unsigned i=0;i<3;i++)seq_sound[i]=0;
 arp_armed=0;
 static const uint8_t first[]={60,67,0,70,63,0,65,58};
 for(unsigned i=0;i<ARP_RATE_COUNT;i++){
  ratios[i][0]=arp_ratios[i][0];ratios[i][1]=arp_ratios[i][1];
 }
 span=1;
 rhythm=(Rhythm){.bpm=120,.gate=70,.rate=ARP_DEFAULT_RATE,.length=8,.step=255};
 for(unsigned i=0;i<SEQ_CAPACITY;i++){
  unsigned v=i<8?first[i]:0;
  rhythm.notes[i]=v;
  last_pitch[i]=v?v:60;
 }
 index_parts();
 last_desc=last_id=last_key=last_order=last_index=seen_chord=revision=0;
 nkeys=ui_only=selected=head=read_index=epoch=cancel_at=cancel=0;
 snapshots[0].n=snapshots[1].n=0;
 mode=seen=phase=advance=sounding=next_step=0;
}
volatile Rhythm *rhythm_state(void){return &rhythm;}
uint8_t *rhythm_history(void){return last_pitch;}
void rhythm_ui(void){ui_only=1;}
unsigned rhythm_meter(void){return rhythm.step|((unsigned)rhythm.held<<8)|((unsigned)rhythm.pitch<<16);}
void rhythm_sync(unsigned packed){
 if(ui_only){rhythm.step=packed;rhythm.held=packed>>8;rhythm.pitch=packed>>16;}
}

// Panel and MIDI callbacks are the single producer. Publishing a sorted chord
// keeps sorting and key management out of the interrupt. Each key remembers
// its original velocity and Bulb branch. Equal pitches keep input order.
static void commit_chord(void){
 unsigned j=1-selected;
 Chord *c=&snapshots[j];
 c->n=nkeys;c->order=rhythm.order;c->revision=++revision;
 for(unsigned i=0;i<nkeys;i++){
  unsigned p=i;
  if(rhythm.order!=3)while(p&&c->k[p-1].key>keys[i].key){
   c->k[p]=c->k[p-1];p--;
  }
  c->k[p]=keys[i];
 }
 score_arp(c);FENCE();selected=j;
}
void rhythm_revoice(unsigned keys_mode,unsigned branch){
 for(unsigned i=0;i<nkeys;i++){
  unsigned id=keys[i].id;
  keys[i].branch=keys_mode?branch:(id<27?id:keys[i].key)%12;
 }
 commit_chord();
}
void rhythm_stop(void){
 arp_armed=0;
 rhythm.recording=rhythm.running=0;previewing=0;
 nkeys=0;commit_chord();epoch++;
 // Mark the cutoff so keys struck immediately after panic survive.
 cancel_at=head;FENCE();cancel=1;
}
void rhythm_direct(unsigned id,unsigned key,unsigned velocity,unsigned branch){
 if(ui_only||(id>=CLOCK_ID-2&&id<=CLOCK_ID)||key>=128||velocity>=128||branch>=12)return;
 unsigned w=head;
 if(w-read_index>=NQUEUE){events_lost++;rhythm_stop();return;}
 queue[w&(NQUEUE-1)]=(Key){id,key,velocity,branch};FENCE();head=w+1;
}
void rhythm_cursor(int delta){
 int length=rhythm.length;
 rhythm.cursor=(rhythm.cursor+length+delta%length)%length;
}
static void set_pitch(unsigned note){
 unsigned i=rhythm.cursor,l=lane,prev=owner[l][i];
 uint8_t *memo=memory_of(l);
 can_undo=0;
 int old=seq_note(l,i);
 if(prev!=i){parts.dur[l][prev]=i-prev;parts.dur[l][i]=1;}
 if(note)memo[i]=note;
 else if(old)memo[i]=old;
 if(l)parts.vel[l-1][i]=96;else step_velocity[i]=106;
 store_note(l,i,note);index_parts();
 if((prev!=i||parts.dur[l][i]>1)&&rhythm.running==R_SEQ&&!previewing&&rhythm.step<64&&prev<=rhythm.step&&i+parts.dur[l][i]>rhythm.step)cut[l]++;
}
void rhythm_toggle(void){
 int i=rhythm.cursor;
 int pitch=memory_of(lane)[i];
 set_pitch(owner[lane][i]==i&&seq_note(lane,i)?0:pitch?pitch:60);
}
static void enter(unsigned note){
 set_pitch(note);
 rhythm_cursor(1);
}
void rhythm_rest(void){enter(0);}
void rhythm_note(unsigned id,unsigned key,unsigned velocity,unsigned branch){
 if((id>=CLOCK_ID-2&&id<=CLOCK_ID)||key>=128||velocity>=128||branch>=12)return;
 unsigned p=0;
 while(p<nkeys&&keys[p].id!=id)p++;
 if(p<nkeys){
  for(unsigned i=p+1;i<nkeys;i++)keys[i-1]=keys[i];
  nkeys--;
 }
 if(velocity){
  if(rhythm.recording)enter(key?key:1);
  if(nkeys<NKEYS)keys[nkeys++]=(Key){id,key,velocity,branch};
 }
 commit_chord();
 if(rhythm.running!=R_ARP)rhythm_direct(id,key,velocity,branch);
 else if(!nkeys)epoch++;
}
void rhythm_play(int page){
 arp_armed=0;
 unsigned target=(page==R_ARP||page==R_SEQ)?(unsigned)page:0;
 if(target==rhythm.running)target=0;
 if(target==R_ARP){
  // A chord held before PLAY now belongs to the arp, not the dry keyboard.
  for(unsigned i=0;i<nkeys;i++)rhythm_direct(keys[i].id,0,0,0);
 }
 rhythm.recording=0;rhythm.running=target;
 if(target!=R_SEQ)previewing=0;
 // Starting already changes mode. Advance the restart epoch on stop only,
 // so a render interrupt between the two writes cannot retrigger the downbeat.
 if(!target)epoch++;
}
void rhythm_rec(void){
 arp_armed=0;
 rhythm.running=0;previewing=0;rhythm.recording^=1;epoch++;
}
static void adjust(volatile uint8_t *v,int delta,int low,int high){
 int val=*v;
 *v=delta<low-val?low:delta>high-val?high:val+delta;
}
void rhythm_knob(int page,int index,int delta){
 if(page!=R_ARP&&page!=R_SEQ)return;
 if(index==0)adjust(&rhythm.bpm,delta,45,220);
 if(index==2)adjust(&rhythm.gate,delta,10,95);
 if(page==R_ARP){
  if(index==1)adjust(&rhythm.rate,delta,0,ARP_RATE_COUNT-1);
  if(index==3){adjust(&rhythm.order,delta,0,ORDER_COUNT-1);commit_chord();}
 }else{
  if(index==1){can_undo=0;adjust(&rhythm.length,delta,1,SEQ_CAPACITY);rhythm_cursor(0);if(rhythm.running==R_SEQ)for(int l=0;l<3;l++)cut[l]++;}
  if(index==3){
   uint8_t pitch=seq_note(lane,owner[lane][rhythm.cursor]);
   adjust(&pitch,delta,0,127);
   set_pitch(pitch);
  }
 }
}

// A step takes QUARTER * beats / (BPM * steps) samples. The integer
// remainder survives each crossing. At 220 BPM the fastest step (13:1)
// lasts >925 frames, so a 256-frame block cannot skip a second crossing.
// Gates round to a block boundary with at least one sounding block.
// The interrupt is the sole writer of the original DSP's event queue.
RT void rhythm_render(int32_t *out,uint32_t count){
 if(cancel){
  FENCE();read_index=cancel_at;cancel=0;mode=sounding=0;
  rhythm.step=255;rhythm.held=rhythm.pitch=0;
  silence();render(out,count);return;
 }
 unsigned run=rhythm.running;
 const Chord *chord=&snapshots[selected];FENCE();
 unsigned held=run==R_ARP?chord->n:0;
 rhythm.held=held;
 if(run==R_ARP&&!held)run=0;
 unsigned request=jump;
 unsigned seek=run==R_SEQ&&request!=jump_seen;
 jump_seen=request;
 unsigned reset=run!=mode||seen!=epoch||seek;
 // The gate belongs to a physical press, even after sorting a changed chord.
 // Release a removed pitch on the next block without restarting the clock.
 int removed=0;
 if(!reset&&run==R_ARP&&seen_chord!=chord->revision){
  unsigned i=0,order=chord->order;
  while(i<held&&chord->k[i].id!=last_id)i++;
  removed=i==held;
  if(order!=last_order)next_step=0;
  else if(order>=PIN_RUSH){/* Keep phrase position across chord edits. */}
  else if(order==3)next_step=removed?last_index:i+1;
  else {
   unsigned desc=order==1||(order==2&&last_desc);
   if(removed){
    i=0;while(i<held&&chord->k[i].key<last_key)i++;
    if(order==1)next_step=held-i;
    else if(order==2&&desc)next_step=i?2*held-1-i:0;
    else next_step=(order==2&&i==held)?held:i;
   }else if(order==1)next_step=held-i;
   else if(order==2&&desc&&i)next_step=2*held-1-i;
   else next_step=i+1;
  }
  if(!removed){last_index=i;if(order<PIN_RUSH)rhythm.step=i;}
  else {rhythm.step=255;rhythm.pitch=0;}
  seen_chord=chord->revision;
 }
 unsigned rate=rhythm.rate;
 if(rate>=ARP_RATE_COUNT)rate=ARP_DEFAULT_RATE;
 unsigned beats=run==R_ARP?ratios[rate][0]:1u;
 unsigned steps=run==R_ARP?ratios[rate][1]:4u;
 // Preserve step progress on K2 changes, including an overdue boundary.
 // Largest intermediate is below (15*2646000+16*220*256)*15 < 2^30.
 if(!reset&&beats!=span)phase=phase*beats/span;
 span=beats;
 unsigned threshold=QUARTER*beats;
 unsigned gate_due=phase>=(QUARTER/100u)*beats*rhythm.gate;
 for(unsigned l=0;l<3;l++){
  unsigned rev=cut[l],cancel_gate=rev!=observed[l];observed[l]=rev;
  if((sounding&(1u<<l))&&(reset||removed||cancel_gate||(gate_due&&remaining[l]<=1))){
   enqueue(CLOCK_ID-l,0,0,0);sounding&=~(1u<<l);remaining[l]=held_tone[l]=0;
  }
 }
 if(reset){
  mode=run;seen=epoch;phase=0;next_step=seek?request&63:0;advance=1;
  rhythm.step=255;rhythm.pitch=0;
 }
 // Reserve three releases and three attacks in the 64-slot DSP queue.
 unsigned end=head,r=read_index;FENCE();
 if(end-r>58)end=r+58;
 for(;r!=end;r++){
  const Key *k=&queue[r&(NQUEUE-1)];
  enqueue(k->id,k->key,k->vel,k->branch);
 }
 FENCE();read_index=end;
 if(mode){
  if(advance||phase>=threshold){
   if(!advance)phase-=threshold;
   advance=0;
   unsigned step=next_step,note,vel,branch;
   if(mode==R_ARP){
    unsigned order=chord->order;
    if(order>=PIN_RUSH){
     step&=31;next_step=(step+1)&31;
     unsigned at=chord->plan[step][1];const Key *k=&chord->k[at];
     note=chord->plan[step][0];vel=note==255?0:k->vel;if(!vel)note=0;
     branch=k->branch;last_id=k->id;last_index=at;last_key=k->key;
     last_order=order;last_desc=0;seen_chord=chord->revision;
    }else{
    unsigned period=order==2&&held>1?2*held-2:held;
    if(step>=period)step=0;
    next_step=step+1;
    last_desc=order==2&&held>1&&step>=held-1;
    if(order==1)step=held-1-step;
    else if(step>=held)step=period-step;
    const Key *k=&chord->k[step];
    note=k->key;vel=k->vel;branch=k->branch;
    last_id=k->id;last_index=step;last_order=order;last_key=note;seen_chord=chord->revision;
    }
    if(vel){enqueue(CLOCK_ID,note,vel,branch);sounding=1;remaining[0]=1;}
   }else{
    const Phrase *p=previewing?&proposals[offer]:0;FENCE();
    unsigned n=p?p->length:rhythm.length;
    if(step>=n)step=0;
    next_step=step+1;
    const Parts *e=p?&p->parts:&parts;
    const Seed *s=&plants[live].seed;
    note=0;
    // A span of L uses L-1 whole steps and the chosen gate on its last step.
    // Each part has its own event ID, even when voices cross on one pitch.
    unsigned budget=s->poly?s->poly:1;
    for(unsigned l=0;l<3;l++){
     unsigned bit=1u<<l;
     if(sounding&bit){
      if(step&&remaining[l]>1&&budget){
       remaining[l]--;budget--;
       if(!note)note=held_tone[l];
       continue;
      }
      enqueue(CLOCK_ID-l,0,0,0);sounding&=~bit;held_tone[l]=remaining[l]=0;
     }
     if(!budget||(!p&&owner[l][step]!=step))continue;
     unsigned key=l?e->note[l-1][step]:p?p->pitch[step]:rhythm.notes[step];
     if(!key)continue;
     unsigned len=e->dur[l][step];
     if(!len)len=1;
     remaining[l]=len>n-step?n-step:len;
     vel=l?e->vel[l-1][step]:p?p->velocity[step]:step_velocity[step];
     branch=s->mode?s->branch:key%12;
     unsigned sound=seq_sound[l];
     if(sound&255u)branch=PART_EVENT+l*2+(sound>>8);
     enqueue(CLOCK_ID-l,key,vel,branch);sounding|=bit;budget--;held_tone[l]=key;
     if(!note)note=key;
    }
   }
   rhythm.step=step;rhythm.pitch=note;
  }
  phase+=count*rhythm.bpm*steps;
 }
 render(out,count);
}
