// SPDX-License-Identifier: GPL-3.0-only
static const char *const order_name[]={"UP","DOWN","UP/DOWN","PLAYED","PIN RUSH","PEDAL","CROSS","OFFBEAT","HOOK"};
static void field14(int i,const char *name,const char *val){
 int x=30+60*i;mono(x,202,name,1,FOG);mono(x,218,val,1,IVORY);
}
static void phrase_screen(const char *msg){
 static const char *const types[]={"BASS","LEAD","PLUCK","KEYS","DRIFT"};
 static const char *const scales[]={"MINOR","DORIAN","MAJOR","PHRYG","HARM MIN"};
 static const char *const pauses[]={"FULL","LIGHT","OPEN","SPARSE"};
 const Phrase *p=candidate();
 int n=p->length,rows=(n+15)/16,lo=127,hi=0,playing=previewing?rhythm.step:255;
 static const char *const forms[]={"ATLAS","SOLO","COUNTER","HARMONY","REPLY","CANON","ORBIT"};
 for(int i=0;i<n;i++)for(int l=0;l<3;l++){
  int v=l?p->parts.note[l-1][i]:p->pitch[i];
  if(!v)continue;
  if(v<lo)lo=v;
  if(v>hi)hi=v;
 }
 char t[8];
 layer(spr_rail);
 if(msg)mono(120,37,msg,1,LIME);
 else{
  mono(74,37,"EDIT >",1,FOG);
  const char *label=forms[form];
  if(form==REPLY)label=n<=16?"CALL ONLY":"REPLY 16";
  if(form==ATLAS&&recipe.style==2&&recipe.seed==1)label="LEGACY 01";
  mono(149,37,label,1,LIME);
 }
 mono(38,57,"ALG",1,FOG);mono(79,57,types[recipe.style],1,IVORY);
 mono(149,57,"SELECT",1,FOG);digits(t,recipe.seed,1,0);mono(192,57,t,1,IVORY);
 int h=76/rows;
 for(int i=0;i<n;i++){
  int x=20+(i%16)*13,base=70+h*(1+i/16)-2;
  line(x-4,base,9,(i%4)?DIM:FOG);
  if(i==playing){line(x-5,base,11,LIME);line(x-5,base+1,11,LIME);}
 }
 // Runs wrap cleanly at column 16. Part A is paper, B is lime, C is grey.
 for(int l=2;l>=0;l--)for(int i=0;i<n;i++){
  int v=l?p->parts.note[l-1][i]:p->pitch[i];
  if(!v)continue;
  int c=l==0?IVORY:l==1?LIME:FOG;
  int j0=i,j1=i+p->parts.dur[l][i];
  while(j0<j1){
   int x=20+(j0%16)*13,end=(j0/16+1)*16;
   int y=70+h*(1+j0/16)-6-(hi>lo?(v-lo)*(h-9)/(hi-lo):0);
   if(end>j1)end=j1;
   line(x-4,y,(end-j0)*13-4,c);
   if(!l||j0==i)line(x-4,y+1,l?3:6,c);
   if(j0<=playing&&playing<end)line(16+(playing%16)*13,y-2,9,LIME);
   j0=end;
  }
 }
 mono(64,156,previewing?"PLAY STOP":rhythm.running?"STOP FIRST":"PLAY HEAR",1,IVORY);
 mono(176,156,"SEQ BACK",1,IVORY);
 mono(74,176,"HOLD EDIT APPLY",1,LIME);mono(181,176,can_undo?"SEL UNDO":"NO UNDO",1,can_undo?IVORY:DIM);
 read_note(t,recipe.root);field14(0,"ROOT",t);field14(1,"SCALE",scales[recipe.scale]);
 digits(t,n,1,0);field14(2,"STEPS",t);field14(3,"RESTS",pauses[recipe.space]);
}
static void shape_screen(const char *msg){
 static const char *const pins[]={"ROOT","FIFTH","OCTAVE"};
 static const char *const ranges[]={"TIGHT","OPEN","WIDE"};
 static const char *const paths[]={"HELD","DUSK","LIFT","TURN"};
 int mode=rhythm.order;
 char t[8];layer(spr_rail);
 mono(120,37,msg?msg:arp_armed?"ARMED  /  HOLD KEYS":rhythm.running==7?"ARP  /  PLAY STOP":rhythm.running==8?"SEQ  /  PLAY STOP":"SHAPE  /  HOLD ARP ARM",1,LIME);
 mono(38,59,"ALG",1,FOG);mono(85,59,order_name[mode],1,LIME);
 mono(151,59,"SELECT",1,FOG);digits(t,arp_opts.seed,1,0);mono(192,59,t,1,IVORY);
 if(mode<PIN_RUSH){
  mono(120,96,"HELD CHORD ORDER",1,IVORY);
  mono(120,117,"ALG > PIN RUSH FOR SHAPE",1,FOG);
 }else if(!rhythm.held){
  mono(120,94,mode==PIN_RUSH?"PIN / 1-3 MOVES / PIN":mode==CROSSOVER?"ABOVE AND BELOW PIN":mode==PEDAL?"ALTERNATING PIN":mode==HOOK?"CALL AND RESPONSE":"SYNCOPATED RESTS",1,IVORY);
  mono(120,116,"HOLD KEYS TO SEE NOTES",1,FOG);
 }else{
  int lo=127,hi=0;
  for(int i=0;i<32;i++){int v=arp_point(i);if(v<0)continue;if(v<lo)lo=v;if(v>hi)hi=v;}
  for(int i=0;i<32;i++){
   int v=arp_point(i),x=21+(i%16)*13,base=106+(i/16)*34;
   line(x-4,base,9,i==rhythm.step?LIME:DIM);
   if(v<0)continue;
   int y=base-5-(hi>lo?(v-lo)*21/(hi-lo):0);
   for(int k=0;k<3;k++)line(x-3,y+k,7,i==rhythm.step?LIME:IVORY);
  }
 }
 mono(68,155,arp_labels[rhythm.rate],1,IVORY);mono(132,155,"GATE",1,FOG);digits(t,rhythm.gate,0,1);mono(173,155,t,1,IVORY);
 mono(120,175,mode<PIN_RUSH?"K4 PATTERN / SEL BACK":"SELECT SEED / SEL BACK",1,LIME);
 field14(0,"PIN",mode>=PIN_RUSH?pins[arp_opts.pin]:"--");
 field14(1,"RANGE",mode>=PIN_RUSH?ranges[arp_opts.reach]:"--");
 field14(2,"CHORDS",mode>=PIN_RUSH?paths[arp_opts.path]:"--");field14(3,"PATTERN",order_name[mode]);
}
