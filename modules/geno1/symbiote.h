// SPDX-License-Identifier: GPL-3.0-only
// Two native Cycles passes share just two scanlines, including during Plant.
// The center pass must be blended against the *live* ink below it.
#include "sine.h"
static const uint8_t *cell_row(const uint8_t *p,int y,uint8_t *row){
 while(*p==y){
  int x=p[1]-60,n=p[2];p+=3;
  while(n--)row[x++]=*p++;
 }
 return p;
}
static uint16_t coat(unsigned i,uint16_t under,const uint16_t *ink,const uint8_t *alpha){
 return i?(alpha[i]==32?ink[i]:mix(ink[i],under,alpha[i])):under;
}
static void cell_pass(const uint8_t *const *poses,const uint16_t *ink,const uint8_t *alpha,
                      unsigned a,unsigned b,unsigned w){
 const uint8_t *p=poses[a],*q=poses[b];
 if(!w||a==b){
  while(*p!=255){
   uint16_t *d=screen+p[0]*240+p[1];
   int n=p[2];p+=3;
   while(n--){*d=flip(coat(*p++,flip(*d),ink,alpha));++d;}
  }
  return;
 }
 static uint8_t ra[120],rb[120];
 while(*p!=255||*q!=255){
  int y=*q<*p?*q:*p;
  p=cell_row(p,y,ra);q=cell_row(q,y,rb);
  uint16_t *d=screen+y*240+60;
  for(int x=0;x<120;x++){
   unsigned i=ra[x],j=rb[x];if(!(i|j))continue;
   uint16_t back=flip(d[x]);
   d[x]=flip(mix(coat(j,back,ink,alpha),coat(i,back,ink,alpha),w));
   ra[x]=rb[x]=0;
  }
 }
}
// The pressure vessel is centered between pixel centers. Clip each of the
// four coverage samples, including the final hairline against its glass lip.
static void vein_pixel(int x,int y,uint16_t c,unsigned k){
 int dx=x*2-239,dy=y*2-245;
 if(k&&dx*dx+dy*dy<=121*121){
  uint16_t *d=screen+240*y+x;
  *d=flip(mix(c,flip(*d),k));
 }
}
static void deposit(int x,int y,uint16_t c,unsigned opacity){
 int u=x&15,v=y&15;x>>=4;y>>=4;
 vein_pixel(x,  y,  c,(opacity*(16-u)*(16-v)+128)>>8);
 vein_pixel(x+1,y,  c,(opacity*u*(16-v)+128)>>8);
 vein_pixel(x,  y+1,c,(opacity*(16-u)*v+128)>>8);
 vein_pixel(x+1,y+1,c,(opacity*u*v+128)>>8);
}
static float turn_sin(float angle){
 float z=angle+512.f;
 unsigned i=(unsigned)z;float a=sin256[i&255];
 return a+(z-i)*(sin256[(i+1)&255]-a);
}
// Twelve anchored polar splines. Each pair of daughter vessels shares its
// parent's position exactly at the fork. Neither time nor RNG enters the
// path, so returning to an encoder position returns to the same pixels.
static void vessels(unsigned q,unsigned mutation){
 static const uint16_t tint[12]={
  0xc7e7,0xff89,0xfb92,0xfaf5,0xff28,0xafe6,
  0x47f5,0x4fdf,0x867f,0x47f6,0x7feb,0xff4a
 };
 static const signed char offsets[12]={-1,1,-2,1,0,-1,0,1,-1,1,-2,0};
 if(!q)return;
 float m=(float)(mutation-2)*(1.f/43),g=q*(1.f/512);
 for(int j=0;j<12;j++){
  float phase=(float)(j*97+11);
  float axis=(j+.5f)*(256.f/12)+offsets[j];
  float reach=7+53.5f*g+(31-(j*7%5)*2)*g*(1-g);
  for(int k=4;k>=0;k--){
   int side=((j+k)&1)?-1:1;
   int root=k==0?6:k==1?16+(j*7%12):k==2?28+(j*11%7):k==3?33+(j*5%8):43+(j*5%6);
   float end=reach;
   if(k){
    float dist=k==1?12+m*21:k==2?4+m*23:k==3?m*22:m*19-5.f;
    float cap=root+dist-(j*7%4);
    if(end>cap)end=cap;
   }
   if(end<=root)continue;
   uint16_t color=tint[j];
   if(k)color=mix(tint[(j+side+12)%12],color,k>2?15:9);
   int px=0,py=0;
   for(int r=root;r<=61;r++){
    float radius=r<end?r:end;
    float bend=turn_sin(phase+radius*4.35f)+.36f*turn_sin(phase*1.65f+radius*9.4f)
              +.14f*turn_sin(phase*.83f+radius*13.6f);
    float a=axis+bend*(1.3f+3.55f*m);
    if(k){
     float t=radius-root;
     a+=side*t*(.51f+.22f*turn_sin(phase+t*6.2f)+.12f*turn_sin(phase*1.4f+t*10.2f));
    }
    int x=(int)(1912.5f+16*radius*turn_sin(a+64));
    int y=(int)(1960.5f+16*radius*turn_sin(a));
    if(r>root){
     int dx=x-px,dy=y-py,lx=dx<0?-dx:dx,ly=dy<0?-dy:dy;
     // One subpixel stroke, thick at the root, tapering at the rim.
     int n=1+((lx>ly?lx:ly)>>4);
     unsigned level=k>2?17:k?23:31;
     if(k&&end-root<4)level=(unsigned)(level*(end-root)*.25f);
     float fade=end-radius;
     if(fade<5)level=(unsigned)(level*(.32f+.135f*fade));
     for(int z=1;z<=n;z++)deposit(px+dx*z/n,py+dy*z/n,color,level);
    }
    if(r>=end)break;
    px=x;py=y;
   }
  }
 }
}
static void symbiote(unsigned amount,unsigned mutation,unsigned frame){
 unsigned ms=(frame&65535u)-1u,start=frame>>16;
 unsigned q=(amount*512u+50)/100,a,b,w;
 if(!amount&&start&&start<=100&&ms<360){
  float f=ms*(1.f/360);q=(unsigned)(start*5.12f*(1.f-f*f*(3-2*f))+.5f);
 }
 a=q>>5;b=a<16?a+1:16;w=q&31;
 if(!amount&&start&&start<=100&&ms>=360&&ms<630){
  static const uint8_t close[]={0,17,18,19,20,0};
  unsigned t=(ms-360)*32/54,i=t>>5;
  a=close[i];b=close[i+1];w=t&31;
 }
 cell_pass(bud_poses,bud_ink,bud_opacity,a,b,w);
 vessels(q,mutation);
 cell_pass(core_poses,core_ink,core_opacity,a,b,w);
}

