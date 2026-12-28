/* Export through the production registry and wire packer for offline comparison. */
#include "../include/warrior_net_pack.h"
#include "../include/plat_warriors.h"
#include <cstdlib>
#include <fstream>
#include <iostream>
extern "C" const char *Port_FileRoot(void){return std::getenv("BT3_DATA");}
extern "C" void *Port_LowAlloc(size_t size){return std::malloc(size);}
extern "C" int MenuLabels_MusicIds(const char *,int *,int){return 0;}
int main(int argc,char **argv) {
    if(argc!=2)return 2;
    unsigned char *bytes=nullptr;unsigned size=0,base=0;
    if(!WarriorNetPack_ExportLocal(0,&bytes,&size,&base)) {
        std::cerr<<"Export refused: "<<PortWarriors_Error()<<"\n";return 3;
    }
    int forms=WarriorNetPack_Check(bytes,size);
    std::ofstream out(argv[1],std::ios::binary);out.write((const char *)bytes,size);
    WarriorNetPack_Free(bytes);
    if(!out || forms<=0)return 4;
    std::cout<<size<<"\t"<<forms<<"\t"<<base<<"\n";
}
