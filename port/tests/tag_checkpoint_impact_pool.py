from pathlib import Path
import subprocess,tempfile
r=Path(__file__).resolve().parents[2]
fixture=(r/'port/tests/tag_checkpoint_impact.c').read_text().replace('int main(void)','int parent_fixture(void)')
test=r'''
#include "tag_checkpoint_impact_pool.h"
static TcImpactPool pool,decodedPool,priorPool;
static unsigned char bytes[TC_IMPACT_POOL_MAX];
int main(void){unsigned i;size_t n;parent_fixture();
 memset(&pool,0,sizeof(pool));pool.count=2;pool.group[1]=2;
 for(i=0;i<30;i++)pool.order[i]=i<2?i:2+(i-2+7)%28;
 pool.parent[0]=pool.parent[1]=before;memset(pool.parent[0].handle,0,sizeof(pool.parent[0].handle));memset(pool.parent[1].handle,0,sizeof(pool.parent[1].handle));
 pool.parent[0].handle[0]=1;pool.parent[1].handle[0]=2;
 assert(TcImpactPool_Encode(&pool,bytes,sizeof(bytes),&n) && TcImpactPool_Decode(bytes,n,&decodedPool));
 assert(!memcmp(&pool,&decodedPool,sizeof(pool)));priorPool=decodedPool;
 for(i=0;i<n;i++){bytes[i]^=1;assert(!TcImpactPool_Decode(bytes,n,&decodedPool) && !memcmp(&priorPool,&decodedPool,sizeof(priorPool)));bytes[i]^=1;}
 pool.group[1]++;assert(!TcImpactPool_Valid(&pool));pool.group[1]--;
 pool.parent[1].handle[0]=1;assert(!TcImpactPool_Valid(&pool));pool.parent[1].handle[0]=2;
 pool.order[29]=pool.order[28];assert(!TcImpactPool_Valid(&pool));pool.order[29]=priorPool.order[29];
 memset(&pool,0,sizeof(pool));for(i=0;i<30;i++)pool.order[i]=i;
 assert(TcImpactPool_Encode(&pool,bytes,sizeof(bytes),&n) && TcImpactPool_Decode(bytes,n,&decodedPool));
 pool.count=30;pool.group[1]=30;for(i=0;i<30;i++){pool.parent[i]=before;memset(pool.parent[i].handle,0,sizeof(pool.parent[i].handle));}
 assert(TcImpactPool_Encode(&pool,bytes,sizeof(bytes),&n) && n==TC_IMPACT_POOL_MAX && TcImpactPool_Decode(bytes,n,&decodedPool));
 pool.count=31;assert(!TcImpactPool_Valid(&pool));
 puts("PASS impact pool codec: empty/full capacity, canonical active/free ordering, shared-child rejection, manager counts, corruption and atomic decode");return 0;
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'test.c').write_text(fixture+test)
 subprocess.run(['gcc','-std=gnu11','-g','-Iport/include','-fsanitize=address,undefined','-fno-sanitize-recover=all',str(p/'test.c'),'port/src/gs/tag_checkpoint_impact.c','port/src/gs/tag_checkpoint_impact_pool.c','-o',str(p/'pool')],cwd=r,check=True)
 subprocess.run([str(p/'pool')],check=True)
