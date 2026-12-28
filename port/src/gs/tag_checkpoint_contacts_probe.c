/* Local-only diagnostic. No remote native memory and no simulation step
   between mutation and restoration. */
#include "../../include/tag_checkpoint_contacts.h"
#include "../port_addr.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int Port_CheckpointContactsProbe(unsigned rows,unsigned count) {
    TcContactsBinding b;TcContacts saved,decoded;size_t bytes;int ok;
    unsigned char original[4*TC_CONTACT_CAPACITY],packet[TC_CONTACT_PACKET_MAX];
    if(!getenv("BT3_CHECKPOINT_FIGHTER_TEST") || !rows || !count || count>TC_CONTACT_CAPACITY)return 0;
    b.count=count;b.rows=Port_Ptr(rows);b.bytes=count*4u;
    if(!TcContacts_Capture(&b,&saved) || !TcContacts_Encode(&saved,packet,sizeof(packet),&bytes) || !TcContacts_Decode(packet,bytes,&decoded)) {
        fprintf(stderr,"checkpoint contacts: capture/codec rejected\n");return 0;
    }
    memcpy(original,b.rows,b.bytes);memset(b.rows,0xa5,b.bytes);
    ok=TcContacts_Apply(&decoded,&b) && !memcmp(original,b.rows,b.bytes);
    memcpy(b.rows,original,b.bytes);
    fprintf(stderr,"checkpoint contacts: %s; native slots=%u contact rows restored before simulation\n",ok?"PASS":"FAIL",count);
    return ok;
}
