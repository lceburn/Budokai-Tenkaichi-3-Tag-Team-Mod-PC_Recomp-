#include "../src/gs/warrior_native_stock.h"
#include "../../include/menu/warrior_fields.h"
#include <cassert>
#include <iostream>
using namespace WarriorNativePack;
static Pack common(const Pack &p) {Pack c;std::string e;assert(decode(p.entries[5],c,e));return c;}
int main(int argc,char **argv) {
    assert(argc==2);std::filesystem::path root=argv[1];std::string error;
    assert(zw_native_editable(ZW_CHARGEFROM));
    WarriorRecipe::Document base{"name=Charge test\nbody=Zangya\nmoves=Goku (End)\n"};
    Pack original;assert(WarriorNativeEffects::assemble(root,base,original,error));auto originalCommon=common(original);
    unsigned checked=0,differing=0;
    for(const char *ki:{"Broly","Vegeta (GT) Super Saiyan 4","Zangya"}) {
        auto blast=base;blast.raw+=std::string("effects=")+ki+"\n";
        Pack blastFx;assert(WarriorNativeEffects::assemble(root,blast,blastFx,error));auto blastCommon=common(blastFx);
        assert(blastCommon.entries[1]==originalCommon.entries[1]);
        for(const char *charge:{"Goku (End)","Broly","Vegeta (GT) Super Saiyan 4","Zangya"}) {
            auto choice=blast;choice.raw+=std::string("chargefrom=")+charge+"\n";
            assert(WarriorNativeStock::supports(choice));assert(WarriorNativeBuild::nonvisual_only(blast,choice));
            assert(WarriorNativeEffects::changed(blast,choice));
            Pack actual,donor;assert(WarriorNativeEffects::assemble(root,choice,actual,error));
            assert(WarriorNativeEffects::load(root,charge,donor,error));auto c=common(actual),dc=common(donor);
            std::string normalized;assert(encode(dc,normalized,error) && decode(normalized,dc,error));
            if(c.entries[1]!=dc.entries[1] || c.flags[1]!=dc.flags[1]) {
                std::cerr<<ki<<" / "<<charge<<" charge sizes "<<c.entries[1].size()<<" "<<dc.entries[1].size()<<" flags "<<int(c.flags[1])<<" "<<int(dc.flags[1])<<"\n";
                return 1;
            }
            assert((word(c.entries[0],0)&1)==(word(dc.entries[0],0)&1));
            auto expectedHeader=blastCommon.entries[0];
            put(expectedHeader,0,(word(expectedHeader,0)&~1u)|(word(dc.entries[0],0)&1u));
            assert(c.entries[0]==expectedHeader);
            for(unsigned i=2;i<c.entries.size();i++)assert(c.entries[i]==blastCommon.entries[i] && c.flags[i]==blastCommon.flags[i]);
            for(unsigned i=0;i<5;i++)assert(actual.entries[i]==blastFx.entries[i]);
            differing+=c.entries[1]!=blastCommon.entries[1];
            auto updated=blastFx;assert(WarriorNativeEffects::update(root,updated,blast,choice,error));
            assert(updated.entries==actual.entries && updated.flags==actual.flags);
            assert(WarriorNativeEffects::update(root,updated,choice,blast,error));
            assert(updated.entries==blastFx.entries && updated.flags==blastFx.flags);
            // Changing standing Aura Source never replaces L2 charging effects.
            auto aura=choice;aura.raw+="aurafrom=Broly\n";Pack withAura;
            assert(WarriorNativeEffects::assemble(root,aura,withAura,error) && withAura.entries==actual.entries);
            auto invalid=choice;auto at=invalid.raw.find("chargefrom=");invalid.raw.erase(at);invalid.raw+="chargefrom=Missing donor\n";
            assert(!WarriorNativeEffects::update(root,updated,blast,invalid,error));
            assert(updated.entries==blastFx.entries && updated.flags==blastFx.flags);
            checked++;
        }
    }
    assert(differing>0);
    std::cout<<"PASS "<<checked<<" charge/blast combinations: donor entry and presence bit; independent projectiles, Aura Source, cameras, edit/reset and invalid-donor rollback\n";
}
