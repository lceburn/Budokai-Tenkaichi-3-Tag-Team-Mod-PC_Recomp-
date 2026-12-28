#ifdef PORT
#include "battle/tag_checkpoint_emitter_resources_native.h"
#include "battle/eft_ab.h"
/* Shared orb-tail burst resources are not character-manager resources.
   Identity only, no key generation or constructor access. */
int TagCheckpointOrbEmitter_Identify(const EftUPtclWork *w,unsigned *slot,unsigned *color){
 unsigned i,j,n=0,a=0,b=0;EftOrbTailMgr *m;
 if(!w || !slot || !color || !gEftOrbTail || !(m=gEftOrbTail->mgr))return 0;
 for(i=0;i<3;i++)for(j=0;j<7;j++)
  if(m->burstImage[i] && m->burstPalette[j] &&
     (void *)w->arg.res==(void *)&m->burstTex[i] &&
     (void *)w->arg.def==(void *)m->burstImage[i] &&
     (void *)w->arg.def2==(void *)m->burstPalette[j]){a=i;b=j;n++;}
 if(n!=1)return 0;*slot=a;*color=b;return 1;
}
#endif
