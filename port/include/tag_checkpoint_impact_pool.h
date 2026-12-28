#ifndef TAG_CHECKPOINT_IMPACT_POOL_H
#define TAG_CHECKPOINT_IMPACT_POOL_H
#include "tag_checkpoint_impact.h"
enum {TC_IMPACT_CAPACITY=30,TC_IMPACT_POOL_MAX=184+30*TC_IMPACT_PACKET};
typedef struct TcImpactPool {uint32_t count,group[2],order[30];TcImpact parent[30];} TcImpactPool;
int TcImpactPool_Valid(const TcImpactPool *);
int TcImpactPool_Encode(const TcImpactPool *,unsigned char *,size_t,size_t *);
int TcImpactPool_Decode(const unsigned char *,size_t,TcImpactPool *);
#endif
