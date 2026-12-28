#include "../../include/tag_checkpoint_impact.h"
#include <string.h>
typedef char PacketShape[(sizeof(TcImpact)==4*TC_IMPACT_WORDS)?1:-1];
static uint32_t rd(const unsigned char *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static void wr(unsigned char *p,uint32_t x){unsigned i;for(i=0;i<4;i++)p[i]=x>>(8*i);}
static int finiteWord(uint32_t x){return (x&0x7f800000u)!=0x7f800000u;}
static int zeros(const unsigned char *p,unsigned n){unsigned i;for(i=0;i<n;i++)if(p[i])return 0;return 1;}
static int overlap(const void *a,size_t n,const void *b,size_t m){uintptr_t x=(uintptr_t)a,y=(uintptr_t)b;return x<=y?y-x<n:x-y<m;}
static uint64_t digest(const unsigned char *p,size_t n){uint64_t h=UINT64_C(14695981039346656037);size_t i;for(i=0;i<n;i++){h^=p[i];h*=UINT64_C(1099511628211);}return h;}
int TcImpact_Valid(const TcImpact *s){
 unsigned i,j;unsigned char seen[TC_IMPACT_CHILDREN]={0};
 if(!s || !(s->hash[0]|s->hash[1]) || s->actor>=15 || s->set>=14 || s->group>1 ||
    (s->group==0?(s->set>=6 || s->id>16):(s->set<6 || s->id>12)) ||
    s->flags&~31u || s->mask&~63u || s->task[0]>255 || (s->task[0]&1) ||
    s->task[1]>255 || s->task[3]>65535 || s->task[4]>255 || s->task[5]>255 || s->task[6] || s->task[7])return 0;
 for(i=8;i<12;i++)if(!finiteWord(s->task[i]))return 0;
 for(i=0;i<8;i++)if(!finiteWord(s->vector[i]))return 0;
 for(i=0;i<4;i++)if(!finiteWord(s->scalar[i]))return 0;
 for(i=10;i<98;i++)if(!finiteWord(s->state[i]))return 0;
 if((s->nodes[0]&~0x1fffu) || (s->nodes[1]&~63u) || (s->nodes[2]&~0x555u) || s->nodes[3])return 0;
 for(i=0;i<18;i++){if(s->nodes[4+5*i]>2048 && s->nodes[4+5*i]!=~0u)return 0;
  for(j=1;j<5;j++)if(!finiteWord(s->nodes[4+5*i+j]))return 0;}
 for(i=0;i<80;i++)if(s->handle[i]){j=s->handle[i]-1;if(j>=TC_IMPACT_CHILDREN || seen[j]++)return 0;}
 return 1;
}
static int binding(const TcImpactBinding *b){
 unsigned i,j;
 if(!b || !b->task || !b->work || b->taskBytes!=0x40 || b->workBytes!=0x560 ||
    b->actor>=15 || b->set>=14 || !b->setAddress || !b->workAddress || !b->classAddress || !(b->hash[0]|b->hash[1]) ||
    overlap(b,sizeof(*b),b->task,0x40) || overlap(b,sizeof(*b),b->work,0x560) ||
    rd(b->task+0x38)!=b->workAddress || rd(b->task+0x28)!=b->classAddress || overlap(b->task,0x40,b->work,0x560) ||
    rd(b->task+0x24) || rd(b->task+0xc) || rd(b->task+0x3c) ||
    rd(b->work+0x20)!=b->setAddress || b->work[0x547]!=b->actor ||
    rd(b->work+0x2ec) || !zeros(b->work+0x558,8))return 0;
 for(i=0;i<TC_IMPACT_CHILDREN;i++)if(b->child[i])for(j=0;j<i;j++)if(b->child[i]==b->child[j])return 0;
 for(i=0;i<18;i++)if(!zeros(b->work+0x2f0+0x10+i*32+4,12))return 0;
 return 1;
}
int TcImpact_Capture(const TcImpactBinding *b,TcImpact *out){
 TcImpact s;unsigned i,j,p;
 if(!out || !binding(b) || overlap(out,sizeof(*out),b->task,0x40) || overlap(out,sizeof(*out),b->work,0x560))return 0;
 memset(&s,0,sizeof(s));s.actor=b->actor;s.set=b->set;memcpy(s.hash,b->hash,8);s.group=b->work[0x545];s.id=b->work[0x546];
 s.task[0]=b->task[0];s.task[1]=b->task[1];s.task[2]=rd(b->task+4);s.task[3]=b->task[8]|(unsigned)b->task[9]<<8;s.task[4]=b->task[10];s.task[5]=b->task[11];
 memcpy(s.task+8,b->task+0x10,16);memcpy(s.vector,b->work,32);s.flags=rd(b->work+0x540);s.mask=b->work[0x544];memcpy(s.scalar,b->work+0x548,16);
 memcpy(s.state,b->work+0x164,392);memcpy(s.nodes,b->work+0x2f0,16);
 for(i=0;i<18;i++){s.nodes[4+i*5]=rd(b->work+0x300+i*32);memcpy(s.nodes+5+i*5,b->work+0x310+i*32,16);}
 for(i=0;i<80;i++){p=rd(b->work+0x24+i*4);if(p){for(j=0;j<TC_IMPACT_CHILDREN;j++)if(b->child[j]==p)break;if(j==TC_IMPACT_CHILDREN)return 0;s.handle[i]=j+1;}}
 if(!TcImpact_Valid(&s))return 0;*out=s;return 1;
}
int TcImpact_CanApply(const TcImpact *s,const TcImpactBinding *b){
 unsigned i;if(!TcImpact_Valid(s) || !binding(b) || s->actor!=b->actor || s->set!=b->set || memcmp(s->hash,b->hash,8) || overlap(s,sizeof(*s),b,sizeof(*b)) ||
 overlap(s,sizeof(*s),b->task,0x40) || overlap(s,sizeof(*s),b->work,0x560))return 0;
 for(i=0;i<80;i++)if(s->handle[i] && !b->child[s->handle[i]-1])return 0;return 1;
}
int TcImpact_Apply(const TcImpact *s,const TcImpactBinding *b){
 unsigned i;if(!TcImpact_CanApply(s,b))return 0;
 b->task[0]=s->task[0];b->task[1]=s->task[1];wr(b->task+4,s->task[2]);b->task[8]=s->task[3];b->task[9]=s->task[3]>>8;b->task[10]=s->task[4];b->task[11]=s->task[5];memcpy(b->task+0x10,s->task+8,16);
 memcpy(b->work,s->vector,32);wr(b->work+0x540,s->flags);b->work[0x544]=s->mask;b->work[0x545]=s->group;b->work[0x546]=s->id;memcpy(b->work+0x548,s->scalar,16);
 memcpy(b->work+0x164,s->state,392);memcpy(b->work+0x2f0,s->nodes,16);
 for(i=0;i<18;i++){wr(b->work+0x300+i*32,s->nodes[4+i*5]);memcpy(b->work+0x310+i*32,s->nodes+5+i*5,16);}
 for(i=0;i<80;i++)wr(b->work+0x24+i*4,s->handle[i]?b->child[s->handle[i]-1]:0);
 return 1;
}
int TcImpact_Encode(const TcImpact *s,unsigned char *p,size_t n){
 unsigned i;uint32_t x;uint64_t h;
 if(!p || n!=TC_IMPACT_PACKET || !TcImpact_Valid(s) || overlap(s,sizeof(*s),p,n))return 0;
 memset(p,0,32);memcpy(p,"TCIMPA01",8);wr(p+8,n);wr(p+12,TC_IMPACT_WORDS);
 for(i=0;i<TC_IMPACT_WORDS;i++){memcpy(&x,(const unsigned char *)s+i*4,4);wr(p+32+i*4,x);}
 h=digest(p+32,n-32);wr(p+16,h);wr(p+20,h>>32);return 1;
}
int TcImpact_Decode(const unsigned char *p,size_t n,TcImpact *out){
 TcImpact s;uint64_t h;unsigned i;uint32_t x;
 if(!p || !out || n!=TC_IMPACT_PACKET || memcmp(p,"TCIMPA01",8) || rd(p+8)!=n || rd(p+12)!=TC_IMPACT_WORDS || rd(p+24) || rd(p+28))return 0;
 h=digest(p+32,n-32);if(rd(p+16)!=(uint32_t)h || rd(p+20)!=(uint32_t)(h>>32))return 0;
 for(i=0;i<TC_IMPACT_WORDS;i++){x=rd(p+32+i*4);memcpy((unsigned char *)&s+i*4,&x,4);}
 if(!TcImpact_Valid(&s))return 0;*out=s;return 1;
}
