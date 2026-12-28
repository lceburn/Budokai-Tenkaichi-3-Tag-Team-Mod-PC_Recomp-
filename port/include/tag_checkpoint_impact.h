#ifndef TAG_CHECKPOINT_IMPACT_H
#define TAG_CHECKPOINT_IMPACT_H
#include <stddef.h>
#include <stdint.h>
enum {TC_IMPACT_CHILDREN=152,TC_IMPACT_WORDS=304,TC_IMPACT_PACKET=32+4*TC_IMPACT_WORDS};
/* Numeric parent state only. Local child IDs are 1..60 emitters,
   61..92 sprites, 93..152 bills. Pool topology/counters remain separate. */
typedef struct TcImpact {
 uint32_t actor,set,group,id,hash[2],task[12],vector[8],flags,mask,scalar[4];
 uint32_t state[98],nodes[94],handle[80];
} TcImpact;
typedef struct TcImpactBinding {
 uint32_t actor,set,setAddress,workAddress,classAddress,hash[2];
 unsigned char *task,*work;size_t taskBytes,workBytes;
 uint32_t child[TC_IMPACT_CHILDREN];
} TcImpactBinding;
int TcImpact_Valid(const TcImpact *);
int TcImpact_Capture(const TcImpactBinding *,TcImpact *);
int TcImpact_CanApply(const TcImpact *,const TcImpactBinding *);
int TcImpact_Apply(const TcImpact *,const TcImpactBinding *);
int TcImpact_Encode(const TcImpact *,unsigned char *,size_t);
int TcImpact_Decode(const unsigned char *,size_t,TcImpact *);
#endif
