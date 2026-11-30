/* Run against assembled models: removed uploads must not be editable, while
   surfaces used only by facial-animation geometry must remain available. */
#include "../src/gs/warrior_native_materials.h"
#include "../src/gs/warrior_native_build.h"
#include <cassert>
#include <iostream>
using namespace WarriorNativeMaterials;
using namespace WarriorNativePack;
int main(int argc,char **argv) {
    assert(argc==2);unsigned models=0,removed=0,edits=0;
    assert(!current_table("# BT4 material colours v2 (unmodified donor defaults)\n"));
    assert(current_table(table({})));
    for(const auto &file:std::filesystem::directory_iterator(argv[1])) {
        auto stem=file.path().stem().string();
        bool numeric=!stem.empty() && stem.find_first_not_of("0123456789")==std::string::npos;
        if(!WarriorNativeBuild::model_name(file.path().filename().string()) && !(numeric && file.path().extension()==".pak"))continue;
        std::string raw,error;Pack model;
        assert(WarriorNativeBuild::read_file(file.path(),raw,true) && decode(raw,model,error));
        auto before=model.entries;std::vector<Material> all,editable;
        assert(catalogue(model,all,error) && editable_catalogue(model,editable,error));
        assert(!editable.empty() && model.entries==before);models++;removed+=all.size()-editable.size();
        for(const auto &surface:editable) {
            auto original=std::find_if(all.begin(),all.end(),[&](const Material &m){return m.key==surface.key;});
            assert(original!=all.end() && original->texture==surface.texture && original->r==surface.r && original->g==surface.g && original->b==surface.b);
            auto painted=model;assert(recolour(painted,{{surface.key,13,42,231}},error));
            std::vector<WarriorNativeTextureBindings::Texture> a,b;
            assert(WarriorNativeTextureBindings::textures(model.entries[11],a,error) && WarriorNativeTextureBindings::textures(painted.entries[11],b,error));
            assert(a[surface.texture].pixels==b[surface.texture].pixels && a[surface.texture].palette!=b[surface.texture].palette);edits++;
        }
        auto animated=model;
        for(unsigned entry=2;entry<=10;entry++)animated.entries[entry].clear();
        animated.entries[3]=model.entries[2];
        std::vector<Material> facialOnly;assert(editable_catalogue(animated,facialOnly,error) && !facialOnly.empty());
        // Main-mesh-only scanning would incorrectly discard this entire set.
        animated.entries[3].clear();assert(editable_catalogue(animated,facialOnly,error) && facialOnly.empty());
        // A marker with an out-of-bounds vertex span is not a usable binding.
        animated.entries[3]=std::string(88,'\0');put(animated.entries[3],0,0x6c058000);put(animated.entries[3],52,0x7fff);
        assert(editable_catalogue(animated,facialOnly,error) && facialOnly.empty());
        // A native cross binding edits the palette owner, even when the
        // geometry takes its pixels from another upload or an offset window.
        std::vector<WarriorNativeTextureBindings::Texture> textures;
        assert(WarriorNativeTextureBindings::textures(model.entries[11],textures,error));
        bool crossChecked=false;
        for(const auto &pixel:all)for(const auto &palette:all)if(!crossChecked && pixel.key!=palette.key) {
            auto &a=textures[pixel.texture];auto &b=textures[palette.texture];
            if(a.cbp==b.cbp || a.palette==b.palette)continue;
            WarriorNativeTextureBindings::Texture bound;
            if(!WarriorNativeTextureBindings::material(textures,a.tbp+1,b.cbp,bound))continue;
            animated.entries[3]=std::string(88+3*48,'\0');put(animated.entries[3],0,0x6c058000);put(animated.entries[3],52,3);
            put(animated.entries[3],20,a.tbp+1);put(animated.entries[3],24,b.cbp<<5);
            assert(editable_catalogue(animated,facialOnly,error));
            assert(std::any_of(facialOnly.begin(),facialOnly.end(),[&](const Material &m){return m.key==palette.key;}));
            assert(std::none_of(facialOnly.begin(),facialOnly.end(),[&](const Material &m){return m.key==pixel.key;}));
            crossChecked=true;
        }
        assert(crossChecked);
        // Auxiliary native trailers do not determine surface-list validity.
        auto trailer=model;size_t tableOffset=size_t(word(trailer.entries[11],4))*4;
        unsigned shade=(unsigned char)trailer.entries[2][0x50];
        assert(shade<word(trailer.entries[11],0));put(trailer.entries[11],tableOffset+shade*64,0);
        assert(editable_catalogue(trailer,facialOnly,error) && facialOnly.size()==editable.size());
    }
    assert(models && removed && edits);
    std::cout<<"PASS editable surfaces: "<<models<<" costume/damage models, "<<removed<<" unused choices removed, "<<edits<<" working palette edits; facial-only bindings retained and legacy cache rejected\n";
}
