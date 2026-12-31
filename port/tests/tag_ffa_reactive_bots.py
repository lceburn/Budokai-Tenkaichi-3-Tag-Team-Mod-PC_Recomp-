"""Compile the dedicated input producer in isolation and exercise its actual pad output."""
from pathlib import Path
import os, subprocess, tempfile

code = (Path(__file__).resolve().parents[1]/'src/gs/tag_net.c').read_text()
start = code.index('static int previewClose[')
end = code.index('int TagNet_FfaVacant(', start)
probe = r'''
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#define TN_PLAYERS 10
static unsigned botReturn[TN_PLAYERS];
static const unsigned char idle[]={255,255,128,128,128,128};
static int TagNet_PersistentFfa(void){return 1;}
''' + code[start:end] + r'''
int main(void){
    unsigned seen[4]={0}, active[3]={0};
    unsigned char pad[18];
    for(unsigned now=1;now<=3000;now++){
        int range=now<=1000?3:now<=2000?1:0;
        for(int i=0;i<5;i++){
            TagNet_FfaClose(i,range);
            preview_bot(i,now,pad,now/2);
            assert(pad[14]==(i==1?250:i==4?1:0));
            assert(pad[15]==(pad[14]?0xb0:0));
            unsigned buttons=255-pad[1];
            if(i==4){assert(pad[16]==250 && pad[17]==206);continue;}
            if(i==3 || !range){assert(!memcmp(idle,pad,6));continue;}
            seen[range]|=buttons;
            if(buttons)active[i]++;
            if(range==1)assert(!(buttons&0x50));
            else assert(!(buttons&0xa0));
        }
    }
    assert(seen[1]==0xa0 && seen[3]==0x50);
    assert(active[2]>active[0]);
    puts("PASS close guard/melee, ranged dash/shot, difficulty, idle, vacant, target lost");
}
'''
with tempfile.TemporaryDirectory() as directory:
    dest=Path(directory)
    (dest/'bots.bin').write_bytes(bytes([15,0,1,0,1,2,3,1,1,1,1,1,1,0,250,0,0,1,0,0,0,0,0]))
    subprocess.run(['gcc','-std=c99','-x','c','-','-o',str(dest/'probe')],input=probe,text=True,check=True)
    result=subprocess.run([str(dest/'probe')],env=dict(os.environ,BT3_FFA_BOTS=str(dest/'bots.bin')),stderr=subprocess.PIPE)
    result.check_returncode()
