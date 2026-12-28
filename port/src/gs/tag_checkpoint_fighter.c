#include "../../include/tag_checkpoint_fighter.h"
#include <string.h>
/* Numeric lanes from BtlMovePose, BtlActState, BtlActAChr, BtlMoveChr and
   BtlMgrChr. Camera yaw is gameplay input orientation, unlike visual cuts.
   The opaque tail of each pose and per-action scratch are deliberately absent. */
static const struct {unsigned offset,words;} lanes[]={
    {0x10,57},{0x100,57},{0x4a0,1},{0x948,7},{0x964,2},
    {0x974,1},{0x97c,1},{0xd78,4},{0x1068,7},{0x1320,3}
};
enum { ACTOR_WORDS=140, ACTION_AT=115, ACTION_COUNT=0x13c };
/* BtlCharInput counters, button edges and stick history. Exclude local
   pad bindings, masks and ring storage. Only the record button pair persists. */
enum { INPUT_AT=ACTOR_WORDS+TC_FIGHTER_GAUGE_BYTES/4, INPUT_BYTES=0x8c0-0x5fc,
       RECORD_AT=INPUT_AT+INPUT_BYTES/4, NEXT_AT=RECORD_AT+2, BLEND_AT=NEXT_AT+1, STICK_AT=INPUT_AT+(0x75c-0x5fc)/4 };
static const unsigned char magic[8]={'T','C','F','C','0','0','0','3'};
static uint32_t read32(const unsigned char *p) {
    return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);
}
static void write32(unsigned char *p,uint32_t v) {
    unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(v>>(8*i));
}
static int identity(uint32_t actor,uint32_t chara,uint32_t costume,uint32_t member) {
    return actor<15 && chara<65536 && costume<16 && member<5;
}
static int valid(const TcFighterCore *state) {
    unsigned i;
    if(!state || !identity(state->actor,state->chara,state->costume,state->member))return 0;
    for(i=0;i<7;i++) {
        uint32_t value=state->word[ACTION_AT+i];
        if(value>=ACTION_COUNT && !(i!=0 && i!=2 && value==UINT32_MAX))return 0;
    }
    if(state->word[NEXT_AT]!=UINT32_MAX && state->word[NEXT_AT]>=0x19e)return 0;
    if((state->word[BLEND_AT]&0x7fffffffu)>0x41200000u)return 0;
    for(i=STICK_AT;i<STICK_AT+9;i++)
        if((state->word[i]&0x7fffffffu)>0x40800000u)return 0; /* includes wrapped angle */
    /* Positions/rotations are real floats. Other pose words can contain
       documented integer flags, so they must not be reinterpreted wholesale. */
    for(i=0;i<8;i++) {
        if((state->word[i]&0x7f800000u)==0x7f800000u ||
           (state->word[57+i]&0x7f800000u)==0x7f800000u)return 0;
    }
    return 1;
}
static int binding(const TcFighterBinding *b) {
    return b && identity(b->actor,b->chara,b->costume,b->member) && b->fighter && b->gauge &&
           b->fighterBytes>=TC_FIGHTER_NATIVE_BYTES && b->gaugeBytes>=TC_FIGHTER_GAUGE_BYTES;
}
int TcFighter_CaptureCore(const TcFighterBinding *b,TcFighterCore *out) {
    TcFighterCore state;unsigned i,n,at=0;
    if(!out || !binding(b))return 0;
    memset(&state,0,sizeof(state));state.actor=b->actor;state.chara=b->chara;
    state.costume=b->costume;state.member=b->member;
    for(i=0;i<sizeof(lanes)/sizeof(lanes[0]);i++)for(n=0;n<lanes[i].words;n++)
        memcpy(&state.word[at++],(unsigned char *)b->fighter+lanes[i].offset+n*4,4);
    if(at!=ACTOR_WORDS)return 0;
    memcpy(state.word+at,b->gauge,TC_FIGHTER_GAUGE_BYTES);
    memcpy(state.word+INPUT_AT,(unsigned char *)b->fighter+0x5fc,INPUT_BYTES);
    /* A pending BtlAnim_Request survives the boundary until the next
       animation flush. Its held flags alone cannot identify the target. */
    memcpy(state.word+NEXT_AT,(unsigned char *)b->fighter+0x978,4);
    memcpy(state.word+BLEND_AT,(unsigned char *)b->fighter+0x984,4);
    memcpy(state.word+RECORD_AT,(unsigned char *)b->fighter+0x940,8);
    if(!valid(&state))return 0;
    *out=state;return 1;
}
int TcFighter_ApplyCore(const TcFighterCore *state,const TcFighterBinding *b) {
    unsigned i,n,at=0;
    if(!valid(state) || !binding(b) || state->actor!=b->actor || state->chara!=b->chara ||
       state->costume!=b->costume || state->member!=b->member)return 0;
    for(i=0;i<sizeof(lanes)/sizeof(lanes[0]);i++)for(n=0;n<lanes[i].words;n++)
        memcpy((unsigned char *)b->fighter+lanes[i].offset+n*4,&state->word[at++],4);
    memcpy((unsigned char *)b->fighter+0x5fc,state->word+INPUT_AT,INPUT_BYTES);
    memcpy((unsigned char *)b->fighter+0x940,state->word+RECORD_AT,8);
    memcpy((unsigned char *)b->fighter+0x978,state->word+NEXT_AT,4);
    memcpy((unsigned char *)b->fighter+0x984,state->word+BLEND_AT,4);
    memcpy(b->gauge,state->word+ACTOR_WORDS,TC_FIGHTER_GAUGE_BYTES);return 1;
}
int TcFighter_EncodeCore(const TcFighterCore *state,unsigned char *out,size_t bytes) {
    unsigned i;
    if(!out || bytes!=TC_FIGHTER_CORE_BYTES || !valid(state))return 0;
    memcpy(out,magic,8);write32(out+8,state->actor);write32(out+12,state->chara);
    write32(out+16,state->costume);write32(out+20,state->member);
    write32(out+24,TC_FIGHTER_CORE_WORDS);write32(out+28,0);
    for(i=0;i<TC_FIGHTER_CORE_WORDS;i++)write32(out+32+i*4,state->word[i]);
    return 1;
}
int TcFighter_DecodeCore(const unsigned char *data,size_t bytes,TcFighterCore *out) {
    TcFighterCore state;unsigned i;
    if(!data || !out || bytes!=TC_FIGHTER_CORE_BYTES || memcmp(data,magic,8) ||
       read32(data+24)!=TC_FIGHTER_CORE_WORDS || read32(data+28))return 0;
    memset(&state,0,sizeof(state));state.actor=read32(data+8);state.chara=read32(data+12);
    state.costume=read32(data+16);state.member=read32(data+20);
    for(i=0;i<TC_FIGHTER_CORE_WORDS;i++)state.word[i]=read32(data+32+i*4);
    if(!valid(&state))return 0;
    *out=state;return 1;
}
