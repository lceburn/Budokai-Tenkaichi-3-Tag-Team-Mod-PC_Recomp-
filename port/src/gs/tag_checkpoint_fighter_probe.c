/* Diagnostic-only in-process core round trip. No file/network checkpoint
   import, and no game step occurs between mutation and restoration. */
#include "../../include/tag_checkpoint_fighter.h"
#include "../port_addr.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int Port_CheckpointFighterProbe(unsigned actor,unsigned chara,unsigned costume,unsigned member,
                                unsigned fighter,unsigned gauge) {
    TcFighterBinding binding;
    TcFighterCore state,decoded;
    unsigned char native[TC_FIGHTER_NATIVE_BYTES],vitals[TC_FIGHTER_GAUGE_BYTES];
    unsigned char packet[TC_FIGHTER_CORE_BYTES];uint32_t zero=0;int ok;
    if(!getenv("BT3_CHECKPOINT_FIGHTER_TEST"))return 0;
    binding.actor=actor;binding.chara=chara;binding.costume=costume;binding.member=member;
    binding.fighter=Port_Ptr(fighter);binding.gauge=Port_Ptr(gauge);
    binding.fighterBytes=sizeof(native);binding.gaugeBytes=sizeof(vitals);
    if(!TcFighter_CaptureCore(&binding,&state) || !TcFighter_EncodeCore(&state,packet,sizeof(packet)) ||
       !TcFighter_DecodeCore(packet,sizeof(packet),&decoded)) {
        fprintf(stderr,"checkpoint fighter core: actor=%u capture/codec rejected\n",actor);return 0;
    }
    memcpy(native,binding.fighter,sizeof(native));memcpy(vitals,binding.gauge,sizeof(vitals));
    memcpy((unsigned char *)binding.fighter+0x10,&zero,4);
    memcpy((unsigned char *)binding.fighter+0x4a0,&zero,4);
    memcpy((unsigned char *)binding.fighter+0x948,&zero,4);
    memcpy((unsigned char *)binding.fighter+0x954,&zero,4);
    memcpy((unsigned char *)binding.fighter+0x964,&zero,4);
    memcpy((unsigned char *)binding.fighter+0xd7c,&zero,4);
    memcpy((unsigned char *)binding.fighter+0x1068,&zero,4);
    memcpy((unsigned char *)binding.fighter+0x1320,&zero,4);
    memset(binding.gauge,0,sizeof(vitals));
    ok=TcFighter_ApplyCore(&decoded,&binding) && !memcmp(native,binding.fighter,sizeof(native)) &&
       !memcmp(vitals,binding.gauge,sizeof(vitals));
    /* A failed diagnostic must still leave its own original local state in
       place. These backups never leave this call/process. */
    memcpy(binding.fighter,native,sizeof(native));memcpy(binding.gauge,vitals,sizeof(vitals));
    fprintf(stderr,"checkpoint fighter core: actor=%u %s; partial numeric core only\n",actor,ok?"PASS":"FAIL");
    return ok;
}
