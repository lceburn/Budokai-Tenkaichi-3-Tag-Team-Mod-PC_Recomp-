// Body lightning is enabled by parameter flags, independently of aura presets
// and the effect packs used by projectiles, L2 charging and special attacks.
#pragma once
#include "warrior_native_sources.h"
namespace WarriorNativeBodyEffects {
constexpr unsigned Mask=0x0c;
inline std::string source(const WarriorRecipe::Document &recipe) {
    for(const char *key:{"bodyfx","moves","body"})if(!recipe.get(key).empty())return recipe.get(key);
    return {};
}
inline bool apply(WarriorNativePack::Pack &model,const WarriorNativePack::Pack &donor,std::string &error) {
    if(model.entries.size()<18 || donor.entries.size()<18 ||
       model.entries[17].size()!=256 || donor.entries[17].size()!=256) {
        error="Incomplete native body effect parameters.";return false;
    }
    // EftAura_UpdateLightning tests 0x0c; EftBolt uses 0x08 to select
    // lightning frequency. All other flags include unrelated combat rules.
    auto original=static_cast<unsigned char>(model.entries[17][0]);
    auto selected=static_cast<unsigned char>(donor.entries[17][0]);
    model.entries[17][0]=char((original&~Mask)|(selected&Mask));
    error.clear();return true;
}
}
