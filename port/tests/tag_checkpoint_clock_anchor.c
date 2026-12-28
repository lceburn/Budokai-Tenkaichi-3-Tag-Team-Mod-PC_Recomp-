#include "../include/tag_checkpoint_clock_anchor.h"
#include <assert.h>
#include <stdio.h>
int main(void){unsigned o=999,s,l;
 for(s=31;s<=900;s++)for(l=31;l<=1200;l++){assert(TcClockAnchor_Offset(s,l,&o));assert((uint32_t)(l+o)==s);assert((uint32_t)(l+1+o)==s+1);}
 assert(TcClockAnchor_Offset(87,31,&o) && o==56);assert(TcClockAnchor_Offset(87,95,&o) && (uint32_t)(96+o)==88);
 o=999;assert(!TcClockAnchor_Offset(30,31,&o) && o==999);assert(!TcClockAnchor_Offset(901,31,&o) && o==999);assert(!TcClockAnchor_Offset(87,30,&o) && o==999);assert(!TcClockAnchor_Offset(87,1201,&o) && o==999);assert(!TcClockAnchor_Offset(87,95,0));
 {const unsigned v[]={31,900,1200,2400,1000000,UINT32_MAX-4096};unsigned i,j;for(i=0;i<6;i++)for(j=0;j<6;j++){assert(TcClockAnchor_StreamOffset(v[i],v[j],&o));assert((uint32_t)(v[j]+o)==v[i]);assert((uint32_t)(v[j]+1+o)==v[i]+1);}}
 o=999;assert(!TcClockAnchor_StreamOffset(30,31,&o) && o==999);assert(!TcClockAnchor_StreamOffset(31,UINT32_MAX-4095,&o) && o==999);assert(!TcClockAnchor_StreamOffset(UINT32_MAX,31,&o) && o==999);assert(!TcClockAnchor_StreamOffset(31,31,0));
 {const unsigned targets[]={1,2,30,31,1000,UINT32_MAX-4096};unsigned i;for(i=0;i<6;i++){assert(TcClockAnchor_ReadyOffset(87,targets[i],&o));assert((uint32_t)(targets[i]+o)==87);assert((uint32_t)(targets[i]+o+1)==88);}}
 o=999;assert(!TcClockAnchor_ReadyOffset(30,1,&o) && o==999);assert(!TcClockAnchor_ReadyOffset(87,0,&o) && o==999);assert(!TcClockAnchor_ReadyOffset(87,UINT32_MAX-4095,&o) && o==999);assert(!TcClockAnchor_ReadyOffset(87,1,0));
 puts("PASS bounded and streaming checkpoint clock rebasing: first and advanced anchors, both directions, unchanged output on invalid context");return 0;}
