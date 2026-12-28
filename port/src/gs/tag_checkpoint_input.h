#ifndef TAG_CHECKPOINT_INPUT_H
#define TAG_CHECKPOINT_INPUT_H
#include <stdio.h>
#include "../../include/tag_checkpoint_live_capture.h"
#include <stdlib.h>
#include <string.h>
extern int Port_CheckpointBoundaryOnly(void);
extern int Port_CheckpointCombinedSection(unsigned,const unsigned char **,size_t *);
typedef struct TcCheckpointInput {FILE *file;const unsigned char *data;size_t bytes,at;} TcCheckpointInput;
static int TcInput_Open(TcCheckpointInput *r,const char *path,unsigned kind){
 memset(r,0,sizeof(*r));
 if(getenv("BT3_CHECKPOINT_COMBINED_IN") && (kind<=5 || getenv("BT3_CHECKPOINT_BATTLE_ARCHIVE")))return Port_CheckpointCombinedSection(kind,&r->data,&r->bytes);
 r->file=fopen(path,"rb");return r->file!=NULL;
}
static size_t TcInput_Read(void *p,size_t n,TcCheckpointInput *r){
 if(r->file)return fread(p,1,n,r->file);if(r->at>r->bytes)return 0;if(n>r->bytes-r->at)n=r->bytes-r->at;memcpy(p,r->data+r->at,n);r->at+=n;return n;
}
static int TcInput_Getc(TcCheckpointInput *r){if(r->file)return fgetc(r->file);return r->at<r->bytes?r->data[r->at++]:EOF;}
static int TcInput_Close(TcCheckpointInput *r){return r->file?fclose(r->file):0;}
#endif
