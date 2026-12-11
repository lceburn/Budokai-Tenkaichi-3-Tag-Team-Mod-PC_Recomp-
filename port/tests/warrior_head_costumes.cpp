#include "../src/gs/warrior_native_stock.h"
#include "../src/gs/warrior_native_regenerate.h"
#include <cassert>
#include <iostream>
#include <iomanip>
#include <sstream>
int main(int argc,char **argv){
    using namespace WarriorNativeStock;
    assert(argc==3);fs::path data=fs::u8path(argv[1]),out=fs::u8path(argv[2]);
    std::string name,error;int costume;
    assert(WarriorNativeHeadSource::parse("Kefla",name,costume,error) && name=="Kefla" && costume==-1);
    for(int i=1;i<=4;i++){
        name="Kefla, costume "+std::to_string(i);
        assert(WarriorNativeHeadSource::parse(name,name,costume,error) && name=="Kefla" && costume==i-1);
    }
    for(const char *bad:{", costume 2","Kefla, costume 0","Kefla, costume 5","Kefla, costume 02","Kefla, costume 2 trailing"})
        assert(!WarriorNativeHeadSource::parse(bad,name,costume,error));
    WarriorNativeSources::Model donor;assert(WarriorNativeSources::model(data,"Kefla",donor,error));
    HeadSource inherit{7,donor,-1},fixed{7,donor,1};
    WarriorNativePack::Pack expected,actual;int resolved,index;
    for(int outfit=0;outfit<4;outfit++)for(int damage=0;damage<2;damage++){
        assert(part_model(data,donor,outfit,damage,expected,error,&index));
        assert(head_model(data,inherit,outfit,damage,actual,error,resolved));
        assert(resolved==index && actual.entries==expected.entries && actual.flags==expected.flags);
    }
    assert(part_model(data,donor,1,false,expected,error,&index) && index==1);
    for(int outfit=0;outfit<4;outfit++){
        assert(head_model(data,fixed,outfit,false,actual,error,resolved));
        assert(resolved==1 && actual.entries==expected.entries && actual.flags==expected.flags);
    }
    // Real intact outfit, intentionally invalid damaged slot: keep outfit two.
    auto fixture=out/"missing-damage";fs::create_directories(fixture/"warrior-sources/files");
    std::string intact;assert(WarriorNativeSources::asset(data,1424+donor.id*10,intact,error));
    std::ostringstream assets;assets<<"# BT4 native warrior generation assets v1\n";
    for(int damaged=0;damaged<2;damaged++){
        auto bytes=damaged?std::string(12,'\0'):intact;int id=1424+donor.id*10+damaged*4;
        std::ostringstream file;file<<std::setfill('0')<<std::setw(5)<<id<<".bin";
        assert(WarriorRecipe::write(fixture/"warrior-sources/files"/file.str(),bytes));
        assets<<std::dec<<id<<'\t'<<bytes.size()<<'\t'<<std::hex<<std::setfill('0')<<std::setw(16)<<WarriorNativeSources::fingerprint(bytes)<<'\n';
    }
    assert(WarriorRecipe::write(fixture/"warrior-sources/assets.tsv",assets.str()));
    assert(head_model(fixture,fixed,0,true,actual,error,resolved) && resolved==1 && actual.entries==expected.entries);
    Document base{"name=Head costume probe\nbody=Zangya\nmoves=Goku (End)\nhead=Videl\nface=Videl\nhair=Videl\n"};
    Document pinned{"name=Head costume probe\nbody=Zangya\nmoves=Goku (End)\nhead=Videl, costume 2\nface=Videl, costume 2\nhair=Videl, costume 2\n"};
    Document mixed{"name=Head costume probe\nbody=Zangya\nmoves=Goku (End)\nhead=Videl, costume 1\nface=Videl, costume 1\nhair=Videl, costume 2\n"};
    for(auto pair:{std::make_pair("base",base),std::make_pair("fixed",pinned),std::make_pair("mixed",mixed)}){
        if(!generate(data,pair.second,out/pair.first,error)){std::cerr<<pair.first<<": "<<error<<'\n';return 1;}
    }
    std::vector<std::string> files;assert(WarriorNativeRegenerate::manifest(out/"base",files));
    unsigned models=0,changed=0;
    for(const auto &file:files){
        std::string a,b,c;assert(WarriorNativeBuild::read_file(out/"base"/file,a,true) && WarriorNativeBuild::read_file(out/"fixed"/file,b,true) && WarriorNativeBuild::read_file(out/"mixed"/file,c,true));
        if(WarriorNativeBuild::model_name(file)){
            WarriorNativePack::Pack p,q,r;
            assert(WarriorNativePack::decode(a,p,error) && WarriorNativePack::decode(b,q,error) && WarriorNativePack::decode(c,r,error));
            assert(p.entries[0]==q.entries[0] && p.entries[0]==r.entries[0]);
            assert(p.entries[17]==q.entries[17] && p.entries[17]==r.entries[17]);
            models++;changed+=(a!=b);
        }else assert(a==b && a==c); // moves, effects, stats and portraits remain unchanged.
    }
    std::cout<<"Generated models="<<models<<" changed="<<changed<<"\n"<<std::flush;
    assert(models>=2 && changed>0);
    std::cout<<"PASS: inherited and independent head costumes, same-donor mixed outfits, damaged fallback and full generation\n";
}
