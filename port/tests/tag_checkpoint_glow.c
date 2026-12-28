#include "../include/tag_checkpoint_glow.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef struct Fixture { unsigned char mgr[0x700],parts[15*70*0xc0],work[15][0x2e0]; } Fixture;
static Fixture a,b,before;
static unsigned char frame[TC_GLOW_FRAME_MAX],damaged[TC_GLOW_FRAME_MAX];
static unsigned char packet[TC_GLOW_MAX],copy[TC_GLOW_MAX],bad[TC_GLOW_MAX];
static unsigned get(const unsigned char *p){return p[0]|p[1]<<8|p[2]<<16|(unsigned)p[3]<<24;}
static void put(unsigned char *p,unsigned n){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(n>>(i*8));}
static TcGlowBinding bind(Fixture *f,unsigned count,unsigned base){TcGlowBinding b={0};unsigned i;b.count=count;b.manager=f->mgr;b.parts=f->parts;b.partBase=base;for(i=0;i<count;i++)b.work[i]=f->work[i];return b;}
static void setup(Fixture *f,TcGlowBinding *b){unsigned i;memset(f,0,sizeof(*f));put(f->mgr,b->count);put(f->mgr+4,b->count*70);put(f->mgr+8,b->partBase);put(f->mgr+0x18,b->count);for(i=0;i<b->count;i++){put(f->work[i],1);put(f->work[i]+0x24,1);put(f->work[i]+0x4c,i);memset(f->work[i]+0x2a0,0xa5,0x40);}}
static void rejects(TcGlowBinding *b,size_t bytes){before=*(Fixture *)b->manager;assert(!TcGlow_Preflight(b,bad,bytes));assert(!TcGlow_Apply(b,bad,bytes));assert(!memcmp(&before,b->manager,sizeof(before)));}
int main(void){unsigned counts[]={1,4,10,15},c,i,k;
 for(c=0;c<4;c++){
  unsigned n=counts[c],max=n*70;size_t bytes=TcGlow_Bytes(n),off=64+n*TC_GLOW_WORK;
  TcGlowBinding x=bind(&a,n,0x100000),y=bind(&b,n,0x900000);
  setup(&a,&x);setup(&b,&y);
  /* Source has progressed emitters; receiver already binds equivalent resources. */
  put(a.work[0]+0x10,2);put(a.work[0]+0x14,2);put(a.work[0]+0x18,1);put(a.work[0]+0x3c,0x3f000000);
  put(a.mgr+0x14,4);put(a.mgr+0xc,x.partBase+0xc0);put(a.mgr+0x10,x.partBase+2*0xc0);
  put(a.parts+2*0xc0+0xb0,x.partBase);put(a.parts+0xc0+0xb0,x.partBase+3*0xc0);
  for(i=0;i<n;i++)memset(b.work[i]+0x2a0,0x5a,0x40);
  memset(b.parts+0xb4,0x77,12);memset(b.mgr+0x20,0x33,0x6e0);
  assert(TcGlow_Capture(&x,packet,bytes));before=b;assert(TcGlow_Preflight(&y,packet,bytes) && !memcmp(&before,&b,sizeof(b)));assert(TcGlow_Apply(&y,packet,bytes));
  assert(get(b.mgr+0xc)==y.partBase+0xc0 && get(b.mgr+0x10)==y.partBase+2*0xc0);
  assert(get(b.parts+2*0xc0+0xb0)==y.partBase && get(b.parts+0xc0+0xb0)==y.partBase+3*0xc0);
  assert(get(b.work[0]+0x10)==2 && get(b.work[0]+0x3c)==0x3f000000);
  for(i=0;i<0x40;i++)assert(b.work[0][0x2a0+i]==0x5a);
  for(i=0;i<12;i++)assert(b.parts[0xb4+i]==0x77);
  for(i=0x20;i<0x700;i++)assert(b.mgr[i]==0x33);
  assert(TcGlow_Capture(&y,copy,bytes) && !memcmp(packet,copy,bytes));
  /* Malformed links, owner indices, finite values and task masks reject atomically. */
  memcpy(bad,packet,bytes);put(bad+off+2*TC_GLOW_PART+0xb0,2);rejects(&y,bytes);
  memcpy(bad,packet,bytes);bad[off+2*TC_GLOW_PART+7]=(unsigned char)n;rejects(&y,bytes);
  memcpy(bad,packet,bytes);put(bad+off+2*TC_GLOW_PART+0x10,0x7fc00000);rejects(&y,bytes);
  memcpy(bad,packet,bytes);put(bad+64+0x50,0x7f800000);rejects(&y,bytes);
  memcpy(bad,packet,bytes);put(bad+32,1u<<n);rejects(&y,bytes);
  memcpy(bad,packet,bytes);put(bad+24,2);rejects(&y,bytes); /* duplicate chain */
  memcpy(bad,packet,bytes);bad[40]=1;rejects(&y,bytes);
  memcpy(bad,packet,bytes);bad[off+4*TC_GLOW_PART]=1;rejects(&y,bytes); /* unused slot is canonical zero */
  memcpy(bad,packet,bytes);bad[off+2*TC_GLOW_PART+5]=4;rejects(&y,bytes); /* config row bound */
  memcpy(bad,packet,bytes);put(bad+off+2*TC_GLOW_PART,0x10);bad[off+2*TC_GLOW_PART+6]=8;rejects(&y,bytes);
  memcpy(bad,packet,bytes);put(bad+36,n+1);rejects(&y,bytes);

  memcpy(bad,packet,bytes);rejects(&y,bytes-1);
  put(b.work[0]+0x1c,8);memcpy(bad,packet,bytes);rejects(&y,bytes);put(b.work[0]+0x1c,0);
  y.work[0]=NULL;rejects(&y,bytes);y.work[0]=b.work[0];
  /* Full allocated pool, mixed free/active order, and every owner slot. */
  put(a.mgr+0x14,max);put(a.mgr+0xc,x.partBase);put(a.mgr+0x10,x.partBase+0xc0);
  for(i=0;i<max;i++){a.parts[i*0xc0+7]=(unsigned char)(i%n);put(a.parts+i*0xc0+0xb0,i+2<max?x.partBase+(i+2)*0xc0:0);}
  assert(TcGlow_Capture(&x,packet,bytes) && TcGlow_Apply(&y,packet,bytes));
  assert(TcGlow_Capture(&y,copy,bytes) && !memcmp(packet,copy,bytes));
  /* Preserve allocation/list order under address rebinding. */
  for(k=0,i=get(b.mgr+0xc);i;i=get(b.parts+(i-y.partBase)+0xb0),k++)assert(k<max);
  assert(k==(max+1)/2);
  /* Numeric task metadata and physical allocation order are checked together. */
  memset(frame,0,sizeof(frame));memcpy(frame,"TCGF0002",8);put(frame+8,TcGlowFrame_Bytes(n));put(frame+12,n);put(frame+16,n);put(frame+20,bytes);
  for(i=0;i<n;i++){put(frame+32+64*i,i);put(frame+36+64*i,254);put(frame+32+64*n+4*i,n-1-i);}
  memcpy(frame+32+86*n,packet,bytes);assert(TcGlowFrame_Validate(frame,TcGlowFrame_Bytes(n)));
  memcpy(damaged,frame,TcGlowFrame_Bytes(n));put(damaged+32,n);assert(!TcGlowFrame_Validate(damaged,TcGlowFrame_Bytes(n)));
  memcpy(damaged,frame,TcGlowFrame_Bytes(n));put(damaged+36,255);assert(!TcGlowFrame_Validate(damaged,TcGlowFrame_Bytes(n)));
  memcpy(damaged,frame,TcGlowFrame_Bytes(n));put(damaged+64,0x7f800000);assert(!TcGlowFrame_Validate(damaged,TcGlowFrame_Bytes(n)));
  memcpy(damaged,frame,TcGlowFrame_Bytes(n));put(damaged+80,1);assert(!TcGlowFrame_Validate(damaged,TcGlowFrame_Bytes(n)));
  assert(!TcGlowFrame_Validate(frame,TcGlowFrame_Bytes(n)-1));
  if(n>1){memcpy(damaged,frame,TcGlowFrame_Bytes(n));put(damaged+32+64*n,0);put(damaged+36+64*n,0);assert(!TcGlowFrame_Validate(damaged,TcGlowFrame_Bytes(n)));}

  /* Empty subsystem and absent tasks clear stale numeric slots, retaining local padding. */
  setup(&a,&x);setup(&b,&y);put(a.mgr+0x18,0);put(b.mgr+0x18,0);
  for(i=0;i<n;i++){x.work[i]=NULL;y.work[i]=NULL;}
  memset(b.parts,0xcc,sizeof(b.parts));
  assert(TcGlow_Capture(&x,packet,bytes) && TcGlow_Apply(&y,packet,bytes));
  assert(TcGlow_Capture(&y,copy,bytes) && !memcmp(packet,copy,bytes));
  for(i=0;i<n*70;i++){for(k=0;k<0xb4;k++)assert(b.parts[i*0xc0+k]==0);for(k=0xb4;k<0xc0;k++)assert(b.parts[i*0xc0+k]==0xcc);}
  for(i=n*70*0xc0;i<sizeof(b.parts);i++)assert(b.parts[i]==0xcc);

 }
 assert(!TcGlow_Bytes(0) && !TcGlow_Bytes(16));
 puts("PASS body-glow numeric restore at 1/4/10/15 actors and full pools; local textures/resources/padding preserved; malformed chains/owners/numbers/tasks reject without writes. Native task construction and battle integration not tested.");return 0;
}
