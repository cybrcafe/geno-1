// SPDX-License-Identifier: GPL-3.0-only
#pragma once
// LCD-endian RGB565. Each tag expands to exactly three pixels.
// Literal tag 255 is followed by three 5-bit palette indices, low bits first.
static void baseplate(void){
 const uint8_t *s=plate_code;
 uint16_t *d=screen;
 while(d<screen+240*240){
  unsigned tag=*s++;
  if(tag!=255){
   const uint16_t *t=plate_tri+tag*3;
   d[0]=t[0];d[1]=t[1];d[2]=t[2];
  }else{
   unsigned word=(unsigned)s[0]|((unsigned)s[1]<<8);
   s+=2;
   d[0]=plate_rgb[word&31];d[1]=plate_rgb[(word>>5)&31];d[2]=plate_rgb[word>>10];
  }
  d+=3;
 }
}
