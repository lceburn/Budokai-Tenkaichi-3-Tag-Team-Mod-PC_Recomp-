#include "../include/warrior_net_pack.h"
#include "../include/warrior_net_recipe.h"
#include "../include/warrior_net_transfer.h"
#include "../include/plat_warriors.h"
#include <cassert>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <chrono>
extern "C" const char *Port_FileRoot(void){return std::getenv("BT3_DATA");}
extern "C" void *Port_LowAlloc(size_t size){return std::malloc(size);}
extern "C" int MenuLabels_MusicIds(const char *,int *,int){return 0;}
#include "../include/tag_live_warrior.h"
#include <algorithm>
int main(){
    LjPeer p={}; LjWarrior w={}; WntBudget budget={};
    unsigned char manifest[32]={1},hash[32],*full=nullptr,*recipe=nullptr;
    unsigned size=0,base=0,len=0;
    int n=WarriorNetPack_ExportLocal(0,&full,&size,&base);
    if(!n) return 2;
    assert(n>0 && WarriorNetRecipe_ExportLocal(0,full,size,&recipe,&len)==n);
    Wnt_Digest(full,size,hash);
    assert(Lj_Begin(&p,1,1,LJ_PLAYER,manifest));
    assert(LjWarrior_Begin(&w,&p,&budget,1,1,size,n,hash,base,0,0));
    assert(LjWarrior_Recipe(&w,&p,recipe,len,1));
    assert(LjWarrior_Verify(&w,&p,2) && !memcmp(full,w.package.data,size));
    assert(Lj_Begin(&p,1,2,LJ_PLAYER,manifest));
    assert(!LjWarrior_Current(&w,&p));
    LjWarrior_Clear(&w);
    const char name[]="Slot 01";
    auto it=std::search(full,full+size,name,name+7);
    assert(it!=full+size);
    it[6]='2';
    assert(WarriorNetPack_Check(full,size)==n);
    Wnt_Digest(full,size,hash);
    assert(LjWarrior_Begin(&w,&p,&budget,1,2,size,n,hash,base,0,5));
    assert(!LjWarrior_Recipe(&w,&p,recipe,len,6));
    assert(!Wnt_Chunk(&w.package,1,1,0,full,1,7));
    for(unsigned i=0;i<size;i+=WNT_CHUNK)
        assert(Wnt_Chunk(&w.package,1,2,i,full+i,std::min(unsigned(WNT_CHUNK),size-i),8));
    assert(LjWarrior_Verify(&w,&p,9) && !memcmp(full,w.package.data,size));
    assert(p.state==LJ_ASSETS && !Lj_ProducesInput(&p));
    LjWarriorBarrier barrier={};
    assert(LjWarrior_Open(&barrier,&w,&p,7));
    assert(!LjWarrior_Ack(&barrier,32,1,2,1,2,base,0,hash));
    assert(!LjWarrior_Ack(&barrier,0,1,1,1,2,base,0,hash));
    assert(!LjWarrior_Ack(&barrier,0,1,2,1,1,base,0,hash));
    assert(!LjWarrior_Ack(&barrier,0,1,2,1,2,base,1,hash));
    assert(!LjWarrior_Ack(&barrier,0,1,2,1,2,base,0,manifest));
    for(unsigned i: {0u,1u,1u})assert(LjWarrior_Ack(&barrier,i,1,2,1,2,base,0,hash));
    assert(!LjWarrior_Ready(&barrier,&w,&p,7,manifest));
    assert(LjWarrior_Ack(&barrier,2,1,2,1,2,base,0,hash));
    assert(!LjWarrior_Ready(&barrier,&w,&p,3,manifest));
    assert(!LjWarrior_Ready(&barrier,&w,&p,7,hash));
    assert(LjWarrior_Ready(&barrier,&w,&p,7,manifest));
    LjCheckpoint cp={1,10,500,{1}};
    assert(Lj_UseCheckpoint(&p,2,&cp,540));
    assert(Lj_Replayed(&p,2,540,540));
    unsigned char proof[32]={3};
    assert(Lj_Verify(&p,2,10,540,540,proof,proof));
    assert(Lj_Schedule(&p,2,540,24));
    assert(!Lj_ProducesInput(&p) && !Lj_Admit(&p,2,563));
    assert(Lj_Admit(&p,2,564) && Lj_ProducesInput(&p));
    Lj_Cancel(&p);
    LjWarrior_Clear(&w);
    assert(!budget.bytes && !budget.forms);
    WarriorNetPack_Free(full);WarriorNetPack_Free(recipe);
    std::cout<<"PASS recipe, edit, stale generation, fallback, peer verification, scheduled admission and cleanup\n";
}
