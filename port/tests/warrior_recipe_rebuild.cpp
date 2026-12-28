/* Offline experiment: rebuild a saved recipe twice and compare playable resources.
   No saved library, game registry or online protocol is modified. */
#include "../src/gs/warrior_native_stock.h"
#include <chrono>
#include <iostream>
#include <sstream>

static std::vector<std::string> resources(const std::filesystem::path &folder) {
    std::string text;if(!WarriorRecipe::read(folder/".warrior_built",text))return {};
    std::istringstream lines(text);std::vector<std::string> names;std::string line;
    while(std::getline(lines,line)) {
        if(!line.empty() && line.back()=='\r')line.pop_back();
        if(!line.empty() && line[0]!='#')names.push_back(line);
    }
    return names;
}
int main(int argc,char **argv) {
    namespace fs=std::filesystem;
    if(argc!=4)return 2;
    auto root=fs::u8path(argv[1]),saved=fs::u8path(argv[2]),output=fs::u8path(argv[3]);
    if(fs::exists(output)){std::cerr<<"Output must be a fresh directory\n";return 2;}
    WarriorRecipe::Document recipe;std::string error;
    if(!WarriorRecipe::read(saved/"warrior.txt",recipe.raw) || !recipe.valid(error))return 2;
    std::set<std::string> family;
    for(const auto &e:fs::directory_iterator(saved.parent_path()))if(e.is_directory())family.insert(e.path().filename().u8string());
    double times[2];
    for(int n=0;n<2;n++) {
        auto begin=std::chrono::steady_clock::now();
        if(!WarriorNativeStock::generate(root,recipe,output/std::to_string(n),error,family,saved.filename().u8string())) {
            std::cerr<<error<<"\n";return 3;
        }
        times[n]=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count();
    }
    auto original=resources(saved),a=resources(output/"0"),b=resources(output/"1");
    if(a.empty() || a.size()!=b.size())return 4;
    unsigned long long bytes=0;unsigned reproducible=0,matches=0;
    for(size_t i=0;i<a.size();i++) {
        std::string x,y,z;
        if(!WarriorNativeBuild::read_file(output/"0"/fs::u8path(a[i]),x,true) ||
           !WarriorNativeBuild::read_file(output/"1"/fs::u8path(b[i]),y,true))return 4;
        bytes+=x.size();reproducible+=x==y;
        if(i<original.size() && WarriorNativeBuild::read_file(saved/fs::u8path(original[i]),z,true))matches+=x==z;
    }
    std::cout<<recipe.raw.size()<<"\t"<<bytes<<"\t"<<a.size()<<"\t"<<times[0]<<"\t"<<times[1]<<"\t"<<reproducible<<"\t"<<matches<<"\t"<<original.size()<<"\n";
    return reproducible==a.size()?0:5;
}
