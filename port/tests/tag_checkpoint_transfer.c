#include "../include/tag_checkpoint_transfer.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned char source[10013],tail[456],target[10013],received[456],packet[TC_WIRE_PACKET],bad[TC_WIRE_PACKET];
static void put(unsigned char *p,uint64_t value,unsigned n){unsigned i;for(i=0;i<n;i++)p[i]=(unsigned char)(value>>(8*i));}
static void malformed_begin(TcTransferRx *r,const unsigned char *good,unsigned at,uint64_t value,unsigned width){memcpy(bad,good,96);put(bad+at,value,width);put(bad+88,TcTransfer_Hash(bad,88),8);TcTransferRx before=*r;assert(!TcTransfer_Receive(r,TC_WIRE_BEGIN,bad,96));assert(!memcmp(&before,r,sizeof(before)));}
static void rejected(TcTransferRx *r,int type,const unsigned char *p,size_t n){TcTransferRx before=*r;unsigned char s[sizeof(target)],t[sizeof(received)];memcpy(s,target,sizeof(s));memcpy(t,received,sizeof(t));assert(!TcTransfer_Receive(r,type,p,n));assert(!memcmp(&before,r,sizeof(before)) && !memcmp(s,target,sizeof(s)) && !memcmp(t,received,sizeof(t)));}
static void payload(TcTransferRx *r,const TcTransferInfo *c,int corrupt){unsigned kind,offset,n;size_t bytes;for(kind=0;kind<2;kind++){unsigned total=kind?c->tailBytes:c->snapshotBytes;const unsigned char *src=kind?tail:source;for(offset=0;offset<total;offset+=n){n=total-offset;if(n>TC_WIRE_PAYLOAD)n=TC_WIRE_PAYLOAD;assert(TcTransfer_Chunk(c->serial,kind,offset,src+offset,n,packet,sizeof(packet),&bytes));if(corrupt && !kind && !offset)packet[24]^=1;assert(TcTransfer_Receive(r,TC_WIRE_CHUNK,packet,bytes));}}}
int main(void){TcTransferRx rx;TcTransferInfo c={1,2,3,1,400,0,0,3,sizeof(source),sizeof(tail),0},wrong;size_t n;unsigned i;
 for(i=0;i<sizeof(source);i++)source[i]=(unsigned char)(i*37);for(i=0;i<sizeof(tail);i++)tail[i]=(unsigned char)(i*19);
 c.snapshotHash=TcTransfer_Hash(source,sizeof(source));c.tailHash=TcTransfer_Hash(tail,sizeof(tail));
 assert(TcTransfer_Init(&rx,1,2,3,target,sizeof(target),received,sizeof(received)));assert(TcTransfer_Begin(&c,packet,sizeof(packet)));
 assert(!memcmp(packet,"TCWIRE01",8) && !packet[80] && !packet[84]);
 for(i=0;i<TC_WIRE_HEADER;i++)rejected(&rx,TC_WIRE_BEGIN,packet,i);
 malformed_begin(&rx,packet,80,1,8);malformed_begin(&rx,packet,72,TC_WIRE_SNAPSHOT_MAX+1,4);malformed_begin(&rx,packet,76,TC_WIRE_TAIL_MAX+1,4);malformed_begin(&rx,packet,76,277,4);malformed_begin(&rx,packet,12,0,4);malformed_begin(&rx,packet,12,1024,4);malformed_begin(&rx,packet,32,0,8);malformed_begin(&rx,packet,40,0,8);malformed_begin(&rx,packet,48,UINT64_MAX,8);
 wrong=c;wrong.epoch++;assert(TcTransfer_Begin(&wrong,bad,sizeof(bad)));rejected(&rx,TC_WIRE_BEGIN,bad,96);
 wrong=c;wrong.build++;assert(TcTransfer_Begin(&wrong,bad,sizeof(bad)));rejected(&rx,TC_WIRE_BEGIN,bad,96);
 wrong=c;wrong.data++;assert(TcTransfer_Begin(&wrong,bad,sizeof(bad)));rejected(&rx,TC_WIRE_BEGIN,bad,96);
 wrong=c;wrong.snapshotBytes++;assert(TcTransfer_Begin(&wrong,bad,sizeof(bad)));rejected(&rx,TC_WIRE_BEGIN,bad,96);
 wrong=c;wrong.mask=1024;assert(!TcTransfer_Begin(&wrong,bad,sizeof(bad)));wrong=c;wrong.snapshotBytes=TC_WIRE_SNAPSHOT_MAX+1;assert(!TcTransfer_Begin(&wrong,bad,sizeof(bad)));
 memcpy(bad,packet,96);bad[80]=1;rejected(&rx,TC_WIRE_BEGIN,bad,96);
 assert(TcTransfer_Receive(&rx,TC_WIRE_BEGIN,packet,96));rejected(&rx,TC_WIRE_BEGIN,packet,96);
 assert(TcTransfer_End(&c,packet,sizeof(packet)));rejected(&rx,TC_WIRE_END,packet,16);
 assert(TcTransfer_Chunk(1,1,0,tail,100,packet,sizeof(packet),&n));rejected(&rx,TC_WIRE_CHUNK,packet,n);
 assert(TcTransfer_Chunk(1,0,1,source,100,packet,sizeof(packet),&n));rejected(&rx,TC_WIRE_CHUNK,packet,n);
 assert(TcTransfer_Chunk(2,0,0,source,100,packet,sizeof(packet),&n));rejected(&rx,TC_WIRE_CHUNK,packet,n);
 assert(TcTransfer_Chunk(1,0,0,source,100,packet,sizeof(packet),&n));for(i=0;i<n;i++)rejected(&rx,TC_WIRE_CHUNK,packet,i);
 memcpy(bad,packet,n);bad[20]=1;rejected(&rx,TC_WIRE_CHUNK,bad,n);
 payload(&rx,&c,0);assert(TcTransfer_End(&c,packet,sizeof(packet)));assert(TcTransfer_Receive(&rx,TC_WIRE_END,packet,16) && rx.state==2);assert(!memcmp(source,target,sizeof(source)) && !memcmp(tail,received,sizeof(tail)));rejected(&rx,TC_WIRE_END,packet,16);
 TcTransfer_Abort(&rx);assert(TcTransfer_Begin(&c,packet,sizeof(packet)));rejected(&rx,TC_WIRE_BEGIN,packet,96);
 c.serial++;assert(TcTransfer_Begin(&c,packet,sizeof(packet)));assert(TcTransfer_Receive(&rx,TC_WIRE_BEGIN,packet,96));payload(&rx,&c,1);assert(TcTransfer_End(&c,packet,sizeof(packet)));rejected(&rx,TC_WIRE_END,packet,16);
 TcTransfer_Abort(&rx);c.serial++;assert(TcTransfer_Begin(&c,packet,sizeof(packet)));assert(TcTransfer_Receive(&rx,TC_WIRE_BEGIN,packet,96));assert(TcTransfer_Chunk(c.serial,0,0,source,100,packet,sizeof(packet),&n));assert(TcTransfer_Receive(&rx,TC_WIRE_CHUNK,packet,n));rejected(&rx,TC_WIRE_CHUNK,packet,n);TcTransfer_Abort(&rx);assert(!rx.state && !rx.snapshotUsed && rx.lastSerial==c.serial);
 /* Full configured capacity, including final short chunk. */
 {unsigned char *s=calloc(TC_WIRE_SNAPSHOT_MAX,1),*t=calloc(TC_WIRE_TAIL_MAX,1),*d=malloc(TC_WIRE_SNAPSHOT_MAX),*e=malloc(TC_WIRE_TAIL_MAX);unsigned kind,at,k;assert(s && t && d && e);c.serial++;c.snapshotBytes=TC_WIRE_SNAPSHOT_MAX;c.tailBytes=TC_WIRE_TAIL_MAX;c.snapshotHash=TcTransfer_Hash(s,c.snapshotBytes);c.tailHash=TcTransfer_Hash(t,c.tailBytes);assert(TcTransfer_Init(&rx,1,2,3,d,c.snapshotBytes,e,c.tailBytes));assert(TcTransfer_Begin(&c,packet,sizeof(packet)));assert(TcTransfer_Receive(&rx,1,packet,96));for(kind=0;kind<2;kind++)for(at=0;at<(kind?c.tailBytes:c.snapshotBytes);at+=k){k=(kind?c.tailBytes:c.snapshotBytes)-at;if(k>3072)k=3072;assert(TcTransfer_Chunk(c.serial,kind,at,(kind?t:s)+at,k,packet,sizeof(packet),&n));assert(TcTransfer_Receive(&rx,2,packet,n));}assert(TcTransfer_End(&c,packet,sizeof(packet)));assert(TcTransfer_Receive(&rx,3,packet,16));free(s);free(t);free(d);free(e);}
 /* A fresh connection can learn a later source clock from its first transfer. */
 c.serial=20;c.boundary=3491;c.sourceTick=599;c.snapshotBytes=sizeof(source);c.tailBytes=sizeof(tail);c.snapshotHash=TcTransfer_Hash(source,sizeof(source));c.tailHash=TcTransfer_Hash(tail,sizeof(tail));
 assert(TcTransfer_Init(&rx,1,2,3,target,sizeof(target),received,sizeof(received)) && TcTransfer_Begin(&c,packet,sizeof(packet)) && !memcmp(packet,"TCWIRE02",8));
 malformed_begin(&rx,packet,80,0,4);malformed_begin(&rx,packet,80,30,4);malformed_begin(&rx,packet,80,UINT32_MAX,4);malformed_begin(&rx,packet,84,1,4);malformed_begin(&rx,packet,48,UINT32_MAX,8);
 memcpy(bad,packet,96);bad[80]^=1;rejected(&rx,TC_WIRE_BEGIN,bad,96);
 assert(TcTransfer_Receive(&rx,TC_WIRE_BEGIN,packet,96) && rx.info.sourceTick==599);payload(&rx,&c,0);
 wrong=c;wrong.sourceTick++;assert(TcTransfer_End(&wrong,bad,sizeof(bad)));rejected(&rx,TC_WIRE_END,bad,16);
 assert(TcTransfer_End(&c,packet,sizeof(packet)) && TcTransfer_Receive(&rx,TC_WIRE_END,packet,16));
 assert(!memcmp(source,target,sizeof(source)) && !memcmp(tail,received,sizeof(tail)));
 assert(TcTransfer_ClockMatches(599,3491,855,4003));assert(TcTransfer_ClockMatches(599,3491,599,3491));
 assert(!TcTransfer_ClockMatches(599,3491,854,4003));assert(!TcTransfer_ClockMatches(599,3491,855,4002));assert(!TcTransfer_ClockMatches(599,3491,0,4003));assert(!TcTransfer_ClockMatches(599,3491,855,UINT64_MAX));
 puts("PASS checkpoint transfer: v1 exact format, v2 source-clock bounds/checksum/end binding, clock progression; bounds, context/epoch, ordered chunks, corruption, truncation, duplicate/replay rejection, abort/retry, no partial writes, full capacity");return 0;
}
