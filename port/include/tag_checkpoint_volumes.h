#ifndef TAG_CHECKPOINT_VOLUMES_H
#define TAG_CHECKPOINT_VOLUMES_H
#include <stddef.h>
#include <stdint.h>
/* Prepared model parts and active hit geometry; no resource or node pointers. */
enum {TC_VOL_PARTS=169,TC_VOL_ATTACKS=19,TC_VOL_OBB_WORDS=95,TC_VOL_PART_BYTES=0x1d0,
 TC_VOL_WORK_BYTES=0x2038,TC_VOL_OBJECT_BYTES=0x1670,
 TC_VOL_PACKET_MAX=104+TC_VOL_PARTS*412+TC_VOL_ATTACKS*380};
typedef struct TcVolumePart {uint32_t node,flags,sphere[6],obb[TC_VOL_OBB_WORDS];} TcVolumePart;
typedef struct TcVolumes {uint32_t count,spheres,boxes,bounds[18];TcVolumePart part[TC_VOL_PARTS];uint32_t sphere[TC_VOL_ATTACKS][6],obb[TC_VOL_ATTACKS][TC_VOL_OBB_WORDS];} TcVolumes;
typedef struct TcVolumeLocalPart {uint32_t node,flags;unsigned char *data;size_t bytes;} TcVolumeLocalPart;
typedef struct TcVolumeBinding {unsigned char *object,*work;size_t objectBytes,workBytes;unsigned count;TcVolumeLocalPart part[TC_VOL_PARTS];} TcVolumeBinding;
int TcVolumes_Capture(const TcVolumeBinding *,TcVolumes *);
int TcVolumes_Preflight(const TcVolumes *,const TcVolumeBinding *);
int TcVolumes_Apply(const TcVolumes *,const TcVolumeBinding *);
int TcVolumes_Encode(const TcVolumes *,unsigned char *,size_t,size_t *);
int TcVolumes_Decode(const unsigned char *,size_t,TcVolumes *);
#endif
