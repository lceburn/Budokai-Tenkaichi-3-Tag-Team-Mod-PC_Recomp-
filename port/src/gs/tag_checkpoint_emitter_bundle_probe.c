/* Separate, bounded diagnostic file. Not a room/network importer. */
#include "../../include/tag_checkpoint_emitter_bundle.h"
#include "../port_addr.h"
#include "tag_checkpoint_input.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern unsigned long long TagNet_BuildIdentity(void);
int Port_CheckpointEmitterBundleMode(void){int a=getenv("BT3_CHECKPOINT_EMITTER_BUNDLE_OUT")!=NULL,b=getenv("BT3_CHECKPOINT_EMITTER_BUNDLE_IN")!=NULL;return a&&b?-1:a?1:b?2:0;}
int Port_CheckpointEmitterBundleTransfer(unsigned address,unsigned size,unsigned stage,unsigned actors){
    TcEmitterBundle s;TcEmitterBundleContext c;unsigned char *p;size_t bytes;FILE *f;int ok=0,mode=Port_CheckpointEmitterBundleMode();unsigned long long build=TagNet_BuildIdentity();
    const char *path=getenv(mode==1?"BT3_CHECKPOINT_EMITTER_BUNDLE_OUT":"BT3_CHECKPOINT_EMITTER_BUNDLE_IN");
    if(mode<1 || !path || !address || size!=sizeof(s))return 0;
    c.build[0]=build;c.build[1]=build>>32;c.stage=stage;c.actors=actors;c.frame[0]=30;c.frame[1]=0;
    p=malloc(TC_EMITTER_BUNDLE_MAX+1);if(!p)return 0;
    if(mode==1){memcpy(&s,Port_Ptr(address),sizeof(s));if(!TcEmitterBundle_Encode(&s,&c,p,TC_EMITTER_BUNDLE_MAX,&bytes))goto done;
        f=fopen(path,"wb");if(!f)goto done;ok=fwrite(p,1,bytes,f)==bytes;if(fclose(f))ok=0;
    }else{
        TcCheckpointInput input;if(!TcInput_Open(&input,path,7))goto done;bytes=TcInput_Read(p,TC_EMITTER_BUNDLE_MAX+1,&input);ok=!TcInput_Close(&input);
        if(!ok || !TcEmitterBundle_Decode(p,bytes,&c,&s)){ok=0;goto done;}memcpy(Port_Ptr(address),&s,sizeof(s));
    }
done:free(p);return ok;
}
void Port_CheckpointEmitterBundleReport(unsigned ok,unsigned mode,unsigned count,unsigned particles){fprintf(stderr,"checkpoint emitter bundle: %s %s emitters=%u particles=%u; checked cross-process data, constructor checkpoint boundary; parent/sprite continuation not proven\n",mode==1?"EXPORT":"IMPORT",ok?"PASS":"FAIL",count,particles);}
