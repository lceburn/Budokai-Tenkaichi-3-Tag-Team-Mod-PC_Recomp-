"""Check reduced white overlays against the unmodified task lifecycle."""
from pathlib import Path
import os
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
source = (root / 'src/battle/eft_q.c').read_text()
header = (root / 'include/battle/eft_q.h').read_text()
types = header[header.index('typedef struct EftFlashArg'):header.index('/* A GS screen position')]
body = source[source.index('void EftFlash_Init('):source.index('/* Task draw: one sprite')]
legacy = body.replace('EftFlash_', 'LegacyFlash_')
skip_source = (root / 'port/src/gs/gs_draw.c').read_text()
skip = skip_source[skip_source.index('int GsDraw_FrameSkip(void)'):skip_source.index('static void skip_decide(')]
prefix = r'''
#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef float f32; typedef int32_t s32; typedef uint8_t u8;
typedef struct __attribute__((aligned(16))) {float x,y,z,w;} EftQVec;
typedef struct { void *work; int step,dead; } EftQTask;
static struct {unsigned flags;} battle;
static void *Battle_GetWork_unused;
#define Battle_GetWork() (&battle)
static int member;
static unsigned fxOff;
static int Port_FxOff(int bit) {return (fxOff & (unsigned)bit)!=0;}
static int BtlCharApi_GetMemberUnk60(int side) {(void)side;return member;}
static void BtlTask_SetDead(EftQTask *t) {t->dead=1;}
'''
tests = r'''
static void scenario(int kind) {
    EftFlash a,b; EftFlashMgr ma={0},mb={0};
    EftQTask ta={&a,0,0},tb={&b,0,0};
    EftFlashArg arg={{255,255,255,255},.5f,0,1,-1,0,{0}};
    if(kind==1){arg.hold=1;arg.wait=1;}
    gEftFlash=&ma;EftFlash_Init(&ta,&arg);
    gEftFlash=&mb;LegacyFlash_Init(&tb,&arg);
    for(int frame=0;frame<280;frame++) {
        battle.flags=(frame>=3 && frame<6)?0x100:0;
        a.pause=b.pause=(frame>=10 && frame<13);
        ma.rushState=mb.rushState=kind==1 && frame<70?1:2;
        member=frame>=70;
        gEftFlash=&ma;EftFlash_Update(&ta);
        gEftFlash=&mb;LegacyFlash_Update(&tb);
        assert(!memcmp(&a,&b,offsetof(EftFlash,visualFrames)));
        assert(!memcmp(&ma,&mb,sizeof ma));
        assert(ta.step==tb.step && ta.dead==tb.dead);
        assert(EftFlash_VisualAlpha(&a,200)>=0 && EftFlash_VisualAlpha(&a,200)<=38.4f);
        if(a.visualFrames>=7.5f)assert(EftFlash_VisualAlpha(&a,200)==0);
        if(ta.dead)break;
        if(frame==279)assert(0);
    }
    assert(ta.dead);
}
int main(void) {
    assert(sizeof(EftFlash)==0x50 && offsetof(EftFlash,visualFrames)==0x48);
    EftFlash f={0};f.arg.color=(EftQVec){255,255,255,255};
    f.visualFrames=0;assert(EftFlash_VisualAlpha(&f,255)==0);
    f.visualFrames=1.5f;assert(fabsf(EftFlash_VisualAlpha(&f,255)-38.4f)<.001f);
    f.visualFrames=4.5f;assert(fabsf(EftFlash_VisualAlpha(&f,255)-19.2f)<.001f);
    f.visualFrames=7.5f;assert(EftFlash_VisualAlpha(&f,255)==0);
    f.visualFrames=1.5f;f.arg.color.w=20;assert(EftFlash_VisualAlpha(&f,255)==20);
    f.arg.color.x=0;assert(EftFlash_VisualAlpha(&f,77)==77);
    scenario(0);scenario(1);
    fxOff=256;
    for(int frame=0;frame<100;frame++) {
        f.arg.color=(EftQVec){255,255,255,255};f.visualFrames=frame;
        assert(EftFlash_VisualAlpha(&f,255)==0);
        f.arg.color.y=100;assert(EftFlash_VisualAlpha(&f,77)==77);
    }
    scenario(0);scenario(1);
    f.arg.color=(EftQVec){255,255,255,255};f.visualFrames=1.5f;
    fxOff=0;assert(fabsf(EftFlash_VisualAlpha(&f,255)-38.4f)<.001f);
    fxOff=255;assert(fabsf(EftFlash_VisualAlpha(&f,255)-38.4f)<.001f);
    puts("PASS: white flash on/off, 0.25s/30% enabled envelope, coloured effects, pause, unchanged native task timing and layout");
}
'''
skip_prefix = r'''
#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
static int sSkipOn=-1,stored=-1;
static int Port_Setting(const char *n,int fallback){(void)n;return stored<0?fallback:stored;}
static void Port_SettingSave(const char *n,int v){(void)n;stored=v;}
'''
skip_tests = r'''
int main(void) {
    unsetenv("BT3_FRAME_SKIP");assert(GsDraw_FrameSkip()==0);
    stored=1;sSkipOn=-1;assert(GsDraw_FrameSkip()==1);
    GsDraw_FrameSkipSet(0);assert(stored==0 && GsDraw_FrameSkip()==0);
    stored=0;sSkipOn=-1;setenv("BT3_FRAME_SKIP","1",1);assert(GsDraw_FrameSkip()==1);
    stored=1;sSkipOn=-1;setenv("BT3_FRAME_SKIP","0",1);assert(GsDraw_FrameSkip()==0);
    puts("PASS: frame skip defaults off; saved choices, checkbox and environment overrides work");
}
'''
with tempfile.TemporaryDirectory(prefix='bt3-flash-') as tmp:
    for name, text in [('flash',prefix+types+'\nstatic EftFlashMgr *gEftFlash;\n#define PORT 1\n'+body+'\n#undef PORT\n'+legacy+tests),
                       ('skip',skip_prefix+skip+skip_tests)]:
        c=Path(tmp)/(name+'.c');exe=Path(tmp)/name;c.write_text(text)
        subprocess.run([os.environ.get('CC','cc'),'-std=c99','-Wall','-Wextra','-Wno-unused-variable',
                        '-fsanitize=address,undefined',str(c),'-lm','-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
