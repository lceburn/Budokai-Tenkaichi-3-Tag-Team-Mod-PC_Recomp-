#include "../include/tag_checkpoint_control.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static unsigned char packet[TC_CONTROL_BYTES];
static void reject(const unsigned char *p,size_t n,const TcCombinedContext *c){TcControl out,before;memset(&out,0xa5,sizeof(out));before=out;assert(!TcControl_Decode(p,n,c,&out) && !memcmp(&out,&before,sizeof(out)));}
int main(int argc,char **argv){
 TcControl s,out,bad;TcCombinedContext c={12345,2,15,30},wrong;size_t n,at;unsigned i;FILE *f;
 memset(&s,0,sizeof(s));s.count=15;s.fighterFrame=0x3fffffff;s.fighterRandom=150888;s.staggerCycles=0x3fffffff;s.cpuTick=1000;s.cpuRandom=0x94b37a25;
 for(i=0;i<15;i++){s.row[i][0]=i;s.row[i][1]=100+i;s.row[i][2]=i%16;s.row[i][3]=i%5;s.row[i][4]=i;s.row[i][5]=(i+1)%15;s.row[i][7]=UINT32_MAX;s.row[i][8]=30001;s.row[i][10]=2;s.row[i][11]=0x100000;s.row[i][12]=3;s.row[i][13]=UINT32_MAX;s.row[i][14]=UINT32_MAX-1;s.row[i][15]=15;s.decision[i][0]=1;s.decision[i][1]=1000;s.decision[i][2]=1015;s.decision[i][3]=1247;s.decision[i][4]=(i+1)%15;s.threat[i][(i+1)%15][0]=1000;s.threat[i][(i+1)%15][1]=32000;}
 assert(TcControl_Valid(&s) && TcControl_Encode(&s,&c,packet,sizeof(packet),&n) && n==3132 && TcControl_Decode(packet,n,&c,&out) && !memcmp(&s,&out,sizeof(s)));
 for(at=0;at<n;at++)reject(packet,at,&c);reject(packet,n+1,&c);
 wrong=c;wrong.build++;reject(packet,n,&wrong);wrong=c;wrong.stage++;reject(packet,n,&wrong);wrong=c;wrong.actors--;reject(packet,n,&wrong);
 packet[n-1]^=1;reject(packet,n,&c);packet[n-1]^=1;
 bad=s;bad.row[0][5]=15;assert(!TcControl_Valid(&bad));bad=s;bad.row[0][4]=UINT32_MAX;assert(!TcControl_Valid(&bad));bad=s;bad.row[0][7]=30002;assert(!TcControl_Valid(&bad));bad=s;bad.row[0][11]=0x300000;assert(!TcControl_Valid(&bad));bad=s;bad.row[0][14]=15;assert(!TcControl_Valid(&bad));bad=s;bad.row[0][15]=16;assert(!TcControl_Valid(&bad));bad=s;bad.count=14;assert(!TcControl_Valid(&bad));
 bad=s;bad.staggerCycles=0x40000000;assert(!TcControl_Valid(&bad));
 bad=s;bad.fighterFrame=0x40000000;assert(!TcControl_Valid(&bad));
 bad=s;bad.fighterRandom=150889;assert(!TcControl_Valid(&bad));
 bad=s;bad.cpuRandom=0;assert(!TcControl_Valid(&bad));bad=s;bad.cpuTick=INT32_MAX;assert(!TcControl_Valid(&bad));bad=s;bad.decision[0][2]=1016;assert(!TcControl_Valid(&bad));bad=s;bad.decision[0][4]=15;assert(!TcControl_Valid(&bad));bad=s;bad.threat[0][1][0]=1001;assert(!TcControl_Valid(&bad));bad=s;bad.threat[0][1][1]=32001;assert(!TcControl_Valid(&bad));
 at=123;assert(!TcControl_Encode(&s,&c,packet,n-1,&at) && at==123);
 if(argc>1){f=fopen(argv[1],"wb");assert(f && fwrite(packet,1,n,f)==n && !fclose(f));}
 puts("PASS control codec: full capacity, identity/target/latch and CPU clock/RNG/timer/threat bounds, context/checksum/truncation rejection and unchanged rejected outputs");return 0;
}
