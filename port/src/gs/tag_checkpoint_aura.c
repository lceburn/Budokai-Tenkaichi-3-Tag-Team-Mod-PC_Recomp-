#include "../../include/tag_checkpoint_battle_audit.h"
/* Numeric aura continuation for the isolated checkpoint experiment. */
#include "../../include/tag_checkpoint_aura.h"
#include "../../include/tag_checkpoint_glow.h"
#include "../port_addr.h"
#include "tag_checkpoint_input.h"
#include "../net_diag.h"
#include "../../include/tag_checkpoint_continuation.h"
#include "../../include/tag_checkpoint_undo.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define NONE UINT32_MAX
static uint32_t rd(const unsigned char *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void wr(unsigned char *p,uint32_t n){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(n>>(8*i));}

static uint32_t slot(uint32_t p,uint32_t base,unsigned stride,unsigned max){return !p?NONE:p>=base && (p-base)%stride==0 && (p-base)/stride<max?(p-base)/stride:max;}
static uint32_t address(uint32_t id,uint32_t base,unsigned stride){return id==NONE?0:base+id*stride;}
static int finiteWords(const unsigned char *p,unsigned n){unsigned i;for(i=0;i<n;i+=4)if((rd(p+i)&0x7f800000u)==0x7f800000u)return 0;return 1;}
#include "tag_checkpoint_bolt.h"
size_t TcAura_Bytes(unsigned n){return n && n<=TC_AURA_ACTORS?64+n*(TC_AURA_WORK+50*196+18*164)+boltBytes(n):0;}
static int chains(const unsigned char *records,unsigned stride,unsigned next,unsigned max,unsigned freeHead,unsigned usedHead,unsigned ownerCount,int spark){
    unsigned char seen[750]={0};unsigned h[2]={freeHead,usedHead},i,j,total=0;
    if(next>max)return 0;
    for(j=0;j<2;j++)for(i=h[j];i!=NONE;i=rd(records+i*stride+stride-4)){
        const unsigned char *r;if(i>=next || seen[i]++)return 0;total++;r=records+i*stride;
        if(j && (r[spark?4:7]>=ownerCount || (!spark && (r[5]>2 || r[9]>=10))))return 0;
    }
    if(total!=next)return 0;
    for(i=0;i<max;i++){
        const unsigned char *r=records+i*stride;
        if(rd(r+stride-4)!=NONE && rd(r+stride-4)>=next)return 0;
        if(spark){if(!finiteWords(r+8,0x1c) || !finiteWords(r+0x30,0x70))return 0;}
        else if(!finiteWords(r+0xc,0xb4))return 0;
    }
    return 1;
}
int TcAura_Validate(const unsigned char *p,size_t bytes){
    unsigned n,i,mask,fmax,smax;const unsigned char *f,*s;
    if(!p || bytes<64 || memcmp(p,"TCAU0001",8))return 0;
    n=rd(p+12);if(!TcAura_Bytes(n) || bytes!=TcAura_Bytes(n) || rd(p+8)!=bytes || rd(p+60))return 0;
    if(boltBytes(n) && !boltValid(p+bytes-boltBytes(n),n))return 0;
    fmax=n*50;smax=n*18;mask=rd(p+56);
    if(rd(p+16)!=fmax || rd(p+20)!=smax || (mask>>n) || rd(p+48)>1 || rd(p+52)>1)return 0;
    for(i=0;i<n;i++){
        const unsigned char *w=p+64+i*TC_AURA_WORK;
        if(mask&(1u<<i)){
            if(rd(w+0x64)!=i || rd(w+0x24)>10 || rd(w+0x34)>fmax ||
               !finiteWords(w+0x38,0x2c) || !finiteWords(w+0x70,0x460))return 0;
        }else{unsigned j;for(j=0;j<TC_AURA_WORK;j++)if(w[j])return 0;}
    }
    f=p+64+n*TC_AURA_WORK;s=f+fmax*196;
    return chains(f,196,rd(p+24),fmax,rd(p+32),rd(p+36),n,0) && chains(s,164,rd(p+28),smax,rd(p+40),rd(p+44),n,1);
}
/* Header: magic/size/count/capacities/cursors, four pool heads, started/wait,
   task mask, reserved. */
static int binding(const TcAuraBinding *b){
    return b && TcAura_Bytes(b->count) && b->manager && b->flames && b->sparks && b->flameBase && b->sparkBase &&
      rd(b->manager)==b->count && rd(b->manager+4)==b->count*50 && rd(b->manager+8)==b->count*18;
}
int TcAura_Capture(const TcAuraBinding *b,unsigned char *p,size_t bytes){
    unsigned i,mask=0,fmax,smax;unsigned char *f,*s;
    if(!binding(b) || !p || bytes!=TcAura_Bytes(b->count))return 0;
    memset(p,0,bytes);memcpy(p,"TCAU0001",8);wr(p+8,bytes);wr(p+12,b->count);fmax=b->count*50;smax=b->count*18;
    wr(p+16,fmax);wr(p+20,smax);wr(p+24,rd(b->manager+0x24));wr(p+28,rd(b->manager+0x28));
    wr(p+32,slot(rd(b->manager+0x10),b->flameBase,0xd0,fmax));wr(p+36,slot(rd(b->manager+0x14),b->flameBase,0xd0,fmax));
    wr(p+40,slot(rd(b->manager+0x1c),b->sparkBase,0xb0,smax));wr(p+44,slot(rd(b->manager+0x20),b->sparkBase,0xb0,smax));
    wr(p+48,rd(b->manager+0x494));wr(p+52,rd(b->manager+0x498));
    for(i=0;i<b->count;i++)if(b->work[i]){mask|=1u<<i;memcpy(p+64+i*TC_AURA_WORK,b->work[i],0x4d0);memcpy(p+64+i*TC_AURA_WORK+0x4d0,b->work[i]+0x508,8);}
    wr(p+56,mask);f=p+64+b->count*TC_AURA_WORK;s=f+fmax*196;
    for(i=0;i<fmax;i++){memcpy(f+i*196,b->flames+i*0xd0,0xc0);wr(f+i*196+0xc0,slot(rd(b->flames+i*0xd0+0xc0),b->flameBase,0xd0,fmax));}
    for(i=0;i<smax;i++){memcpy(s+i*164,b->sparks+i*0xb0,0xa0);wr(s+i*164+0xa0,slot(rd(b->sparks+i*0xb0+0xa0),b->sparkBase,0xb0,smax));}
    if(boltBytes(b->count) && !boltCapture(p+bytes-boltBytes(b->count),b->count))return 0;
    return TcAura_Validate(p,bytes);
}
int TcAura_Preflight(const TcAuraBinding *b,const unsigned char *p,size_t bytes){
    unsigned i,mask=0;
    if(!binding(b) || !TcAura_Validate(p,bytes) || rd(p+12)!=b->count)return 0;
    for(i=0;i<b->count;i++)if(b->work[i]){
        const unsigned char *w=p+64+i*TC_AURA_WORK;mask|=1u<<i;
        /* Type, colour/texture selection and variant must already be bound to
           equivalent local resources. This adapter does not construct them. */
        if(memcmp(b->work[i]+0x10,w+0x10,0x14) || memcmp(b->work[i]+0x64,w+0x64,8))return 0;
    }
    if(boltBytes(b->count) && !boltBound(p+bytes-boltBytes(b->count),b->count))return 0;
    if(mask!=rd(p+56))return 0; /* task constructors/roster changes are separate */
 return 1;
}
int TcAura_Apply(const TcAuraBinding *b,const unsigned char *p,size_t bytes){
 unsigned i,fmax,smax;const unsigned char *f,*s;
 if(!TcAura_Preflight(b,p,bytes))return 0;
 if(boltBytes(b->count))boltApply(p+bytes-boltBytes(b->count),b->count);
    fmax=b->count*50;smax=b->count*18;f=p+64+b->count*TC_AURA_WORK;s=f+fmax*196;
    for(i=0;i<b->count;i++)if(b->work[i]){memcpy(b->work[i],p+64+i*TC_AURA_WORK,0x4d0);memcpy(b->work[i]+0x508,p+64+i*TC_AURA_WORK+0x4d0,8);}
    for(i=0;i<fmax;i++){memcpy(b->flames+i*0xd0,f+i*196,0xc0);wr(b->flames+i*0xd0+0xc0,address(rd(f+i*196+0xc0),b->flameBase,0xd0));}
    for(i=0;i<smax;i++){memcpy(b->sparks+i*0xb0,s+i*164,0xa0);wr(b->sparks+i*0xb0+0xa0,address(rd(s+i*164+0xa0),b->sparkBase,0xb0));}
    wr(b->manager+0x24,rd(p+24));wr(b->manager+0x28,rd(p+28));wr(b->manager+0x10,address(rd(p+32),b->flameBase,0xd0));wr(b->manager+0x14,address(rd(p+36),b->flameBase,0xd0));
    wr(b->manager+0x1c,address(rd(p+40),b->sparkBase,0xb0));wr(b->manager+0x20,address(rd(p+44),b->sparkBase,0xb0));wr(b->manager+0x494,rd(p+48));wr(b->manager+0x498,rd(p+52));return 1;
}

/* Opt-in, trusted local-file fixture, not a room protocol. The surrounding
   battle must already have matching aura tasks/resources. */
extern unsigned long long TagNet_BuildIdentity(void);
#define AURA_BUFFER (TC_AURA_MAX+8+TC_AURA_ACTORS*BOLT_PER)
static unsigned char auraTrace[9][AURA_BUFFER+TC_GLOW_FRAME_MAX],auraCurrent[AURA_BUFFER],glowCurrent[TC_GLOW_FRAME_MAX],combinedCurrent[32+AURA_BUFFER+TC_GLOW_FRAME_MAX];
static size_t glowCurrentBytes;
static int auraLoad(unsigned count){
 const char *input=getenv("BT3_CHECKPOINT_DISC_BUILD_IN");char path[4096];unsigned i;unsigned char actual[24],expected[24];TcCheckpointInput reader;int ok;size_t a=TcAura_Bytes(count),g=TcGlowFrame_Bytes(count),record=a+g;unsigned long long build=TagNet_BuildIdentity();
 if(!input || snprintf(path,sizeof(path),"%s.aura",input)>=(int)sizeof(path))return 0;
 memset(expected,0,24);memcpy(expected,"TCAJ0002",8);wr(expected+8,record);wr(expected+12,9);wr(expected+16,(uint32_t)build);wr(expected+20,(uint32_t)(build>>32));
 if(!TcInput_Open(&reader,path,2))return 0;ok=TcInput_Read(actual,24,&reader)==24 && !memcmp(actual,expected,24);
 for(i=0;i<9 && ok;i++)ok=TcInput_Read(auraTrace[i],record,&reader)==record && TcAura_Validate(auraTrace[i],a) && TcGlowFrame_Validate(auraTrace[i]+a,g);
 if(ok)ok=TcInput_Getc(&reader)==EOF;if(TcInput_Close(&reader))ok=0;return ok;
}
int Port_CheckpointGlowMode(void){return !getenv("BT3_CHECKPOINT_AURA_RESTORE")?0:getenv("BT3_CHECKPOINT_DISC_BUILD_IN")?2:1;}
int Port_CheckpointGlowValidate(unsigned address,unsigned bytes){return TcGlowFrame_Validate(Port_Ptr(address),bytes);}
int Port_CheckpointGlowNumeric(unsigned apply,unsigned manager,unsigned address,unsigned bytes){
 TcGlowBinding b;unsigned i,table;memset(&b,0,sizeof(b));b.manager=Port_Ptr(manager);if(!b.manager)return 0;b.count=rd(b.manager);if(!TcGlow_Bytes(b.count))return 0;
 b.partBase=rd(b.manager+8);b.parts=Port_Ptr(b.partBase);table=rd(b.manager+0x6f0);if(!table)return 0;
 for(i=0;i<b.count;i++){unsigned task=rd((const unsigned char *)Port_Ptr(table)+i*4);if(task)b.work[i]=Port_Ptr(rd((const unsigned char *)Port_Ptr(task)+0x38));}
 return apply?TcGlow_Apply(&b,Port_Ptr(address),bytes):TcGlow_Capture(&b,Port_Ptr(address),bytes);
}
int Port_CheckpointGlowTransfer(unsigned index,unsigned address,unsigned bytes){
 unsigned char *p=Port_Ptr(address);unsigned n;size_t a;int input=getenv("BT3_CHECKPOINT_DISC_BUILD_IN")!=NULL;
 if(!p || !TcGlowFrame_Validate(p,bytes) || index>9)return 0;n=rd(p+12);a=TcAura_Bytes(n);
 if(index==9){memcpy(glowCurrent,p,bytes);glowCurrentBytes=bytes;return 1;}
 if(input){if(index==0){if(!auraLoad(n))return 0;memcpy(p,auraTrace[0]+a,bytes);}else if(!Port_CheckpointBoundaryOnly() && memcmp(p,auraTrace[index]+a,bytes)){fprintf(stderr,"checkpoint glow: FAIL step=%u\n",index);return 0;}}
 else memcpy(auraTrace[index]+a,p,bytes);
 if(index==8)fprintf(stderr,"checkpoint glow: %s PASS snapshots=9; task/pool order and local resources verified\n",input?(Port_CheckpointBoundaryOnly()?"IMPORT OBSERVED":"IMPORT"):"EXPORT");
 return 1;
}
static int rememberAura(const TcAuraBinding *b){
 unsigned i;if(!TcUndo_Active())return 1;
 if(boltBytes(b->count) && !boltRemember(b->count))return 0;
 if(!TcUndo_Remember(b->manager,0x49c) || !TcUndo_Remember(b->flames,b->count*50*0xd0) || !TcUndo_Remember(b->sparks,b->count*18*0xb0))return 0;
 for(i=0;i<b->count;i++)if(b->work[i] && !TcUndo_Remember(b->work[i],0x510))return 0;
 return 1;
}
void Port_CheckpointSpeedAudit(unsigned tick,unsigned speed){
 unsigned i,trails=0,streaks=0;const unsigned char *p=Port_Ptr(speed);if(!p || (tick!=30 && tick!=31))return;
 for(i=0;i<30;i++)if(rd(p+i*0x50+0x40))trails++;
 for(i=0;i<40;i++)if(rd(p+0x960+i*0x60+0x44))streaks++;
 fprintf(stderr,"checkpoint speed audit: role=%s tick=%u liveTrails=%u liveStreaks=%u declared=%u/%u; read-only\n",getenv("BT3_CHECKPOINT_DISC_BUILD_IN")?"import":"export",tick,trails,streaks,rd(p+0x1860),rd(p+0x1864));
}
/* Trusted local addresses only. Never imports data or changes the effect. */
void Port_CheckpointGlowAudit(unsigned tick,unsigned glow){
 const unsigned char *m=Port_Ptr(glow),*parts,*table;unsigned n,max,used,i,active=0;
 if(!getenv("BT3_CHECKPOINT_AURA_RESTORE") || !m || (tick!=30 && tick!=31))return;
 n=rd(m);max=rd(m+4);used=rd(m+0x14);
 if(!n || n>15 || max!=n*70 || used>max || !rd(m+8) || !rd(m+0x6f0))return;
 parts=Port_Ptr(rd(m+8));table=Port_Ptr(rd(m+0x6f0));
 for(i=0;i<used;i++)if(rd(parts+i*0xc0)&1)active++;
 fprintf(stderr,"checkpoint glow audit: role=%s tick=%u actors=%u tasks=%u allocated=%u flaggedActive=%u; read-only\n",getenv("BT3_CHECKPOINT_DISC_BUILD_IN")?"import":"export",tick,n,rd(m+0x18),used,active);
 for(i=0;i<n;i++){
  unsigned task=rd(table+i*4),work;const unsigned char *w;
  if(!task)continue;work=rd((const unsigned char *)Port_Ptr(task)+0x38);if(!work)continue;w=Port_Ptr(work);
  fprintf(stderr,"checkpoint glow actor: tick=%u actor=%u taskFlags=%u flags=%x step=%u node=%u count=%u liveQuads=%u fade=%u\n",tick,i,*(const unsigned char *)Port_Ptr(task),rd(w),rd(w+0x10),rd(w+0x14),rd(w+0x18),rd(w+0x30),rd(w+0x34));
 }
}
int Port_CheckpointAuraStep(unsigned index,unsigned manager){
    TcAuraBinding b;const char *setting,*input;char path[4096];unsigned i,task,table;size_t bytes;FILE *f;unsigned char header[24];unsigned long long identity;
    if(!getenv("BT3_CHECKPOINT_AURA_RESTORE"))return 1;
    if(!getenv("BT3_CHECKPOINT_DISC_BUILD_TEST") || !manager || index>=9)return 0;
    memset(&b,0,sizeof(b));b.manager=Port_Ptr(manager);b.count=rd(b.manager);bytes=TcAura_Bytes(b.count);if(!bytes)return 0;
    b.flameBase=rd(b.manager+0xc);b.sparkBase=rd(b.manager+0x18);b.flames=Port_Ptr(b.flameBase);b.sparks=Port_Ptr(b.sparkBase);
    table=rd(b.manager+0x490);if(!table)return 0;
    for(i=0;i<b.count;i++){task=rd((unsigned char *)Port_Ptr(table)+i*4);if(task){unsigned work=rd((unsigned char *)Port_Ptr(task)+0x38);if(!work)return 0;b.work[i]=Port_Ptr(work);}}
    input=getenv("BT3_CHECKPOINT_DISC_BUILD_IN");setting=input?input:getenv("BT3_CHECKPOINT_DISC_BUILD_OUT");
    if(!setting || snprintf(path,sizeof(path),"%s.aura",setting)>=(int)sizeof(path))return 0;
    identity=TagNet_BuildIdentity();memset(header,0,sizeof(header));memcpy(header,"TCAJ0002",8);wr(header+8,bytes+TcGlowFrame_Bytes(b.count));wr(header+12,9);wr(header+16,(uint32_t)identity);wr(header+20,(uint32_t)(identity>>32));
    if(index==0 && input){
        if(!auraLoad(b.count) || !rememberAura(&b) || !TcAura_Apply(&b,auraTrace[0],bytes))return 0;
    }
    if(!TcAura_Capture(&b,auraCurrent,bytes)){fprintf(stderr,"checkpoint aura: invalid local state step=%u\n",index);return 0;}
    if(input){
        if((!Port_CheckpointBoundaryOnly() || index==0) && memcmp(auraCurrent,auraTrace[index],bytes)){
         const char *diagnostic=getenv("BT3_CHECKPOINT_DISC_RNG_TRACE");char name[4096];unsigned word,shown=0;
         for(i=0;i<bytes && auraCurrent[i]==auraTrace[index][i];i++){}fprintf(stderr,"checkpoint aura: FAIL step=%u byte=%u\n",index,i);
         for(word=0;word+4<=bytes && shown<12;word+=4)if(rd(auraCurrent+word)!=rd(auraTrace[index]+word)){fprintf(stderr,"checkpoint aura difference: wordByte=%u actual=%08x expected=%08x\n",word,rd(auraCurrent+word),rd(auraTrace[index]+word));shown++;}
         if(diagnostic){ND_CheckpointDump(diagnostic);if(snprintf(name,sizeof(name),"%s.aura-current",diagnostic)<(int)sizeof(name)){FILE *out=fopen(name,"wb");if(out){fwrite(auraCurrent,1,bytes,out);fclose(out);}}}
         return 0;
        }
    }else {memcpy(auraTrace[index],auraCurrent,bytes);if(index==0 && !TcLiveCapture_Store(2,auraTrace[index],bytes+TcGlowFrame_Bytes(b.count)))return 0;}
    if(index==8){
        if(!input){int ok;f=fopen(path,"wb");if(!f)return 0;ok=fwrite(header,1,24,f)==24;for(i=0;i<9 && ok;i++)ok=fwrite(auraTrace[i],1,bytes+TcGlowFrame_Bytes(b.count),f)==bytes+TcGlowFrame_Bytes(b.count);if(fclose(f))ok=0;if(!ok)return 0;}
        fprintf(stderr,"checkpoint aura: %s PASS snapshots=9; native links rebound, local texture handles retained\n",input?(Port_CheckpointBoundaryOnly()?"IMPORT OBSERVED":"IMPORT"):"EXPORT");
    }
    return 1;
}

int Port_CheckpointAuraContinuation(unsigned tick,unsigned manager){
 TcAuraBinding b;unsigned i,task,table;size_t bytes;if(!manager)return 0;
 memset(&b,0,sizeof(b));b.manager=Port_Ptr(manager);b.count=rd(b.manager);bytes=TcAura_Bytes(b.count);if(!bytes)return 0;
 b.flameBase=rd(b.manager+0xc);b.sparkBase=rd(b.manager+0x18);b.flames=Port_Ptr(b.flameBase);b.sparks=Port_Ptr(b.sparkBase);table=rd(b.manager+0x490);if(!table)return 0;
 for(i=0;i<b.count;i++){task=rd((unsigned char *)Port_Ptr(table)+i*4);if(task){unsigned work=rd((unsigned char *)Port_Ptr(task)+0x38);if(!work)return 0;b.work[i]=Port_Ptr(work);}}
 if(glowCurrentBytes!=TcGlowFrame_Bytes(b.count) || !TcAura_Capture(&b,auraCurrent,bytes))return 0;
 memset(combinedCurrent,0,32);memcpy(combinedCurrent,"TCAV0001",8);wr(combinedCurrent+8,32+bytes+glowCurrentBytes);wr(combinedCurrent+12,b.count);wr(combinedCurrent+16,bytes);wr(combinedCurrent+20,glowCurrentBytes);
 memcpy(combinedCurrent+32,auraCurrent,bytes);memcpy(combinedCurrent+32+bytes,glowCurrent,glowCurrentBytes);
 return TcContinuation_Record(5,tick,combinedCurrent,32+bytes+glowCurrentBytes);
}


/* Fresh read-only capture for the same end-of-update battle audit. Does not
   reuse continuation glowCurrent, import traces or publish a candidate. */
int Port_CheckpointAuraForBattleAudit(unsigned manager,unsigned glow,unsigned glowBytes){
 TcAuraBinding b;unsigned i,task,table;size_t a;unsigned char *p;int ok;
 if(!Port_CheckpointBattlePlanEnabled())return 1;
 if(!manager || !glow)return 0;memset(&b,0,sizeof(b));b.manager=Port_Ptr(manager);b.count=rd(b.manager);
 a=TcAura_Bytes(b.count);if(!a || glowBytes!=TcGlowFrame_Bytes(b.count) || !TcGlowFrame_Validate(Port_Ptr(glow),glowBytes))return 0;
 b.flameBase=rd(b.manager+0xc);b.sparkBase=rd(b.manager+0x18);b.flames=Port_Ptr(b.flameBase);b.sparks=Port_Ptr(b.sparkBase);
 table=rd(b.manager+0x490);if(!table)return 0;
 for(i=0;i<b.count;i++){task=rd((unsigned char *)Port_Ptr(table)+i*4);if(task){unsigned work=rd((unsigned char *)Port_Ptr(task)+0x38);if(!work)return 0;b.work[i]=Port_Ptr(work);}}
 p=malloc(a+glowBytes);if(!p)return 0;ok=TcAura_Capture(&b,p,a);
 if(ok){memcpy(p+a,Port_Ptr(glow),glowBytes);ok=TcBattleAudit_Record(1,p,a+glowBytes);}free(p);return ok;
}

/* Resolve the validated lightning mask only for a fresh private receiver. */
int Port_CheckpointWarmBolts(unsigned actors){
 const unsigned char *p;size_t n,a=TcAura_Bytes(actors),b=boltBytes(actors);
 if(!b || a<b || !TcBattleAudit_View(1,&p,&n) || n<a || !TcAura_Validate(p,a))return -1;
 return (int)rd(p+a-b);
}
int Port_CheckpointWholeAura(unsigned manager,unsigned glow,unsigned operation){
 TcAuraBinding b;TcGlowBinding gb;const unsigned char *p;size_t n,a,g;unsigned table,i,task;unsigned char *check;int ok;
 if((operation!=0 && operation!=1 && operation!=4) || !TcBattleAudit_View(1,&p,&n) || !manager || !glow)return 0;
 memset(&b,0,sizeof(b));b.manager=Port_Ptr(manager);b.count=rd(b.manager);a=TcAura_Bytes(b.count);g=TcGlowFrame_Bytes(b.count);
 if(!a || n!=a+g)return 0;
 b.flameBase=rd(b.manager+0xc);b.sparkBase=rd(b.manager+0x18);b.flames=Port_Ptr(b.flameBase);b.sparks=Port_Ptr(b.sparkBase);
 table=rd(b.manager+0x490);if(!table)return 0;
 for(i=0;i<b.count;i++){task=rd((unsigned char *)Port_Ptr(table)+i*4);if(task)b.work[i]=Port_Ptr(rd((unsigned char *)Port_Ptr(task)+0x38));}
 memset(&gb,0,sizeof(gb));gb.manager=Port_Ptr(glow);gb.count=rd(gb.manager);gb.partBase=rd(gb.manager+8);gb.parts=Port_Ptr(gb.partBase);
 table=rd(gb.manager+0x6f0);if(!table || gb.count!=b.count)return 0;
 for(i=0;i<gb.count;i++){task=rd((unsigned char *)Port_Ptr(table)+i*4);if(task)gb.work[i]=Port_Ptr(rd((unsigned char *)Port_Ptr(task)+0x38));}
 if(!TcAura_Preflight(&b,p,a)){
  fprintf(stderr,"checkpoint preflight: aura mismatch mask=%x bolts=%d\n",rd(p+56),boltBytes(b.count)?boltBound(p+a-boltBytes(b.count),b.count):-1);
  return 0;
 }
 if(!TcGlow_Preflight(&gb,p+a+32+86*b.count,TcGlow_Bytes(b.count))){
  fprintf(stderr,"checkpoint preflight: glow mismatch\n");return 0;
 }
 if(operation==1 && (!TcAura_Apply(&b,p,a) || !TcGlow_Apply(&gb,p+a+32+86*b.count,TcGlow_Bytes(b.count))))return 0;
 if(operation!=4){
 check=malloc(a+TcGlow_Bytes(b.count));if(!check)return 0;
 ok=TcAura_Capture(&b,check,a) && TcGlow_Capture(&gb,check+a,TcGlow_Bytes(b.count)) &&
 !memcmp(check,p,a) && !memcmp(check+a,p+a+32+86*b.count,TcGlow_Bytes(b.count));free(check);if(!ok)return 0;}
 if(operation!=0 && operation!=4)return 1;
 if(!TcUndo_Active() || !rememberAura(&b) || !TcUndo_Remember(gb.manager,0x700) || !TcUndo_Remember(gb.parts,b.count*70*0xc0))return 0;
 for(i=0;i<gb.count;i++)if(gb.work[i] && !TcUndo_Remember(gb.work[i],0x2a0))return 0;return 1;
}

/* Per-frame fighter FX requests are part of the glow frame, separate from
   pool numeric state. Validate every local binding before any copy. */
int Port_CheckpointWholeFx(unsigned count,unsigned descriptors,unsigned operation){
 const unsigned char *p,*wire;size_t bytes,a,g;unsigned i,j;unsigned char *local[15];const unsigned *rows=Port_Ptr(descriptors);
 if(!TcUndo_Active() || (operation!=0 && operation!=1 && operation!=3 && operation!=4) || !count || count>15 || !rows || !TcBattleAudit_View(1,&p,&bytes))return 0;
 a=TcAura_Bytes(count);g=TcGlowFrame_Bytes(count);
 if(bytes!=a+g || !TcGlowFrame_Validate(p+a,g) || rd(p+a+12)!=count)return 0;
 wire=p+a+32+68*count;
 for(i=0;i<count;i++){
  unsigned char *fighter=Port_Ptr(rows[8*i+4]);if(rows[8*i]!=i || !fighter)return 0;local[i]=fighter+0x1262;
  for(j=0;j<i;j++)if(local[j]==local[i])return 0;
 }
 if(operation==0 || operation==4){if(!TcUndo_Active())return 0;for(i=0;i<count;i++)if(!TcUndo_Remember(local[i],18))return 0;}
 if(operation==1)for(i=0;i<count;i++)memcpy(local[i],wire+18*i,18);
 if(operation!=4)for(i=0;i<count;i++)if(memcmp(local[i],wire+18*i,18))return 0;
 return 1;
}
