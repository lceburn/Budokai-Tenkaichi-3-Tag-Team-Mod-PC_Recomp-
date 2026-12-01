#include "../src/gs/warrior_native_stock.h"
#include <cassert>
#include <iostream>
using namespace WarriorNativeMaterials;
using namespace WarriorNativePack;
static Pack load(const std::filesystem::path &p){std::string raw,e;Pack m;assert(WarriorNativeBuild::read_file(p,raw,true)&&decode(raw,m,e));return m;}
static std::string ramp(const Pack &m,unsigned address){std::vector<WarriorNativeTextureBindings::Texture> t;std::string e;assert(WarriorNativeTextureBindings::textures(m.entries[11],t,e));for(auto &v:t)if(v.psm==0&&v.tbp==address)return v.pixelUpload;assert(false);return {};}
int main(int argc,char **argv){
    assert(argc==2);unsigned models=0,expanded=0,comparisons=0;
    // The tint target and fade/light texture are protected at every boundary.
    assert(MdlShading_Base(64,64)==0x3d00);
    assert(MdlShading_Base(72,64)==0x3cf8);
    assert(MdlShading_Base(256,64)==0x3c40);
    assert(MdlShading_Base(257,64)<0 && MdlShading_Base(256,65)<0);
    for(unsigned n=0;n<=256;n++)for(unsigned p=0;p<=320;p++){
        int base=MdlShading_Base(n,p);if(base<0)continue;
        assert(unsigned(base)>=0x3c40 && unsigned(base)>=0x3c00+p && unsigned(base)+n<=0x3d40);
    }
    for(const auto &file:std::filesystem::directory_iterator(argv[1]))if(WarriorNativeBuild::model_name(file.path().filename().string())){
        auto original=load(file.path());std::vector<Material> materials;std::string error;
        assert(catalogue(original,materials,error));std::vector<Colour> changes;
        for(auto &m:materials)changes.push_back({m.key,215,152,73});
        auto painted=original,reverse=original;assert(recolour(painted,changes,error));
        std::reverse(changes.begin(),changes.end());assert(recolour(reverse,changes,error) && painted.entries==reverse.entries);
        std::map<unsigned,Pack> isolated;for(auto &m:materials){auto p=original;assert(recolour(p,{{m.key,215,152,73}},error));isolated.emplace(m.texture,std::move(p));}
        std::vector<WarriorNativeTextureBindings::Texture> tex;assert(WarriorNativeTextureBindings::textures(original.entries[11],tex,error));
        for(unsigned entry=2;entry<=10;entry++){
            auto &a=original.entries[entry],&b=painted.entries[entry];auto geometry=b;assert(a.size()==b.size());
            for(size_t at=0;at+88<=a.size();at+=4)if(word(a,at)==0x6c058000){
                unsigned tbp=word(a,at+20)&0x3fff,cbp=(word(a,at+24)>>5)&0x3fff;
                for(auto &m:materials)if(tex[m.texture].tbp==tbp && tex[m.texture].cbp==cbp){
                    const auto &ref=isolated.at(m.texture);
                    assert(ramp(painted,(word(b,at+40)>>5)&0x3fff)==ramp(ref,(word(ref.entries[entry],at+40)>>5)&0x3fff));comparisons++;break;
                }
                put(geometry,at+40,word(a,at+40));
            }
            if(entry==2)for(unsigned field:{0x4cu,0x4du,0x51u,0x52u})geometry[field]=a[field];
            assert(geometry==a);
        }
        expanded+=(unsigned char)painted.entries[2][0x51]>16;models++;
        // Genuine address exhaustion remains an atomic failure.
        auto invalid=original;auto &data=invalid.entries[11];unsigned first=(unsigned char)invalid.entries[2][0x50],count=(unsigned char)invalid.entries[2][0x51];
        size_t table=word(data,4)*4;put(data,table+(first+count-1)*64+32,256);
        auto before=invalid.entries;assert(!recolour(invalid,changes,error) && invalid.entries==before);
    }
    assert(models && comparisons);
    std::cout<<"PASS expanded shading: "<<models<<" models, "<<expanded<<" beyond sixteen ramps, "<<comparisons<<" independent mesh/facial comparisons; order-independent edits, unchanged geometry and atomic address rejection\n";
}
