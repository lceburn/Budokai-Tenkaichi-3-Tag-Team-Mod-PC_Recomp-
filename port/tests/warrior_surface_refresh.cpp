/* Open a legacy saved surface catalogue and refresh it through the actual
   editor API without rewriting the saved character or its colour choices. */
#include "../src/gs/warrior_native.cpp"
#include <cassert>
extern "C" void WarriorView_Clear(void){abort();}
extern "C" void Port_FileWarriorClose(void){abort();}
extern "C" void PortWarriors_Reload(void){abort();}
extern "C" int PortWarriors_Preview(int){abort();return 0;}
int main(int argc,char **argv) {
    assert(argc==2);
#ifdef _WIN32
    assert(!_putenv_s("BT3_DATA",argv[1]));
#else
    assert(!setenv("BT3_DATA",argv[1],1));
#endif
    assert(PortZwNative_Open()==1 && selected() && !selected()->coloursOriginal);
    auto saved=selected()->original.raw,folder=selected()->folder;
    auto old=PortZwNative_ColourCount();assert(old>0);
    assert(PortZwNative_ColourRefresh());
    auto now=PortZwNative_ColourCount();assert(now>0 && now<old && selected()->coloursOriginal);
    assert(selected()->original.raw==saved && selected()->edited.raw==saved && selected()->folder==folder);
    assert(PortZwNative_ColourRefresh() && PortZwNative_ColourCount()==now);
    assert(PortZwNative_ColourWrite(0,13,42,231));
    assert(PortZwNative_ColourValue(0,0)==13 && PortZwNative_ColourCopy(0));
    PortZwNative_ColourMode(1);assert(PortZwNative_ColourCount()>0 && PortZwNative_ColourPaste(0));
    assert(PortZwNative_ColourValue(0,2)==231 && PortZwNative_ColourReset(0));
    PortZwNative_ColourMode(0);assert(PortZwNative_ColourValue(0,0)==13);
    assert(selected()->original.raw==saved);
    printf("PASS legacy surface cache: %d -> %d normal choices, saved identity/recipe retained, edits and damaged copy/reset work\n",old,now);
}
