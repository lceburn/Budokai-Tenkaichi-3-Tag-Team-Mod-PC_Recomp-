#define _POSIX_C_SOURCE 200809L
#include "../include/tag_checkpoint_contacts.h"
#include "battle/tag_capacity.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
_Static_assert(TC_CONTACT_CAPACITY==TAG_ACTOR_CAPACITY,"contact fighter capacity changed");
extern void TagContact_Clear(int),TagContact_Record(int,int);
extern int TagContact_Has(int,int);
extern int Port_CheckpointContactsProbe(unsigned,unsigned);
static unsigned char src[TC_CONTACT_CAPACITY*4],dst[TC_CONTACT_CAPACITY*4],beforeRows[TC_CONTACT_CAPACITY*4];
static void put32(unsigned char *p,uint32_t n){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(n>>(i*8));}
int main(void) {
    TcContactsBinding source={TC_CONTACT_CAPACITY,src,sizeof(src)},target;
    TcContacts saved,decoded,before,bad;unsigned a,v,i;size_t bytes,againBytes;
    unsigned char packet[TC_CONTACT_PACKET_MAX],again[TC_CONTACT_PACKET_MAX];
#ifdef _WIN32
    assert(!_putenv("BT3_CHECKPOINT_FIGHTER_TEST="));
#else
    assert(!unsetenv("BT3_CHECKPOINT_FIGHTER_TEST"));
#endif
    assert(!Port_CheckpointContactsProbe(1,TC_CONTACT_CAPACITY));
#ifdef _WIN32
    assert(!_putenv("BT3_CHECKPOINT_FIGHTER_TEST=1"));
#else
    assert(!setenv("BT3_CHECKPOINT_FIGHTER_TEST","1",1));
#endif
    assert(!Port_CheckpointContactsProbe(0,TC_CONTACT_CAPACITY));
    assert(!Port_CheckpointContactsProbe(1,TC_CONTACT_CAPACITY+1));
    memset(&saved,0,sizeof(saved));
    for(a=0;a<TC_CONTACT_CAPACITY;a++) {
        TagContact_Clear(a);
        TagContact_Record(a,(a+1)%TC_CONTACT_CAPACITY);
        TagContact_Record(a,(a+3)%TC_CONTACT_CAPACITY);
        for(v=0;v<TC_CONTACT_CAPACITY;v++)if(TagContact_Has(a,v))saved.row[a]|=1u<<v;
        put32(src+a*4,saved.row[a]);
    }
    assert(TcContacts_Capture(&source,&saved));assert(TcContacts_Encode(&saved,packet,sizeof(packet),&bytes));
    assert(TcContacts_Decode(packet,bytes,&decoded));assert(!memcmp(&saved,&decoded,sizeof(saved)));
    memset(dst,0xa5,sizeof(dst));target=source;target.rows=dst;
    assert(TcContacts_Apply(&decoded,&target));assert(!memcmp(dst,src,sizeof(dst)));
    assert(TcContacts_Capture(&target,&decoded));assert(TcContacts_Encode(&decoded,again,sizeof(again),&againBytes));
    assert(bytes==againBytes && !memcmp(packet,again,bytes));
    /* Restore rows through the game's actual API and check all queries. */
    for(a=0;a<TC_CONTACT_CAPACITY;a++) {
        TagContact_Clear(a);assert(!TagContact_Has(a,-1));
        for(v=0;v<TC_CONTACT_CAPACITY;v++)if(decoded.row[a]&(1u<<v))TagContact_Record(a,v);
        assert(TagContact_Has(a,-1));
        for(v=0;v<TC_CONTACT_CAPACITY;v++)assert(!!TagContact_Has(a,v)==!!(saved.row[a]&(1u<<v)));
    }
    TagContact_Record(-1,0);TagContact_Record(0,TC_CONTACT_CAPACITY);
    assert(!TagContact_Has(-1,0) && !TagContact_Has(0,TC_CONTACT_CAPACITY));
    before=decoded;
    for(i=0;i<bytes;i++){assert(!TcContacts_Decode(packet,i,&decoded));assert(!memcmp(&before,&decoded,sizeof(before)));}
    memcpy(beforeRows,dst,sizeof(dst));bad=saved;bad.row[TC_CONTACT_CAPACITY-1]|=1u<<TC_CONTACT_CAPACITY;
    assert(!TcContacts_Apply(&bad,&target));assert(!memcmp(beforeRows,dst,sizeof(dst)));
    target.count--;assert(!TcContacts_Apply(&saved,&target));target.count++;
    target.bytes--;assert(!TcContacts_Apply(&saved,&target));assert(!memcmp(beforeRows,dst,sizeof(dst)));
    put32(packet+12,32);assert(!TcContacts_Decode(packet,bytes,&decoded));assert(!memcmp(&before,&decoded,sizeof(before)));
    /* Prepared tables may have fewer slots; preserve destination capacity
       beyond the transmitted prefix and reject masks beyond that slot count. */
    for(i=1;i<=10;i+=9) {
        bad=saved;bad.count=i;
        for(a=0;a<i;a++)bad.row[a]&=(1u<<i)-1;
        assert(TcContacts_Encode(&bad,packet,sizeof(packet),&bytes));
        assert(TcContacts_Decode(packet,bytes,&decoded));
        target.count=i;target.bytes=sizeof(dst);memset(dst,0xa5,sizeof(dst));
        assert(TcContacts_Apply(&decoded,&target));
        for(a=i*4;a<sizeof(dst);a++)assert(dst[a]==0xa5);
        bad.row[i-1]|=1u<<i;memcpy(beforeRows,dst,sizeof(dst));
        assert(!TcContacts_Apply(&bad,&target));assert(!memcmp(beforeRows,dst,sizeof(dst)));
    }
    puts("PASS contact component: different-address restore, native record/clear/query semantics, invalid slot masks/count/size/truncation rejected atomically, diagnostic guards");
    return 0;
}
