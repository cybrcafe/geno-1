// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <stdint.h>
#define GENES 48
#define VOICES 6
#define BRANCHES 12
#define SLOTS 24 /* legacy record boundary, never move */
#define FACTORIES 100
#define USERS 28
#define TOTAL (FACTORIES+USERS)
static inline int is_factory(int s){return s>=SLOTS&&s<SLOTS+FACTORIES;}
static inline int user_id(int s){return s<SLOTS?s:s-FACTORIES;}
static inline int user_slot(int u){return u<SLOTS?u:u+FACTORIES;}
typedef struct {float g[36];uint32_t salt;uint8_t grow,mutate,poly,glide,space,branch,mode,slot;uint32_t tag;} Legacy;
typedef struct {uint8_t bytes[216];} Aether;
typedef struct {float g[GENES]; uint32_t salt; uint8_t grow,mutate,poly,glide,space,branch,mode,slot; uint32_t tag;uint8_t locks[6],version,reserved;
 // v3 extension. Route depths are bipolar around 128. Timing is per note.
 uint8_t motion,delay,rise,settle,drift,blend,fm,cut,wave,lfodelay,lfofade,free_run;
 uint8_t model,strike,damping,material;
} Seed;
_Static_assert(sizeof(Seed)==232 && sizeof(Legacy)==160,"storage layout");
static inline __attribute__((always_inline)) int locked(const Seed *s,int i){return (s->locks[i>>3]>>(i&7))&1;}
int migrate(Seed *out,const Legacy *old);
int migrate2(Seed *out,const Aether *old);
void edit_gene(unsigned i,int v);
typedef struct {Seed seed;float child[12][48];unsigned family,voice_seed;float macro[3];} Garden;
extern Garden plants[2];
extern volatile unsigned live;
extern Seed draft;
extern unsigned generation;
int factory_seed(Seed *out,unsigned index);
void factory(unsigned index);
typedef struct {Seed seed;unsigned voice_seed;float macro[2];} PartSound;
extern PartSound part_sounds[3][2];
void part_sound_prepare(unsigned lane,unsigned bank,const Seed *seed);
void genetics(void);
void publish(void);
void plant(void);
void reroll(void);
int valid(const Seed *p);
static inline __attribute__((always_inline)) float clip(float x,float a,float b){return x<a?a:x>b?b:x;}
static inline __attribute__((always_inline)) float lerp(float a,float b,float t){return a+(b-a)*t;}
static inline __attribute__((always_inline)) unsigned rnd(unsigned *p){unsigned x=*p;x^=x<<13;x^=x>>17;x^=x<<5;return *p=x;}
#define FENCE() __asm__ volatile("":::"memory")


