// Read the enabled library through the game registry. Only write to the
// private per-run directory supplied by the demo coordinator.
#include "../include/plat_game.h"
#include "../include/plat_warriors.h"
#include "../include/warrior_net_pack.h"
#include "../include/warrior_net_recipe.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include "../src/gs/warrior_native_stock.h"
#include <filesystem>
static std::string sessionRoot;
extern "C" const char *Port_FileRoot(void){return sessionRoot.empty()?std::getenv("BT3_DATA"):sessionRoot.c_str();}
extern "C" void *Port_LowAlloc(size_t n){return std::malloc(n);}
extern "C" int MenuLabels_MusicIds(const char *,int *,int){return 0;}
int main(int argc,char **argv){
    if(!Port_FileRoot() || (argc!=1 && argc!=3))return 1;
    if(argc==3 && std::string(argv[1])=="--generate-test"){
        auto root=std::filesystem::path(Port_FileRoot());
        auto target=root/"mods"/"Edited";
        if(std::filesystem::exists(target))return 7;
        std::ifstream file(root/"mods"/"Slot01"/"warrior.txt");
        std::string raw((std::istreambuf_iterator<char>(file)),{}),err;
        WarriorRecipe::Document doc{raw};
        if(!doc.valid(err) || !WarriorNativeStock::generate(root,doc,target,err)){
            fprintf(stderr,"Generate failed: %s\n",err.c_str());return 8;
        }
        return 0;
    }
    int selected=argc==3?std::atoi(argv[1]):0;
    if(selected<0){
        // Encode the roster ID as -(id+1) so custom library index zero is unambiguous.
        auto root=std::filesystem::path(Port_FileRoot());
        auto dir=std::filesystem::path(argv[2]);
        std::ifstream sources(root/"warrior-sources"/"index.tsv");
        std::string line,id=std::to_string(-(selected+1))+"\t",name,err;
        while(std::getline(sources,line))if(line.rfind(id,0)==0){
            name=line.substr(id.size(),line.find('\t',id.size())-id.size());break;
        }
        if(name.empty() || !std::filesystem::create_directory(dir/"mods"))return 9;
        WarriorRecipe::Document doc{"name="+name.substr(0,24)+"\ntitle=Z Warrior\nbody="+name+
            "\nmoves="+name+"\nvoice="+name+"\nstyle="+name+"\n"};
        if(!doc.valid(err) || !WarriorNativeStock::generate(root,doc,dir/"mods"/"Stock",err)){
            fprintf(stderr,"Stock fighter unavailable: %s\n",err.c_str());return 10;
        }
        std::ofstream(dir/"mods"/"enabled.txt")<<"Stock\n";
        if(!PortGame_IsBT4() || !PortGame_CharacterName(0))return 11;
        sessionRoot=dir.string();PortWarriors_Reload();selected=0;
    }
    int count=PortWarriors_LocalCount();
    if(!count){std::fprintf(stderr,"No usable enabled fighters. %s\n",PortWarriors_Error());return 2;}
    if(argc==1){
        for(int i=0;i<count;i++)std::puts(PortWarriors_Name(i));
        return 0;
    }

    if(selected<0 || selected>=count)return 3;
    unsigned char *full=nullptr,*recipe=nullptr;
    unsigned size=0,bytes=0,base=0;
    int n=WarriorNetPack_ExportLocal(selected,&full,&size,&base);
    if(!n || WarriorNetPack_Check(full,size)!=n)return 4;
    if(base>=(unsigned)n)return 5;
    int forms=WarriorNetRecipe_ExportLocal(selected,full,size,&recipe,&bytes);
    auto dir=std::filesystem::path(argv[2]);
    auto save=[&](const char *name,unsigned char *data,unsigned length){
        std::ofstream out(dir/name,std::ios::binary);
        out.write((const char *)data,length);out.close();return bool(out);
    };
    unsigned char choice[1]={(unsigned char)base};
    bool ok=save("selected.wnp",full,size) && save("selected.form",choice,1);
    if(forms==n)ok=ok && save("selected.wnr",recipe,bytes);
    WarriorNetPack_Free(full);WarriorNetPack_Free(recipe);
    if(!ok)return 6;
    std::puts(PortWarriors_Name(selected));
}
