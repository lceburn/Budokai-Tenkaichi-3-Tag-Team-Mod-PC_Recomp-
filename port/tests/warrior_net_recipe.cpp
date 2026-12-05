#include "../include/warrior_net_pack.h"
#include "../include/warrior_net_recipe.h"
#include "../include/warrior_net_transfer.h"
#include "../include/plat_warriors.h"
#include <cassert>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <chrono>
extern "C" const char *Port_FileRoot(void){return std::getenv("BT3_DATA");}
extern "C" void *Port_LowAlloc(size_t size){return std::malloc(size);}
extern "C" int MenuLabels_MusicIds(const char *,int *,int){return 0;}
int main(int argc,char **argv){
    int selected=argc>1?std::atoi(argv[1]):0;unsigned char *full=nullptr,*recipe=nullptr,*rebuilt=nullptr;unsigned size=0,base=0,recipeSize=0,rebuiltSize=0;unsigned char hash[32];
    int forms=WarriorNetPack_ExportLocal(selected,&full,&size,&base);
    if(!forms){std::cerr<<"Export failed: "<<PortWarriors_Error()<<"\n";return 2;}
    assert(WarriorNetRecipe_ExportLocal(selected,full,size,&recipe,&recipeSize)==forms);
    assert(WarriorNetRecipe_Check(recipe,recipeSize)==forms);Wnt_Digest(full,size,hash);
    for(unsigned i=0;i<recipeSize;i++)assert(!WarriorNetRecipe_Check(recipe,i));
    auto start=std::chrono::steady_clock::now();int result=WarriorNetRecipe_Rebuild(recipe,recipeSize,size,hash,&rebuilt,&rebuiltSize);
    double elapsed=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
    if(argc>=3 && std::string(argv[2])=="fallback")assert(!result);
    if(result){assert(result==forms && rebuiltSize==size && !memcmp(full,rebuilt,size));WarriorNetPack_Free(rebuilt);}
    else if(argc<3 || std::string(argv[2])!="fallback"){std::cerr<<"Rebuild did not match saved package\n";return 3;}
    hash[0]^=1;rebuilt=(unsigned char *)1;rebuiltSize=42;
    assert(!WarriorNetRecipe_Rebuild(recipe,recipeSize,size,hash,&rebuilt,&rebuiltSize) && !rebuilt && !rebuiltSize);
    std::cout<<"PASS recipe package: forms="<<forms<<" full="<<size<<" recipe="<<recipeSize<<" rebuilt="<<result<<" milliseconds="<<elapsed<<"; malformed input and hash mismatch rejected\n";
    WarriorNetPack_Free(full);WarriorNetPack_Free(recipe);
}
