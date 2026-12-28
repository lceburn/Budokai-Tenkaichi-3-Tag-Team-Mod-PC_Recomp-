#ifndef TAG_CHECKPOINT_CONTACTS_H
#define TAG_CHECKPOINT_CONTACTS_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
enum {TC_CONTACT_CAPACITY=15,TC_CONTACT_PACKET_MAX=16+4*TC_CONTACT_CAPACITY};
/* Victim bitmask by stable fighter slot, including inactive native slots.
   The enclosing checkpoint must verify roster/epoch identity. This component
   does not represent collision volumes, projectile tasks or live admission. */
typedef struct TcContacts {uint32_t count,row[TC_CONTACT_CAPACITY];} TcContacts;
typedef struct TcContactsBinding {uint32_t count;unsigned char *rows;size_t bytes;} TcContactsBinding;
int TcContacts_Capture(const TcContactsBinding *,TcContacts *);
/* Validate every row and the prepared slot count before any write. */
int TcContacts_Apply(const TcContacts *,const TcContactsBinding *);
int TcContacts_Encode(const TcContacts *,unsigned char *,size_t,size_t *);
int TcContacts_Decode(const unsigned char *,size_t,TcContacts *);
#ifdef __cplusplus
}
#endif
#endif
