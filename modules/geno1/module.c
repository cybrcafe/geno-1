// SPDX-License-Identifier: GPL-3.0-only
#include "hb_module.h"
#include "dsp.h"
#include "screen.h"
#include "rhythm.h"
#include "catalogue.h"
int section13;
static int arp_jump;
static unsigned oct_press;
static uint8_t panel[41];
static const hb_host_t *H;
uint32_t (*clock_fn)(void);
static Seed bank[SLOTS],more[USERS-SLOTS],resume;
static int more_ok;
_Static_assert(sizeof more<=HB_BANK_MAX && TOTAL==128 && USERS<=32,"Atlas capacity");
static Aether aether_bank[SLOTS];
static Legacy legacy_bank[SLOTS];
_Static_assert(sizeof(Seed)<=240 && sizeof bank<=HB_BANK_MAX,"Dock persistence limits");
enum { AETHER_BANK=1, MOTION_BANK=2, EXTRA_BANK=3 };
static int settings_ok;
static int octave,has_old,bank_ok,confirm_slot=-1;
static uint32_t confirm_end;
enum { PREVIEW_ID=0x7fff };
static int view,cursor,inspect,saving,choice,audition,last_factory,last_user;
static int gesture,undo_ready,seq_grid;
enum { SEQ_MODIFIED=255 };
// An edit buffer per visited sound. PRESETS never writes a bank or stops a clock.
static Seed work[TOTAL];
static uint8_t edited[TOTAL];
static int dirty,return_view,return_inspect,return_grid,arp_focus;
static unsigned intro_started,intro_next;
static int intro;
volatile unsigned wake_draws,wake_last,wake_skip;
static void dismiss(void){
 if(intro){intro=0;wake_skip=H->ms()-intro_started+1;}
}
static void remember(void){
 if(dirty){work[draft.slot]=draft;edited[draft.slot]=1;}
}
enum { SEQ_HOLD_MS=450 };
static unsigned gesture_start;
static Seed previous;
static char readout[24];
static unsigned occupied,v2mask,oldmask;
static Seed before_preview;
static int playable(int i){
 return is_factory(i)||((occupied|v2mask|oldmask)&(1u<<user_id(i)))!=0;
}

static void end_preview(void);

static uint32_t rendered,update,last_ms,last_voices,notice_end,last_frame,last_motion;
static const char *notice;
// Only the display rewinds. The seed is committed once, on SEL release.
// These exported diagnostics are sampled from emulator RAM, never from audio.
enum { PLANT_MS=630 };
volatile unsigned plant_start_grow,plant_redraws,plant_elapsed_ms,plant_frame,plant_last_pose;
static const char planted[]="Planted";
static unsigned plant_start_ms;
static int planting;
static void cancel_plant(void){
 if(!planting)return;
 planting=0;plant_elapsed_ms=H->ms()-plant_start_ms;
 if(notice==planted)notice=0;
 update++;
}
static int clamp(int n,int a,int b){return n<a?a:n>b?b:n;}
static void tell(const char *msg){notice=msg;notice_end=H->ms()+1100;update++;}
static void glide_readout(void){
 int n=0,v=draft.glide;
 const char *title="Glide ";while(*title)readout[n++]=*title++;
 if(v>=100)readout[n++]='1';
 if(v>=10)readout[n++]='0'+v/10%10;
 readout[n++]='0'+v%10;readout[n++]='%';readout[n]=0;tell(readout);
}
static void press(unsigned id,unsigned key,unsigned vel,unsigned branch){
 if(vel){dismiss();end_preview();confirm_slot=-1;if(gesture==HB_BTN_EDIT||(view==GROW_VIEW&&gesture==HB_BTN_SEL))gesture=0;}
 if(vel&&!draft.mode){cancel_plant();dirty=1;draft.branch=branch;publish();}
 rhythm_note(id,key,vel,draft.branch);
 if(vel&&rhythm.recording)update++;
}
static void note(uint32_t ch,uint32_t key,uint32_t vel){
 if(key<128)press((ch+1)*128+key,key,vel,key%12);
}
static void cc(uint32_t ch,uint32_t num,uint32_t val){(void)ch;(void)val;if(num==123||num==120){gesture=0;rhythm_stop();update++;}}
// The browse cursor is separate from the playing patch. Only a successful
// recall or explicit save can change the slot associated with the patch.
static void end_preview(void){
 if(!audition)return;
 rhythm_direct(PREVIEW_ID,60,0,0);
 draft=before_preview;publish();audition=0;update++;
}
static void page(int page_id){
 if(previewing)rhythm_play(0);
 generator_page=shape_page=0;
 cancel_plant();end_preview();
 // Navigation can disarm step recording, but never edits notes.
 if(page_id==PRESET_VIEW&&view!=PRESET_VIEW){return_view=view;return_inspect=inspect;return_grid=seq_grid;}
 if(page_id!=SEQ_VIEW&&rhythm.recording)rhythm_rec();
 if(page_id==SEQ_VIEW)seq_grid=0;

 view=page_id;saving=0;gesture=0;confirm_slot=-1;notice=0;update++;
 if(view==PLAY_VIEW)inspect=-1;
 if(view==PRESET_VIEW){choice=draft.slot;section13=!is_factory(choice);}
}
static void back(void){
 int target=return_view;page(target);
 if(target==PLAY_VIEW)inspect=return_inspect;
 if(target==SEQ_VIEW)seq_grid=return_grid;
}
static void select_slot(int slot){
 end_preview();choice=slot;if(saving)section13=1;
 if(!is_factory(choice))last_user=choice;else last_factory=choice;
 notice=0;confirm_slot=-1;update++;
}
static void move_choice(int delta){
 select_slot(at_row(clamp(row_of(choice)+delta,0,section_size()-1)));
}
static void pick_section(int delta){
 section13=(section13+9+delta%9)%9;
 select_slot(!section13?last_factory:section13==1?last_user:at_row(0));
}
// SEL reads newest available. LFO explicitly reads the original primary
// bank, or Aether if the slot never had a v1 record. Never migrate in place.
static int read_slot(Seed *out,int slot,int old_only){
 if(is_factory(slot))return !old_only&&factory_seed(out,slot-SLOTS);
 unsigned bit=1u<<user_id(slot);
 if(!old_only&&(occupied&bit)){
  *out=slot<SLOTS?bank[slot]:more[slot-SLOTS-FACTORIES];out->slot=slot;return 1;
 }
 if(slot>=SLOTS)return 0;
 if((v2mask&bit)&&(!old_only||!(oldmask&bit))){
  if(!migrate2(out,aether_bank+slot))return 0;
 }else if(!(oldmask&bit)||!migrate(out,legacy_bank+slot))return 0;
 out->slot=slot;return 2;
}
static int recall(int slot,int old_only){
 Seed next;
 int result=read_slot(&next,slot,old_only);
 if(result){draft=next;publish();}
 return result;
}
static void part_sound_turn(int delta){
 unsigned previous=seq_sound[lane];
 int slot=(int)(previous&255u)-1;
 int i=slot<0?0:is_factory(slot)?1+slot-SLOTS:1+FACTORIES+user_id(slot);
 int n=1+FACTORIES;
 for(int u=0;u<USERS;u++)n+=playable(user_slot(u));
 int count=(delta<0?-delta:delta)%n,dir=delta<0?-1:1;
 if(!count)return;
 while(count){
  i=(i+TOTAL+1+dir)%(TOTAL+1);
  slot=!i?-1:i<=FACTORIES?SLOTS+i-1:user_slot(i-FACTORIES-1);
  if(slot<0||playable(slot))count--;
 }
 unsigned bank=(previous>>8)^1u;
 if(slot>=0){
  Seed next;
  if(!read_slot(&next,slot,0))return;
  part_sound_prepare(lane,bank,&next);
 }
 FENCE();seq_sound[lane]=(bank<<8)|(unsigned)(slot+1);
}
static void quick(int delta){
 // Keep the transport and mode, wrap factory 01..100 then occupied user slots.
 if(rhythm.recording){tell("REC / STOP FIRST");return;}
 int n=FACTORIES,p=draft.slot;
 for(int i=0;i<USERS;i++)n+=playable(user_slot(i));
 int dir=delta<0?-1:1,steps=(delta<0?-delta:delta)%n;
 if(!steps)return;
 while(steps){
  int i=is_factory(p)?p-SLOTS:user_id(p)+FACTORIES;
  i=(i+TOTAL+dir)%TOTAL;
  p=i<FACTORIES?i+SLOTS:user_slot(i-FACTORIES);
  if(playable(p))steps--;
 }
 remember();cancel_plant();end_preview();
 if(edited[p]){draft=work[p];publish();dirty=1;}
 else {if(!recall(p,0))return;dirty=0;}
 undo_ready=0;
 if(view==PLAY_VIEW)inspect=-1;
 if(!is_factory(p))last_user=p;else last_factory=p;
 // No stale chord, preview note, or synthetic key-down on a sound change.
 rhythm_revoice(draft.mode,draft.branch);
 patch_text(readout,&draft,dirty);tell(readout);
}
static void preview(void){
 if(audition)return;
 before_preview=draft;
 if(!recall(choice,0)){tell("Empty");return;}
 audition=1;notice=0;update++;
 rhythm_direct(PREVIEW_ID,60,100,draft.branch);
}
static void store_slot(int slot){
 if((unsigned)slot>=TOTAL||is_factory(slot))return;
 int ext=slot>=SLOTS;
 unsigned bit=1u<<user_id(slot);
 if(activity||tail){confirm_slot=-1;tell("Release");return;}
 if(!(ext?more_ok:bank_ok)){tell("No bank");return;}
 if(((occupied|v2mask|oldmask)&bit)&&(confirm_slot!=slot||(int32_t)(H->ms()-confirm_end)>=0)){
  confirm_slot=slot;confirm_end=H->ms()+1800;tell("Save again");notice_end=confirm_end;return;
 }
 confirm_slot=-1;
 Seed *rec=ext?more+(slot-SLOTS-FACTORIES):bank+slot;
 Seed old=*rec;*rec=draft;rec->slot=slot;
 if(H->bank_save_n(ext?EXTRA_BANK:MOTION_BANK,ext?more:bank,ext?sizeof more:sizeof bank)){
  *rec=old;tell("Save failed");return;
 }
 draft.slot=slot;occupied|=bit;dirty=0;edited[slot]=0;last_user=slot;
 // Rollback can load the same timbre using a v12-compatible settings ID.
 // Only restore the extended ID if every byte matches a valid extension record.
 if(settings_ok){resume=draft;if(ext)resume.slot-=FACTORIES;H->save(&resume,sizeof resume);}
 undo_ready=0;page(PLAY_VIEW);tell(settings_ok?"Saved":"Bank only");
}
static int wrap(int x,int n){x%=n;return x<0?x+n:x;}
static int performing(void){return view==PLAY_VIEW||view==GROW_VIEW;}
static int editing(void){return view==GENES_VIEW||view==SPACE_VIEW||view==ENV_VIEW||view==LFO_VIEW;}
static int rhythmic(void){return view==ARP_VIEW||view==SEQ_VIEW;}
static void snapshot(void){previous=draft;undo_ready=1;}
static void button_released(unsigned id){
 if(id==HB_BTN_PLAY)end_preview();
 if(gesture==SEQ_MODIFIED&&id==HB_BTN_SEQ){gesture=0;return;}
 if(!gesture||id!=(unsigned)gesture)return;
 unsigned held=H->ms()-gesture_start;gesture=0;
 if(generator_page&&id==HB_BTN_EDIT){
  if(held<SEQ_HOLD_MS){phrase_change(6,1);notice=0;update++;return;}
  if(!phrase_commit(0)){tell("STOP FIRST");return;}
  tell("APPLIED  /  SEL UNDO");return;
 }
 if(id==HB_BTN_SEL&&rhythmic()){
  if(held<SEQ_HOLD_MS)page(GROW_VIEW);
  else if(rhythm.recording)tell("STOP REC FIRST");
  else{notice=0;generator_page=view==SEQ_VIEW;shape_page=view==ARP_VIEW;update++;}
  return;
 }
 if(id==HB_BTN_SEQ&&view==SEQ_VIEW){
  // Decide on release so holding to switch views never writes a rest.
  int hold=held>=SEQ_HOLD_MS;
  if(rhythm.recording){
   if(hold)seq_grid^=1;else rhythm_rest();
  }else{
   if(hold)rhythm_toggle();else seq_grid^=1;
  }
  update++;return;
 }
 if(id==HB_BTN_ARP&&view==ARP_VIEW){
  if(held>=SEQ_HOLD_MS){
   if(rhythm.running==SEQ_VIEW){tell("STOP SEQ FIRST");return;}
   if(arp_armed)rhythm_play(0);
   else{if(rhythm.running!=ARP_VIEW)rhythm_play(ARP_VIEW);arp_armed=1;}
   notice=0;update++;
  }else if(arp_jump){
   int rate=rhythm.rate;
   int to=rate<ARP_FIRST_ODD?ARP_FIRST_ODD:ARP_DEFAULT_RATE;
   notice=0;arp_focus=1;rhythm_knob(ARP_VIEW,1,to-rate);update++;
  }
  return;
 }
 if(!performing())return;
 if(id==HB_BTN_PLAY){
  if(held>=650){cancel_plant();snapshot();dirty=1;reroll();tell("Reseed");}
  else{dirty=1;draft.mode^=1;publish();tell(draft.mode?"Keys":"Bulb");}
 }else if(id==HB_BTN_SEL&&view==GROW_VIEW){
  if(held>=650){
   cancel_plant();
   if(undo_ready){dirty=1;draft=previous;publish();undo_ready=0;tell("Undone");}
   else tell("No undo");
  }else if(draft.grow){
   // Repeated taps at zero must preserve both the current pose and Undo.
   snapshot();dirty=1;plant();
   plant_start_grow=previous.grow;
   plant_redraws=plant_elapsed_ms=plant_last_pose=0;
   plant_start_ms=H->ms();planting=1;
   notice=planted;notice_end=plant_start_ms+PLANT_MS;update++;
  }
 }
}
// The transport keeps its 40 stable rate IDs. The panel browses them in
// conventional note-value order and ALGORITHM jumps between musical groups.
static void arp_rate(int d){
 int pos=arp_pos(rhythm.rate);
 int target=arp_ordered[clamp(pos+d,0,ARP_RATE_COUNT-1)];
 rhythm_knob(ARP_VIEW,1,target-(int)rhythm.rate);
}
static void arp_bank(int d){
 int group=arp_group(rhythm.rate);
 int target=arp_first[wrap(group+d,ARP_BANKS)];
 arp_focus=1;rhythm_knob(ARP_VIEW,1,target-(int)rhythm.rate);
}
static void ui(uint32_t ev,int32_t arg){
 unsigned id=HB_EV_ID(ev),kind=HB_EV_KIND(ev);
 if(kind==HB_EV_BTN_UP){if(id<=HB_BTN_OCT_UP)oct_press&=~(1u<<id);button_released(id);return;}
 if(kind==HB_EV_BTN_DOWN||kind==HB_EV_KEY_DOWN||(kind==HB_EV_ENC&&arg))dismiss();
 if(kind==HB_EV_KEY_PRESSURE)return;
 if(!(kind==HB_EV_BTN_DOWN&&id==HB_BTN_SAVE))confirm_slot=-1;
 if((kind==HB_EV_KEY_DOWN||kind==HB_EV_KEY_UP)&&id<27){
  press(id,53+(int)id+octave*12,kind==HB_EV_KEY_UP?0:arg>0?(unsigned)clamp(arg,1,127):106,id%12);return;
 }
 // SEQ + encoder is a modifier. Consume its release even after many detents.
 if(view==SEQ_VIEW&&!generator_page&&!rhythm.recording&&kind==HB_EV_ENC&&
   (gesture==HB_BTN_SEQ||gesture==SEQ_MODIFIED)&&
   (id==HB_ENC_KNOB4||id==HB_ENC_KNOB3||id==HB_ENC_SELECT||id==HB_ENC_PRESETS)){
   gesture=SEQ_MODIFIED;notice=0;
   if(id==HB_ENC_PRESETS)part_sound_turn(clamp(arg,-4096,4096));
   else if(id==HB_ENC_KNOB4&&!seq_len(lane,rhythm.cursor))tell("ADD A NOTE FIRST");
   else seq_shift(id,clamp(arg,-4096,4096));
   update++;return;
 }
 // A different encoder or button cancels a pending tap/hold action.
 gesture=0;
 if(view==PRESET_VIEW&&kind==HB_EV_BTN_DOWN&&id==HB_BTN_PLAY){
  if(rhythm.running){rhythm_play(0);tell("STOPPED");}
  else if(!saving)preview();
  return;
 }
 int was_preview=audition;
 end_preview();
 if(was_preview&&kind==HB_EV_BTN_DOWN&&(id==HB_BTN_SEL||id==HB_BTN_SAVE||id==HB_BTN_ENV||id==HB_BTN_LFO))return;
 if(kind==HB_EV_ENC){
  if(!arg)return;
  int delta=clamp(arg,-4096,4096);
  if(id==HB_ENC_PRESETS){
   if(view==PRESET_VIEW)move_choice(delta);
   else quick(delta);
   return;
  }
  if(generator_page||shape_page){
   if(id<=HB_ENC_KNOB4){notice=0;
    if(generator_page)phrase_change(id,delta);else shape_change(id,delta);
    update++;
   }
   return;
  }
  if(view==PRESET_VIEW){
   if(id==HB_ENC_SELECT)move_choice(delta);
   else if(id==HB_ENC_ALGORITHM&&!saving)pick_section(delta);
   return;
  }
  if(rhythmic()){
   notice=0;
   if(view==ARP_VIEW){
    if(id==HB_ENC_ALGORITHM)arp_bank(delta);
    else if(id==HB_ENC_SELECT)arp_focus=wrap(arp_focus+delta,4);
    else if(id>=HB_ENC_KNOB1&&id<=HB_ENC_KNOB4){
     arp_focus=(int)id-HB_ENC_KNOB1;
     if(arp_focus==1)arp_rate(delta);
     else rhythm_knob(view,arp_focus,delta);
    }
   }else if(id>=HB_ENC_KNOB1&&id<=HB_ENC_KNOB4)rhythm_knob(view,id-HB_ENC_KNOB1,delta);
   else if(view==SEQ_VIEW&&(id==HB_ENC_SELECT||id==HB_ENC_ALGORITHM)){
    int stride=id==HB_ENC_ALGORITHM&&rhythm.length>8?8:1;
    rhythm_cursor(delta*stride);
   }
   update++;return;
  }
  if(editing()){
   notice=0;
   if(id==HB_ENC_SELECT)cursor=(cursor&~3)+wrap((cursor&3)+delta,4);
   else if(id==HB_ENC_ALGORITHM){
    int start=view==SPACE_VIEW?9:view==ENV_VIEW?4:view==LFO_VIEW?7:0;
    int count=view==GENES_VIEW?12:view==SPACE_VIEW?3:2;
    cursor=4*(start+wrap(cursor/4-start+delta,count))+(cursor&3);
   }else if(id>=HB_ENC_KNOB1&&id<=HB_ENC_KNOB4){
    cursor=(cursor&~3)+(int)id-HB_ENC_KNOB1;
    int g=gene_id(cursor);
    dirty=1;edit_gene(g,clamp((int)(draft.g[g]*1000+.5f)+delta*10,0,1000));
   }
   update++;return;
  }
  notice=0;
  switch(id){
  case HB_ENC_SELECT:
   if(view==PLAY_VIEW){inspect=wrap(cursor/4+delta,12);cursor=inspect*4;update++;return;}
   draft.glide=clamp(draft.glide+delta,0,100);glide_readout();break;
  case HB_ENC_ALGORITHM:
   page(GROW_VIEW);draft.branch=wrap(draft.branch+delta,12);break;
  case HB_ENC_KNOB1:cancel_plant();draft.grow=clamp(draft.grow+delta,0,100);break;
  case HB_ENC_KNOB2:draft.mutate=clamp(draft.mutate+delta,2,45);break;
  case HB_ENC_KNOB3:draft.space=clamp(draft.space+delta,0,100);break;
  case HB_ENC_KNOB4:draft.poly=clamp(draft.poly+delta,1,6);break;
  default:return;
  }
  dirty=1;publish();return;
 }
 if(kind!=HB_EV_BTN_DOWN)return;
 if(generator_page){
  if(id==HB_BTN_SEQ){
   if(previewing)rhythm_play(0);
   generator_page=0;notice=0;update++;return;
  }
  if(id==HB_BTN_REC){tell("SEQ TO EXIT");return;}
  if(id==HB_BTN_PLAY){
   if(rhythm.running&&!previewing){rhythm_play(0);tell("STOPPED");}
   else{notice=0;phrase_preview();update++;}
   return;
  }
  if(id==HB_BTN_SEL){
   if(!can_undo)tell("NO UNDO");
   else if(phrase_commit(1))tell("RESTORED");else tell("STOP FIRST");
   return;
  }
  if(id==HB_BTN_EDIT){gesture=id;gesture_start=H->ms();return;}
 }
 if(shape_page&&id==HB_BTN_SEL){shape_page=0;notice=0;update++;return;}
 if(id==HB_BTN_HOME){page(PLAY_VIEW);inspect=-1;return;}
 if(id==HB_BTN_GLO){if(view==PRESET_VIEW)back();else page(PRESET_VIEW);return;}
 if(id==HB_BTN_SAVE){
  if(rhythm.running||rhythm.recording){tell("STOP BEFORE SAVE");return;}
  if(view!=PRESET_VIEW||!saving){
   int dest=view==PRESET_VIEW&&!is_factory(choice)?choice:!is_factory(draft.slot)?draft.slot:last_user;
   page(PRESET_VIEW);saving=1;select_slot(dest);tell("Choose slot");
  }else store_slot(choice);
  return;
 }
 if(view==PRESET_VIEW&&(id==HB_BTN_SEL||
    (id==HB_BTN_LFO&&!saving&&choice<SLOTS&&((oldmask|v2mask)&(1u<<choice))))){
  if(saving){tell("SAVE slot");return;}
  remember();
  int result=recall(choice,id==HB_BTN_LFO);
  if(result){dirty=0;edited[choice]=0;undo_ready=0;page(PLAY_VIEW);inspect=-1;rhythm_revoice(draft.mode,draft.branch);tell(result==2?"Legacy":"Loaded");}
  else tell("Empty");
  return;
 }
 switch(id){
 case HB_BTN_OCT_DOWN:case HB_BTN_OCT_UP:
  oct_press|=1u<<id;
  octave=clamp(octave+(id==HB_BTN_OCT_UP?1:-1),-3,3);hb_key0(H,53+octave*12);
  {static const char *const names[]={"Octave -3","Octave -2","Octave -1","Octave 0","Octave +1","Octave +2","Octave +3"};
   tell(names[octave+3]);}
  break;
 case HB_BTN_EDIT:
  // SEL locks in Genes, so EDIT also provides a direct way back.
  page(view==GENES_VIEW?GROW_VIEW:GENES_VIEW);
  break;
 case HB_BTN_ENV:
  cursor=view==ENV_VIEW&&cursor/4==4?20:16;page(ENV_VIEW);break;
 case HB_BTN_LFO:
  cursor=view==LFO_VIEW&&cursor/4==7?32:28;page(LFO_VIEW);break;
 case HB_BTN_FX:
  cursor=view!=SPACE_VIEW?40:cursor/4==10?44:cursor/4==11?36:40;page(SPACE_VIEW);break;
 case HB_BTN_SEL:
  if(rhythmic()||view==GROW_VIEW){gesture=id;gesture_start=H->ms();}
  else if(view==GENES_VIEW){dirty=1;notice=0;edit_gene(gene_id(cursor),-1);update++;}
  else page(GROW_VIEW);
  break;
 case HB_BTN_ARP:
  arp_jump=view==ARP_VIEW;
  if(!arp_jump)page(ARP_VIEW);
  gesture=id;gesture_start=H->ms();
  break;
 case HB_BTN_SEQ:
  if(view==SEQ_VIEW){gesture=id;gesture_start=H->ms();}
  else page(SEQ_VIEW);
  break;
 case HB_BTN_REC:
  if(view==SEQ_VIEW){rhythm_rec();update++;}
  break;
 case HB_BTN_PLAY:
  notice=0;
  if(arp_armed&&view==SEQ_VIEW){rhythm_play(SEQ_VIEW);update++;}
  else if(rhythm.running){rhythm_play(0);update++;if(!rhythmic())tell("Stopped");}
  else if(rhythmic()){rhythm_play(view);update++;}
  else if(performing()){gesture=id;gesture_start=H->ms();}
  break;
 }
}
static int init(const hb_host_t *h){
 H=h;clock_fn=h->ticks;genetics();engine_init();rhythm_init();
 dirty=0;return_view=return_inspect=return_grid=0;arp_focus=1;
 for(unsigned i=0;i<TOTAL;i++)edited[i]=0;
 wake_draws=wake_last=wake_skip=0;
 intro_started=H->ms();intro_next=0;
 // ms is absolute host uptime. The long HOME picker takes 1.5 s to enter.
 intro=intro_started<1500u;
 notice=0;
 // Aether and pre-Aether saves remain read-only. Only a deliberate save
 // updates the settings record. Protect an unfamiliar version at known sizes.
 union { Seed current;Aether v2;Legacy v1;uint8_t full[240]; } rec;
 Seed tmp;
 int found=0;
 settings_ok=1;
 if(!h->load(&rec.current,sizeof rec.current)){
  if(valid(&rec.current)){tmp=rec.current;found=1;}
  else settings_ok=0;
 }else if(!h->load(&rec.v2,sizeof rec.v2)){
  found=migrate2(&tmp,&rec.v2);settings_ok=found;
 }else if(!h->load(&rec.v1,sizeof rec.v1)){
  found=migrate(&tmp,&rec.v1);settings_ok=found;
 }else if(!h->load(rec.full,sizeof rec.full))settings_ok=0;
 if(found){draft=tmp;publish();}
 has_old=HB_HOST_HAS(h,bank_load)&&h->bank_load&&!h->bank_load(legacy_bank,sizeof legacy_bank);
 int indexed=HB_HOST_HAS(h,bank_load_n)&&h->bank_load_n;
 int has_v2=indexed&&h->bank_load_n(AETHER_BANK,0,0)==(int)sizeof aether_bank&&
             h->bank_load_n(AETHER_BANK,aether_bank,sizeof aether_bank)==(int)sizeof aether_bank;
 for(unsigned i=0;i<sizeof bank;i++)((uint8_t*)bank)[i]=0;
 bank_ok=indexed&&HB_HOST_HAS(h,bank_save_n)&&h->bank_save_n;
 // The host may report just n bytes for a truncated read. Probe first to
 // avoid treating an oversized future format as a writable v3 bank.
 int bytes=indexed?h->bank_load_n(MOTION_BANK,0,0):-1;
 int loaded=bytes==(int)sizeof bank&&h->bank_load_n(MOTION_BANK,bank,sizeof bank)==bytes;
 if(bytes>=0&&!loaded)bank_ok=0;
 occupied=v2mask=oldmask=0;
 for(int i=0;i<SLOTS;i++){
  if(loaded){
   if(valid(bank+i))occupied|=1u<<i;
   else for(unsigned j=0;j<sizeof(Seed);j++)if(((uint8_t*)&bank[i])[j])bank_ok=0;
  }
  if(has_v2&&migrate2(&tmp,aether_bank+i))v2mask|=1u<<i;
  if(has_old&&migrate(&tmp,legacy_bank+i))oldmask|=1u<<i;
 }
 more_ok=indexed&&HB_HOST_HAS(h,bank_save_n)&&h->bank_save_n;
 for(unsigned i=0;i<sizeof more;i++)((uint8_t*)more)[i]=0;
 int size=indexed?h->bank_load_n(EXTRA_BANK,0,0):-1;
 int got=size==(int)sizeof more&&h->bank_load_n(EXTRA_BANK,more,sizeof more)==size;
 if(size>=0&&!got)more_ok=0;
 for(int i=0;got&&i<USERS-SLOTS;i++){
  if(valid(more+i)&&more[i].slot==user_slot(i+SLOTS)){
   occupied|=1u<<(SLOTS+i);
   if(found&&draft.slot==SLOTS+i){
    tmp=draft;tmp.slot=more[i].slot;
    unsigned j=0;
    while(j<sizeof tmp&&((uint8_t*)&tmp)[j]==((uint8_t*)&more[i])[j])j++;
    if(j==sizeof tmp){draft=tmp;publish();}
   }
  }else for(unsigned j=0;j<sizeof(Seed);j++)if(((uint8_t*)&more[i])[j])more_ok=0;
 }
 oct_press=section13=0;
 view=PLAY_VIEW;inspect=-1;cursor=audition=saving=gesture=undo_ready=octave=seq_grid=0;confirm_slot=-1;notice=0;
 planting=0;plant_start_grow=plant_redraws=plant_elapsed_ms=plant_frame=plant_last_pose=0;
 last_user=!is_factory(draft.slot)?draft.slot:0;
 last_factory=is_factory(draft.slot)?draft.slot:SLOTS;
 update++;
 hb_key0(h,53);H->log("GENO-1 ready");return 0;
}
static void release(void){gesture=0;cancel_plant();end_preview();rhythm_stop();for(unsigned i=0;i<41;i++)H->led(i,0);}
// Diagnostics read back from emulator RAM after display testing.
// Count completed frame changes only. No calls from the audio thread.
volatile unsigned pose_changes,pose_skipped,pose_ms,pose_maxgap;
static unsigned last_turn,previous_pose=32;
volatile unsigned loop_ms;static unsigned cycle_mark,turns;
static void monitor_pose(unsigned frame){
 if(view!=PLAY_VIEW||inspect>=0){previous_pose=32;return;}
 if(frame==previous_pose)return;
 unsigned now=H->ms();
 if(turns==1)cycle_mark=now;else if(turns==33)loop_ms=now-cycle_mark;turns++;
 if(previous_pose<32){
  unsigned dt=now-last_turn;
  pose_ms+=dt;pose_changes++;
  if(dt>pose_maxgap)pose_maxgap=dt;
  pose_skipped+=(frame+31-previous_pose)&31;
 }
 previous_pose=frame;last_turn=now;
}

// Sample only allocated sounding gates; never infer an arp hit from held input.
// A dim octave equivalent marks a pitch beyond the local F..G window.
static void refresh_lights(unsigned full){
 unsigned frame=panel_frame;FENCE();
 unsigned bright=0,fold=0;
 for(int i=0;i<6;i++){
  int key=panel_notes[frame][i];
  if(!key)continue;
  int k=key-1-53-octave*12;
  if(k>=0&&k<27)bright|=1u<<k;
  else{
   while(k<0)k+=12;
   while(k>=27)k-=12;
   fold|=1u<<k;
  }
 }
 unsigned on=oct_press,dim=octave<0?1:octave>0?2:0;
 static const uint8_t mode_led[]={HB_BTN_HOME,HB_BTN_SEL,HB_BTN_EDIT,HB_BTN_FX,HB_BTN_GLO,HB_BTN_ENV,HB_BTN_LFO,HB_BTN_ARP,HB_BTN_SEQ};
 on|=1u<<mode_led[view];
 if(rhythm.running==ARP_VIEW)dim|=1u<<HB_BTN_ARP;
 if(rhythm.running==SEQ_VIEW)dim|=1u<<HB_BTN_SEQ;
 if(rhythm.recording)on|=1u<<HB_BTN_REC;
 if((rhythm.running&&!arp_armed)||audition)on|=1u<<HB_BTN_PLAY;
 if(saving){if(confirm_slot>=0)on|=1u<<HB_BTN_SAVE;else dim|=1u<<HB_BTN_SAVE;}
 for(int i=0;i<41;i++){
  if(i==14){on=bright;dim=fold;}
  int v=(on&1)?1:(dim&1)?2:0;
  if(full||panel[i]!=v){H->led(i,v);panel[i]=v;}
  on>>=1;dim>>=1;
 }
}
static void draw(uint32_t full){
 unsigned now=H->ms();
 if(confirm_slot>=0&&(int32_t)(now-confirm_end)>=0)confirm_slot=-1;
 refresh_lights(full);
 if(notice&&(int32_t)(now-notice_end)>=0){notice=0;update++;}
 unsigned shown=display_mask;
 unsigned frame=(view==PLAY_VIEW&&inspect<0)?(now/125u)%32u:view==SEQ_VIEW?(unsigned)seq_grid:0;
 if(planting){
  unsigned elapsed=now-plant_start_ms;
  if(view!=GROW_VIEW||elapsed>=PLANT_MS)cancel_plant();
  else frame=(plant_start_grow<<16)|(1u+elapsed);
 }
 // Show the first and cleared poses on the next host draw, even when the
 // preceding blit was recent. A stalled draw skips to real elapsed time.
 int edge=planting?!plant_redraws:plant_frame!=0;
 unsigned wake_ms=now-intro_started, wake_prev=wake_last;
 if(intro&&wake_ms>=WAKE_END){intro=0;full=1;}
 if(intro){
  if(!full&&wake_ms<intro_next)return;
  wake_draws++;wake_last=wake_ms;
  intro_next=wake_next(wake_ms);
 }else if(wake_skip){full=1;wake_skip=0;}
 if(!intro&&!full&&!edge&&now-last_ms<50)return;
 unsigned motion=rhythmic()?((unsigned)rhythm.step<<16)|((unsigned)rhythm.held<<8)|rhythm.pitch:0;
 if(!intro&&!full&&rendered==generation+update&&last_voices==shown&&last_frame==frame&&last_motion==motion)return;
 last_ms=now;last_voices=shown;last_frame=frame;last_motion=motion;rendered=generation+update;
 int focus=view==PRESET_VIEW?choice:view==PLAY_VIEW?inspect:view==SEQ_VIEW?rhythm.cursor:view==ARP_VIEW?arp_focus:cursor;
 if(!intro||wake_ms>=WAKE_FLOW){
  display(&draft,view,focus,shown,frame,occupied|v2mask,oldmask|v2mask,saving?2:audition,
          notice?notice:saving?"SAVE slot":0);
 }
 int inset=0;
 if(intro){
  int margin=wake_frame(wake_ms,wake_prev);
  if(!full&&wake_draws>1)inset=margin;
 }
 // A short preview gate can fit inside a full panel redraw. Poll the
 // audio snapshot between composition and both groups of five DMA strips.
 if(generator_page&&previewing){
  refresh_lights(0);
  H->blit(0,0,240,120,screen);
  refresh_lights(0);
  H->blit(0,120,240,120,screen+240*120);
 }else if(inset)H->blit(0,inset,240,240-2*inset,screen+240*inset);
 else H->blit(0,0,240,240,screen);
 monitor_pose(frame);
 plant_frame=planting?frame:0;
 if(planting){
  plant_last_pose=frame;plant_redraws++;plant_elapsed_ms=now-plant_start_ms;
 }
}
HB_DESC={HB_ABI,"GENO-1",init,release,note,cc,rhythm_render,ui,draw,0,0,HB_F_SCREEN|HB_F_PANEL,0,0};
