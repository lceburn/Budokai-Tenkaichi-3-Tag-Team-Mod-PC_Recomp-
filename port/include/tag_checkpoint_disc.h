#ifndef TAG_CHECKPOINT_DISC_H
#define TAG_CHECKPOINT_DISC_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
enum {TC_DISC_TASK_BYTES=0x40,TC_DISC_WORK_BYTES=0x4c0,TC_DISC_PACKET_BYTES=340};
/* Ordinary disc kinds 0/1/3 only. Technique-piece emitter/source references are
   not supported. resource identifies an independently verified, locally
   prepared model/texture binding; it is never a serialized native address. */
typedef struct TcDisc {
    uint32_t actor,kind,resource;
    uint32_t task[8],arg[20],attack[17],dynamic[32];
} TcDisc;
typedef struct TcDiscBinding {
    uint32_t actor,kind,resource;
    unsigned char *task,*work;size_t taskBytes,workBytes;
} TcDiscBinding;
int TcDisc_Capture(const TcDiscBinding *,TcDisc *);
int TcDisc_Apply(const TcDisc *,const TcDiscBinding *);
int TcDisc_Encode(const TcDisc *,unsigned char *,size_t);
int TcDisc_Decode(const unsigned char *,size_t,TcDisc *);
#ifdef __cplusplus
}
#endif
#endif
