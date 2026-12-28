#include "tag_checkpoint_impact.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static unsigned char ta[64],tb[64],wa[0x560],wb[0x560],oldT[64],oldW[0x560],packet[TC_IMPACT_PACKET];
static TcImpact s,decoded,before,bad,again;
static TcImpactBinding a,b;
static void wr(unsigned char *p,unsigned x){unsigned i;for(i=0;i<4;i++)p[i]=x>>(8*i);}
static unsigned rd(const unsigned char *p){unsigned x;memcpy(&x,p,4);return x;}
static void setup(TcImpactBinding *v,unsigned char *t,unsigned char *w,unsigned base){
 unsigned i;memset(t,0,64);memset(w,0,0x560);memset(v,0,sizeof(*v));
 v->actor=2;v->set=7;v->setAddress=base;v->workAddress=base+0x100;v->classAddress=base+0x200;v->hash[0]=123;
 v->task=t;v->work=w;v->taskBytes=64;v->workBytes=0x560;
 wr(t+0x28,v->classAddress);wr(t+0x38,v->workAddress);wr(t+0x20,base+0x300);wr(t+0x2c,base+0x400);t[2]=37;
 wr(w+0x20,v->setAddress);w[0x547]=2;w[0x545]=1;w[0x546]=1;w[0x544]=3;wr(w+0x540,16);
 for(i=0;i<TC_IMPACT_CHILDREN;i++)v->child[i]=base+0x1000+i*0x40;
}
static void unchanged(void){assert(!memcmp(oldT,tb,64) && !memcmp(oldW,wb,0x560));}
int main(void){unsigned i;setup(&a,ta,wa,0x10000);setup(&b,tb,wb,0x90000);tb[2]=119;
 wr(wa+0x24,a.child[0]);wr(wa+0x28,a.child[60]);wr(wa+0x2c,a.child[92]);
 wr(wa,0x3f800000);wr(wa+0x10,0x40000000);wr(wa+0x548,0x3f800000);wr(wa+0x54c,0x3e800000);wr(wa+0x554,0x42c80000);
 wa[0x164]=0x62;wr(wa+0x18c,0x3f800000);wr(wa+0x22c,0x40000000);
 assert(TcImpact_Capture(&a,&s) && s.handle[0]==1 && s.handle[1]==61 && s.handle[2]==93);
 assert(TcImpact_Encode(&s,packet,sizeof(packet)) && TcImpact_Decode(packet,sizeof(packet),&decoded));
 assert(!memcmp(&s,&decoded,sizeof(s)));before=decoded;
 for(i=0;i<sizeof(packet);i++){packet[i]^=1;assert(!TcImpact_Decode(packet,sizeof(packet),&decoded) && !memcmp(&before,&decoded,sizeof(before)));packet[i]^=1;}
 for(i=0;i<sizeof(packet);i++)assert(!TcImpact_Decode(packet,i,&decoded));
 assert(TcImpact_CanApply(&s,&b) && TcImpact_Apply(&s,&b));
 assert(rd(wb+0x24)==b.child[0] && rd(wb+0x28)==b.child[60] && rd(wb+0x2c)==b.child[92]);
 assert(rd(tb+0x20)==0x90300 && rd(tb+0x28)==b.classAddress && rd(tb+0x38)==b.workAddress && tb[2]==119);
 assert(rd(wb+0x20)==b.setAddress && TcImpact_Capture(&b,&again) && !memcmp(&s,&again,sizeof(s)));
 memcpy(oldT,tb,64);memcpy(oldW,wb,0x560);
 bad=s;bad.handle[1]=bad.handle[0];assert(!TcImpact_Apply(&bad,&b));unchanged();
 bad=s;bad.actor=15;assert(!TcImpact_Apply(&bad,&b));unchanged();
 bad=s;bad.scalar[2]=0x7fc00000;assert(!TcImpact_Apply(&bad,&b));unchanged();
 b.child[0]=0;assert(!TcImpact_Apply(&s,&b));unchanged();b.child[0]=0x91000;
 b.child[1]=b.child[0];assert(!TcImpact_Apply(&s,&b));unchanged();b.child[1]=0x91040;
 b.hash[0]++;assert(!TcImpact_Apply(&s,&b));unchanged();b.hash[0]--;
 b.set++;assert(!TcImpact_Apply(&s,&b));unchanged();b.set--;
 before=s;wr(wa+0x2ec,1);assert(!TcImpact_Capture(&a,&s) && !memcmp(&s,&before,sizeof(s)));wr(wa+0x2ec,0);
 wr(wa+0x24,0xdeadbeef);assert(!TcImpact_Capture(&a,&s) && !memcmp(&s,&before,sizeof(s)));
 wr(wa+0x24,a.child[0]);wr(wa+0x304,1);assert(!TcImpact_Capture(&a,&s) && !memcmp(&s,&before,sizeof(s)));
 puts("PASS impact parent numeric capture/apply: pointer-free codec, relocated resource/children, local task links preserved, atomic rejection and every-byte corruption checks");return 0;
}
