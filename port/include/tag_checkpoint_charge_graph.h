#ifndef TAG_CHECKPOINT_CHARGE_GRAPH_H
#define TAG_CHECKPOINT_CHARGE_GRAPH_H
#include <stddef.h>
#include <stdint.h>
/* Trusted local directed-fixture graph. Numeric fields and logical selectors
   only; native addresses, resource pointers and caches are never encoded. */
/* Resource-only owners identify detached leaves. task[6] is a typed owner
   marker, not native task state; all other owner task/runtime words are zero.
   Such owners are never constructed or installed as a charging task. The
   packet feature bit makes old readers reject this extension explicitly. */
enum {TC_CG_RESOURCE_ONLY=1,TC_CG_DETACHED_FEATURE=1,TC_CG_EXTERNAL_EMITTER_FEATURE=2};
enum {TC_CG_PARENTS=15,TC_CG_LEAVES=92,TC_CG_PARENT_WORDS=224,TC_CG_LEAF_WORDS=80,TC_CG_TASK_WORDS=12};
typedef struct TcChargeParent {uint32_t actor,chara,costume,hash[2],task[12],word[224],handle[80];} TcChargeParent;
typedef struct TcChargeLeaf {uint32_t parent,bank,part,kind,hash[2],layers,task[12],word[80],layer[16][20];} TcChargeLeaf;
typedef struct TcChargeGraph {uint32_t parents,leaves,emitters;TcChargeParent parent[15];TcChargeLeaf leaf[92];} TcChargeGraph;
typedef struct TcChargeContext {uint32_t build[2],stage,actors,frame[2];} TcChargeContext;
enum {TC_CG_MAX=64+12+15*sizeof(TcChargeParent)+92*sizeof(TcChargeLeaf)};
/* External emitter mask is accepted only by an enclosing impact-aware validator.
   Legacy Decode continues rejecting external ownership. */
int TcChargeGraph_ValidExternal(const TcChargeGraph *,uint64_t);
int TcChargeGraph_EncodeExternal(const TcChargeGraph *,const TcChargeContext *,uint64_t,unsigned char *,size_t,size_t *);
int TcChargeGraph_DecodeExternal(const unsigned char *,size_t,const TcChargeContext *,TcChargeGraph *,uint64_t *);
int TcChargeGraph_Valid(const TcChargeGraph *);
int TcChargeGraph_Encode(const TcChargeGraph *,const TcChargeContext *,unsigned char *,size_t,size_t *);
int TcChargeGraph_Decode(const unsigned char *,size_t,const TcChargeContext *,TcChargeGraph *);
#endif
