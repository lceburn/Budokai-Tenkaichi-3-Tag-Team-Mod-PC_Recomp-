"""Exercise the production redirected update branches before and after release."""
from pathlib import Path
import subprocess,tempfile
r=Path(__file__).resolve().parents[2]
for ball in (False,True):
 source=(r/('src/battle/eft_o_b.c' if ball else 'src/battle/eft_j.c')).read_text()
 start=source.index('    if(w->flags&TAG_SUPER_DEFLECTED) {',source.index('void EftBlastObj_Update(' if ball else 'void EftBlast_Update('))
 end=start+source[start:].index('{');depth=1;end+=1
 while depth:
  depth+=(source[end]=='{')-(source[end]=='}');end+=1
 branch=source[start:end]
 header='eft_o.h' if ball else 'eft_j.h'
 task='EftOTask' if ball else 'EftJTask';work='EftBlastObj' if ball else 'EftBlast';src='EftOSrc' if ball else 'EftJSrc'
 prefix='#include "battle/'+header+'"\n#include "battle/tag_combat_options.h"\n#include <assert.h>\n#include <math.h>\n#include <stdio.h>\n'
 prefix+=r"""
static int hits,stopped,lastAge,dead;static Vec4 hand={10,20,30,1};
int BtlScene_IsTimeStopped(void){return stopped;}
void BtlCharApi_GetNodePos(int id,int node,void *out){assert(id==7 && node==0x30);*(Vec4 *)out=hand;}
void Vec3_Sub(void *d,void *x,void *y){Vec4 a=*(Vec4 *)x,b=*(Vec4 *)y;*(Vec4 *)d=(Vec4){a.x-b.x,a.y-b.y,a.z-b.z,0};}
void Vec3_Add(void *d,void *x,void *y){Vec4 a=*(Vec4 *)x,b=*(Vec4 *)y;*(Vec4 *)d=(Vec4){a.x+b.x,a.y+b.y,a.z+b.z,1};}
void Vec4_Copy(void *d,void *s){*(Vec4 *)d=*(Vec4 *)s;}
void EftEmit_UpdateAlive(void *s,void *e){(void)s;(void)e;}
void EftEmit_UpdateTrailWidth(void *s,void *e){(void)s;(void)e;}
void BtlTask_SetDead(void *t){(void)t;dead++;}
void EftObj_SetVisible(int o,int v){(void)o;(void)v;}
"""
 prefix+='void '+('EftBlastObj' if ball else 'EftBlast')+'_AddHit('+task+' *t){(void)t;hits++;}\n'
 prefix+='void '+('EftBlastObj' if ball else 'EftBlast')+'_UpdateParts(int id,'+task+' *t,'+('EftOSet' if ball else 'EftJSet')+' *s,int mode){(void)id;(void)s;(void)mode;lastAge=(('+work+' *)t->work)->swatAge;}\n'
 if ball:prefix+='void EftBlastObj_UpdateModel(EftOTask *t){(void)t;}\n'
 prefix+='void update('+task+' *task){'+work+' *w=task->work;'+src+' *src=w->src;EftJVec pos;\n'.replace('EftJVec','EftOVec' if ball else 'EftJVec')+branch+'}\n'
 pos='w.pose.pos' if ball else 'w.head';vel='w.pose.vel' if ball else 'w.vel'
 main='int main(void){'+work+' w={0};'+src+' src={0};'+task+' task={0};int i;task.work=&w;w.src=&src;w.flags=TAG_SUPER_DEFLECTED;w.deflector=7;'
 main+=vel+'.x=10;'
 if not ball:main+='w.swatLength=30;'
 main+='stopped=1;update(&task);assert(w.swatAge==0 && hits==0);stopped=0;'
 main+='for(i=0;i<15;i++){hand.x+=1;update(&task);assert(w.swatAge==i+1 && '+pos+'.x==hand.x && '+pos+'.y==hand.y && hits==0 && !dead && lastAge==i);}'
 main+='update(&task);assert(w.swatAge==16 && '+pos+'.x==hand.x+10 && hits==1 && lastAge==15);'
 main+='for(i=0;i<20;i++)update(&task);assert(hits==21 && !dead);puts("PASS production '+('ball' if ball else 'beam')+' holds at moving defender hand for 15 updates without damage, then launches and restores hit records");}'
 with tempfile.TemporaryDirectory() as d:
  c=Path(d)/'release.c';exe=Path(d)/'release';c.write_text(prefix+main)
  subprocess.run(['gcc','-std=gnu99','-Iinclude','-fsanitize=address,undefined',str(c),'-lm','-o',str(exe)],cwd=r,check=True)
  subprocess.run([str(exe)],check=True)
