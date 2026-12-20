// SPDX-License-Identifier: GPL-3.0-only
// GENO-1 phosphor. No persistent state, audio PRNG, wall-clock waits or extra surface.
#include "mark.h"
#include "micro.h"
enum { LINE_AT=52, OPEN_AT=228, PEAK_AT=454, CUT_AT=635,
       DUST_AT=738, SET_AT=1484, HOLD_TO=1776 };
unsigned wake_next(unsigned t){
 if(t<LINE_AT)return LINE_AT;
 if(t<OPEN_AT+24)return OPEN_AT+24;
 if(t<PEAK_AT)return t+40;
 if(t<CUT_AT)return CUT_AT;
 if(t<DUST_AT)return DUST_AT;
 if(t<SET_AT+130)return t+84;
 if(t<HOLD_TO)return HOLD_TO;
 return t+48;
}
static void letter(int x,int y,int col,char c){
 unsigned mask=micro[(unsigned char)c-32];
 for(int j=0;j<4;j++)for(int k=0;k<3;k++,mask<<=1)
  if((mask&2048)&&(unsigned)(x+k)<240&&(unsigned)(y+j)<240)
   pixel(x+k,y+j,j==3?mix(col,0,16):col);
}
static int tube(unsigned t){
 // A single, centered exposure. Both sides share identical field boundaries.
 int dt=t<OPEN_AT?0:t<PEAK_AT?(int)t-OPEN_AT:PEAK_AT-OPEN_AT;
 int h=(dt*dt*120)/((PEAK_AT-OPEN_AT)*(PEAK_AT-OPEN_AT));
 for(int d=0;d<120;d++){
  int edge=d-h;
  unsigned c=edge>6?0:edge>3?0x0021:edge>1?0x08a4:edge==1?0x29c9:
             edge==0?0xdfff:edge>=-4?0x86dc:0xb75d;
  if(h==120)c=0xb75d;
  uint16_t a=flip(c),b=flip(h&&edge<0?mix(c,0,31):c);
  uint16_t *p=screen+240*(119-d),*q=screen+240*(120+d);
  for(int x=0;x<240;x++){p[x]=d&1?a:b;q[x]=d&1?b:a;}
 }
 // The light only grows before the cut. Rows beyond its halo stay black.
 return h<113?113-h:0;
}
static unsigned grain(unsigned k){
 k=(k^0xa753u)*0x45d9f3bu;
 return (k^(k>>16))*0x119de1f3u;
}
int wake_frame(unsigned t,unsigned prev){
 if(t>=LINE_AT&&t<CUT_AT)return tube(t);
 for(int i=0;i<57600;i++)screen[i]=0;
 if(t<DUST_AT)return 0;
 int elapsed=(int)t-DUST_AT;
 // Sparse ballistic dust trails the moving edge and dies out before the cut.
 for(unsigned k=0;k<95;k++){
  unsigned r=grain(k+3321);
  int age=elapsed-(int)(r&511)+35;
  if(age<0||age>=380+(int)((r>>11)&127))continue;
  int x=4+((r>>9)&255)-age/23;
  int y=8+((r>>18)&255);
  y+=((int)(r>>28)-8)*age/125;
  if(y<12||y>=228)continue;
  int col=age<116?0xabfa:age<238?0x44f1:age<342?0x238a:0x0965;
  pixel(x,y,col);
  if(!(k&7)&&age<180)pixel(x+1,y,col);
 }
 unsigned light=t<HOLD_TO?32:t>=WAKE_END?0:(WAKE_END-t)*32/(WAKE_END-HOLD_TO);
 for(int j=0;j<41;j++)for(int i=0;i<60;i++){
  char c=mark[j][i];if(c==' ')continue;
  int x=30+3*i,y=21+4*j;
  unsigned r=grain(60*j+i);
  int age=elapsed-11*i-(int)(r&63);
  if(age<-160)continue;
  if(age<0){
   // One glint per incoming cell. Motion converges on the actual ASCII mask.
   if((r&3)==0||age<-(int)(r>>24))continue;
   x+=(-age)*(18+(int)((r>>10)&31))/160;
   y+=age*((int)((r>>16)&63)-32)/128;
   if(y<12||y>=228)continue;
   pixel(x,y,age<-86?0x1b88:age<-34?0x67d1:0xbff6);
   if(age>=-74&&(r&4))pixel(x+1,y,0x34c9);
   continue;
  }
  int col=age<54?0x6fef:age<154?0xf7ff:0xdffb;
  letter(x,y,light==32?col:mix(col,0,light),c);
 }
 if(elapsed>=526){
  unsigned fade=elapsed<686?(unsigned)((elapsed-526)/5):light;
  mono(120,204,"CYBER CAFE",2,mix(0xdff7,0,fade));
 }
 // A delayed frame crossing the black cut must clear the entire old field.
 return prev<CUT_AT?0:12;
}
