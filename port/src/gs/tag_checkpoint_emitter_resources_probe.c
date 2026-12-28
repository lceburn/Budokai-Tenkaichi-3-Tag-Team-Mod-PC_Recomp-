#include "../../include/tag_checkpoint_emitter_resources.h"
#include "../port_addr.h"
#include "tag_checkpoint_input.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern unsigned long long TagNet_BuildIdentity(void);
static uint32_t rd(const unsigned char *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void wr(unsigned char *p,uint32_t x){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(x>>(8*i));}
int Port_CheckpointEmitterResourcesMode(void){int a=getenv("BT3_CHECKPOINT_EMITTER_RES_OUT")!=NULL,b=getenv("BT3_CHECKPOINT_EMITTER_RES_IN")!=NULL;return a&&b?-1:a?1:b?2:0;}
int Port_CheckpointEmitterResourcesTransfer(unsigned address,unsigned size,unsigned stage,unsigned actors){
    TcEmitterResources s;unsigned char h[32]={0},packet[TC_EMITTER_RESOURCES_PACKET_MAX];size_t bytes;FILE *f;int ok,mode=Port_CheckpointEmitterResourcesMode();unsigned long long build=TagNet_BuildIdentity();
    const char *path=getenv(mode==1?"BT3_CHECKPOINT_EMITTER_RES_OUT":"BT3_CHECKPOINT_EMITTER_RES_IN");
    if(mode<1 || !path || !address || size!=sizeof(s) || !actors || actors>15)return 0;
    if(mode==1){
        memcpy(&s,Port_Ptr(address),sizeof(s));if(!TcEmitterResources_Encode(&s,packet,sizeof(packet),&bytes))return 0;
        memcpy(h,"TCERTR01",8);wr(h+8,32+bytes);wr(h+12,s.count);wr(h+16,build);wr(h+20,build>>32);wr(h+24,stage);wr(h+28,actors);
        f=fopen(path,"wb");if(!f)return 0;ok=fwrite(h,1,32,f)==32 && fwrite(packet,1,bytes,f)==bytes;if(fclose(f))ok=0;return ok;
    }
    {TcCheckpointInput input;
    if(!TcInput_Open(&input,path,6))return 0;ok=TcInput_Read(h,32,&input)==32;
    if(!ok || memcmp(h,"TCERTR01",8) || rd(h+8)<64 || rd(h+8)>32+sizeof(packet) || rd(h+12)>60 || rd(h+16)!=(unsigned)build || rd(h+20)!=(unsigned)(build>>32) || rd(h+24)!=stage || rd(h+28)!=actors){TcInput_Close(&input);return 0;}
    bytes=rd(h+8)-32;ok=TcInput_Read(packet,bytes,&input)==bytes && TcInput_Getc(&input)==EOF;if(TcInput_Close(&input))ok=0;
    }
    if(!ok || !TcEmitterResources_Decode(packet,bytes,&s) || s.count!=rd(h+12))return 0;
    memcpy(Port_Ptr(address),&s,sizeof(s));return 1;
}
void Port_CheckpointEmitterResourcesReport(unsigned ok,unsigned mode,unsigned keys,unsigned local){fprintf(stderr,"checkpoint emitter resources: %s %s keys=%u localEmitters=%u; pointers resolved locally, no tasks created\n",mode==1?"EXPORT":"IMPORT",ok?"PASS":"FAIL",keys,local);}
