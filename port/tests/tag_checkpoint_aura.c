#include "../include/tag_checkpoint_aura.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef struct Fixture {unsigned char mgr[0x4a0],flames[750*0xd0],sparks[270*0xb0],work[15][0x510];} Fixture;
static Fixture a,b,before;static unsigned char packet[TC_AURA_MAX],copy[TC_AURA_MAX],bad[TC_AURA_MAX];
int Port_CheckpointCombinedSection(unsigned kind,const unsigned char **data,size_t *bytes){(void)kind;(void)data;(void)bytes;return 0;} /* standalone legacy-file path */
unsigned long long TagNet_BuildIdentity(void){return 0x123456789abcdef0ULL;}
static void put(unsigned char *p,unsigned x){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(x>>(8*i));}
static unsigned get(const unsigned char *p){return p[0]|p[1]<<8|p[2]<<16|(unsigned)p[3]<<24;}
static TcAuraBinding bind(Fixture *f,unsigned n,unsigned base){TcAuraBinding b={0};unsigned i;b.count=n;b.manager=f->mgr;b.flames=f->flames;b.sparks=f->sparks;b.flameBase=base;b.sparkBase=base+0x100000;for(i=0;i<n;i++)b.work[i]=f->work[i];return b;}
static void setup(Fixture *f,TcAuraBinding *b){
    unsigned i;memset(f,0,sizeof(*f));put(f->mgr,b->count);put(f->mgr+4,b->count*50);put(f->mgr+8,b->count*18);
    put(f->mgr+0x24,5);put(f->mgr+0x28,3);put(f->mgr+0x10,b->flameBase+3*0xd0);put(f->mgr+0x14,b->flameBase+2*0xd0);
    put(f->mgr+0x1c,b->sparkBase+2*0xb0);put(f->mgr+0x20,b->sparkBase+0xb0);put(f->mgr+0x494,1);
    /* used flames 2->0->4; free 3->1; used sparks 1->0; free 2. */
    put(f->flames+2*0xd0+0xc0,b->flameBase);put(f->flames+0xc0,b->flameBase+4*0xd0);put(f->flames+3*0xd0+0xc0,b->flameBase+0xd0);
    put(f->sparks+0xb0+0xa0,b->sparkBase);
    for(i=0;i<b->count;i++){put(f->work[i]+0x64,i);put(f->work[i]+0x38,0x3f800000);memset(f->work[i]+0x4d0,0xa5,0x38);}
}
int main(void){
    static const unsigned counts[]={1,4,10,15};unsigned c,n;for(c=0;c<4;c++){n=counts[c];
        TcAuraBinding x=bind(&a,n,0x100000),y=bind(&b,n,0x900000);size_t bytes=TcAura_Bytes(n),i;
        setup(&a,&x);setup(&b,&y);memset(b.work[0]+0x4d0,0x5a,0x38);memset(b.flames+0xc4,0x77,12);
        assert(TcAura_Capture(&x,packet,bytes));assert(TcAura_Validate(packet,bytes));
        /* IDs are independent of the source's artificial native address range. */
        assert(get(packet+36)==2 && get(packet+32)==3);put(b.work[0]+0x38,0x40000000);before=b;assert(TcAura_Preflight(&y,packet,bytes) && !memcmp(&before,&b,sizeof(b)));assert(TcAura_Apply(&y,packet,bytes));
        assert(get(b.mgr+0x14)==y.flameBase+2*0xd0);assert(get(b.flames+2*0xd0+0xc0)==y.flameBase);
        for(i=0;i<0x38;i++)assert(b.work[0][0x4d0+i]==0x5a);
        for(i=0;i<12;i++)assert(b.flames[0xc4+i]==0x77);
        assert(TcAura_Capture(&y,copy,bytes) && !memcmp(packet,copy,bytes));
        before=b;memcpy(bad,packet,bytes);put(bad+64+n*TC_AURA_WORK+2*196+192,2); /* self-cycle */
        assert(!TcAura_Apply(&y,bad,bytes) && !memcmp(&before,&b,sizeof(b)));
        memcpy(bad,packet,bytes);put(bad+56,1u<<n);assert(!TcAura_Apply(&y,bad,bytes));
        memcpy(bad,packet,bytes);put(bad+64+0x38,0x7fc00000);assert(!TcAura_Apply(&y,bad,bytes));
        assert(!TcAura_Apply(&y,packet,bytes-1));y.work[0]=NULL;assert(!TcAura_Apply(&y,packet,bytes));
        assert(!memcmp(&before,&b,sizeof(b)));
        y.work[0]=b.work[0];put(b.work[0]+0x10,9);before=b;
        assert(!TcAura_Preflight(&y,packet,bytes) && !memcmp(&before,&b,sizeof(b)));assert(!TcAura_Apply(&y,packet,bytes) && !memcmp(&before,&b,sizeof(b)));put(b.work[0]+0x10,0);
        /* Exhaust both native capacities, then restore at different addresses. */
        put(a.mgr+0x24,n*50);put(a.mgr+0x28,n*18);put(a.mgr+0x10,0);put(a.mgr+0x14,x.flameBase);put(a.mgr+0x1c,0);put(a.mgr+0x20,x.sparkBase);
        for(i=0;i<n*50;i++)put(a.flames+i*0xd0+0xc0,i+1<n*50?x.flameBase+(i+1)*0xd0:0);
        for(i=0;i<n*18;i++)put(a.sparks+i*0xb0+0xa0,i+1<n*18?x.sparkBase+(i+1)*0xb0:0);
        assert(TcAura_Capture(&x,packet,bytes) && TcAura_Apply(&y,packet,bytes));
        assert(TcAura_Capture(&y,copy,bytes) && !memcmp(packet,copy,bytes));
    }
    puts("PASS aura numeric state and pool-link rebinding at 1/4/10/15 fighters including full pools; local textures/padding retained; cycles, nonfinite values, wrong roster/resources and truncation fail before writes");return 0;
}
