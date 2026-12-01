/* Real assembled costume/damage fixtures with a saved multi-colour recipe.
   Verify an additional torso/waist edit at the native shading-bank boundary. */
#include "../src/gs/warrior_native_stock.h"
#include <cassert>
#include <iostream>
using namespace WarriorNativeMaterials;
using namespace WarriorNativePack;
static Pack load(const std::filesystem::path &path) {
    std::string raw,error;Pack model;
    assert(WarriorNativeBuild::read_file(path,raw,true) && decode(raw,model,error));return model;
}
static std::string ramp(const Pack &model,unsigned address) {
    std::string error;std::vector<WarriorNativeTextureBindings::Texture> textures;
    assert(WarriorNativeTextureBindings::textures(model.entries[11],textures,error));
    for(const auto &t:textures)if(t.psm==0 && t.tbp==address)return t.pixelUpload;
    assert(false);return {};
}
int main(int argc,char **argv) {
    assert(argc==3);namespace fs=std::filesystem;fs::path root=argv[1];std::string raw,error;
    assert(WarriorRecipe::read(argv[2],raw));WarriorRecipe::Document recipe{raw};
    std::vector<Colour> saved;assert(WarriorNativeStock::recipe_colours(recipe,saved));
    std::set<uint32_t> target;
    for(const auto &file:fs::directory_iterator(root))if(WarriorNativeBuild::model_name(file.path().filename().string()) && file.path().filename().string().find("dmg")==std::string::npos) {
        auto model=load(file.path());std::vector<Material> materials;std::map<uint32_t,std::set<unsigned>> use;
        assert(editable_catalogue(model,materials,error) && usage(model,use,error));
        for(const auto &m:materials)if(m.r>m.g && m.g>m.b && m.b>80 &&
            (use[m.key].count(16)||use[m.key].count(17)||use[m.key].count(18)||use[m.key].count(32)))target.insert(m.key);
    }
    assert(!target.empty());unsigned models=0,bindings=0,guarded=0,seamGuarded=0,fadeGuarded=0;
    for(const auto &file:fs::directory_iterator(root))if(WarriorNativeBuild::model_name(file.path().filename().string())) {
        auto original=load(file.path());std::vector<Material> materials;assert(editable_catalogue(original,materials,error));
        bool damage=file.path().filename().string().find("dmg")!=std::string::npos;
        if(damage) {
            auto name=file.path().filename().string();name.erase(name.find("_dmg"),4);auto normal=load(root/name);
            std::vector<Material> normalMaterials;assert(editable_catalogue(normal,normalMaterials,error));
            assert(link_damage(normal,original,normalMaterials,materials,error));
        }
        auto choices=saved;for(auto key:target)choices.push_back({key,91,53,28});
        auto changes=variant_colours(materials,choices,{},damage);auto painted=original;
        assert(recolour(painted,changes,error) && (unsigned char)painted.entries[2][0x51]<=MDL_SHADING_CAPACITY);
        std::map<unsigned,Pack> isolated;
        for(const auto &m:materials)for(const auto &c:changes)if(m.key==c.key) {
            auto single=original;assert(recolour(single,{c},error));isolated.emplace(m.texture,std::move(single));
        }
        std::vector<WarriorNativeTextureBindings::Texture> textures;assert(WarriorNativeTextureBindings::textures(original.entries[11],textures,error));
        unsigned first=(unsigned char)original.entries[2][0x50],count=(unsigned char)original.entries[2][0x51];std::set<unsigned> used;
        for(unsigned entry=2;entry<=10;entry++) {
            const auto &a=original.entries[entry];const auto &b=painted.entries[entry];auto geometry=b;
            assert(a.size()==b.size());
            for(size_t at=0;at+88<=a.size();at+=4)if(word(a,at)==0x6c058000) {
                size_t n=word(a,at+52)&0x7fff;if(n>(a.size()-at-88)/48)continue;
                unsigned tbp=word(a,at+20)&0x3fff,cbp=(word(a,at+24)>>5)&0x3fff;
                unsigned oldShade=(word(a,at+40)>>5)&0x3fff,now=(word(b,at+40)>>5)&0x3fff;
                for(unsigned j=first;j<first+count;j++)if(textures[j].tbp==oldShade)used.insert(j);
                for(unsigned i=0;i<first;i++)if(textures[i].tbp==tbp && textures[i].cbp==cbp) {
                    auto found=isolated.find(i);const auto &ref=found==isolated.end()?original:found->second;
                    assert(ramp(painted,now)==ramp(ref,(word(ref.entries[entry],at+40)>>5)&0x3fff));bindings++;break;
                }
                put(geometry,at+40,word(a,at+40));
            }
            if(entry==2)for(unsigned field:{0x4cu,0x4du,0x51u,0x52u})geometry[field]=a[field];
            assert(geometry==a);
        }
        // Occupy every spare slot. Expanded banks may grow, but must not
        // overwrite a live window, CPU seam or fade-only ramp.
        auto full=original;
        for(unsigned j=first;j<first+count;j++)if(!used.count(j)) {
            auto at=full.entries[10].size();full.entries[10].resize(at+88+3*48,'\0');
            put(full.entries[10],at,0x6c058000);put(full.entries[10],at+52,3);
            put(full.entries[10],at+20,textures[0].tbp);put(full.entries[10],at+24,textures[0].cbp<<5);
            put(full.entries[10],at+40,textures[j].tbp<<5);
        }
        auto before=full.entries;
        bool fullRejected=!recolour(full,changes,error);
        if(fullRejected){assert(full.entries==before);guarded++;}
        auto windows=original;
        for(unsigned j=first;j<first+count;j++)if(!used.count(j)) {
            auto at=windows.entries[10].size();windows.entries[10].resize(at+88+3*48,'\0');
            put(windows.entries[10],at,0x6c058000);put(windows.entries[10],at+52,3);
            put(windows.entries[10],at+20,textures[0].tbp);put(windows.entries[10],at+24,textures[0].cbp<<5);
            put(windows.entries[10],at+40,(textures[j].tbp+1)<<5);
        }
        before=windows.entries;
        bool windowRejected=!recolour(windows,changes,error);
        assert(windowRejected==fullRejected);
        if(windowRejected)assert(windows.entries==before);
        else for(unsigned j=first;j<first+count;j++)if(!used.count(j))
            assert(ramp(windows,textures[j].tbp)==textures[j].pixelUpload);
        std::vector<unsigned> unused;for(unsigned j=first;j<first+count;j++)if(!used.count(j))unused.push_back(j);
        if(!unused.empty()) {
            // Ramps referenced only by CPU-skinned seam triangles are live.
            auto seamFull=original;auto &mesh=seamFull.entries[2];size_t sec=mesh.size(),vertex=sec+16,tri=vertex+112;
            mesh.resize(tri+unused.size()*32,'\0');put(mesh,0x70,unsigned(sec));
            put(mesh,sec,1);put(mesh,sec+4,unsigned(unused.size()));put(mesh,sec+8,unsigned(vertex));put(mesh,sec+12,unsigned(tri));
            for(unsigned i=0;i<unused.size();i++) {
                uint64_t tex0=uint64_t(textures[unused[i]].tbp+1)<<37;
                put(mesh,tri+i*32+24,uint32_t(tex0));put(mesh,tri+i*32+28,uint32_t(tex0>>32));
            }
            before=seamFull.entries;
            if(!recolour(seamFull,changes,error)){assert(seamFull.entries==before);seamGuarded++;}
            else for(auto j:unused)assert(ramp(seamFull,textures[j].tbp)==textures[j].pixelUpload);
            // Fade-only resources must not be borrowed for surface colours.
            auto fadeFull=original;fadeFull.entries[2][0x52]=char(unused.front());
            fadeFull.entries[2][0x53]=char(unused.back()-unused.front()+1);before=fadeFull.entries;
            if(!recolour(fadeFull,changes,error)){assert(fadeFull.entries==before);fadeGuarded++;}
            else for(unsigned j=unused.front();j<=unused.back();j++)assert(ramp(fadeFull,textures[j].tbp)==textures[j].pixelUpload);
        }
        models++;
    }
    assert(models && bindings);
    std::cout<<"PASS shading capacity: "<<models<<" costume/damage models, "<<bindings<<" ramp comparisons, geometry preserved; expanded banks, CPU-seam and fade-only ramps protected\n";
}
