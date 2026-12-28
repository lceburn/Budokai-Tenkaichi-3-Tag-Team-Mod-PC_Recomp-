#include "../../include/tag_checkpoint_contacts.h"
#include <string.h>
static const unsigned char magic[8]={'T','C','C','N','0','0','0','1'};
static uint32_t get32(const unsigned char *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void put32(unsigned char *p,uint32_t n){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(n>>(8*i));}
static int countValid(uint32_t n){return n && n<=TC_CONTACT_CAPACITY;}
static int valid(const TcContacts *s) {
    unsigned i;uint32_t mask;
    if(!s || !countValid(s->count))return 0;
    mask=(1u<<s->count)-1;
    for(i=0;i<s->count;i++)if(s->row[i]&~mask)return 0;
    return 1;
}
static int binding(const TcContactsBinding *b){return b && countValid(b->count) && b->rows && b->bytes>=b->count*4u;}
int TcContacts_Capture(const TcContactsBinding *b,TcContacts *out) {
    TcContacts s;unsigned i;
    if(!out || !binding(b))return 0;
    memset(&s,0,sizeof(s));s.count=b->count;
    for(i=0;i<s.count;i++)s.row[i]=get32(b->rows+i*4);
    if(!valid(&s))return 0;
    *out=s;return 1;
}
int TcContacts_Apply(const TcContacts *s,const TcContactsBinding *b) {
    unsigned i;
    if(!valid(s) || !binding(b) || s->count!=b->count)return 0;
    for(i=0;i<s->count;i++)put32(b->rows+i*4,s->row[i]);
    return 1;
}
int TcContacts_Encode(const TcContacts *s,unsigned char *out,size_t capacity,size_t *written) {
    unsigned i;size_t bytes;
    if(!out || !written || !valid(s))return 0;
    bytes=16+s->count*4u;if(bytes>capacity)return 0;
    memcpy(out,magic,8);put32(out+8,(uint32_t)bytes);put32(out+12,s->count);
    for(i=0;i<s->count;i++)put32(out+16+i*4,s->row[i]);
    *written=bytes;return 1;
}
int TcContacts_Decode(const unsigned char *data,size_t bytes,TcContacts *out) {
    TcContacts s;unsigned i;
    if(!data || !out || bytes<16 || bytes>TC_CONTACT_PACKET_MAX || memcmp(data,magic,8) || get32(data+8)!=bytes)return 0;
    memset(&s,0,sizeof(s));s.count=get32(data+12);
    if(!countValid(s.count) || bytes!=16+s.count*4u)return 0;
    for(i=0;i<s.count;i++)s.row[i]=get32(data+16+i*4);
    if(!valid(&s))return 0;
    *out=s;return 1;
}
