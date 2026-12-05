// Included once by the packer so recipes use its exact playback metadata.
#include "../../include/warrior_net_recipe.h"
#include "../../include/warrior_net_transfer.h"
#include "warrior_native_stock.h"
#include <map>
namespace {
struct RecipeForm {Form form;WarriorRecipe::Document recipe;};
void recipe_meta(std::vector<unsigned char> &b,const Form &f){
    text(b,f.name.c_str());text(b,f.style.c_str());text(b,f.voice.c_str());for(const auto &s:f.attack)text(b,s.c_str());word(b,f.aura);word(b,f.rules);
    for(unsigned s=0;s<4;s++){word(b,f.target[s]);for(int v:f.field[s])word(b,v);}
}
WarriorRecipe::Document recipe_clean(const std::string &raw){
    WarriorRecipe::Document d{raw},out;std::string error;std::map<std::string,std::string> fields;
    if(raw.size()>WarriorRecipe::Limit || !d.valid(error))throw 1;
    std::istringstream lines(raw);std::string line;
    while(std::getline(lines,line)){
        if(!line.empty() && line.back()=='\r')line.pop_back();if(line.empty() || line[0]=='#')continue;
        auto eq=line.find('=');if(eq==std::string::npos || !eq || eq>63)throw 1;
        auto k=line.substr(0,eq),v=line.substr(eq+1);if(k!="colour" && k!="damagecolour" && !fields.emplace(k,v).second)throw 1;
        if(!WarriorNativeForms::key(k))out.raw+=k+"="+v+"\n";
    }

    if(out.raw.size()>8192 || !WarriorNativeStock::supports(out))throw 1;return out;
}
std::vector<RecipeForm> recipe_parse(const void *data,unsigned size){
    if(!data || size<12 || size>WNR_MAX_BYTES || memcmp(data,"TTWRP001",8))throw 1;
    Reader r{(const unsigned char *)data,size};unsigned count=r.word();if(!count || count>PORT_WARRIOR_PLAYABLE_MAX)throw 1;
    std::vector<RecipeForm> forms(count);
    for(auto &rf:forms){
        auto &f=rf.form;f.name=r.text(192);f.style=r.text(192);f.voice=r.text(192);if(!donor_ok(f.style) || !donor_ok(f.voice))throw 1;
        for(auto &s:f.attack)s=r.text(32,true);f.aura=(int)r.word();f.rules=(int)r.word();if(f.aura< -1 || f.aura>0xffffff || f.rules<0 || f.rules>1)throw 1;
        for(unsigned s=0;s<4;s++){f.target[s]=(int)r.word();if(f.target[s]< -1 || f.target[s]>=(int)count)throw 1;for(int &v:f.field[s]){v=(int)r.word();if(v< -32768 || v>32767)throw 1;}}
        for(unsigned role=0;role<PORT_WARRIOR_FILE_ROLES;role++){
            unsigned n=r.word();if(n>64u*1024*1024)throw 1;
            for(int c=0;c<4;c++)if((role==(unsigned)PortWarriors_ModelRole(c,0) || role==(unsigned)PortWarriors_ModelRole(c,1)) && n>PORT_WARRIOR_MODEL_CAPACITY)throw 1;
            f.resource[role].size=n;
            if(role==PORT_WARRIOR_CHIP){if(n>r.size-r.at || (n && !PortGame_CheckWarriorChip(r.data+r.at,(int)n)))throw 1;f.resource[role].offset=r.at;r.at+=n;}
        }
        for(unsigned role=PORT_WARRIOR_ANIMATION;role<PORT_WARRIOR_RESOURCES;role++)if(!f.resource[role].size)throw 1;
        bool gap=false;for(int c=0;c<4;c++){bool a=f.resource[PortWarriors_ModelRole(c,0)].size,b=f.resource[PortWarriors_ModelRole(c,1)].size;if(a!=b || (gap && a) || (!c && !a))throw 1;if(!a)gap=true;}
        unsigned n=r.word();if(!n || n>8192 || n>r.size-r.at)throw 1;
        rf.recipe=recipe_clean(std::string((const char *)r.data+r.at,n));r.at+=n;
    }
    if(r.at!=size)throw 1;return forms;
}
void recipe_temp_remove(const char *prefix){
    try{
        std::string rel=prefix;if(!prefix_ok(rel) || !ownedRooms.count(rel))return;
        auto base=fs::path(Port_FileRoot())/".warrior-sessions",dir=fs::path(Port_FileRoot())/rel;
        if(linked(base) || linked(dir) || fs::canonical(dir).parent_path()!=fs::canonical(base))return;
        for(auto it=fs::recursive_directory_iterator(dir);it!=fs::recursive_directory_iterator();++it)if(linked(it->path()))return;
        // Private generation roots are never registered with the game.
        fs::remove_all(dir);ownedRooms.erase(rel);
    }catch(...){}
}
std::array<std::string,PORT_WARRIOR_FILE_ROLES> recipe_files(const fs::path &dir){
    std::array<std::string,PORT_WARRIOR_FILE_ROLES> names{};std::string built;if(!WarriorRecipe::read(dir/".warrior_built",built))throw 1;
    unsigned member=0;std::istringstream lines(built);std::string n;
    auto ends=[](const std::string &s,const std::string &tail){return s.size()>=tail.size() && s.compare(s.size()-tail.size(),tail.size(),tail)==0;};
    while(std::getline(lines,n)){
        if(!n.empty() && n.back()=='\r')n.pop_back();if(n.empty() || n[0]=='#')continue;
        if(n.find("..")!=std::string::npos || n.find_first_of("\\:")!=std::string::npos || n[0]=='/')throw 1;
        int role=-1;
        for(int c=0;c<4;c++){if(ends(n,"_"+std::to_string(c+1)+"p.pak"))role=PortWarriors_ModelRole(c,0);if(ends(n,"_"+std::to_string(c+1)+"p_dmg.pak"))role=PortWarriors_ModelRole(c,1);}
        if(ends(n,"_anm.pak"))role=PORT_WARRIOR_ANIMATION;else if(ends(n,"_eff.pak"))role=PORT_WARRIOR_EFFECTS;else if(ends(n,"_img.cdbt"))role=PORT_WARRIOR_PORTRAIT;
        else if(n.rfind("pzs3us1/",0)==0 && member<2)role=PORT_WARRIOR_MEMBER_1+member++;
        if(role<0 || !names[role].empty())throw 1;names[role]=n;
    }return names;
}
}
extern "C" int WarriorNetRecipe_Check(const void *p,unsigned size){try{return (int)recipe_parse(p,size).size();}catch(...){return 0;}}
extern "C" int WarriorNetRecipe_ExportLocal(int selected,const void *package,unsigned packageSize,unsigned char **out,unsigned *size){
    if(!out || !size)return 0;*out=nullptr;*size=0;
    try{
        auto forms=parse(package,packageSize);int count=PortWarriors_LocalCount();if(selected<0 || selected>=count || count>PORT_WARRIOR_PLAYABLE_MAX)throw 1;
        std::vector<PortWarriorLocal> local(count);for(int i=0;i<count;i++)if(!PortWarriors_LocalCopy(i,&local[i]))throw 1;
        std::set<int> used{selected};std::vector<int> order{selected};
        for(size_t i=0;i<order.size();i++)for(int target:local[order[i]].target)if(target>=0){if(target>=count)throw 1;if(used.insert(target).second)order.push_back(target);}
        std::sort(order.begin(),order.end());if(forms.size()!=order.size())throw 1;
        std::vector<unsigned char> b((const unsigned char *)"TTWRP001",(const unsigned char *)"TTWRP001"+8);word(b,forms.size());
        for(size_t i=0;i<forms.size();i++){
            auto &f=forms[i];std::string raw;auto path=fs::u8path(local[order[i]].file[0]).parent_path()/"warrior.txt";
            if(linked(path) || !WarriorRecipe::read(path,raw))throw 1;auto recipe=recipe_clean(raw);recipe_meta(b,f);
            for(unsigned role=0;role<PORT_WARRIOR_FILE_ROLES;role++){word(b,f.resource[role].size);if(role==PORT_WARRIOR_CHIP && f.resource[role].size){auto p=(const unsigned char *)package+f.resource[role].offset;b.insert(b.end(),p,p+f.resource[role].size);}}
            word(b,recipe.raw.size());b.insert(b.end(),recipe.raw.begin(),recipe.raw.end());if(b.size()>WNR_MAX_BYTES)throw 1;
        }
        if(WarriorNetRecipe_Check(b.data(),b.size())!=(int)forms.size())throw 1;
        auto p=(unsigned char *)malloc(b.size());if(!p)throw 1;memcpy(p,b.data(),b.size());*out=p;*size=b.size();return forms.size();
    }catch(...){return 0;}
}
extern "C" int WarriorNetRecipe_Rebuild(const void *p,unsigned bytes,unsigned expectedSize,const unsigned char expectedHash[32],unsigned char **out,unsigned *size){
    if(!out || !size || !expectedHash)return 0;*out=nullptr;*size=0;char temp[WNP_ROOT_SIZE]={0};int result=0;
    try{
        auto forms=recipe_parse(p,bytes);if(!PortGame_IsBT4() || !WarriorNetPack_CreateRoom(temp))throw 1;
        std::vector<unsigned char> b((const unsigned char *)magic,(const unsigned char *)magic+8);word(b,forms.size());
        for(size_t i=0;i<forms.size();i++){
            auto &f=forms[i].form;auto dir=fs::path(Port_FileRoot())/temp/("generate-"+std::to_string(i));std::string error;
            if(!WarriorNativeStock::generate(fs::path(Port_FileRoot()),forms[i].recipe,dir,error))throw 1;
            auto names=recipe_files(dir);recipe_meta(b,f);
            for(unsigned role=0;role<PORT_WARRIOR_FILE_ROLES;role++){
                auto n=f.resource[role].size;word(b,n);if(!n)continue;if(b.size()+n>WNP_MAX_BYTES)throw 1;
                if(role==PORT_WARRIOR_CHIP){auto start=(const unsigned char *)p+f.resource[role].offset;b.insert(b.end(),start,start+n);continue;}
                std::string raw;if(names[role].empty() || !WarriorNativeBuild::read_file(dir/fs::u8path(names[role]),raw,true) || raw.size()!=n)throw 1;
                b.insert(b.end(),raw.begin(),raw.end());
            }
        }
        unsigned char actual[32];Wnt_Digest(b.data(),b.size(),actual);
        if((expectedSize && b.size()!=expectedSize) || memcmp(actual,expectedHash,32) || WarriorNetPack_Check(b.data(),b.size())!=(int)forms.size())throw 1;
        auto data=(unsigned char *)malloc(b.size());if(!data)throw 1;memcpy(data,b.data(),b.size());*out=data;*size=b.size();result=forms.size();
    }catch(...){}
    if(temp[0])recipe_temp_remove(temp);return result;
}
