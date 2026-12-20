// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <stdint.h>
// Stable byte IDs. Slash denotes whole-note fraction, '.' is dotted, 'T'
// triplet. Colon denotes N evenly spaced steps in B quarter-note beats.
// 3/8 and dotted quarter are the same duration and share a single slot.
#define ARP_DEFAULT_RATE 1
#define ARP_FIRST_ODD 18
#define ARP_RATE_COUNT 40
#define GENO_ARP_CATALOG(X) \
 X("1/4",1,1) \
 X("1/8",1,2) \
 X("1/16",1,4) \
 X("1/8T",1,3) \
 X("1/1",4,1) \
 X("1/2",2,1) \
 X("1/32",1,8) \
 X("1/1.",6,1) \
 X("1/2.",3,1) \
 X("3/8",3,2) \
 X("1/8.",3,4) \
 X("1/16.",3,8) \
 X("1/32.",3,16) \
 X("1/1T",8,3) \
 X("1/2T",4,3) \
 X("1/4T",2,3) \
 X("1/16T",1,6) \
 X("1/32T",1,12) \
 X("5:1",1,5) \
 X("7:1",1,7) \
 X("9:1",1,9) \
 X("11:1",1,11) \
 X("13:1",1,13) \
 X("5:2",2,5) \
 X("7:2",2,7) \
 X("9:2",2,9) \
 X("11:2",2,11) \
 X("13:2",2,13) \
 X("5/16",5,4) \
 X("7/16",7,4) \
 X("5/8",5,2) \
 X("7/8",7,2) \
 X("5/32",5,8) \
 X("7/32",7,8) \
 X("9/32",9,8) \
 X("11/32",11,8) \
 X("13/32",13,8) \
 X("15/32",15,8) \
 X("5/4",5,1) \
 X("7/4",7,1)
#define GENO_NAME(s,b,d) s,
static const char arp_labels[ARP_RATE_COUNT][7]={GENO_ARP_CATALOG(GENO_NAME)};
#undef GENO_NAME
#define GENO_RATIO(s,b,d) {b,d},
// Each row contains quarter-note beats, then steps in that span.
static const uint8_t arp_ratios[ARP_RATE_COUNT][2]={GENO_ARP_CATALOG(GENO_RATIO)};
#undef GENO_RATIO
#undef GENO_ARP_CATALOG

enum { ARP_BANKS=8 };
static const uint8_t arp_ordered[40]={4,5,0,1,2,6, 7,8,9,10,11,12, 13,14,15,3,16,17, 18,19,20,21,22, 23,24,25,26,27, 28,29,30,31, 32,33,34,35,36,37, 38,39};
static const uint8_t arp_first[8]={4,7,13,18,23,28,32,38};
static inline int arp_pos(unsigned n){
 for(int i=0;i<ARP_RATE_COUNT;i++)if(n==arp_ordered[i])return i;
 return 3;
}
static inline int arp_group(unsigned n){
 int p=arp_pos(n);
 return p<6?0:p<12?1:p<18?2:p<23?3:p<28?4:p<32?5:p<38?6:7;
}

