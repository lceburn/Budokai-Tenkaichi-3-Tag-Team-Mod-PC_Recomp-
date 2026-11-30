// Real generation and saved-character edits must agree on the independent
// lightning lane, including choosing a donor without lightning and reset.
#include "../src/gs/warrior_native.cpp"
#include <cassert>
#include <iostream>
extern "C" void WarriorView_Clear(void){}
extern "C" void Port_FileWarriorClose(void){}
extern "C" void PortWarriors_Reload(void){}
extern "C" int PortWarriors_Preview(int){return 0;}
extern "C" const char *Port_FileRoot(void){abort();return "";}
extern "C" void *Port_LowAlloc(size_t){abort();return nullptr;}
extern "C" int PortGame_CheckAnimation(void *,int){abort();return 0;}
static WarriorNativePack::Pack pack(const fs::path &path) {
    std::string bytes,error;WarriorNativePack::Pack p;
    assert(WarriorNativeBuild::read_file(path,bytes,true) && WarriorNativePack::decode(bytes,p,error));return p;
}
static void compare(const fs::path &baseline,const fs::path &actual,const WarriorNativePack::Pack &donor,unsigned &models) {
    for(const auto &f:fs::directory_iterator(baseline)) {
        auto name=f.path().filename().string();if(f.path().extension()!=".pak")continue;
        auto before=pack(f.path()),after=pack(actual/f.path().filename());
        if(WarriorNativeBuild::model_name(name)) {
            auto expected=before;std::string error;assert(WarriorNativeBodyEffects::apply(expected,donor,error));
            assert(after.entries==expected.entries && after.flags==before.flags);
            auto params=after.entries[17];params[0]=before.entries[17][0];assert(params==before.entries[17]);
            models++;
        }else assert(after.entries==before.entries && after.flags==before.flags);
    }
}
int main(int argc,char **argv) {
    assert(argc==3);fs::path sources=fs::u8path(argv[1]),out=fs::u8path(argv[2]);assert(!fs::exists(out));
    fs::create_directories(out);std::string error;unsigned models=0;
    assert(zw_native_editable(ZW_BODYFX) && std::string(zwFields[ZW_BODYFX].label)=="Effects");
    WarriorNativeSources::Model lightning,plain;
    assert(WarriorNativeSources::model(sources,"Vegeta Super Saiyan 3",lightning,error));
    assert(WarriorNativeSources::model(sources,"Burter",plain,error));
    assert((static_cast<unsigned char>(lightning.pack.entries[17][0])&0xc)!=0);
    assert((static_cast<unsigned char>(plain.pack.entries[17][0])&0xc)==0);
    // Failure leaves the entire target unchanged.
    auto invalid=plain.pack;invalid.entries[17].resize(3);auto target=lightning.pack;
    assert(!WarriorNativeBodyEffects::apply(target,invalid,error) && target.entries==lightning.pack.entries);
    for(const char *moves:{"Burter","Vegeta Super Saiyan 3"}) {
        auto root=out/(moves==std::string("Burter")?"plain":"lightning");fs::create_directories(root/"mods");
        fs::copy(sources/"warrior-sources",root/"warrior-sources",fs::copy_options::recursive);
        assert(WarriorRecipe::write(root/"native-roster.tsv","3\tGoku (End)\t\n9\tVegeta (Scouter)\t\n"));
        WarriorRecipe::Document base{std::string("name=Body effect test\nbody=Goku (End)\nmoves=")+moves+
            "\neffects=Broly\nchargefrom=Zangya\naurafrom=Piccolo (Early)\nstyle=Vegeta (Scouter)\n"};
        assert(WarriorNativeStock::generate(root,base,root/"mods/Test",error));
        assert(WarriorRecipe::write(root/"mods/enabled.txt","Test\n"));
        auto baseline=root/"baseline";fs::copy(root/"mods/Test",baseline,fs::copy_options::recursive);
#ifdef _WIN32
        assert(!_putenv_s("BT3_DATA",root.u8string().c_str()));
#else
        assert(!setenv("BT3_DATA",root.c_str(),1));
#endif
        assert(PortZwNative_Open()==1 && selected() && !refresh_selected(*selected()));
        for(const char *donor:{"Vegeta Super Saiyan 3","Burter",""}) {
            auto edited=base;if(*donor)edited.raw+=std::string("bodyfx=")+donor+"\n";
            assert(WarriorNativeStock::supports(edited) && WarriorNativeBuild::nonvisual_only(base,edited));
            assert(!WarriorNativeEffects::changed(base,edited));
            auto name=WarriorNativeBodyEffects::source(edited);WarriorNativeSources::Model expected;
            assert(WarriorNativeSources::model(root,name,expected,error));
            assert(patch_choice(selected()->edited,ZW_BODYFX,donor));
            assert(save_native_metadata()==1 && selected()->folder=="Test");
            assert(selected()->edited.get("bodyfx")==donor);
            compare(baseline,root/"mods/Test",expected.pack,models);
            auto generated=root/(std::string("generated-")+(*donor?donor:"default"));
            if(!WarriorNativeStock::generate(root,edited,generated,error)){std::cerr<<error<<'\n';return 1;}
            compare(baseline,generated,expected.pack,models);
            for(const auto &f:fs::directory_iterator(generated))if(f.path().extension()==".pak") {
                std::string a,b;assert(WarriorNativeBuild::read_file(f.path(),a,true));
                assert(WarriorNativeBuild::read_file(root/"mods/Test"/f.path().filename(),b,true) && a==b);
            }
        }
        auto old=selected()->original;assert(patch_choice(selected()->edited,ZW_BODYFX,"Missing donor"));
        assert(save_native_metadata()==-1);WarriorRecipe::Document onDisk;
        assert(WarriorRecipe::read(selected()->source/"warrior.txt",onDisk.raw) && onDisk.raw==old.raw);
        compare(baseline,root/"mods/Test",moves==std::string("Burter")?plain.pack:lightning.pack,models);
    }
    std::cout<<"PASS body lightning on/off/default, full generation versus saved edits, "<<models
             <<" normal/damaged models; unchanged aura, stats, moves, charging and attack resources; invalid donor preserves saved files\n";
}
