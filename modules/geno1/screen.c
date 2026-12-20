// SPDX-License-Identifier: GPL-3.0-only
#include "screen.h"
#include "catalogue.h"
#include "rhythm.h"
#include "sprites.h"
#include "type.h"
#include "pixeltype.h"
uint16_t screen[240*240];
enum {IVORY=0xffbd,WHITE=0xffff,LIME=0xcfe9,DIM=0xadb3,FOG=0xded8};
static uint16_t flip(uint16_t c){return (uint16_t)((c>>8)|(c<<8));}
static uint16_t mix(uint16_t f,uint16_t b,unsigned a){
 unsigned x=((f&0xf81f)*a+(b&0xf81f)*(32-a))>>5;
 unsigned y=((f&0x07e0)*a+(b&0x07e0)*(32-a))>>5;
 return (x&0xf81f)|(y&0x07e0);
}
// All origins refer to the native 240 px Cycles render. Each span is
// [y,x,count,indices...], so transparent margins take no flash.
static void blit(const uint8_t *p,int x,int y){
 while(*p!=255){
  int row=*p++ +y,col=*p++ +x,n=*p++;
  if((unsigned)row>=240||col<0||col+n>240){p+=n;continue;}
  uint16_t *d=screen+row*240+col;
  for(;n;n--,d++){
   int k=*p++;
   if(k){uint16_t fg=colors[k];if(k>=166)fg=mix(fg,flip(*d),k>=223?9:20);*d=flip(fg);}
  }
 }
}
#include "plate.h"
static void halfblit(const uint8_t *p,const uint16_t *lut){
 while(*p!=255){
  int y=*p++,x=*p++,n=*p++;
  uint16_t *d=screen+y*240+x;
  for(int j=0;j<n;j+=2){
   unsigned v=*p++;
   if(v&15)d[j]=lut[v&15];
   if(v>>4)d[j+1]=lut[v>>4];
  }
 }
}
static void layer(const uint8_t *p){blit(p,0,0);}
static void pixel(int x,int y,int c){
 if((unsigned)x<240&&(unsigned)y<240)screen[y*240+x]=flip(c);
}
static void line(int x,int y,int n,int c){for(int i=0;i<n;i++)pixel(x+i,y,c);}
static void digits(char *b,int v,int two,int pct){
 if(v>=100)*b++='0'+v/100;
 if(two||v>=10)*b++='0'+v/10%10;
 *b++='0'+v%10;if(pct)*b++='%';*b=0;
}
static void mono(int cx,int y,const char *s,int z,int c){
 int n=0;while(s[n])n++;
 int x=cx-(n*6*z-z)/2;
 for(;*s;s++,x+=6*z){
  int j=*s;
  if(j==':'){pixel(x+2,y+1,c);pixel(x+2,y+5,c);continue;}
  if(j>='a'&&j<='z')j-=32;
  int k=j>='A'&&j<='Z'?j-55:j>='0'&&j<='9'?j-'0':
     j=='%'?36:j=='-'?37:j=='/'?38:j=='<'?39:j=='>'?40:j=='+'?41:j=='.'?42:j=='#'?43:-1;
  if(k<0)continue;
  for(int i=0;i<5;i++)for(int r=0;r<7;r++)if((glyphs[k][i]>>r)&1){
   pixel(x+i*z,y+r*z,c);
   if(z==2){pixel(x+i*z+1,y+r*z,c);pixel(x+i*z,y+r*z+1,c);pixel(x+i*z+1,y+r*z+1,c);}
  }
 }
}
static void type(int cx,int y,const char *s,int face,int c){
 const struct Glyph *a=face==2?face2:face?face1:face0;
 int w=0;for(int k=0;s[k];k++)w+=a[(unsigned char)s[k]].adv;
 int x=cx-w/2;
 while(*s){
  const struct Glyph *g=a+(unsigned char)*s++;
  int at=g->at;
  for(int j=0;j<g->h;j++)for(int i=0;i<g->w;i++){
   int v=ink[at++],u=x+g->left+i,b=y+g->top+j;
   if(v&&(unsigned)u<240&&(unsigned)b<240)pixel(u,b,mix(c,flip(screen[240*b+u]),(v+4)>>3));
  }
  x+=g->adv;
 }
}
static void value(int x,int y,int v,int face,int pct,int c){
 char b[6];digits(b,v,0,pct);type(x,y,b,face,c);
}
static const char *const groups[]={"OSCILLATORS","FM","PITCH AND NOISE","FILTER","FILTER ENVELOPE","AMP ENVELOPE","SHAPE AND RESPONSE","LFO","MODULATION","CHORUS","REVERB","STEREO AND EQ"};
static const char *const abbr[]={"OSC","FM","PIT","FLT","F.E","A.E","SHP","LFO","MOD","CHO","REV","EQ"};
static const char *const shortname[]={"WAV A","WAV B","BLEND","X FM","RATIO","TUNE","NOISE","PITCH","CUT","MODE","RES","DEPTH","DRIVE","FOLD","BIAS","ATT","DEC","SUS","REL","ATT","DEC","HOLD","TAIL","RATE","SHAPE","FLT","VIB","TREM","DEPTH","RATE","MIX","SWELL","MIX","FDBK","DAMP","SHIM","FINE","WAV A","WAV B","VEL","RTN","DEC","TRACK","VEL","WIDTH","BAL","BASS","AIR"};
#include "labels.h"
static int percent(const Seed *s,int i){return (int)(s->g[i]*100+.5f);}
static void header(int page,int focus,unsigned voices,int poly){
 static const char *const titles[]={"HOME","GROW","GENES","FX","GLO","ENV","LFO","ARP","SEQ"};
 mono(47,11,"GENO-1",2,IVORY);
 for(int j=10;j<25;j++)pixel(90,j,DIM);
 mono(101,14,">",1,LIME);type(137,23,titles[page],1,LIME);
 if(page==GENES_VIEW){
  int a=1+(focus&~3);char t[11];digits(t,a,1,0);t[2]='-';digits(t+3,a+3,1,0);
  t[5]='/';t[6]='4';t[7]='8';t[8]=0;mono(202,14,t,1,IVORY);
 }else if(rhythm.running&&page<7)mono(201,14,arp_armed?"ARMED":rhythm.running==7?"ARP >":"SEQ >",1,IVORY);
 else for(int j=0;j<6;j++){
  int x=173+9*j;
  if(j<poly)blit(spr_led0,x-1,15);
  if(voices&(1u<<j)){blit(spr_led1,x-1,15);blit(spr_led1,x-1,10);}
 }
}
void patch_text(char *buf,const Seed *s,int changed){
 int fac=is_factory(s->slot);
 *buf++=fac?'F':'U';digits(buf,fac?s->slot-23:user_id(s->slot)+1,1,0);while(*buf)buf++;
 *buf++=' ';*buf++=' ';
 const char *name=fac?names[s->slot-24]:"User seed";
 while(*name)*buf++=*name++;
 if(changed){*buf++=' ';*buf++='+';}
 *buf=0;
}
static void patch(const Seed *s){
 char t[24];patch_text(t,s,0);
 mono(120,37,t,1,IVORY);
}
static void mode(const Seed *s){
 char b[4];digits(b,s->branch+1,1,0);
 mono(24,92,s->mode?"KEYS":"BULB",1,FOG);
 mono(216,92,"BR",1,FOG);type(216,116,b,1,LIME);
}
static void controls(const Seed *s,int fx){
 static const char *const knobs[]={"GROW","MUTATE","SPACE","VOICES"};
 int v[]={s->grow,s->mutate,s->space,s->poly};
 for(int j=0;j<4;j++){
  int x=30+j*60,i=fx<0?0:gene_id((fx&~3)+j),sel=fx>=0&&(fx&3)==j;
  mono(x,202,fx<0?knobs[j]:shortname[i],1,sel?LIME:FOG);
  value(x,227,fx<0?v[j]:percent(s,i),1,fx>=0||j<3,sel?LIME:IVORY);
  if(fx>=0&&locked(s,i))blit(spr_lock1,x-6,182);
 }
}
static void play(const Seed *s,int focus,unsigned voices,int frame,const char *msg){
 layer(spr_vessel);layer(spr_rim);layer(spr_seed);layer(spr_rail);
 if(msg)mono(120,37,msg,1,LIME);
 else if(focus>=0)mono(120,37,groups[focus],1,LIME);
 else patch(s);
 if(focus>=0)frame=upright[focus];
 halfblit(rotor[frame],rotor_clut[frame]);
 for(int j=0;j<12;j++){
  const signed short *p=endpoints[frame][j];
  for(int k=0;k<4;k++){
   int id=gene_id(j*4+k);
   float t=(k+.12f+.76f*s->g[id])*.25f;
   int x=(int)(p[0]+t*(p[3]-p[0])+.5f),y=(int)(p[1]+t*(p[4]-p[1])+.5f);
   if(focus==j)blit(spr_pulse,x-6,y-6);
   else if((voices&63)&&((frame+j)%8==0))blit(spr_locus,x-4,y-4);
   else blit(p[2]+t*(p[5]-p[2])>0?spr_lit:spr_pearl,x-3,y-3);
  }
 }
 if(focus<0){
  mode(s);
  mono(25,148,"PRESET",1,FOG);mono(25,160,"SOUND",1,LIME);
  mono(215,148,"GLO",1,FOG);mono(215,160,"LIST",1,LIME);
 }
 else{
  for(int k=0;k<4;k++){
   int i=gene_id(4*focus+k),x=k<2?25:215,y=85+42*(k%2);
   mono(x,y,shortname[i],1,FOG);value(x,y+23,percent(s,i),0,1,LIME);
  }
 }
 controls(s,-1);
}
// Adjacent Cycles poses are mixed one LCD scanline at a time. The index 0
// always reveals the vessel under that pixel. No full-frame scratch buffer.
static const uint8_t *pose_row(const uint8_t *src,int y,uint8_t *row){
 while(*src==y){
  unsigned x=src[1],n=src[2];src+=3;
  for(unsigned i=0;i<n;i+=2){
   unsigned b=*src++;row[x+i]=b&15;
   if(i+1<n)row[x+i+1]=b>>4;
  }
 }
 return src;
}
static void dissolve(unsigned a,unsigned b,unsigned weight){
 if(!weight||a==b){halfblit(life[a],life_pal[a]);return;}
 if(weight>=32){halfblit(life[b],life_pal[b]);return;}
 const uint8_t *p=life[a],*q=life[b];
 const uint16_t *u=life_pal[a],*v=life_pal[b];
 static uint8_t row1[240],row2[240];
 while(*p!=255||*q!=255){
  int y=*q<*p?*q:*p;
  p=pose_row(p,y,row1);q=pose_row(q,y,row2);
  uint16_t *d=screen+y*240;
  for(int x=60;x<180;x++){
   int lo=row1[x],hi=row2[x];if(!(lo|hi))continue;
   uint16_t c=lo?u[lo]:d[x],t=hi?v[hi]:d[x];
   d[x]=flip(mix(flip(t),flip(c),weight));
   row1[x]=row2[x]=0;
  }
 }
}
static void symbiote(unsigned amount,unsigned frame){
 unsigned ms=(frame&65535u)-1u,start=frame>>16;
 unsigned q=(amount*512u+50)/100;
 if(!amount&&start&&start<=100&&ms<630){
  if(ms<360){
   // Ease the captured branch back to its core independent of the audio.
   float f=ms*(1.f/360);q=(unsigned)(start*5.12f*(1.f-f*f*(3-2*f))+.5f);
  }else{
   static const uint8_t close[]={0,17,18,19,20,0};
   unsigned t=(ms-360)*32/54,i=t>>5;
   dissolve(close[i],close[i+1],t&31);return;
  }
 }
 if(q>=512)halfblit(life[16],life_pal[16]);
 else dissolve(q>>5,(q>>5)+1,q&31);
}

static void grow(const Seed *s,unsigned voices,const char *msg,unsigned frame){
 layer(spr_vessel);layer(spr_rim);symbiote(s->grow,frame);halfblit(spr_ports,pal_ports);layer(spr_rail);
 if(msg)mono(120,37,msg,1,LIME);else patch(s);
 mode(s);mono(24,116,"SELECT",1,FOG);mono(24,128,"GLIDE",1,LIME);mono(216,128,"ALG",1,FOG);
 mono(26,154,"SEL",1,DIM);mono(26,165,"PLANT",1,IVORY);

 mono(214,154,"HOLD",1,DIM);mono(214,165,"UNDO",1,IVORY);
 for(int j=0;j<12;j++){
  int x=branch_xy[j][0],y=branch_xy[j][1];
  if(j==s->branch){
   blit(spr_locator,x-12,y-12);blit(spr_satellite,x-10,y-10);
  }
  if(s->mode?((voices&63)&&s->branch==j):(voices&(1u<<(8+j)))){blit(spr_sounding,x-13,y-13);blit(spr_pulse,x-6,y-6);}
 }
 controls(s,-1);
}
static void edit_page(const Seed *s,int focus,int mode_id,const char *msg,unsigned voices){
 static const char *const left[]={"DET","VEL","DEC","ENV","END","REL","TRK","W B","VEL","SWL","SHM","AIR"};
 static const char *const right[]={"W A","RAT","FIN","CUT","ATT","ATT","DRV","SPD","FLT","DPT","MIX","WID"};
 int base=focus&~3,g=base/4;
 layer(spr_rail);mono(120,37,msg?msg:groups[g],1,msg?LIME:IVORY);
 if(!msg){mono(27,37,"ALG",1,FOG);mono(212,37,"< >",1,LIME);}
 if(mode_id!=GENES_VIEW){
  if(mode_id==ENV_VIEW||mode_id==LFO_VIEW){
   layer(mode_id==ENV_VIEW?spr_env:spr_lfo);
   for(int j=0;j<4;j++){
    int v=percent(s,gene_id(base+j)),active=base+j==focus;
    int x=mode_id==ENV_VIEW?30+60*j:phase_xy[j][v][0];
    int y=mode_id==ENV_VIEW?148-(72*v+50)/100:phase_xy[j][v][1];
    char tag[]="K1";tag[1]+=j;mono(30+60*j,54,tag,1,active?LIME:FOG);
    if(active)blit(spr_lime,x-9,y-9);else blit(spr_silver,x-8,y-8);
    if(active&&(voices&63))blit(spr_locator,x-12,y-12);
   }
   type(120,179,labels[gene_id(focus)],1,LIME);controls(s,focus);return;
  }
  layer(spr_space);
  for(int i=0;i<6;i++)if(voices&(1u<<i))blit(spr_locus,16+12*i,62);
  type(120,178,labels[gene_id(focus)],0,LIME);
  controls(s,focus);return;
 }
 layer(spr_genes);
 for(int j=-1;j<=4;j++){
  int id=gene_id(base+j),v=percent(s,id),selected=base+j==focus;
  int x=j==-1?18:j==4?222:54+44*j;
  int y=119-(int)(44*s->g[id]+.5f);
  if(j<0||j==4){
   blit(spr_neighbor,x-5,y-5);
   mono(x,137,j<0?"<":">",1,FOG);mono(x,150,abbr[(g+(j<0?11:1))%12],1,DIM);
   mono(x,164,j<0?left[(g+11)%12]:right[(g+1)%12],1,FOG);
   continue;
  }
  if(selected)blit(spr_lime,x-9,y-9);
  else blit(spr_silver,x-8,y-8);
  if(selected&&(voices&63))blit(spr_locator,x-12,y-12);
  blit(selected?spr_tile1:spr_tile0,x-22,131);
  char tag[]="K1";tag[1]+=j;
  mono(x,54,tag,1,selected?LIME:FOG);
  mono(x,139,shortname[id],1,selected?LIME:IVORY);
  value(x,166,v,0,1,selected?LIME:WHITE);
  if(locked(s,id))blit(spr_lock1,x-6,179);
 }
 int id=gene_id(focus);
 mono(30,205,"ID",1,DIM);
 char t[4];digits(t,id+1,1,0);mono(30,218,t,1,IVORY);
 type(120,220,labels[id],1,IVORY);
 mono(120,201,"EDIT > GROW",1,FOG);
  mono(210,205,"SEL",1,DIM);

 mono(210,218,locked(s,id)?"UNLOCK":"LOCK",1,locked(s,id)?LIME:FOG);
}
static void presets(int slot,unsigned used,unsigned oldmask,int hear,const char *msg){
 static const char *const sections13[]={"ALL","USER","BASS","PADS","KEYS","LEADS","PLUCKS","TEXTURES","FX"};
 int fac=is_factory(slot),idx=row_of(slot),count=section_size();
 mono(17,37,"<",1,FOG);mono(223,37,">",1,FOG);
 mono(54,37,sections13[section13],1,LIME);
 mono(125,37,!section13?sections13[2+sections[slot-24]]:fac?"FACTORY":"SEEDS",1,IVORY);
 char num[9],*p=num;digits(p,1+idx/6,0,0);while(*p)p++;*p++='/';digits(p,(count+5)/6,0,0);mono(192,37,num,1,FOG);
 for(int k=0;k<6;k++){
  int j=idx/6*6+k,y=57+23*k,sel=j==idx;
  if(j>=count)break;
  int id=at_row(j),i=fac?id-SLOTS:user_id(id);
  char b[5];b[0]=fac?'F':'U';digits(b+1,i+1,1,0);
  if(sel){mono(14,y+8,">",1,LIME);line(12,y+22,216,LIME);}
  mono(35,y+8,b,1,sel?LIME:FOG);
  type(118,y+16,fac?names[i]:(used&(1u<<i))?"Saved seed":(oldmask&(1u<<i))?"Legacy seed":"Empty",1,sel?LIME:IVORY);
  if(sel&&hear==2)mono(205,y+8,"SAVE",1,LIME);
  else if(sel&&hear==1)mono(207,y+8,"HEAR",1,LIME);
  else if(!fac&&(oldmask&(1u<<i)))mono(205,y+8,sel?"LFO OLD":"OLD",1,FOG);
 }
 if(hear==2){
  mono(30,205,"SELECT",1,FOG);mono(30,218,"SLOT",1,IVORY);
  mono(90,205,"SAVE",1,FOG);mono(90,218,"WRITE",1,LIME);
  mono(150,205,"HOME",1,FOG);mono(150,218,"EXIT",1,IVORY);
 mono(120,201,"EDIT > GROW",1,FOG);
  mono(210,205,"GLO",1,FOG);mono(210,218,"CANCEL",1,IVORY);
 }else{
 mono(30,205,"PLAY",1,FOG);mono(30,218,rhythm.running?"STOP":"HEAR",1,LIME);
 mono(90,205,"SEL",1,FOG);mono(90,218,"LOAD",1,IVORY);
 mono(150,205,"ALG",1,FOG);mono(150,218,"BANK",1,IVORY);
 mono(210,205,"GLO",1,FOG);mono(210,218,"BACK",1,IVORY);
 }

 if(msg)mono(167,14,msg,1,LIME);
}
static void read_note(char *dst,int n){
 static const char *const pitch[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
 if(!n){dst[0]='-';dst[1]='-';dst[2]=0;return;}
 const char *src=pitch[n%12];
 while(*src)*dst++=*src++;
 if(n<12){*dst++='-';*dst++='1';}else *dst++='0'+n/12-1;
 *dst=0;
}
static void bead(int x,int y,const uint8_t a[16][16]){
 for(int j=0;j<16;j++)for(int k=0;k<16;k++){
  int v=a[j][k];if(v)screen[(y+j-8)*240+x+k-8]=pal_matrix[v];
 }
}
#include "phrase_ui.inc"
static void performance(int page,const char *msg,unsigned frame,int focus){
 int seq=page==SEQ_VIEW,running=rhythm.running,rec=rhythm.recording,grid=seq&&frame==1;
 int pos=rhythm.step,n=rhythm.length,cur=rhythm.cursor;
 unsigned rate=rhythm.rate<ARP_RATE_COUNT?rhythm.rate:ARP_DEFAULT_RATE;
 char t[8];
 if(generator_page){phrase_screen(msg);return;}
 if(shape_page){shape_screen(msg);return;}
 layer(spr_rail);
 if(msg)mono(120,37,msg,1,LIME);
 else if(seq){
  mono(83,37,"NOTES",1,grid?DIM:LIME);mono(117,37,"/",1,DIM);mono(148,37,"GRID",1,grid?LIME:DIM);
  line(grid?136:68,46,grid?24:30,LIME);
 }else mono(120,37,arp_armed?(rhythm.held?"AUTO   RELEASE TO STOP":"ARMED   HOLD KEYS"):running==SEQ_VIEW?"SEQ ON   PLAY > STOP":running==ARP_VIEW?(rhythm.held?"ON   PLAY > STOP":"ON   HOLD A CHORD"):"OFF   PLAY > START",1,LIME);
 if(!seq)mono(120,53,arp_armed?"HOLD ARP OFF / SEL SHAPE":"HOLD ARP ARM / SEL SHAPE",1,FOG);
 else if(!rec){
  int slot=(int)(seq_sound[lane]&255u)-1;
  if(slot>=0){Seed label;label.slot=slot;char shortname[24];patch_text(shortname,&label,0);mono(84,51,shortname,1,LIME);}
  else mono(84,51,"SOUND: FOLLOW MAIN",1,FOG);
  mono(120,189,"HOLD SEL GEN / SEQ+PRESETS SOUND",1,FOG);
  char d[8]={'A'+lane,' ','X',0};
  digits(d+3,seq_len(lane,cur),1,0);mono(187,51,d,1,LIME);
 }
 if(grid){
  for(int i=0;i<64;i++){
   int x=57+18*(i&7),y=66+16*(i>>3);
   int src=seq_origin(lane,i);
   bead(x,y,i>=n?bead2:src==i&&seq_note(lane,i)?bead0:bead1);
   if(i<n&&src!=i){line(x-4,y,9,LIME);line(x-4,y+1,9,LIME);}
   if(i<n)for(int l=0;l<3;l++)if(l!=(int)lane&&seq_note(l,i)&&seq_origin(l,i)==i)line(x-5+l*4,y+6,2,FOG);
   if(i==cur)bead(x,y,bead3);
   if(running==SEQ_VIEW&&i==pos)bead(x,y,bead4);
  }
  mono(26,77,"STEP",1,FOG);digits(t,cur+1,1,0);type(26,104,t,1,LIME);
  mono(214,77,rec?"REC":running==SEQ_VIEW?"PLAY":"STOP",1,FOG);
  if(running==SEQ_VIEW&&pos<64){digits(t,pos+1,1,0);type(214,104,t,1,IVORY);}
  else mono(214,95,rec?"ARM":"--",1,rec?LIME:DIM);
  mono(26,132,rec?"HOLD":"SEQ+K3",1,FOG);mono(26,145,rec?"VIEW":"PART",1,IVORY);
  mono(214,132,rec?"SEQ":"SEQ+K4",1,FOG);mono(214,145,rec?"REST":"HOLD",1,IVORY);

 }else if(seq){
  // A sliding 16-note window into the same pattern as the sphere matrix.
  int first=cur<7?0:cur>55?48:cur-7;
  for(int j=0;j<16;j++){
   int i=first+j,x=22+28*(j&7),y=87+53*(j>>3),active=running==SEQ_VIEW&&pos==i;
   int on=i<n;
   blit(i==cur?spr_pad1:on?spr_pad0:spr_pad2,x-14,y-23);
   digits(t,i+1,1,0);mono(x,y-16,t,1,i==cur?LIME:on?FOG:DIM);
   if(on){
    int src=seq_origin(lane,i),v=seq_note(lane,src);
    read_note(t,v);mono(x,y-5,src==i?t:"---",1,i==cur||src!=i?LIME:IVORY);
    if(v&&src==i){
     t[0]='X';digits(t+1,seq_len(lane,i),0,0);mono(x,y+7,t,1,seq_len(lane,i)>1?LIME:FOG);
    }
    if(src!=i){line(x-9,y+9,18,LIME);line(x-9,y+10,18,DIM);}
    if(active){line(x-10,y+16,20,LIME);line(x-10,y+17,20,LIME);}
   }
  }
  if(running==SEQ_VIEW&&pos<64){
   digits(t,pos+1,1,0);mono(44,176,"PLAY",1,DIM);mono(71,176,t,1,IVORY);
   read_note(t,rhythm.pitch);mono(100,176,t,1,LIME);
   mono(178,176,"SEQ+K4 HOLD",1,FOG);
  }else mono(120,176,rec?"REC / KEY NOTE / SEQ REST":running==ARP_VIEW?"ARP RUN / PLAY > STOP":"SEQ+K3 PART   /   SEQ+K4 HOLD",1,FOG);
 }else{
  layer(spr_arp);
  for(int i=0;i<16;i++){
   int x=22+i*13;
   if(i<rhythm.held)blit(spr_led1,x-6,143);
   if(pos<64&&(pos%16)==i&&running==ARP_VIEW)blit(spr_lime,x-9,reed_y[i]-9);
  }
  static const char *const group[]={"STRAIGHT","DOTTED","TRIPLET","PER BEAT","PER 2 BEATS","LONG","32NDS","CYCLES"};
  int g=arp_group(rate);
  mono(27,155,"ALG",1,FOG);
  mono(79,155,group[g],1,LIME);
  mono(177,155,g<3?"ARP > ODD":"ARP > STD",1,FOG);
  if(focus==1){
   if(g==3||g==4){
    digits(t,arp_ratios[rate][1],0,0);mono(28,175,t,1,IVORY);
    mono(72,175,g==3?"IN 1 BEAT":"IN 2 BEATS",1,FOG);
   }else{
    int i=arp_pos(rate);
    mono(33,175,i?arp_labels[arp_ordered[i-1]]:"--",1,DIM);
    mono(65,175,"< K2 >",1,LIME);
    mono(98,175,i<39?arp_labels[arp_ordered[i+1]]:"--",1,DIM);
   }
  }else mono(66,175,focus==0?"K1  TEMPO":focus==2?"K3  NOTE LENGTH":"K4  NOTE ORDER",1,LIME);
  mono(148,175,"HELD",1,DIM);digits(t,rhythm.held,0,0);mono(173,175,t,1,IVORY);
  read_note(t,running==ARP_VIEW?rhythm.pitch:0);mono(207,175,t,1,LIME);
  line(12+focus*60,232,36,LIME);
 }
 mono(30,202,"BPM",1,FOG);mono(90,202,seq?"LENGTH":"RATE",1,FOG);
 mono(150,202,"GATE",1,FOG);mono(210,202,seq?"PITCH":"ORDER",1,FOG);
 value(30,227,rhythm.bpm,1,0,IVORY);
 if(seq)value(90,227,n,1,0,IVORY);else type(90,227,arp_labels[rate],1,focus==1?LIME:IVORY);
 value(150,227,rhythm.gate,1,1,IVORY);
 if(seq){read_note(t,seq_note(lane,seq_origin(lane,cur)));mono(210,216,t,1,LIME);}
 else mono(210,216,order_name[rhythm.order],1,LIME);
}
void display(const Seed *s,int page,int focus,unsigned voices,unsigned frame,unsigned occupied,unsigned oldmask,int audition,const char *msg){
 baseplate();layer(spr_ooze);
 if(page==PRESET_VIEW&&msg){
  mono(47,11,"GENO-1",2,IVORY);
 }else header(page,focus,voices,s->poly);
 switch(page){
 case PLAY_VIEW:play(s,focus,voices,frame%32,msg);break;
 case GROW_VIEW:grow(s,voices,msg,frame);break;
 case GENES_VIEW:case SPACE_VIEW:case ENV_VIEW:case LFO_VIEW:edit_page(s,focus,page,msg,voices);break;
 case ARP_VIEW:case SEQ_VIEW:performance(page,msg,frame,focus);break;
 case PRESET_VIEW:presets(focus,occupied,oldmask,audition,msg);break;
 }
}

#include "wake.h"
