"""Exercise production collector/queue/pool algorithms on host pointer fixtures.

Native 32-bit layout is checked by the Windows build and in-game regression.
This sanitizer harness aliases the two native task views, since host pointers
are 64 bits, and supplies only the work owner field read by these algorithms.
It does not test projectile flight/resource reconstruction.
"""
from pathlib import Path
import subprocess,tempfile
r=Path(__file__).resolve().parents[2]
prefix=r"""
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define TYPES_H
#define EFT_DISC_OWNERS 15
#define EFT_DISC_CAPACITY 150
typedef signed char s8;typedef unsigned char u8;typedef short s16;typedef unsigned short u16;typedef int s32;typedef unsigned u32;typedef long long s64;typedef unsigned long long u64;typedef float f32;
#include "battle/eft_ae.h"
#include "tag_checkpoint_disc_queue.h"
#include "tag_checkpoint_task_pool.h"
typedef BtlTask EftPTask;
typedef struct {struct {unsigned objId;} arg;unsigned char unused[0x4c0-4];} EftDisc;
typedef struct EftDiscNode {unsigned flags;EftPTask *task;struct EftDiscNode *next;} EftDiscNode;
typedef struct {BtlTaskList *list;unsigned cursor;EftDiscNode *head[15],*tail[15],node[150];} EftDiscMgr;
"""
parts=[]
for name in ('tag_checkpoint_task_pool.c','tag_checkpoint_disc_queue.c','tag_checkpoint_disc_describe.c'):
 s=(r/'src/battle'/name).read_text()
 parts.append('\n'.join(line for line in s.splitlines() if not line.startswith(('#include','#ifdef PORT','#endif'))))
test=(r/'port/tests/tag_checkpoint_disc_describe.c').read_text().replace('#include "battle/tag_checkpoint_disc_describe.h"','')
test=test.replace('assert(sizeof(BtlTask)==0x40 && sizeof(EftPTask)==0x40 && sizeof(EftDisc)==0x4c0);','assert(sizeof(EftDisc)==0x4c0);')
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'unit.c').write_text(prefix+'\n'.join(parts)+test)
 subprocess.run(['gcc','-std=gnu11','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all','-Iinclude','-Iport/include',str(p/'unit.c'),'port/src/gs/tag_checkpoint_task_pool.c','-o',str(p/'unit')],cwd=r,check=True)
 subprocess.run([str(p/'unit')],cwd=r,check=True)
