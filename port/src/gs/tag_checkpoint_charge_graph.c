#include "../../include/tag_checkpoint_charge_graph.h"
#include <string.h>
static int finite(uint32_t w){return (w&0x7f800000u)!=0x7f800000u;}
static int zero(const uint32_t *p,unsigned n){unsigned i;for(i=0;i<n;i++)if(p[i])return 0;return 1;}
static int task(const uint32_t *p){unsigned i;if(p[0]>255 || p[1]>255 || p[3]>65535 || p[4]>255 || p[5]>255 || p[6] || p[7] || (p[0]&1))return 0;for(i=8;i<12;i++)if(!finite(p[i]))return 0;return 1;}
int TcChargeGraph_ValidExternal(const TcChargeGraph *s,uint64_t external){
 unsigned i,j,k,sprites=0,bills=0,leafRefs[92]={0},emitterRefs[60]={0};
 if(!s || s->parents>15 || s->leaves>92 || s->emitters>60 || (!s->parents && s->leaves) || (external>>s->emitters))return 0;
 for(i=0;i<s->parents;i++){
  const TcChargeParent *p=s->parent+i;
  if(p->actor>=15 || p->chara>=65536 || p->costume>=16 || !(p->hash[0]|p->hash[1]) || (p->task[6]==TC_CG_RESOURCE_ONLY?(!zero(p->task,6) || !zero(p->task+7,5) || !zero(p->word,224)):!task(p->task)) || p->word[12]>2048 || (p->word[207]&~15u) || !zero(p->word+213,11))return 0;
  for(j=0;j<i;j++)if(s->parent[j].actor==p->actor)return 0;
  for(j=0;j<12;j++)if(!finite(p->word[j]))return 0;
  for(j=25;j<113;j++)if(!finite(p->word[j]))return 0;
  if((p->word[113]&~0x1fffu) || (p->word[114]&~63u) || (p->word[115]&~0x555u) || p->word[116])return 0;
  for(j=0;j<18;j++){
   if(p->word[117+5*j]>2048 && p->word[117+5*j]!=0xffffffffu)return 0;
   for(k=1;k<5;k++)if(!finite(p->word[117+5*j+k]))return 0;
  }
  if(!finite(p->word[209]) || !finite(p->word[211]) || !finite(p->word[212]))return 0;
  if(p->task[6]==TC_CG_RESOURCE_ONLY && zero(p->handle,80))return 0;
  for(j=0;j<80;j++)if(p->handle[j]){
   uint32_t h=p->handle[j];
   if(h<=60){if(p->task[6]==TC_CG_RESOURCE_ONLY || h>s->emitters || ++emitterRefs[h-1]!=1)return 0;}
   else {const TcChargeLeaf *l;if((h&0xffff0000u)!=0x10000u || !(h&65535) || (h&65535)>s->leaves)return 0;k=(h&65535)-1;l=s->leaf+k;
    if(++leafRefs[k]!=1 || l->parent!=i || l->bank!=j/40 || l->part!=j%40)return 0;}
  }
 }
 for(i=0;i<s->emitters;i++)if(emitterRefs[i]!=((external>>i)&1?0:1))return 0;
 for(i=0;i<s->leaves;i++){
  const TcChargeLeaf *l=s->leaf+i;const uint32_t *w=l->word;
  if(leafRefs[i]!=1 || l->parent>=s->parents || l->bank>1 || l->part>=40 || !(l->hash[0]|l->hash[1]) || !task(l->task))return 0;
  for(j=0;j<8;j++)if(!finite(w[j]))return 0;
  if(!finite(w[9]) || !finite(w[10]) || w[11]>255)return 0;
  if(l->kind==14){
   if(++sprites>32 || !l->layers || l->layers>16 || w[8]>9 || (w[12]&~31u) || (w[29]&~31u) || !zero(w+36,44))return 0;
   for(j=13;j<29;j++)if(!finite(w[j]))return 0;
   for(j=30;j<35;j++)if(!finite(w[j]))return 0;
   for(j=0;j<l->layers;j++)for(k=0;k<20;k++){
    uint32_t v=l->layer[j][k];if(k==7){if(v>65536 && v!=0xffffffffu)return 0;}
    else if(k==8 || k==9){if(v>0x7fffffffu)return 0;}
    else if(k==10){if(v&~1u)return 0;}else if(!finite(v))return 0;
   }
   for(j=l->layers;j<16;j++)if(!zero(l->layer[j],20))return 0;
  }else if(l->kind==16){
   if(++bills>60 || l->layers || w[8]>=32 || (w[40]&~0xfffu) || w[41]>255 || w[42]>65536 || !zero(w+65,15))return 0;
   for(j=12;j<40;j++)if(!finite(w[j]))return 0;
   for(j=43;j<65;j++)if(!finite(w[j]))return 0;
   for(j=0;j<16;j++)if(!zero(l->layer[j],20))return 0;
  }else return 0;
 }
 return 1;
}
int TcChargeGraph_Valid(const TcChargeGraph *s){return TcChargeGraph_ValidExternal(s,0);}
static uint32_t rd(const unsigned char *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void wr(unsigned char *p,uint32_t v){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(v>>(8*i));}
static uint64_t hash(const unsigned char *p,size_t n){uint64_t h=UINT64_C(14695981039346656037);size_t i;for(i=0;i<n;i++)if(i<48 || i>=56){h^=p[i];h*=UINT64_C(1099511628211);}return h;}
static unsigned features(const TcChargeGraph *s){unsigned i,bits=0;for(i=0;i<s->parents;i++)if(s->parent[i].task[6]==TC_CG_RESOURCE_ONLY)bits|=TC_CG_DETACHED_FEATURE;return bits;}
static int context(const TcChargeContext *c){return c && (c->build[0]|c->build[1]) && c->actors && c->actors<=15;}
int TcChargeGraph_EncodeExternal(const TcChargeGraph *s,const TcChargeContext *c,uint64_t external,unsigned char *p,size_t capacity,size_t *written){
 uint32_t words[sizeof(TcChargeGraph)/4];size_t at=64,n,i;uint64_t h;
 if(!p || !written || !context(c) || !TcChargeGraph_ValidExternal(s,external))return 0;
 n=76+s->parents*sizeof(TcChargeParent)+s->leaves*sizeof(TcChargeLeaf);if(n>capacity)return 0;
 for(i=0;i<s->parents;i++)if(s->parent[i].actor>=c->actors)return 0;
 memset(p,0,64);memcpy(p,"TCCHRG01",8);wr(p+8,n);wr(p+12,features(s)|(external?TC_CG_EXTERNAL_EMITTER_FEATURE:0));wr(p+40,external);wr(p+44,external>>32);for(i=0;i<6;i++)wr(p+16+4*i,((const uint32_t *)c)[i]);
 wr(p+at,s->parents);wr(p+at+4,s->leaves);wr(p+at+8,s->emitters);at+=12;
 memcpy(words,s->parent,s->parents*sizeof(TcChargeParent));for(i=0;i<s->parents*sizeof(TcChargeParent)/4;i++,at+=4)wr(p+at,words[i]);
 memcpy(words,s->leaf,s->leaves*sizeof(TcChargeLeaf));for(i=0;i<s->leaves*sizeof(TcChargeLeaf)/4;i++,at+=4)wr(p+at,words[i]);
 h=hash(p,n);wr(p+48,h);wr(p+52,h>>32);*written=n;return 1;
}
int TcChargeGraph_DecodeExternal(const unsigned char *p,size_t n,const TcChargeContext *c,TcChargeGraph *out,uint64_t *mask){
 TcChargeGraph s;uint32_t words[sizeof(TcChargeGraph)/4];size_t at=76,i,bytes;uint64_t h,external;
 if(!p || !out || !mask || !context(c) || n<76 || n>TC_CG_MAX || memcmp(p,"TCCHRG01",8) || rd(p+8)!=n || (rd(p+12)&~(TC_CG_DETACHED_FEATURE|TC_CG_EXTERNAL_EMITTER_FEATURE)) || rd(p+56) || rd(p+60))return 0;
 for(i=0;i<6;i++)if(rd(p+16+4*i)!=((const uint32_t *)c)[i])return 0;h=hash(p,n);if(rd(p+48)!=(uint32_t)h || rd(p+52)!=(uint32_t)(h>>32))return 0;
 external=rd(p+40)|((uint64_t)rd(p+44)<<32);memset(&s,0,sizeof(s));s.parents=rd(p+64);s.leaves=rd(p+68);s.emitters=rd(p+72);
 if(s.parents>15 || s.leaves>92 || n!=76+s.parents*sizeof(TcChargeParent)+s.leaves*sizeof(TcChargeLeaf))return 0;
 bytes=s.parents*sizeof(TcChargeParent);for(i=0;i<bytes/4;i++,at+=4)words[i]=rd(p+at);memcpy(s.parent,words,bytes);
 bytes=s.leaves*sizeof(TcChargeLeaf);for(i=0;i<bytes/4;i++,at+=4)words[i]=rd(p+at);memcpy(s.leaf,words,bytes);
 if(!TcChargeGraph_ValidExternal(&s,external) || (features(&s)|(external?TC_CG_EXTERNAL_EMITTER_FEATURE:0))!=rd(p+12))return 0;for(i=0;i<s.parents;i++)if(s.parent[i].actor>=c->actors)return 0;*out=s;*mask=external;return 1;
}

int TcChargeGraph_Encode(const TcChargeGraph *s,const TcChargeContext *c,unsigned char *p,size_t n,size_t *written){return TcChargeGraph_EncodeExternal(s,c,0,p,n,written);}
int TcChargeGraph_Decode(const unsigned char *p,size_t n,const TcChargeContext *c,TcChargeGraph *out){
 TcChargeGraph s;uint64_t external;if(!out || !TcChargeGraph_DecodeExternal(p,n,c,&s,&external) || external)return 0;*out=s;return 1;
}
