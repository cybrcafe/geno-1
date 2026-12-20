// SPDX-License-Identifier: GPL-3.0-only
// Offline panel preview. Same module descriptor as on FM-1.
#include "module.c"
void *memcpy(void *d,const void *s,unsigned n){for(unsigned i=0;i<n;i++)((char *)d)[i]=((const char *)s)[i];return d;}
void *memset(void *d,int c,unsigned n){for(unsigned i=0;i<n;i++)((char *)d)[i]=c;return d;}
static unsigned millis,leds,frames,writes;
static struct {unsigned setting,size;char nv[240],data[sizeof(Seed)*SLOTS];} storage;
static uint8_t lights[41];
static unsigned auxlen;
static uint8_t aux[sizeof more];
unsigned led(unsigned id){return id<41?lights[id]:0;}
static int load(void *p,unsigned n){if(n!=storage.setting)return -1;memcpy(p,storage.nv,n);return 0;}
static void save(const void *p,unsigned n){if(n<=240){memcpy(storage.nv,p,n);storage.setting=n;}}
static int get(unsigned slot,void *p,unsigned n){
 if(slot==EXTRA_BANK){if(!auxlen)return -1;if(!n)return auxlen;if(n>auxlen)n=auxlen;memcpy(p,aux,n);return n;}
 if(slot!=MOTION_BANK||!storage.size||storage.size>sizeof storage.data)return -1;
 if(!n)return storage.size;if(n>storage.size)n=storage.size;
 memcpy(p,storage.data,n);return n;
}
static int put(unsigned slot,const void *p,unsigned n){
 if(slot==EXTRA_BANK&&n==sizeof aux){memcpy(aux,p,n);auxlen=n;writes++;return 0;}
 if(slot!=MOTION_BANK||n!=sizeof storage.data)return -1;
 memcpy(storage.data,p,n);storage.size=n;writes++;return 0;
}
static unsigned ms(void){return millis;}
static void base(unsigned k){(void)k;}
static void logmsg(const char *s){(void)s;}
static void light(unsigned id,unsigned v){if(id<41)lights[id]=v;if(id<14)leds=(leds&~(1u<<id))|((!!v)<<id);}
static void blit(int x,int y,int w,int h,const uint16_t *s){(void)x;(void)y;(void)w;(void)h;(void)s;frames++;}
static const hb_host_t host={.abi=HB_ABI,.size=sizeof host,.ms=ms,.load=load,.save=save,.bank_save_n=put,.bank_load_n=get,.key_base=base,.log=logmsg,.blit=blit,.led=light};
void boot(void){millis=0;frames=0;hb_module.init(&host);hb_module.draw(1);}
void ev(unsigned time,unsigned kind,unsigned id,int amount){millis=time;hb_module.ui(kind<<24|id,amount);}
unsigned paint(unsigned time){millis=time;hb_module.draw(0);return (unsigned)screen;}
unsigned check(unsigned k){
 unsigned v[]={leds,frames,view,draft.slot,rhythm.running,rhythm.held,rhythm.pitch,rhythm.rate,activity,intro,writes,seq_grid,draft.grow,events_lost,rhythm.recording,choice,saving,rhythm.cursor,rhythm.length,arp_focus,locked(&draft,gene_id(cursor)),draft.mode,occupied,section13,arp_armed,octave+3,generator_page,shape_page,previewing,can_undo,recipe.seed,recipe.style,recipe.length,rhythm.order,arp_opts.pin,arp_opts.reach,arp_opts.path,rhythm.step,tail,form,lane,seq_len(lane,rhythm.cursor),recipe.root,recipe.scale,recipe.space};
 if(k>=45&&k<48)return seq_sound[k-45]&255u;
 if(k>=100&&k<164)return rhythm.notes[k-100];
 if(k>=200&&k<264)return candidate()->pitch[k-200];
 if(k>=300&&k<492)return seq_note((k-300)/64,(k-300)%64);
 if(k>=500&&k<692)return seq_len((k-500)/64,(k-500)%64);
 if(k>=700&&k<892){int l=(k-700)/64,i=(k-700)%64;return l?candidate()->parts.note[l-1][i]:candidate()->pitch[i];}
 return k<sizeof v/sizeof v[0]?v[k]:0;
}
static int32_t buf[512];
unsigned samples(void){memset(buf,0,sizeof buf);hb_module.render(buf,256);return (unsigned)buf;}
void panic(void){hb_module.cc(0,123,0);}




// Browser listening shortcuts. No patch or sequence writes.
int example(unsigned time,int preset,int style,int seed,int root,int scale,int space,int length,int which){
 millis=time;
 if(saving||rhythm.recording||(rhythm.running&&!previewing)||audition||preset<1||preset>100||
    style<0||style>4||seed<1||seed>999||root<32||root>71||scale<0||scale>4||space<0||space>3||length<8||length>64||which<0||which>=FORM_COUNT)return 0;
 dismiss();page(SEQ_VIEW);
 if(!is_factory(draft.slot)){for(int i=0;i<USERS&&!is_factory(draft.slot);i++)quick(1);}
 quick(preset-1-(draft.slot-SLOTS));
 recipe=(Recipe){seed,style,root,scale,length,space};form=which;phrase_change(0,0);
 notice=0;generator_page=1;update++;
 return phrase_preview();
}
