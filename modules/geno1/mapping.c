// SPDX-License-Identifier: GPL-3.0-only
#include "screen.h"
int gene_id(int row){
 static const uint8_t order[]={0,1,2,5,4,3,40,39,36,6,7,41,8,9,10,11,19,20,21,22,15,16,17,18,12,13,14,42,23,24,37,38,25,26,27,43,28,29,30,31,32,33,34,35,44,45,46,47};
 return order[(row+48)%48];
}
