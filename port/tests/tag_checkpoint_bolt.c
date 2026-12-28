/* Standalone low-address fixture, compiled with -no-pie -DTC_BOLT_TEST. */
#include <assert.h>
#include "../src/gs/tag_checkpoint_aura.c"
uint32_t gEftBoltPool;
typedef struct BoltFixture {
 unsigned char manager[0x478],segment[100][64],table[4],pairs[160],task[64],work[0xeb0];
} BoltFixture;
static BoltFixture src,dst,before;
static unsigned char packet[8+BOLT_PER],again[8+BOLT_PER];
static void bindBolt(BoltFixture *f){
 gEftBoltPool=Port_Addr(f->manager);
 wr(f->manager+0x474,Port_Addr(f->pairs));wr(f->manager,1);wr(f->manager+4,100);wr(f->manager+8,Port_Addr(f->segment));
 wr(f->manager+0x470,Port_Addr(f->table));wr(f->table,Port_Addr(f->task));
 wr(f->task+0x38,Port_Addr(f->work));wr(f->work,1);
}
int main(void){
 unsigned i;
 bindBolt(&src);wr(src.manager+12,9);
 wr(src.work+16,Port_Addr(src.segment));wr(src.work+24,3);wr(src.work+28,1);
 wr(src.work+0xe78,1);wr(src.work+0xe7c,2);wr(src.work+0x5b0,1);
 for(i=0;i<3;i++){
  wr(src.segment[i],1);
  if(i<2)wr(src.segment[i]+48,Port_Addr(src.segment[i+1]));
 }
 assert(boltCapture(packet,1));
 bindBolt(&dst);wr(dst.work+0xe98,123);before=dst;
 assert(boltBound(packet,1) && TcUndo_Begin(32000,8) && boltRemember(1));
 boltApply(packet,1);
 assert(rd(dst.work+0xe98)==123 && rd(dst.work+16)==Port_Addr(dst.segment));
 assert(rd(dst.segment[1]+48)==Port_Addr(dst.segment[2]));
 assert(boltCapture(again,1) && !memcmp(packet,again,sizeof(packet)));
 assert(TcUndo_Rollback() && !memcmp(&dst,&before,sizeof(dst)));
 wr(again+8+BOLT_WORK+48,0);assert(!boltValid(again,1));
 wr(again+8+BOLT_WORK+48,100);assert(!boltValid(again,1));
 wr(packet+8+0xe7c,4);assert(!boltValid(packet,1));
 puts("PASS bolt relocation, texture isolation, undo and invalid chains");
}
