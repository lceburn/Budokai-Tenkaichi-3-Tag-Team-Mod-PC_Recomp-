#include "../src/gs/warrior_native_stock.h"
#include <iostream>
int main(int argc,char **argv){
 if(argc!=2)return 2;
 std::string error;unsigned passed=0,failed=0;
 for(const char *bodyName:{"Goku (End)","Zangya","Kefla"}){
  WarriorNativeSources::Model body;if(!WarriorNativeSources::model(argv[1],bodyName,body,error)){std::cerr<<error;return 2;}
  for(const char *headName:{"Kefla","Chi-Chi","Pan"}){
   WarriorNativeSources::Model donor;if(!WarriorNativeSources::model(argv[1],headName,donor,error)){std::cerr<<error;return 2;}
   for(int costume=0;costume<2;costume++){
    WarriorNativePack::Pack target,source;int bodyIndex,donorIndex;
    if(!WarriorNativeStock::part_model(argv[1],body,costume,false,target,error,&bodyIndex) || !WarriorNativeStock::part_model(argv[1],donor,costume,false,source,error,&donorIndex)){std::cerr<<error;return 2;}
    for(unsigned mask:{1u,2u,4u,7u}){
     WarriorNativePack::Pack result;
     bool ok=WarriorNativeHead::compose(target,source,result,error,mask);
     std::cout<<(ok?"PASS":"REJECT")<<" body="<<bodyName<<" donor="<<headName<<" costume="<<costume+1<<" resolved="<<bodyIndex<<","<<donorIndex<<" mask="<<mask;
     if(ok)passed++;else{failed++;std::cout<<" reason="<<error;}
     std::cout<<"\n";
    }
   }
  }
 }
 std::cout<<"TOTAL passed="<<passed<<" rejected="<<failed<<"; composition-only audit, not rendered or full recipe generation\n";
}
