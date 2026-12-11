#pragma once
#include <string>

namespace WarriorNativeHeadSource {
// Unspecified preserves the historical body-outfit inheritance. An explicit
// donor outfit is independent of the clothing on the assembled character.
inline bool parse(const std::string &value,std::string &name,int &costume,std::string &error) {
    name=value;costume=-1;
    auto at=value.find(", costume ");
    if(at==std::string::npos){if(name.empty()){error="Choose a head donor.";return false;}error.clear();return true;}
    if(!at || value.size()!=at+11 || value[at+10]<'1' || value[at+10]>'4') {
        error="Choose a head donor outfit from one to four.";return false;
    }
    int chosen=value[at+10]-'1';name=value.substr(0,at);costume=chosen;error.clear();return true;
}
}
