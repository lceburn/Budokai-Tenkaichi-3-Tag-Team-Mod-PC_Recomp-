#include "../include/tag_checkpoint_stage_objects.h"
#include "../include/tag_checkpoint_stage_rigid.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef struct Fixture {unsigned char stage[0x60],data[16],obj[0x50],def[0x40],part[2][0x20],node[0x50],keys[32],pieces[4],navCtx[12],navHead[16],nav[0x30],rigid[TC_RIGID_NATIVE_BYTES];} Fixture;
static Fixture f,before;static TcStagePartBinding parts[4],other[4];
static unsigned records,kinds[2];static unsigned char packets[2][2048];static size_t sizes[2];
static unsigned auditRecords;
int TcBattleAudit_Record(unsigned kind,const unsigned char *p,size_t n){assert(kind==2 || kind==3);assert(kind==2?TcRigid_Validate(p,n):TcStageObjects_Validate(p,n));auditRecords++;return 1;}
extern int Port_CheckpointStageInspect(unsigned,unsigned,unsigned,unsigned);
extern int Port_CheckpointStageContinuation(unsigned,unsigned,unsigned,unsigned,unsigned);
static unsigned addr(const void *p){assert((uintptr_t)p<=UINT32_MAX);return (unsigned)(uintptr_t)p;}
static void put(unsigned char *p,unsigned x){memcpy(p,&x,4);}
int TcContinuation_Record(unsigned kind,unsigned tick,const unsigned char *p,size_t n){assert(records<2 && tick==73 && n<=2048);kinds[records]=kind;sizes[records]=n;memcpy(packets[records++],p,n);return 1;}
static void setup(void){unsigned i;memset(&f,0,sizeof(f));records=auditRecords=0;
 put(f.stage+4,addr(f.data));put(f.stage+0x44,1);put(f.stage+0x48,addr(f.obj));put(f.data+8,1);put(f.data+12,addr(f.def));
 put(f.obj+8,90);put(f.obj+0xc,addr(f.part[0]));put(f.obj+0x24,1);put(f.obj+0x28,addr(f.pieces));put(f.obj+0x38,UINT32_MAX);put(f.def,100);
 put(f.pieces,addr(f.part[1]));put(f.part[0]+8,addr(f.node));put(f.part[1]+8,addr(f.node));put(f.node+0x40,1);put(f.node+0x44,addr(f.keys));put(f.node+0x4c,UINT32_MAX);
 put(f.navCtx,addr(f.navHead));put(f.navCtx+4,1);put(f.navCtx+8,2);put(f.navHead,1);put(f.navHead+4,1);put(f.navHead+12,addr(f.nav));
 for(i=0;i<128;i++)put(f.rigid+i*0x240+0xc,i+1);
}
static int bind(TcStageObjectsBinding *b,TcStagePartBinding *p,size_t cap){return TcStageObjects_BindLocal(b,addr(f.stage),2,addr(f.navCtx),addr(f.rigid),p,cap);}
static void rejected(size_t cap){TcStageObjectsBinding b,saved;memset(&b,0xa5,sizeof(b));saved=b;before=f;assert(!bind(&b,parts,cap));assert(!memcmp(&b,&saved,sizeof(b)) && !memcmp(&f,&before,sizeof(f)));}
int main(void){TcStageObjectsBinding a,b;unsigned char packet[2048];size_t n;
 setup();put(f.stage+0x5c,addr(f.stage));put(f.obj+0x14,addr(f.stage));
 assert(bind(&a,parts,4) && a.refs==2 && parts[1].slot==6);
 put(f.pieces,addr(f.stage));rejected(4);
 setup();before=f;assert(bind(&a,parts,4));assert(a.count==1 && a.refs==2 && a.navCount==1 && a.stage==2 && a.part==parts);
 assert(parts[0].slot==0 && parts[1].slot==6 && parts[0].node==f.node && parts[1].node==f.node);
 assert(bind(&b,other,4) && b.part==other && !memcmp(parts,other,2*sizeof(*parts)));
 assert(TcStageObjects_Capture(&a,packet,sizeof(packet),&n));assert(!memcmp(&before,&f,sizeof(f)));
 assert(Port_CheckpointStageInspect(addr(f.stage),2,addr(f.navCtx),addr(f.rigid)) && !records && auditRecords==2 && !memcmp(&before,&f,sizeof(f)));
 assert(Port_CheckpointStageContinuation(73,addr(f.stage),2,addr(f.navCtx),addr(f.rigid)) && records==2 && kinds[0]==3 && kinds[1]==4);
 assert(TcRigid_Validate(packets[0],sizes[0]) && sizes[1]==n && !memcmp(packets[1],packet,n) && !memcmp(&before,&f,sizeof(f)));
 setup();rejected(1);rejected(TC_STG_REFS+1);put(f.data+8,TC_STG_OBJECTS+1);rejected(4);
 setup();put(f.stage+0x44,0);put(f.stage+0x48,0);put(f.def+28,0x40400000);
 assert(bind(&a,parts,4) && TcStageObjects_Capture(&a,packet,sizeof(packet),&n));
 put(f.def+28,0);assert(TcStageObjects_Apply(&a,packet,n) && f.def[30]==0x40);
 put(f.def,999);before=f;assert(!TcStageObjects_Apply(&a,packet,n) && !memcmp(&before,&f,sizeof(f)));
 setup();put(f.data+8,0);put(f.data+12,0);
 assert(bind(&a,parts,4) && TcStageObjects_Capture(&a,packet,sizeof(packet),&n) && TcStageObjects_Apply(&a,packet,n));
 setup();put(f.pieces,0);rejected(4);setup();put(f.node+0x40,4097);rejected(4);setup();put(f.node+0x44,0);rejected(4);
 setup();put(f.navCtx+8,3);rejected(4);setup();put(f.rigid+0x12004,addr(f.rigid));put(f.rigid+4,addr(f.rigid));rejected(4);
 setup();put(f.obj,9);before=f;assert(!Port_CheckpointStageContinuation(73,addr(f.stage),2,addr(f.navCtx),addr(f.rigid)) && !records && !memcmp(&before,&f,sizeof(f)));
 setup();put(f.rigid+0x12008,128);before=f;assert(!Port_CheckpointStageContinuation(73,addr(f.stage),2,addr(f.navCtx),addr(f.rigid)) && !records && !memcmp(&before,&f,sizeof(f)));
 setup();assert(!TcStageObjects_BindLocal(&a,0,2,0,0,parts,4));assert(!TcStageObjects_BindLocal(0,addr(f.stage),2,0,0,parts,4));
 puts("PASS production stage binding/observation: independent caller scratch, alias references, unchanged objects/navigation/debris, atomic binding rejection and no recording on invalid stage or debris");return 0;}
