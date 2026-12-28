#include "../../include/tag_checkpoint_impact_pool.h"
#include <string.h>
static uint32_t rd(const unsigned char *p){return p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static void wr(unsigned char *p,uint32_t x){unsigned i;for(i=0;i<4;i++)p[i]=x>>(8*i);}
static int overlap(const void *a,size_t n,const void *b,size_t m){uintptr_t x=(uintptr_t)a,y=(uintptr_t)b;return x<=y?y-x<n:x-y<m;}
static uint64_t hash(const unsigned char *p,size_t n){uint64_t h=UINT64_C(14695981039346656037);size_t i;for(i=0;i<n;i++)if(i<24 || i>=32){h^=p[i];h*=UINT64_C(1099511628211);}return h;}
int TcImpactPool_Valid(const TcImpactPool *s){
 unsigned i,j,groups[2]={0,0};unsigned char seen[30]={0},child[TC_IMPACT_CHILDREN]={0};
 if(!s || s->count>30)return 0;
 for(i=0;i<30;i++){if(s->order[i]>=30 || seen[s->order[i]]++ || (i<s->count && s->order[i]!=i))return 0;}
 for(i=0;i<s->count;i++){
  if(!TcImpact_Valid(s->parent+i))return 0;groups[s->parent[i].group]++;
  for(j=0;j<80;j++)if(s->parent[i].handle[j] && child[s->parent[i].handle[j]-1]++)return 0;
 }
 return s->group[0]==groups[0] && s->group[1]==groups[1];
}
int TcImpactPool_Encode(const TcImpactPool *s,unsigned char *p,size_t capacity,size_t *written){
 size_t n;unsigned i;uint64_t h;
 if(!p || !written || !TcImpactPool_Valid(s))return 0;n=184+s->count*TC_IMPACT_PACKET;if(n>capacity || overlap(s,sizeof(*s),p,n))return 0;
 memset(p,0,64);memcpy(p,"TCIMPP01",8);wr(p+8,n);wr(p+12,s->count);wr(p+16,s->group[0]);wr(p+20,s->group[1]);
 for(i=0;i<30;i++)wr(p+64+4*i,s->order[i]);
 for(i=0;i<s->count;i++)if(!TcImpact_Encode(s->parent+i,p+184+i*TC_IMPACT_PACKET,TC_IMPACT_PACKET))return 0;
 h=hash(p,n);wr(p+24,h);wr(p+28,h>>32);*written=n;return 1;
}
int TcImpactPool_Decode(const unsigned char *p,size_t n,TcImpactPool *out){
 TcImpactPool s;unsigned i;uint64_t h;
 if(!p || !out || n<184 || n>TC_IMPACT_POOL_MAX || memcmp(p,"TCIMPP01",8) || rd(p+8)!=n || rd(p+12)>30 || n!=184+rd(p+12)*TC_IMPACT_PACKET)return 0;
 for(i=32;i<64;i++)if(p[i])return 0;
 h=hash(p,n);if(rd(p+24)!=(uint32_t)h || rd(p+28)!=(uint32_t)(h>>32))return 0;
 memset(&s,0,sizeof(s));s.count=rd(p+12);s.group[0]=rd(p+16);s.group[1]=rd(p+20);
 for(i=0;i<30;i++)s.order[i]=rd(p+64+4*i);
 for(i=0;i<s.count;i++)if(!TcImpact_Decode(p+184+i*TC_IMPACT_PACKET,TC_IMPACT_PACKET,s.parent+i))return 0;
 if(!TcImpactPool_Valid(&s))return 0;*out=s;return 1;
}
