// Host-boundary tests of the module descriptor. No external I/O.
#include <assert.h>
#include <string.h>
#include <stdio.h>
#include "module.c"
static char nv[240],flash[8176];static unsigned saved,used,now,writes;
static unsigned extra_len,refuse;static Seed extension[4];
static Aether prior[24];static int installed,fail_write;
_Static_assert(sizeof(Seed)==232 && sizeof(Aether)==216 && sizeof(Legacy)==160,"record sizes");
static int load(void *p,uint32_t n){if(n!=saved)return -1;memcpy(p,nv,n);return 0;}
static Legacy orig[24];
static int get(void *p,uint32_t n){if(n!=sizeof orig)return -1;memcpy(p,orig,n);return 0;}
static int indexed(uint32_t idx,void *p,uint32_t n){
 if(idx==3){
  if(!extra_len)return -1;
  if(!n)return extra_len;
  if(refuse||extra_len!=n)return -1;
  memcpy(p,extension,n);return n;
 }
 assert(idx==1||idx==2);
 const void *source=idx==1?(const void *)prior:(const void *)flash;
 unsigned len=idx==1?(installed?sizeof prior:0):used;
 if(!len)return -1;
 if(!n)return len;
 if(n>len)n=len;
 memcpy(p,source,n);return (int)n;
}
static int put(uint32_t idx,const void *p,uint32_t n){
 if(idx==3){
  assert(n==sizeof extension);
  if(refuse)return -1;
  extra_len=n;memcpy(extension,p,n);writes++;return 0;
 }
 assert(idx==2&&n==sizeof(Seed)*24&&n<=8176);
 writes++;if(fail_write)return -1;
 memcpy(flash,p,n);used=n;return 0;
}
static void save(const void *p,uint32_t n){assert(n<=240);memcpy(nv,p,n);saved=n;}
static unsigned ms(void){return now;}
static void base_note(uint32_t n){assert(n>0&&n<128);}
static void log_t(const char *s){(void)s;}
#define TURN(control, clicks) hb_module.ui(HB_EV_ENC|HB_ENC_##control,clicks)
#define DOWN(control) hb_module.ui(HB_EV_BTN_DOWN|HB_BTN_##control,0)
#define UP(control) hb_module.ui(HB_EV_BTN_UP|HB_BTN_##control,0)
#define TAP(control) do {DOWN(control);now+=80;UP(control);}while(0)
#define HOLD(control) do {DOWN(control);now+=750;UP(control);}while(0)
// Optional instrumented display stub for stand-alone panel tests. The default
// harness links the real sprite renderer and only mocks host blit/LED outputs.
#ifdef PANEL_STUB
uint16_t screen[240*240];
void display(const Seed *s,int p,int focus,unsigned voices,unsigned frame,unsigned cm,unsigned lm,int a,const char *msg){
 (void)voices;(void)cm;(void)lm;(void)a;
 assert(valid(s)&&p>=0&&p<=8);
 if(p==GROW_VIEW&&frame){
  assert(!s->grow&&!s->branch&&(frame>>16)>0&&(frame>>16)<=100);
  assert((frame&65535)>0&&(frame&65535)<=630);
 }else assert(frame<32);
 if(p==PLAY_VIEW)assert(focus>=-1&&focus<=11);
 if(p==GENES_VIEW)assert(focus>=0&&focus<48);
 if(p==ENV_VIEW)assert(focus>=16&&focus<24);
 if(p==LFO_VIEW)assert(focus>=28&&focus<36);
 if(p==SEQ_VIEW)assert(focus==rhythm.cursor&&frame<2&&frame==(unsigned)seq_grid);
 if(p==ARP_VIEW)assert(!focus);
 if(p==SPACE_VIEW)assert(focus>=36&&focus<48);
 if(p==PRESET_VIEW)assert(focus>=0&&focus<42);
 if(msg)assert(strlen(msg)<=15);
}
#endif
static int blits;
static unsigned leds[41];
static void mock_led(uint32_t id,uint32_t on){assert(id<41&&on<3);leds[id]=on;}
static void mock_blit(int32_t x,int32_t y,int32_t w,int32_t h,const uint16_t *fb){
 assert(!x&&w==240&&((!y&&h==240)||(intro&&y>0&&y<120&&h==240-2*y)||(h==120&&(y==0||y==120)&&generator_page&&previewing))&&fb==screen+y*240);
 if(y+h==240)blits++;
}
static void draw_step(void){now+=125;hb_module.draw(0);}
static void check_panel(int expected){
 static const unsigned buttons[]={HB_BTN_HOME,HB_BTN_SEL,HB_BTN_EDIT,HB_BTN_FX,HB_BTN_GLO,HB_BTN_ENV,HB_BTN_LFO,HB_BTN_ARP,HB_BTN_SEQ};
 hb_module.draw(1);assert(view==expected);
 for(int j=0;j<9;j++)assert((leds[buttons[j]]==1)==(j==expected));
}
static int sound(unsigned blocks){
 int signal=0;
 for(unsigned i=0;i<blocks;i++){
  int32_t samples[512]={0};hb_module.render(samples,256);
  for(int k=0;k<512;k++)signal|=samples[k]!=0;
 }
 return signal;
}
static void arp_sweep(void){
 assert(view==ARP_VIEW&&rhythm.running==ARP_VIEW&&rhythm.held==2);
 assert(ARP_RATE_COUNT==40&&ARP_FIRST_ODD==18&&ARP_DEFAULT_RATE==1);
 assert(!strcmp(arp_labels[ARP_FIRST_ODD],"5:1")&&!strcmp(arp_labels[ARP_DEFAULT_RATE],"1/8"));
 Seed before=draft;
 TAP(ARP);check_panel(7);assert(rhythm.rate==ARP_FIRST_ODD&&rhythm.running==ARP_VIEW);
 TURN(KNOB2,4);TAP(ARP);check_panel(7);assert(rhythm.rate==ARP_DEFAULT_RATE&&rhythm.running==ARP_VIEW);
 TURN(KNOB2,-4096);assert(rhythm.rate==4);
#ifndef PANEL_STUB
 // Compare only the RATE readout, excluding BPM, GATE and all moving pixels.
 uint16_t labels[ARP_RATE_COUNT][24][60];
#endif
 for(int i=0;i<ARP_RATE_COUNT;i++){
  if(i)TURN(KNOB2,1);
  assert(rhythm.rate==arp_ordered[i]&&rhythm.running==ARP_VIEW);
  sound(4);check_panel(7);
  assert(leds[HB_BTN_PLAY]&&rhythm.held==2&&rhythm.step!=255);
  assert(rhythm.bpm==120&&rhythm.gate==55&&rhythm.order==0);
#ifndef PANEL_STUB
  for(int y=0;y<24;y++)memcpy(labels[i][y],screen+(y+211)*240+60,sizeof labels[i][y]);
  for(int j=0;j<i;j++)assert(memcmp(labels[i],labels[j],sizeof labels[i]));
#endif
 }
 TURN(KNOB2,1);assert(rhythm.rate==ARP_RATE_COUNT-1);
 for(int i=ARP_RATE_COUNT-2;i>=0;i--){
  TURN(KNOB2,-1);assert(rhythm.rate==arp_ordered[i]&&rhythm.running==ARP_VIEW);
 }
 TURN(KNOB2,-1);assert(rhythm.rate==4);TAP(ARP);assert(rhythm.rate==ARP_FIRST_ODD);
 TAP(HOME);TAP(ARP);assert(rhythm.rate==ARP_FIRST_ODD&&rhythm.running==ARP_VIEW);
 TAP(ARP);assert(rhythm.rate==ARP_DEFAULT_RATE&&rhythm.running==ARP_VIEW);
 assert(!memcmp(&draft,&before,sizeof draft)&&!events_lost);
 puts("PASS all 40 ARP rates, both K2 limits, standard/odd jump, live two-note chord, mode re-entry, unchanged patch");
#ifndef PANEL_STUB
 puts("PASS 40 distinct RGB565 rate readouts");
#endif
}
static void sequence_sweep(void){
 _Static_assert(SEQ_CAPACITY==64&&sizeof(Rhythm)==75,"64 step rhythm mirror");
 TAP(SEQ);check_panel(8);assert(!last_frame&&rhythm.length==8&&!rhythm.cursor);
 Seed patch=draft;
 TURN(ALGORITHM,-1);assert(rhythm.cursor==7);TURN(ALGORITHM,1);assert(!rhythm.cursor);
 TURN(KNOB2,4096);assert(rhythm.length==64);
 TURN(ALGORITHM,-1);assert(rhythm.cursor==56);TURN(SELECT,-1);assert(rhythm.cursor==55);
 TURN(ALGORITHM,1);assert(rhythm.cursor==63);
 TURN(KNOB4,70-(int)rhythm.notes[63]);assert(rhythm.notes[63]==70);
 check_panel(8);assert(!last_frame);
 DOWN(SEQ);now+=449;UP(SEQ);check_panel(8);
 assert(last_frame==1&&rhythm.cursor==63&&rhythm.notes[63]==70);
 DOWN(SEQ);now+=450;UP(SEQ);check_panel(8);
 assert(last_frame==1&&rhythm.cursor==63&&!rhythm.notes[63]);
 HOLD(SEQ);assert(rhythm.notes[63]==70&&rhythm.cursor==63);
 DOWN(SEQ);TURN(SELECT,1);now+=501;UP(SEQ);assert(!rhythm.cursor&&seq_grid&&rhythm.notes[63]==70);
 TURN(SELECT,-1);assert(rhythm.cursor==63);TAP(REC);assert(rhythm.recording);
 HOLD(SEQ);check_panel(8);assert(!last_frame&&rhythm.recording&&rhythm.cursor==63&&rhythm.notes[63]==70);
 TAP(SEQ);assert(!rhythm.notes[63]&&!rhythm.cursor&&rhythm.recording&&!seq_grid);
 hb_module.note(0,63,90);hb_module.note(0,63,0);assert(rhythm.notes[0]==63&&rhythm.cursor==1);
 TAP(REC);TURN(SELECT,-2);assert(!rhythm.recording&&rhythm.cursor==63);
 TURN(KNOB4,73);assert(rhythm.notes[63]==73);
 TURN(KNOB2,-4096);assert(rhythm.length==1&&!rhythm.cursor);TURN(SELECT,1);assert(!rhythm.cursor);
 TURN(KNOB2,12);assert(rhythm.length==13);TURN(ALGORITHM,-1);assert(rhythm.cursor==5);
 TURN(ALGORITHM,1);assert(!rhythm.cursor);TURN(KNOB2,51);assert(rhythm.length==64&&rhythm.notes[63]==73);
 // Exercise both screens at every possible cursor without touching playback.
 for(int i=0;i<64;i++){
  check_panel(8);assert(!last_frame&&rhythm.cursor==i);TAP(SEQ);check_panel(8);assert(last_frame==1&&rhythm.cursor==i);
  TAP(SEQ);TURN(SELECT,1);
 }
 assert(!rhythm.cursor&&!seq_grid&&!rhythm.running);
 TURN(KNOB1,220);TAP(PLAY);assert(rhythm.running==SEQ_VIEW);
 uint64_t seen=0;int wrapped=0;
 for(int k=0;k<900;k++){
  sound(1);
  unsigned step=rhythm.step;assert(step<64&&rhythm.running==SEQ_VIEW);
  if(step==0&&seen==UINT64_MAX){wrapped=1;break;}
  seen|=UINT64_C(1)<<step;
  if(k==317||k==589){
   TAP(SEQ);check_panel(8);assert(last_frame==(unsigned)(k==317)&&rhythm.step==step&&!rhythm.cursor);
  }
 }
 assert(wrapped&&seen==UINT64_MAX&&rhythm.notes[63]==73&&!memcmp(&patch,&draft,sizeof patch));
 TAP(PLAY);TAP(SEQ);assert(seq_grid);TAP(HOME);TAP(SEQ);check_panel(8);assert(!last_frame&&!rhythm.running);
 puts("PASS 64 steps, continuous cursor, NOTES/GRID, 449/450 ms taps and holds, REC rest wrap, pitch toggles, short loops, full transport cycle");
}
static void test_plant(const hb_host_t *h){
 saved=used=installed=0;
 assert(!hb_module.init(h));
 TAP(SEL);check_panel(GROW_VIEW);
 Seed idle=draft;unsigned gen=generation;assert(!idle.grow&&!undo_ready);
 TAP(SEL);assert(!memcmp(&idle,&draft,sizeof idle)&&!undo_ready&&!planting&&generation==gen);
 TURN(ALGORITHM,7-draft.branch);TURN(KNOB1,40);TURN(KNOB1,-3);
 assert(draft.grow==37&&draft.branch==7);
 Seed original=draft;
 float grown[48];
 for(int i=0;i<48;i++)grown[i]=lerp(original.g[i],plants[live].child[7][i],.37f);
 // A note on SEL down cancels the pending commit, even in Keys mode.
 DOWN(SEL);hb_module.ui(HB_EV_KEY_DOWN|7,100);UP(SEL);hb_module.ui(HB_EV_KEY_UP|7,0);
 assert(!planting&&!undo_ready&&!memcmp(&original,&draft,sizeof original));
 // Plant directly before 32-bit ms rollover, two ms after a full redraw.
 now=UINT32_MAX-161;DOWN(SEL);now+=78;hb_module.draw(1);
 uint16_t top[29*240],rim[8*240];
 memcpy(top,screen,sizeof top);memcpy(rim,screen+193*240,sizeof rim);
 now+=2;UP(SEL);unsigned t=now;
 assert(planting&&plant_start_grow==37&&undo_ready&&!draft.grow&&!draft.branch);
 assert(draft.salt!=original.salt&&valid(&draft)&&!memcmp(&previous,&original,sizeof original));
 assert(!memcmp(&plants[live].seed,&draft,sizeof draft));
 for(int i=0;i<48;i++){
  float d=draft.g[i]-grown[i];assert(d>=-1e-6f&&d<=1e-6f);
 }
 Seed committed=draft;gen=generation;int b=blits;
 for(unsigned dt=0;dt<=630;dt++){
  now=t+dt;
  if(dt==5)DOWN(SEL);
  if(dt==85)UP(SEL); // No-op at zero must not restart the clock.
  hb_module.draw(0);
  assert(generation==gen&&!memcmp(&draft,&committed,sizeof committed));
  if(dt<630){
   assert(planting&&plant_frame==((37u<<16)|(1u+dt/50*50))&&notice==planted);
   assert(plant_redraws==1+dt/50&&plant_start_ms==t);
  }
  assert(!memcmp(top,screen,sizeof top)&&!memcmp(rim,screen+193*240,sizeof rim));
 }
 assert(blits==b+14&&plant_redraws==13&&plant_elapsed_ms==630&&!planting&&!notice&&!plant_frame);
 assert(plant_last_pose==((37u<<16)|601u)&&!last_frame&&undo_ready);
 now+=90;hb_module.draw(0);assert(blits==b+14);
 printf("PASS Plant from 37%%, %u timed poses, settle at %u ms, last 0x%08x, zero-growth tap and 32-bit wrap\n",
        plant_redraws,plant_elapsed_ms,plant_last_pose);
 HOLD(SEL);assert(!memcmp(&original,&draft,sizeof original)&&!undo_ready);
 // A K1 delta applies to the actual zero, never to the interpolated pose.
 TAP(SEL);hb_module.draw(0);assert(plant_frame);now++;TURN(KNOB1,1);hb_module.draw(0);
 assert(!planting&&!plant_frame&&!notice&&draft.grow==1);
 TURN(KNOB1,-6);assert(!draft.grow);TAP(SEL);HOLD(SEL);
 assert(!memcmp(&original,&draft,sizeof original));
 // Forced redraw at the final animated millisecond. Cleanup must bypass throttling.
 TAP(SEL);now+=629;hb_module.draw(1);assert(plant_frame==((37u<<16)|630u));
 now++;hb_module.draw(0);assert(!plant_frame&&!planting&&!notice);
 HOLD(SEL);TAP(SEL);hb_module.draw(0);TURN(ALGORITHM,-1);hb_module.draw(0);
 assert(draft.branch==11&&!planting&&!notice&&!plant_frame);
 HOLD(SEL);TAP(SEL);hb_module.draw(0);
 hb_module.note(0,67,100);hb_module.note(0,67,0);assert(planting);
 TAP(PLAY);assert(!draft.mode);hb_module.note(0,65,110);hb_module.note(0,65,0);hb_module.draw(0);
 assert(!planting&&!plant_frame&&draft.branch==5&&notice&&strcmp(notice,"Planted"));
 HOLD(SEL);TAP(SEL);hb_module.draw(0);HOLD(PLAY);hb_module.draw(0);
 assert(!planting&&!plant_frame&&notice&&!strcmp(notice,"Reseed"));
 HOLD(SEL);assert(!memcmp(&draft,&committed,sizeof committed));
 TURN(KNOB1,100);TAP(SEL);hb_module.draw(0);assert(plant_start_grow==100);
 TAP(HOME);check_panel(PLAY_VIEW);assert(!planting&&!plant_frame&&last_frame==(now/125u)%32u);
 TAP(SEL);check_panel(GROW_VIEW);assert(!plant_frame&&!last_frame&&!notice);
 HOLD(SEL);assert(draft.grow==100);TAP(SEL);hb_module.draw(0);
 Seed before_bank=draft;TAP(GLO);check_panel(PRESET_VIEW);assert(!planting&&!plant_frame);
 TURN(SELECT,1);DOWN(PLAY);assert(audition);TAP(EDIT);UP(PLAY);check_panel(GENES_VIEW);TAP(EDIT);check_panel(GROW_VIEW);
 assert(!audition&&!planting&&!last_frame&&!memcmp(&draft,&before_bank,sizeof draft));
 HOLD(SEL);TAP(SEL);TAP(GLO);TURN(SELECT,1);TAP(SEL);
 assert(view==PLAY_VIEW&&!planting&&!undo_ready&&!draft.grow);
 TAP(SEL);TURN(KNOB1,17);TAP(SEL);hb_module.draw(0);
 assert(planting&&!draft.grow&&!draft.branch&&plant_start_grow==17);
 Seed to_save=draft;TAP(SAVE);assert(saving&&!planting);TURN(SELECT,9-choice);TAP(SAVE);
 to_save.slot=9;assert(saved==232&&used==5568&&view==PLAY_VIEW&&!undo_ready);
 assert(!hb_module.init(h)&&!memcmp(&draft,&to_save,sizeof draft)&&!planting&&!plant_frame);
 puts("PASS first K1 delta, undo, last pose, branch/voice routing, reseed, mode exits, audition, load and planted v3 round-trip");
}
int main(void){
 const hb_host_t h={.abi=HB_ABI,.size=sizeof h,.ms=ms,.load=load,.save=save,.bank_save_n=put,.bank_load_n=indexed,.bank_load=get,.key_base=base_note,.log=log_t,.blit=mock_blit,.led=mock_led};
 now=4000;assert(hb_module.abi==2&&hb_module.init(&h)==0);
 Seed start=draft;
 hb_module.draw(1);assert(blits==1);
 for(unsigned n=1;n<=32;n++){draw_step();assert(last_frame==n%32);}
 assert(blits==33&&view==PLAY_VIEW&&inspect==-1);
 TURN(SELECT,3);draw_step();assert(inspect==3&&blits==34);draw_step();assert(blits==34);
 TAP(EDIT);check_panel(2);assert(view==GENES_VIEW&&cursor==12&&gene_id(cursor)==8);
 TURN(SELECT,-1);assert(cursor==15);TURN(SELECT,1);assert(cursor==12);
 TURN(ALGORITHM,-3);assert(cursor==0&&!memcmp(&draft,&start,sizeof draft));
 const uint8_t expected[48]={0,1,2,5,4,3,40,39,36,6,7,41,8,9,10,11,19,20,21,22,15,16,17,18,12,13,14,42,23,24,37,38,25,26,27,43,28,29,30,31,32,33,34,35,44,45,46,47};
 unsigned seen[48]={0};
 for(int p=0;p<12;p++){
  assert(cursor/4==p);
  for(int k=0;k<4;k++){
   int g=expected[p*4+k];seen[g]++;
   Seed before=draft;
   hb_module.ui(HB_EV_ENC|(HB_ENC_KNOB1+k),draft.g[g]>.7f?-5:5);
   assert(cursor==p*4+k&&gene_id(cursor)==g&&before.g[g]!=draft.g[g]);
   before.g[g]=draft.g[g];assert(!memcmp(&before,&draft,sizeof draft));
   TAP(SEL);assert(locked(&draft,g));draw_step();TAP(SEL);assert(!locked(&draft,g));
  }
  TURN(ALGORITHM,1);
 }
 for(int i=0;i<48;i++)assert(seen[i]==1);
 assert(cursor==3);TURN(ALGORITHM,-1);assert(cursor==47);
 TAP(HOME);check_panel(0);assert(inspect==-1);
 TAP(ENV);check_panel(5);assert(cursor==16);TAP(ENV);assert(cursor==20);
 TURN(ALGORITHM,1);assert(cursor==16);TURN(SELECT,-1);assert(cursor==19);
 TURN(KNOB1,4);assert(cursor==16);TAP(EDIT);check_panel(2);assert(cursor==16);
 TAP(LFO);check_panel(6);assert(cursor==28);TAP(LFO);assert(cursor==32);TURN(ALGORITHM,1);assert(cursor==28);
 TURN(KNOB2,4);assert(cursor==29);TAP(EDIT);check_panel(2);assert(cursor==29);
 TAP(FX);check_panel(3);assert(cursor==40);TAP(FX);assert(cursor==44);
 TURN(KNOB3,4);assert(cursor==46);TAP(EDIT);assert(view==GENES_VIEW&&cursor==46&&!locked(&draft,46));
 TAP(SEL);assert(locked(&draft,46));TAP(SEL);assert(!locked(&draft,46));
 TAP(FX);TAP(FX);TAP(FX);assert(cursor==36);TURN(ALGORITHM,-1);assert(cursor==44);TURN(ALGORITHM,1);assert(cursor==36);
 TAP(HOME);TAP(GLO);check_panel(4);TAP(GLO);check_panel(0);
 puts("PASS 32 idle frames, inspect/freeze, SEL focus, all 48 K1-K4 bindings and locks, both wrap directions, ENV/LFO/FX subsets");
 draft=start;publish();int b=draft.branch;
 TAP(SEL);check_panel(1);assert(!memcmp(&draft,&start,sizeof draft));
 // Encoder movement during an SEL press must not accidentally commit a Plant.
 DOWN(SEL);TURN(KNOB1,1);UP(SEL);TURN(KNOB1,-1);assert(!memcmp(&draft,&start,sizeof draft));
 TAP(HOME);
 TURN(ALGORITHM,-1);assert(view==GROW_VIEW&&draft.branch==(b+11)%12);draw_step();
 TURN(SELECT,100);assert(draft.glide==100);draw_step();
 TURN(KNOB1,80);TURN(KNOB2,50);TURN(KNOB3,-100);TURN(KNOB4,-3);
 assert(draft.grow==80&&draft.mutate==45&&!draft.space&&draft.poly==3);
 Seed pre=draft;
 TAP(SEL);assert(pre.salt!=draft.salt);HOLD(SEL);assert(!memcmp(&pre,&draft,sizeof pre));
 HOLD(PLAY);assert(draft.salt!=pre.salt&&!memcmp(pre.g,draft.g,sizeof pre.g));HOLD(SEL);assert(!memcmp(&pre,&draft,sizeof pre));
 TAP(PLAY);assert(!draft.mode);for(int i=0;i<12;i++){hb_module.ui(HB_EV_KEY_DOWN|i,110);assert(draft.branch==i);hb_module.ui(HB_EV_KEY_UP|i,0);}
 TAP(PLAY);hb_module.ui(HB_EV_KEY_DOWN|1,112);assert(draft.branch==11);
 int32_t buf[512]={0};hb_module.render(buf,256);assert(activity);
 TAP(SAVE);assert(view==PRESET_VIEW&&saving&&choice==0);TAP(SAVE);assert(!writes);TAP(HOME);
 TAP(OCT_UP);assert(octave==1);TAP(OCT_DOWN);assert(octave==0);
 puts("PASS Grow branch picker, glide, macro knobs, tap/hold Plant, Reseed, Undo, 12 Bulb branches, Keys mode, active save guard, octave controls");
 Legacy old={0};memcpy(old.g,start.g,sizeof old.g);
 old.salt=78221;old.slot=23;old.mode=1;old.grow=0;old.poly=6;old.mutate=28;old.tag=0x314f4e47u;
 orig[23]=old;memcpy(nv,&old,160);saved=160;
 assert(!hb_module.init(&h)&&draft.salt==78221&&draft.version==3);
 for(int i=36;i<48;i++)assert(draft.g[i]==.5f);
 edit_gene(47,800);edit_gene(47,-1);TURN(KNOB1,52);
 TAP(SAVE);assert(saving&&!writes&&choice==23);TURN(SELECT,100);assert(choice==127);TURN(SELECT,-4);assert(choice==23);draw_step();
 TAP(SEL);assert(saving&&!writes);TAP(SAVE);assert(!writes&&confirm_slot==23);
 TAP(SAVE);Seed copy=draft;
 assert(saved==232&&used==5568&&copy.slot==23&&copy.grow==52);
 assert(!hb_module.init(&h)&&!memcmp(&copy,&draft,sizeof copy));
 TAP(GLO);TAP(LFO);assert(draft.g[47]==.5f&&!locked(&draft,47));
 TAP(GLO);TAP(SEL);assert(!memcmp(&draft,&copy,sizeof draft));assert(!memcmp(&old,orig+23,160));
 puts("PASS legacy settings, primary bank, protected Save picker, explicit v1 load and v3 restore");
 const Seed stored24=bank[23];
 const Seed unsaved=draft;
 TAP(GLO);TURN(ALGORITHM,-1);TURN(PRESETS,34-choice);assert(view==PRESET_VIEW&&choice==34&&!memcmp(&unsaved,&draft,sizeof draft));
 DOWN(PLAY);assert(audition&&draft.slot==34);DOWN(SAVE);assert(!saving&&!audition&&!memcmp(&draft,&unsaved,sizeof draft));UP(PLAY);DOWN(PLAY);
 memset(buf,0,sizeof buf);hb_module.render(buf,256);assert(activity);
 UP(PLAY);assert(!audition&&!memcmp(&unsaved,&draft,sizeof draft));
 DOWN(PLAY);TURN(SELECT,1);assert(!audition&&choice==35&&!memcmp(&unsaved,&draft,sizeof draft));
 UP(PLAY);DOWN(PLAY);DOWN(GLO);UP(PLAY);assert(view!=PRESET_VIEW&&!audition&&!memcmp(&unsaved,&draft,sizeof draft));
 // All factory entries audition and restore the previous patch on release.
 TAP(GLO);TURN(ALGORITHM,-1);TURN(PRESETS,24-choice);
 for(int i=0;i<100;i++){
  assert(choice==24+i);DOWN(PLAY);assert(audition&&draft.slot==24+i&&valid(&draft));
  memset(buf,0,sizeof buf);hb_module.render(buf,256);assert(activity);UP(PLAY);
  memset(buf,0,sizeof buf);hb_module.render(buf,256);
  assert(!memcmp(&unsaved,&draft,sizeof draft));TURN(SELECT,1);
 }
 assert(choice==123);TURN(SELECT,-82);assert(choice==41);DOWN(SEL);assert(view!=PRESET_VIEW&&draft.slot==41);
 Seed loaded=draft;DOWN(GLO);TURN(ALGORITHM,1);assert(view==PRESET_VIEW&&choice<24);
 TURN(SELECT,-choice);assert(choice==0);DOWN(SEL);assert(view==PRESET_VIEW&&!memcmp(&loaded,&draft,sizeof draft));
 DOWN(PLAY);assert(!audition&&!memcmp(&loaded,&draft,sizeof draft));UP(PLAY);
 DOWN(SAVE);assert(view==PRESET_VIEW&&!memcmp(&loaded,&draft,sizeof draft));
 // Wait for preview envelopes and the reverb tail to release.
 for(int i=0;i<3300&&(activity||tail);i++){memset(buf,0,sizeof buf);hb_module.render(buf,256);}
 assert(!activity&&!tail);
 DOWN(GLO);assert(view!=PRESET_VIEW);DOWN(SAVE);assert(view==PRESET_VIEW&&choice==0&&draft.slot==41);
 DOWN(SAVE);assert(view!=PRESET_VIEW&&draft.slot==0&&valid(&bank[0])&&occupied==(1u|(1u<<23)));
 Seed saved_zero=draft;assert(!memcmp(&saved_zero,nv,sizeof draft));
 TAP(GLO);TURN(ALGORITHM,-1);TURN(PRESETS,25-choice);DOWN(SEL);assert(view!=PRESET_VIEW&&draft.slot==25);Seed another=draft;
 DOWN(GLO);TURN(ALGORITHM,1);assert(choice==0);DOWN(SAVE);assert(saving);DOWN(SAVE);assert(confirm_slot==0);
 TURN(SELECT,1);TURN(SELECT,-1);assert(confirm_slot<0);
 DOWN(SAVE);assert(!memcmp(&bank[0],&saved_zero,sizeof draft));
 now+=2000;DOWN(SAVE);assert(!memcmp(&bank[0],&saved_zero,sizeof draft));DOWN(SAVE);
 another.slot=0;assert(!memcmp(&draft,&another,sizeof draft));assert(!memcmp(&bank[0],&another,sizeof draft));
 assert(!hb_module.init(&h)&&!memcmp(&draft,&another,sizeof draft));
 TAP(GLO);TURN(PRESETS,23);DOWN(LFO);assert(view!=PRESET_VIEW&&draft.slot==23&&draft.salt==old.salt);
 DOWN(GLO);DOWN(SEL);assert(!memcmp(&draft,&stored24,sizeof draft));
 puts("PASS 100 previews, release/back restoration, focus, banks, empty recall, slot 1 save, timeout, overwrite confirmation, reboot, old/new loads");

 // Make a complete bank using Aether's historical 216-byte wire layout,
 // with one bipolar gene and its lock, then test without a v3 bank.
 used=0;installed=1;
 for(int k=0;k<24;k++){
  factory((unsigned)k%18);draft.slot=(uint8_t)k;
  draft.salt=987000u+(unsigned)k;draft.g[46]=.72f;draft.locks[5]=64;
  draft.tag=0x324f4e47u;draft.version=2;draft.reserved=0;
  memcpy(prior+k,&draft,sizeof(Aether));
 }
 Aether untouched[24];memcpy(untouched,prior,sizeof prior);
 memcpy(nv,prior+12,sizeof(Aether));saved=sizeof(Aether);writes=0;
 assert(!hb_module.init(&h)&&draft.slot==12&&draft.salt==987012);
 assert(draft.tag==0x334f4e47u&&draft.version==3&&draft.g[46]==.72f&&locked(&draft,46));
 assert(!writes&&!memcmp(nv,prior+12,sizeof(Aether)));
 assert(v2mask==0xffffffu&&!occupied&&oldmask==(1u<<23));
 for(int k=0;k<24;k++){
  DOWN(GLO);TURN(SELECT,k-choice);
  DOWN(SEL);assert(view!=PRESET_VIEW&&draft.slot==k&&draft.salt==987000u+(unsigned)k&&locked(&draft,46));
 }
 DOWN(GLO);DOWN(LFO);assert(draft.salt==old.salt);
 DOWN(GLO);DOWN(SEL);assert(draft.salt==987023);
 assert(!writes&&!memcmp(untouched,prior,sizeof prior));
 // Save a fixture with nonzero motion bytes to a v2 destination, reload its
 // motion bytes and the original, then ensure a rejected save rolls back.
 TAP(GLO);TURN(ALGORITHM,-1);TURN(PRESETS,34-choice);assert(choice==34);DOWN(SEL);assert(draft.slot==34);
 draft.motion=1;draft.fm=194;draft.rise=42;draft.delay=19;publish();
 Seed expressive=draft;
 DOWN(SAVE);assert(view==PRESET_VIEW&&choice<24);TURN(SELECT,12-choice);
 DOWN(SAVE);assert(!writes&&confirm_slot==12);DOWN(SAVE);assert(writes==1&&used==5568);
 expressive.slot=12;
 assert(!memcmp(&draft,&expressive,sizeof draft)&&!memcmp(&draft,nv,sizeof draft));
 assert(!hb_module.init(&h)&&!memcmp(&draft,&expressive,sizeof draft));
 DOWN(GLO);DOWN(LFO);assert(draft.salt==987012&&locked(&draft,46));
 DOWN(GLO);DOWN(SEL);assert(!memcmp(&draft,&expressive,sizeof draft));
 TURN(KNOB1,30);fail_write=1;DOWN(SAVE);DOWN(SAVE);DOWN(SAVE);fail_write=0;
 assert(writes==2&&!memcmp(bank+12,&expressive,sizeof draft)&&!memcmp(nv,&expressive,sizeof draft));
 assert(!memcmp(untouched,prior,sizeof prior)&&!memcmp(&old,orig+23,sizeof old));
 puts("PASS 24 Aether imports, v2 settings, locks, legacy precedence, v3 extension round-trip, no old bank writes, rollback");
 // Unsupported formats remain read-only, including a bank whose first
 // 5568 bytes happen to be a completely valid v3 image.
 writes=0;
 used=sizeof bank+1;assert(!hb_module.init(&h)&&!bank_ok);
 DOWN(SAVE);DOWN(SAVE);DOWN(SAVE);assert(!writes);
 used=sizeof bank-1;assert(!hb_module.init(&h)&&!bank_ok);DOWN(SAVE);DOWN(SAVE);DOWN(SAVE);assert(!writes);
 used=sizeof bank;flash[0]=1;assert(!hb_module.init(&h)&&!bank_ok&&occupied==(1u<<12));
 DOWN(SAVE);DOWN(SAVE);DOWN(SAVE);assert(!writes);
 flash[0]=0;nv[214]=4;
 char protected_nv[240];memcpy(protected_nv,nv,sizeof nv);
 assert(!hb_module.init(&h)&&bank_ok&&!settings_ok);
 DOWN(SAVE);DOWN(SAVE);DOWN(SAVE);
 assert(writes==1&&!memcmp(protected_nv,nv,sizeof nv));
 assert(!memcmp(untouched,prior,sizeof prior)&&!memcmp(&old,orig+23,sizeof old));
 puts("PASS future/wrong-size/current damaged bank write protection, readable valid records, unknown settings protection");
 // Timing and capture are verified via the real descriptor, including panic.
 saved=used=installed=0;assert(!hb_module.init(&h));assert(!rhythm.running&&!rhythm.recording);
 TAP(REC);assert(!rhythm.recording);TAP(ARP);check_panel(7);TAP(REC);assert(!rhythm.recording);
 assert(rhythm.rate==ARP_DEFAULT_RATE);
 TAP(ARP);assert(!rhythm.running&&rhythm.rate==ARP_FIRST_ODD);
 TAP(ARP);assert(!rhythm.running&&rhythm.rate==ARP_DEFAULT_RATE);
 TURN(KNOB1,400);TURN(KNOB2,4096);TURN(KNOB3,200);TURN(KNOB4,10);
 assert(rhythm.bpm==220&&rhythm.rate==ARP_RATE_COUNT-1&&rhythm.gate==95&&rhythm.order==8);
 TURN(KNOB1,-100);TURN(KNOB2,4-arp_pos(rhythm.rate));TURN(KNOB3,-40);TURN(KNOB4,-8);
 assert(rhythm.bpm==120&&rhythm.rate==2&&rhythm.gate==55&&!rhythm.order);
 TAP(PLAY);check_panel(7);assert(rhythm.running==ARP_VIEW&&leds[HB_BTN_PLAY]);
 hb_module.ui(HB_EV_KEY_DOWN|7,111);hb_module.note(0,64,120);
 assert(sound(96));draw_step();assert(rhythm.held==2&&rhythm.step!=255);
 arp_sweep();
 hb_module.ui(HB_EV_KEY_UP|7,0);hb_module.note(0,64,0);sound(30);assert(!rhythm.held);
 TAP(SEL);check_panel(1);TAP(EDIT);check_panel(2);assert(rhythm.running==ARP_VIEW);
 TAP(PLAY);assert(!rhythm.running);
 TAP(SEQ);check_panel(8);TURN(KNOB1,-20);TURN(KNOB2,16-(int)rhythm.length);TURN(KNOB3,5);
 assert(rhythm.bpm==100&&rhythm.length==16&&rhythm.gate==60&&rhythm.rate==ARP_DEFAULT_RATE);
 TURN(SELECT,1);assert(rhythm.cursor==1);TURN(ALGORITHM,-1);assert(rhythm.cursor==9);TURN(SELECT,-9);assert(!rhythm.cursor);
 TURN(KNOB4,200);assert(rhythm.notes[0]==127);TURN(KNOB4,-200);assert(!rhythm.notes[0]);
 TAP(REC);check_panel(8);assert(rhythm.recording&&leds[HB_BTN_REC]);
 hb_module.ui(HB_EV_KEY_DOWN|7,90);hb_module.ui(HB_EV_KEY_UP|7,0);
 assert(rhythm.notes[0]==60&&rhythm.cursor==1);
 TAP(SEQ);assert(!rhythm.notes[1]&&rhythm.cursor==2);
 hb_module.note(1,67,110);hb_module.note(1,67,0);assert(rhythm.notes[2]==67&&rhythm.cursor==3);
 TAP(REC);assert(!rhythm.recording);TAP(REC);TAP(ENV);assert(!rhythm.recording);
 TAP(SEQ);TAP(PLAY);assert(rhythm.running==SEQ_VIEW);
 assert(sound(90));draw_step();assert(rhythm.step<16);
 TAP(HOME);assert(rhythm.running==SEQ_VIEW);
 unsigned mode=draft.mode;TAP(PLAY);assert(!rhythm.running&&draft.mode==mode);
 TAP(SEQ);TAP(PLAY);TAP(GLO);assert(rhythm.running==SEQ_VIEW&&view==PRESET_VIEW);TAP(PLAY);assert(!rhythm.running&&!audition);
 DOWN(PLAY);assert(audition);sound(8);UP(PLAY);assert(!audition);
 TAP(SEQ);TAP(PLAY);TAP(SAVE);assert(rhythm.running==SEQ_VIEW&&!saving);TAP(PLAY);TAP(SAVE);assert(!rhythm.running&&saving);
 TAP(ARP);TAP(PLAY);hb_module.cc(0,123,0);sound(1);assert(!rhythm.running&&!rhythm.held);
 TAP(SEQ);TAP(PLAY);hb_module.cc(0,120,0);sound(1);assert(!rhythm.running&&!rhythm.recording);
 TAP(SEQ);TAP(REC);hb_module.release();assert(!rhythm.running&&!rhythm.recording);
 assert(!events_lost);
 puts("PASS all nine mode LEDs, ARP chord via local and MIDI, SEQ capture and rests, knobs, global stop, preview isolation, panic, release");
 assert(!hb_module.init(&h));sequence_sweep();
 test_plant(&h);
 saved=used=installed=0;memset(orig,0,sizeof orig);writes=0;
 now=800;assert(!hb_module.init(&h)&&intro);check_panel(0);
 TURN(PRESETS,1);check_panel(0);assert(!intro&&draft.slot==25);
 TURN(KNOB1,32);Seed keep=draft;assert(dirty);
 for(int i=1;i<=100;i++){
  TURN(PRESETS,1);check_panel(0);assert(!intro&&draft.slot==24+(i+1)%100&&valid(&draft));
 }
 assert(!memcmp(&draft,&keep,sizeof draft)&&dirty&&!writes);
 TAP(GLO);TURN(PRESETS,1);TAP(GLO);assert(!memcmp(&draft,&keep,sizeof draft));
 TAP(GLO);TAP(ENV);check_panel(5);TAP(GLO);TAP(LFO);check_panel(6);
 TAP(ARP);TAP(PLAY);hb_module.note(1,50,100);hb_module.note(1,57,110);sound(1);
 for(int i=0;i<8;i++){
  TURN(ALGORITHM,1);assert(arp_group(rhythm.rate)==(i+1)%8);
  TURN(PRESETS,1);sound(1);check_panel(7);assert(rhythm.running==7&&rhythm.held==2);
 }
 TAP(SEQ);TAP(SEQ);assert(seq_grid);TAP(GLO);check_panel(4);assert(leds[HB_BTN_PLAY]);
 TAP(GLO);check_panel(8);assert(seq_grid&&rhythm.running==7);
 TAP(SAVE);assert(view==SEQ_VIEW&&!saving&&rhythm.running==7);
 TAP(PLAY);sound(1);assert(!rhythm.running);
 hb_module.note(1,50,0);hb_module.note(1,57,0);sound(1);
 TAP(REC);Seed stable=draft;TURN(PRESETS,4);assert(rhythm.recording&&!memcmp(&draft,&stable,sizeof draft));
 TAP(REC);TAP(HOME);now=4500;assert(!hb_module.init(&h)&&!intro&&!writes&&!events_lost);
 puts("PASS 100 immediate PRESETS, edit cache, first-turn skip, direct mode keys, 8 ARP banks, held revoice, GRID back, recording and save guards, zero writes");

 // Check 100 stable IDs in both orders and seven disjoint families.
 int groups[100]={0},buttons[]={8,3,6,2,7,4,5,10,11};
 for(int v=0;v<9;v++){
  hb_module.ui(HB_EV_BTN_DOWN|buttons[v],0);now+=70;hb_module.ui(HB_EV_BTN_UP|buttons[v],0);
  check_panel(v);
  if(v==PRESET_VIEW){TURN(PRESETS,1);assert(choice==25&&draft.slot==24);TAP(GLO);continue;}
  for(int j=0;j<100;j++){TURN(PRESETS,1);assert(view==v&&draft.slot==24+(j+1)%100);}
  TURN(PRESETS,-1);assert(draft.slot==123);TURN(PRESETS,1);assert(draft.slot==24);
  TAP(GLO);assert(choice==24);TURN(ALGORITHM,-1);assert(section13==8&&choice==27);TAP(GLO);assert(view==v);
 }
 TAP(GLO);TURN(ALGORITHM,1);
 for(int i=0;i<USERS;i++){assert(choice==user_slot(i));TURN(SELECT,1);}
 for(int k=0;k<7;k++){
  TURN(ALGORITHM,1);assert(section13==k+2);
  for(int j=0;j<section_size();j++){
   assert(choice>=24&&choice<124&&sections[choice-24]==k);groups[choice-24]++;
   check_panel(PRESET_VIEW);TURN(PRESETS,1);
  }
 }
 for(int i=0;i<100;i++)assert(groups[i]==1);
 TURN(ALGORITHM,1);assert(!section13);TAP(GLO);TAP(HOME);assert(!writes);
 puts("PASS full 100 sound wheel in every performance mode, all 100 category memberships, user list U01-U28, Back, no writes");
 // Shortest possible tone gate. Display is sampled once per audio block in this test.
 assert(!hb_module.init(&h));sound(1);check_panel(0);assert(!leds[12]);
 hb_module.ui(HB_EV_KEY_DOWN|7,110);sound(1);draw_step();assert(leds[21]==1);
 DOWN(OCT_UP);draw_step();assert(leds[1]==1&&leds[21]==2);
 UP(OCT_UP);draw_step();assert(leds[1]==2&&leds[21]==2);
 hb_module.ui(HB_EV_KEY_UP|7,0);sound(1);draw_step();assert(!leds[21]);
 TAP(OCT_DOWN);draw_step();assert(!leds[1]&&!leds[0]);
 hb_module.note(3,36,100);hb_module.note(4,60,112);sound(1);draw_step();assert(leds[21]==1);
 hb_module.note(4,60,0);sound(1);draw_step();assert(leds[21]==2);
 hb_module.note(3,36,0);sound(1);draw_step();assert(!leds[21]);
 for(int i=0;i<128;i++){
  hb_module.note(3,i,109);sound(1);draw_step();
  int count=0;
  for(int j=0;j<27;j++)if(leds[14+j]){
   count++;assert((i-53-j)%12==0);assert(leds[14+j]==(i==j+53?1:2));
  }
  assert(count==1);hb_module.note(3,i,0);sound(1);draw_step();
  for(int j=0;j<27;j++)assert(!leds[14+j]);
 }
 HOLD(ARP);sound(1);draw_step();assert(arp_armed&&rhythm.running==7&&!rhythm.held&&!leds[12]);
 TURN(KNOB1,200);TURN(KNOB2,19);TURN(KNOB3,-99);
 assert(rhythm.bpm==220&&rhythm.rate==22&&rhythm.gate==10);
 hb_module.note(0,60,100);hb_module.note(0,64,105);hb_module.note(0,67,112);
 int hits=0;
 for(int i=0;i<1100;i++){
  sound(1);hb_module.draw(0);assert(!leds[12]);int lit=0;
  for(int j=0;j<27;j++)if(leds[14+j]){lit++;assert(rhythm.pitch==53+j);}
  assert(lit<2);hits+=lit;
  if(i==250)TAP(ENV);
  if(i==500)TURN(PRESETS,5);
 }
 assert(hits==305);
 hb_module.note(0,60,0);hb_module.note(0,64,0);hb_module.note(0,67,0);sound(1);draw_step();
 assert(arp_armed&&!rhythm.held&&rhythm.step==255&&leds[10]==2&&!leds[12]);
 for(int j=0;j<27;j++)assert(!leds[14+j]);
 hb_module.note(0,64,110);sound(1);draw_step();assert(leds[25]&&rhythm.pitch==64);
 TAP(SEQ);TAP(PLAY);sound(1);draw_step();assert(!arp_armed&&rhythm.running==8&&leds[12]&&leds[21]&&!leds[25]);
 HOLD(ARP);assert(!arp_armed&&rhythm.running==8);TAP(PLAY);sound(1);draw_step();assert(!rhythm.running&&!leds[12]&&!leds[21]);
 hb_module.note(0,64,0);HOLD(ARP);assert(arp_armed);HOLD(ARP);assert(!arp_armed&&!rhythm.running);
 HOLD(ARP);TAP(SEQ);TAP(REC);assert(rhythm.recording&&!arp_armed);TAP(REC);
 hb_module.cc(0,123,0);sound(1);draw_step();for(int i=12;i<41;i++)assert(!leds[i]);
 puts("PASS 128 MIDI pitches, bright/dim priority, held transposition and key up, 305 fastest single-block arp gates with page/preset change, SEQ, REC, stop, panic");
 saved=used=writes=extra_len=0;assert(!hb_module.init(&h));
 TAP(SAVE);TURN(SELECT,99);draw_step();assert(choice==127&&leds[9]==2);refuse=1;TAP(SAVE);assert(!writes&&!saved&&!used&&!extra_len&&draft.slot==24);
 refuse=0;TAP(SAVE);assert(writes==1&&draft.slot==127&&extra_len==928&&saved==232&&!used);
 assert(!hb_module.init(&h)&&draft.slot==127);TAP(SAVE);TAP(SAVE);draw_step();assert(leds[9]==1&&writes==1);
 now+=2000;draw_step();assert(leds[9]==2);
 extra_len=929;assert(!hb_module.init(&h)&&!more_ok&&bank_ok);TAP(SAVE);TURN(SELECT,99);TAP(SAVE);assert(writes==1);
 extra_len=928;refuse=1;assert(!hb_module.init(&h)&&!more_ok);refuse=0;extension[1].version=5;
 assert(!hb_module.init(&h)&&!more_ok&&bank_ok);TAP(SAVE);TURN(SELECT,99);TAP(SAVE);TAP(SAVE);assert(writes==1);
 puts("PASS separate 928 byte bank, refusal, reboot, timeout LED, malformed, future and failed extension reads protected");
}
