// Offline audit of every cached donor and every supported source/destination
// technique lane. This never edits the player's library or donor assets.
#include "../src/gs/warrior_native_attacks.h"
#include "../src/gs/warrior_native_attack_names.h"
#include <iostream>

int main(int argc,char **argv) {
    if(argc!=2)return 2;
    auto root=std::filesystem::u8path(argv[1]);
    std::string error;std::vector<WarriorNativeSources::CatalogueEntry> entries;
    if(!WarriorNativeSources::catalogue(root,entries,error)) {
        std::cerr<<error<<'\n';return 2;
    }
    unsigned failures=0,transfers=0,donors=0;
    WarriorNativePack::Pack target,targetMotion;
    for(const auto &entry:entries) {
        WarriorNativeSources::Model source;std::string raw;
        WarriorNativePack::Pack motion;std::array<std::string,5> labels;
        if(!WarriorNativeSources::model(root,entry.name,source,error) ||
           !WarriorNativeAttackNames::extract(source.pack,labels,error) ||
           !WarriorNativeSources::asset(root,1431+source.id*10,raw,error) ||
           !WarriorNativePack::decode(raw,motion,error)) {
            std::cerr<<entry.name<<": "<<error<<'\n';++failures;continue;
        }
        if(!donors){target=source.pack;targetMotion=motion;}
        ++donors;
        for(unsigned from=0;from<5;++from) {
            if(labels[from].empty()) {std::cerr<<entry.name<<": empty label "<<from<<'\n';++failures;}
            for(unsigned to=0;to<5;++to)if((from<2)==(to<2)) {
                auto model=target,animations=targetMotion;
                std::array<std::string,5> result;
                if(!WarriorNativeAttacks::parameters(model,source.pack,to,from,error) ||
                   !WarriorNativeAttacks::names(model,source.pack,to,from,error) ||
                   !WarriorNativeAttacks::motions(animations,motion,to,from,error) ||
                   !WarriorNativeAttackNames::extract(model,result,error) || result[to]!=labels[from]) {
                    std::cerr<<entry.name<<": "<<from<<" -> "<<to<<": "<<error<<'\n';++failures;
                }else ++transfers;
            }
        }
    }
    std::cout<<"donors="<<donors<<" techniques="<<donors*5
             <<" lane_transfers="<<transfers<<" failures="<<failures<<'\n';
    return failures?1:0;
}
