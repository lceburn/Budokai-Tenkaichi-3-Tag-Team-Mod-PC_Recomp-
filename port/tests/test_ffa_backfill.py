"""Exercise the native ten-pad backfill and wire format across ring wrap."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
gs = root/'port/src/gs'
src = (gs/'tag_net_checkpoint_feed.h').read_text()
code = src[src.index('static const LhHistory *ffa_backfill'):src.index('static int checkpoint_feed_packet')]
if __name__ == '__main__':
    with tempfile.TemporaryDirectory() as tmp:
        exe = Path(tmp)/'backfill'
        subprocess.run(['cc','-std=c99','-Wall','-Werror','-I',root/'port/include',
                    gs/'tag_checkpoint_feed.c',gs/'tag_live_history.c','-x','c','-','-o',exe],
                   input=r"""
#include <assert.h>
#include <string.h>
#include "tag_checkpoint_feed.h"
enum {RING=8192,PAD=LH_PAD_BYTES,FFA_BACKFILL=2400};
static unsigned inputStamp[10][RING],roundId=9,ffaCold=1,resim,verified=10400;
static unsigned char inputs[10][RING][PAD];
static LhHistory checkpointHistory;
static unsigned confirmed(void){return verified;}
static int preview_ten(void){return 1;}
""" + code + r"""
int main(void) {
 TcFeedContext c={1,2,9,3,7998,4,1023};
 checkpointHistory.first=9800;checkpointHistory.next=10400;
 for(int p=0;p<10;p++)for(unsigned t=8000;t<10400;t++){
   inputStamp[p][t%RING]=t;
   memset(inputs[p][t%RING],(t+p)&255,PAD);
 }
 assert(!ffa_backfill(&c,7999) && !ffa_backfill(&c,9800));
 for(unsigned t=8000;t<9800;t+=16){
   const LhHistory *h=ffa_backfill(&c,t);
   unsigned char packet[TC_FEED_MAX],rows[16*LH_FRAME_BYTES];
   size_t size;TcFeedRange r;
   assert(h && TcFeed_Encode(h,&c,t,16,packet,sizeof(packet),&size));
   assert(TcFeed_Read(packet,size,&c,t,16,rows,sizeof(rows),&r));
   assert(r.head==t+600 && r.oldest==t);
   for(unsigned j=0;j<16;j++)for(unsigned p=0;p<10;p++)
     assert(!memcmp(rows+(10*j+p)*PAD,inputs[p][(t+j)%RING],PAD));
 }
 verified--;assert(!ffa_backfill(&c,8000));verified++;
 c.epoch++;assert(!ffa_backfill(&c,8000));c.epoch--;
 resim=1;assert(!ffa_backfill(&c,8000));resim=0;
 inputStamp[9][8192%RING]=0;assert(!ffa_backfill(&c,8000));
 return 0;
}
""",text=True,check=True)
        subprocess.run([exe],check=True)
    print('PASS backfill wrap, ten inputs, batch decoding and stale/invalid rejection')
