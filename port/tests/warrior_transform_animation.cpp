#include "../src/gs/warrior_native_stock.h"
#include "../../include/menu/warrior_fields.h"
#include <cassert>
#include <iostream>
using namespace WarriorNativePack;
static Pack load(const std::filesystem::path &path){Pack p;std::string s,e;assert(WarriorNativeBuild::read_file(path,s,true) && decode(s,p,e));return p;}
int main(int argc,char **argv) {
    assert(argc==3);namespace fs=std::filesystem;fs::path root=argv[1],out=argv[2];assert(!fs::exists(out));
    assert(zw_native_editable(ZW_ANIM_TRANSFORM));std::string error,raw;
    WarriorRecipe::Document base{"name=Transformation routing\nbody=Broly\nmoves=Goku (End)\nbodyfx=Burter\neffects=Zangya\nchargefrom=Broly\naurafrom=Piccolo (Early)\n"};
    assert(WarriorNativeStock::generate(root,base,out/"default",error));
    auto defaults=load(out/"default/Goku_3_anm.pak");std::set<unsigned> affected;
    const auto *range=WarriorNativeMotionGroups::ranges(10);
    for(unsigned j=0;j<8 && range[j+1];j+=2)for(unsigned i=range[j];i<range[j]+range[j+1];i++)affected.insert(i);
    assert(affected.count(420) && !affected.count(43) && !affected.count(418));
    unsigned differing=0,models=0;
    for(const char *name:{"Burter","Vegeta Super Saiyan 3","Vegeta (GT) Super Saiyan 4"}) {
        auto edited=base;edited.raw+=std::string("anim_transform=")+name+"\n";
        assert(WarriorNativeStock::supports(edited) && !WarriorNativeBuild::nonvisual_only(base,edited));
        assert(!WarriorNativeEffects::changed(base,edited));
        auto folder=out/name;
        if(!WarriorNativeStock::generate(root,edited,folder,error)){std::cerr<<error<<'\n';return 1;}
        auto actual=load(folder/"Goku_3_anm.pak");WarriorNativeSources::Model donor;
        assert(WarriorNativeSources::model(root,name,donor,error));Pack source;
        assert(WarriorNativeSources::asset(root,1431+donor.id*10,raw,error) && decode(raw,source,error));
        assert(encode(source,raw,error) && decode(raw,source,error));
        for(unsigned i=0;i<actual.entries.size();i++) {
            assert(actual.entries[i]==(affected.count(i)?source.entries[i]:defaults.entries[i]));
            differing+=actual.entries[i]!=defaults.entries[i];
        }
        for(const auto &f:fs::directory_iterator(out/"default")) {
            auto file=f.path().filename().string();if(f.path().extension()!=".pak" || file=="Goku_3_anm.pak")continue;
            auto before=load(f.path()),after=load(folder/f.path().filename());
            if(WarriorNativeBuild::model_name(file)) {
                assert(before.entries.size()==after.entries.size());
                for(unsigned i=0;i<before.entries.size();i++)if(i!=252)assert(before.entries[i]==after.entries[i]);
                assert(after.entries[252].substr(0,8)=="BT4WARRI");models++;
            }else assert(before.entries==after.entries && before.flags==after.flags);
        }
    }
    assert(differing>0 && models>=6);
    std::cout<<"PASS transformation donor overrides all eight native/BT4 clips; Melee defaults retained, "<<models<<" costume/damage models retain geometry, stats, effects, aura and technique data\n";
}
