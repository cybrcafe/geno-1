// SPDX-License-Identifier: GPL-3.0-only
// Degree motifs and onset masks. One bit per sixteenth, little end first.
// Call, answer, reprise and exit are assembled on the UI task.
static const int8_t motif[5][4][8]={
 {{0,0,7,0,2,3,4,2},{0,4,0,-1,0,7,6,4},{0,7,6,0,-2,-3,0,4},{0,0,2,3,2,0,-3,-1}},
 {{0,4,7,9,8,6,4,2},{4,7,6,4,5,4,2,1},{7,9,11,8,7,4,6,7},{0,2,3,7,6,5,4,1}},
 {{0,4,8,9,11,13,14,11},{0,7,4,9,8,4,2,4},{7,4,9,4,11,9,8,6},{0,2,4,7,11,12,9,8}},
 {{0,2,4,8,7,4,9,6},{4,2,0,6,5,4,7,2},{0,4,6,9,8,7,4,2},{2,4,7,11,8,6,4,1}},
 {{0,4,8,11,9,6,4,2},{7,6,4,1,0,4,2,6},{0,2,6,7,11,10,8,7},{4,8,7,5,2,1,0,2}}
};
static const uint16_t groove[5][6]={
 {0x6549,0x4953,0x9325,0x5251,0x9529,0x4b15},
 {0x2a95,0x4951,0x53a5,0x29c9,0xa549,0x6545},
 {0x77ff,0x6db7,0xdb6d,0x5f5b,0x6b6b,0xe757},
 {0x4925,0x5949,0x1149,0x5329,0x4945,0x2525},
 {0x1109,0x2081,0x1041,0x2121,0x4209,0x1089}
};
static const int8_t routes[][4]={{0,-2,-3,4},{0,3,5,4},{0,-3,-1,0},{0,2,3,-3},{0,-2,1,-1},{0,5,2,4},{0,4,1,3},{0,1,-2,4}};
static int melody_pitch(int degree){
 int p=recipe.root+tone_at(degree,recipe.scale);
 while(p<28)p+=12;
 while(p>95)p-=12;
 return p;
}
static int velocity_at(Phrase *p,int part,int i){
 return part?p->parts.vel[part-1][i]:p->velocity[i];
}
static int pitch_at(Phrase *p,int part,int i){
 return part?p->parts.note[part-1][i]:p->pitch[i];
}
static void put_tone(Phrase *p,int part,int i,int degree,int velocity,int dur){
 int mid=melody_pitch(degree);
 if(part&&mid==p->pitch[i])mid+=mid>80?-12:12;
 if(part==2&&mid==p->parts.note[0][i])mid+=mid>60?-12:12;
 if(!part){p->pitch[i]=mid;p->velocity[i]=velocity;}
 else{p->parts.note[part-1][i]=mid;p->parts.vel[part-1][i]=velocity;}
 p->parts.dur[part][i]=dur;
}
// First four attacks in scale degrees. Each group of six adjacent seeds
// covers all contours. The sound slot never enters the recipe.
enum { FALL, DROP, PEDAL_NOTE, ARCH, STEPS_DOWN, RISE };
static const int8_t head_phrase[5][6][4]={
 {{4,2,0,-1},{7,0,2,0},{0,0,4,0},{0,4,2,0},{7,4,2,0},{0,2,3,4}},
 {{7,6,4,2},{9,2,6,4},{4,4,2,6},{2,9,7,4},{11,9,7,6},{0,2,4,7}},
 {{11,9,7,4},{9,0,4,7},{0,0,7,4},{4,11,9,7},{9,7,4,2},{0,4,7,9}},
 {{9,7,4,2},{7,0,4,2},{2,2,4,0},{0,7,4,2},{7,4,2,0},{0,2,4,8}},
 {{7,4,2,0},{11,4,8,6},{0,0,4,2},{2,7,4,0},{9,7,6,4},{0,4,6,7}}
};
static int opening(void){
 static const uint8_t pick[5]={PEDAL_NOTE,FALL,ARCH,DROP,STEPS_DOWN};
 unsigned block=(recipe.seed-1)/6;
 return (pick[recipe.style]+(recipe.seed-1)%6+block*2u)%6;
}
static int intro_degree(int shape,int index){
 int d=head_phrase[recipe.style][shape][index];
 return d;
}
static void arrange(Phrase *p){
 int n=p->length,s=recipe.style,sp=recipe.space;
 unsigned state=0xb5297a4du*(recipe.seed+13u*s);
 unsigned a=rnd(&state),b=rnd(&state);
 int theme=a%4,feel=(a>>4)%6,route=(a>>9)%8;
 int8_t degree[64];
 int hand=0,unit=16,lead=opening();
 for(int i=0;i<n;i++){
  int bar=i/16,j=i%16,answer=form==REPLY&&(i/unit)%2;
  int role=(bar==2&&j<8)?0:bar;
  if(!j)hand=0;
  int shape=role==1&&((a>>12)&1)?(theme+1)%4:theme;
  int root=routes[route][role];
  int pulse=groove[s][(feel+(role==3?2:role==1?1:0))%6];
  int k=j;
  int attack=(pulse>>k)&1;
  unsigned v=rnd(&state);
  if(!k)attack=1;
  if(k==12&&form==REPLY)attack=1;
  if(role&&j==11&&s!=4)attack=1;
  if(k&&sp&&((v>>9)%10)<(unsigned)(sp*2+(k%4==0?-1:0)))attack=0;
  if(k&&sp==0&&s!=4&&((v&15)==3))attack=1;
  // On long pedals make room before the next attack. Force the second
  // gesture within a short loop, even with maximum rests.
  if((role==0||answer)&&k&&lead==PEDAL_NOTE&&k<4)attack=0;
  if((role==0||answer)&&k==(lead==PEDAL_NOTE?4:3)&&hand==1)attack=1;
  if(i==n-1)attack=(form==REPLY&&!k);
  if(i==n-2)attack=1;
  if(form==REPLY&&i%unit==unit-1&&i<n-2)attack=0;
  int d=motif[s][shape][hand&7];
  if(hand>=8)d=motif[s][shape][7-(hand&7)];
  if(hand&&((b>>(hand%15))&3)==1&&k%4)d+=(b&1)?1:-1;
  if(role==1&&hand&&s!=0&&((a>>15)&1))d=7-d;
  if(role==2&&hand&&j>=8)d-=2;
  if(role==3&&hand)d+=hand%2?1:-1;
  if(!k)d=0;
  if(role==0&&hand<4)d=intro_degree(lead,hand);
  if(answer){
   // Answer the call's actual gesture in contrary motion around the fifth.
   if(hand<4)d=intro_degree(lead,hand);
   d=(s==0?4:7)-d;
  }
  d+=root;
  if(i==n-3&&attack)d=(s==0?-1:6);
  if(i==n-2)d=s==1||s==3?7:0;
  degree[i]=d;
  if(!attack)continue;
  hand++;
  int vel=fit((k%4?91:113)+(int)((v>>5)&15)-8-6*answer,66,124);
  int dur=s==4?10:s==3?5:s==2?(v&1?2:1):s==0?(k?2:4):(k?3:5);
  if(k%4==0&&sp>=2)dur+=2;
  if(!k&&lead==PEDAL_NOTE&&(role==0||answer)&&dur<4)dur=4;
  if(i==n-2)dur=2;
  if(form==REPLY)dur=fit(dur,1,unit-i%unit);
  put_tone(p,answer,i,d,vel,dur);
  if(form==HARMONY){
   // Invert a third or sixth as the tune moves above the first octave.
   int h=d+(d-root>=7?-2:2);
   put_tone(p,1,i,h,vel*3/4,dur);
   if(!k||i==n-2||(!sp&&!(k%4)))put_tone(p,2,i,(i==n-2?0:root)+(s==0?4:-7),vel*2/3,7);
  }
 }
 // A slower opposite contour, a literal time-delayed imitation, or a
 // separate broken chord against a sustained root. Keep entrances distinct.
 for(int i=0;i<n;i++){
  int j=i%16,bar=i/16,root=routes[route][bar],bass=s==0;
  int beat=i%8,delay=(b&1)&&n>=16?5:3;
  if(form==COUNTER){
   static const int8_t opposite[][6]={{4,2,0,1,2,4},{2,0,4,6,4,2},{6,4,2,4,1,0}};
   int mask=(a&1)?0x49a4:0x9264;
   if(sp>=2)mask=0x4244;
   if(((mask>>j)&1)&&i<n-2){
    int last=i;while(last&&!p->pitch[last])last--;
    int d=opposite[b%3][(j/3+bar)%6]+root+(bass?7:-7);
    if((degree[last]-d)%7==0)d-=2;
    put_tone(p,1,i,d,78+6*(i%3),s==4?6:4);
   }
   if(i==n-2)put_tone(p,1,i,bass?4:-3,86,2);
  }else if(form==CANON&&i>=delay&&i<n-1&&p->pitch[i-delay]){
   put_tone(p,1,i,degree[i-delay]+(bass?4:-4),velocity_at(p,0,i-delay)*3/4,p->parts.dur[0][i-delay]);
  }else if(form==ORBIT){
   if(!beat)put_tone(p,2,i,root+(bass?7:-7),79,8);
   if(beat==2||beat==5||(!sp&&beat==7)){
    static const int8_t ring[]={2,4,6,4,2,4};
    put_tone(p,1,i,root+ring[(i/3+theme)%6]+(bass?7:0),beat==5?78:68,beat==2?3:2);
   }
  }
 }
 for(int l=0;l<3;l++){
  int stop=n;
  for(int i=n-1;i>=0;i--)if(pitch_at(p,l,i)){
   p->parts.dur[l][i]=fit(p->parts.dur[l][i],1,stop-i);stop=i;
  }
 }
}
