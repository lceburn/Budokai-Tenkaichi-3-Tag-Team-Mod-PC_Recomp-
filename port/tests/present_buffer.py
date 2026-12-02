"""Exercise the actual present/hold path across undrawn simulation swaps."""
import os
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
source = (root / 'port/src/gs/gs_draw.c').read_text()
present = source[source.index('static int sPresentedFbp'):source.index('/* The last picture again')]
hold = source[source.index('void Gs_HoldFrame('):source.index('static int sSmooth2d')]
prefix = r'''
#include <stdint.h>
#include <assert.h>
#include <stdio.h>
typedef struct { void (*frameEnd)(void); } GsBackend;
static int gGsMainFbp = -1, seen, calls;
static uint32_t gsDrawCount, gsVertCount, gsVuVertCount, gsVuIdxCount, gsVuUniCount;
static uint64_t clockNow;
static uint64_t SDL_GetTicksNS(void) { return clockNow += 40000000; }
static int threaded, onThread, gl;
static int Gs_RenderThreaded(void) { return threaded; }
static int Gs_OnRenderThread(void) { return onThread; }
static int GsGpu_BackendIsGl(void) { return gl; }
static void Gs_RenderIdle(void) {}
static void backend(void) { seen = gGsMainFbp; calls++; gsDrawCount = 0; }
static GsBackend api = { backend }, *sBackend = &api;
'''
tests = r'''
int main(void) {
    /* A room can wait before it has rendered any game picture. */
    Gs_HoldFrame(); assert(seen == -1 && sPresentedFbp == -1);
    gGsMainFbp = 0; gsDrawCount = 20; frame_present();
    assert(seen == 0 && sPresentedFbp == 0);
    /* Simulation swaps to 112, but skips/resimulates that picture. */
    gGsMainFbp = 112; gsDrawCount = 7; gsVertCount = 21;
    gsVuVertCount = 6; gsVuIdxCount = 9; gsVuUniCount = 2;
    for (int i = 0; i < 8; i++) {
        Gs_HoldFrame(); assert(seen == 0 && gGsMainFbp == 112);
        assert(gsDrawCount == 7 && gsVertCount == 21);
        assert(gsVuVertCount == 6 && gsVuIdxCount == 9 && gsVuUniCount == 2);
    }
    /* Once 112 really is rendered, it becomes the held picture. */
    frame_present(); assert(seen == 112 && sPresentedFbp == 112);
    gGsMainFbp = 0; Gs_HoldFrame(); assert(seen == 112 && gGsMainFbp == 0);
    /* Repeats with an empty list cannot promote an undrawn target either. */
    frame_present(); assert(seen == 112 && sPresentedFbp == 112);
    gsDrawCount = 12; frame_present(); assert(seen == 0 && sPresentedFbp == 0);
    threaded = gl = 1; onThread = 0;
    int before = calls; Gs_HoldFrame(); assert(calls == before);
    onThread = 1; Gs_HoldFrame(); assert(calls == before + 1);
    puts("PASS: waits/repeats retain the rendered buffer; simulation state and pending draws survive");
}
'''
with tempfile.TemporaryDirectory(prefix='bt3-present-') as tmp:
    c = Path(tmp) / 'present.c'
    exe = Path(tmp) / 'present'
    c.write_text(prefix + present + hold + tests)
    subprocess.run([os.environ.get('CC', 'cc'), '-std=c99', '-Wall', '-Wextra',
                    str(c), '-o', str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
