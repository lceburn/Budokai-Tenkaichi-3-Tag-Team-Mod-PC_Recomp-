#include "../include/warrior_net_pack.h"
#include "../include/plat_warriors.h"
#include "../include/plat_game.h"
#include <cassert>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <vector>
extern "C" const char *Port_FileRoot(void){return std::getenv("BT3_DATA");}
extern "C" void *Port_LowAlloc(size_t n){return std::malloc(n);}
extern "C" int MenuLabels_MusicIds(const char *,int *,int){return 0;}
static unsigned word(const unsigned char *p){return unsigned(p[0])<<24|unsigned(p[1])<<16|unsigned(p[2])<<8|p[3];}
int main(){
 unsigned char *bytes=nullptr;unsigned size=0,base=0;int forms=WarriorNetPack_ExportLocal(0,&bytes,&size,&base);assert(forms>0);
 std::vector<unsigned char> original(bytes,bytes+size);WarriorNetPack_Free(bytes);
 unsigned rulesAt=12;for(int n=0;n<8;n++){assert(rulesAt+4<size);rulesAt+=4+word(original.data()+rulesAt);}rulesAt+=4;assert(rulesAt+4<=size);
 for(unsigned profile=0;profile<2;profile++){
  auto packet=original;packet[rulesAt]=packet[rulesAt+1]=packet[rulesAt+2]=0;packet[rulesAt+3]=profile;
  assert(WarriorNetPack_Check(packet.data(),packet.size())==forms);
  char room[WNP_ROOT_SIZE],roots[PORT_WARRIOR_SESSION_MAX][WNP_ROOT_SIZE];assert(WarriorNetPack_CreateRoom(room));
  assert(WarriorNetPack_Install(packet.data(),packet.size(),room,0,roots,PORT_WARRIOR_SESSION_MAX)==forms);
  const char *paths[PORT_WARRIOR_SESSION_MAX];for(int i=0;i<forms;i++)paths[i]=roots[i];
  assert(PortWarriors_Session(paths,forms));
  assert(PortWarriors_UsesBT4Rules(0)==int(profile));
  assert(PortGame_UsesBT4Rules(PORT_WARRIOR_SESSION_FIRST)==int(profile));
  assert(PortWarriors_Session(nullptr,0));assert(WarriorNetPack_RemoveRoom(room));
 }
 std::cout<<"PASS: BT3 and BT4 online install retain their rules profile through the real room registry and gameplay lookup\n";
}
