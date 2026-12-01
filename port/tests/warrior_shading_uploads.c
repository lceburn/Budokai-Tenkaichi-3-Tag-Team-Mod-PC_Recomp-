/* Link the production ObjDraw_UploadTextures function to the recording stubs. */
#include "sys/gfxm_d_c.h"
#include "sys/mdl_shading.h"
#include <assert.h>
#include <stdio.h>
static unsigned ranges, lights, expectedCount, expectedBase;
void ObjDraw_UploadTextures(ObjDrawObj *obj);
void Dma_AddData(void *p,s32 size){(void)p;(void)size;assert(0);}
void Dma_AddRef(void *p,s32 size){(void)p;(void)size;assert(0);}
TexEntry *BtlObj_GetFaceTexture(ObjDrawObj *obj){(void)obj;assert(0);return 0;}
void TexFile_UploadRange(TexFile *file,s32 first,s32 count,s32 tbp,s32 cbp){
    (void)file;assert(first==10 && (unsigned)count==expectedCount && (unsigned)tbp==expectedBase && cbp==-1);ranges++;
}
void BtlObjLight_FindRes1(s32 address){assert((unsigned)address==expectedBase+lights*4 && address+4<=0x3d40);lights++;}
int main(void){
    unsigned counts[]={1,16,18,64},flags[]={0,0x10000,0x20000,0x40000,0x400000,0x80000,0xc0000,0xa0000};
    TexFile file={0};ObjDrawModel model={0};ObjDrawObj obj={0};obj.mdl.tex=&file;obj.mdl.model=&model;
    for(unsigned i=0;i<4;i++)for(unsigned j=0;j<8;j++){
        expectedCount=counts[i];expectedBase=MdlShading_Base(expectedCount*4,64);
        model.clutFirst=10;model.clutCount=expectedCount;model.clutTbp=expectedBase;obj.state.flags=flags[j];ranges=lights=0;
        ObjDraw_UploadTextures(&obj);
        if(flags[j] & 0x30000)assert(ranges==1 && lights==0);
        else if(flags[j] & 0x80000)assert(ranges==0 && lights==expectedCount);
        else if(flags[j] & 0x440000)assert(ranges==1 && lights==0);
        else assert(!ranges && !lights);
    }
    puts("PASS production shading uploads: 1/16/18/64 ramps, all colour paths and priority; one range upload per draw, every lighting ramp inside its bank");
}
