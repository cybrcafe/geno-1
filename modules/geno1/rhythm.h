// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "dsp.h"
#include "rates.h"

#define SEQ_CAPACITY 64
// 75 bytes shared by the browser control mirror and the on-device panel.
// Only step, held and pitch are written by the audio callback (bytes 8..10).
typedef struct {
 uint8_t running,recording,bpm,gate,rate,order,length,cursor;
 uint8_t step,held,pitch;
 uint8_t notes[SEQ_CAPACITY];
} Rhythm;
_Static_assert(sizeof(Rhythm)==75,"transport mirror layout");
extern volatile Rhythm rhythm;
void rhythm_init(void);
void rhythm_note(unsigned id,unsigned key,unsigned velocity,unsigned branch);
void rhythm_direct(unsigned id,unsigned key,unsigned velocity,unsigned branch);
void rhythm_knob(int page,int index,int delta);
void rhythm_cursor(int delta);
void rhythm_play(int page);
void rhythm_stop(void);
void rhythm_rec(void);
void rhythm_rest(void);
void rhythm_toggle(void);
RT void rhythm_render(int32_t *out,uint32_t count);

// Browser only: a control mirror processes the same input as the worklet.
volatile Rhythm *rhythm_state(void);
uint8_t *rhythm_history(void);
void rhythm_ui(void);
unsigned rhythm_meter(void);
void rhythm_sync(unsigned packed);



void rhythm_revoice(unsigned keys_mode,unsigned branch);


extern unsigned arp_armed;
// Low byte: slot+1, or zero for Follow Main. Bit 8 selects the immutable published snapshot.
extern volatile unsigned seq_sound[3];
enum { PART_EVENT=12 };


enum { PIN_RUSH=4,PEDAL,CROSSOVER,OFFBEAT,HOOK,ORDER_COUNT };
typedef struct {uint16_t seed;uint8_t style,root,scale,length,space;} Recipe;
enum { ATLAS=0,SOLO,COUNTER,HARMONY,REPLY,CANON,ORBIT,FORM_COUNT };
typedef struct {uint8_t dur[3][64],note[2][64],vel[2][64];} Parts;
typedef struct {uint8_t length,pitch[64],velocity[64];Parts parts;} Phrase;
extern unsigned form,lane;
int seq_note(unsigned part,int i);
int seq_len(unsigned part,int i);
int seq_origin(unsigned part,int i);
void seq_shift(int id,int delta);
typedef struct {uint8_t seed,pin,reach,path;} MotionOptions;
extern Recipe recipe;
extern MotionOptions arp_opts;
extern unsigned generator_page,shape_page,can_undo;
extern volatile unsigned previewing;
const Phrase *candidate(void);
void phrase_change(int id,int delta);
int phrase_preview(void);
int phrase_commit(int restore);
void shape_change(int id,int delta);
int arp_point(unsigned i);
