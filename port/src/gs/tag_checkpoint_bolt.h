/* Numeric continuation for an existing, locally constructed lightning task.
   Native pointers become bounded segment indices. Texture handles, task
   storage, padding and unused records never cross the connection. */
enum { BOLT_WORK=0xea4, BOLT_SEG=52, BOLT_PER=BOLT_WORK+100*BOLT_SEG };
static size_t boltBytes(unsigned n){
 return getenv("BT3_CHECKPOINT_BOLT_TEST")?8+n*BOLT_PER:0;
}
static unsigned char *boltManager(unsigned n){
#if defined(_WIN32) || defined(TC_BOLT_TEST)
 extern uint32_t gEftBoltPool;
 unsigned char *m=Port_Ptr(gEftBoltPool);
 if(m && rd(m)==n && rd(m+4)==100*n && rd(m+8) && rd(m+0x470))return m;
#endif
 return NULL;
}
static unsigned char *boltTask(unsigned char *m,unsigned i){
 const unsigned char *tasks=Port_Ptr(rd(m+0x470));
 const unsigned char *task=Port_Ptr(rd(tasks+4*i));
 return task?Port_Ptr(rd(task+0x38)):NULL;
}
static int boltValid(const unsigned char *p,unsigned n){
 unsigned char seen[TC_AURA_ACTORS*100]={0};
 unsigned i,j,k,mask=rd(p),max=n*100;
 const unsigned char *pool=p+8+n*BOLT_WORK;
 if(mask>>n || rd(p+4)>=max)return 0;
 for(i=0;i<n;i++){
  const unsigned char *w=p+8+i*BOLT_WORK;
  unsigned live=0;
  if(!(mask&(1u<<i)))continue;
  if(rd(w+4)!=i || rd(w)>15 || rd(w+0xe74)>1 || rd(w+0xe7c)>3 ||
     !finiteWords(w+0xe90,8) || !finiteWords(w+0xea0,4))return 0;
  for(j=0;j<4;j++)if(rd(w+0xe80+4*j)>3)return 0;
  for(j=0;j<10;j++){
   const unsigned char *b=w+16+j*144;
   unsigned count=rd(b+8),idx=rd(b);
   if(!rd(b+12)){if(idx!=NONE)return 0;continue;}
   if(!(rd(b+12)&1) || rd(b+12)>7 || count<3 || count>10 || rd(b+4)>count ||
      rd(b+16)>7 || rd(b+20)>255 || rd(b+24)>255 ||
      !finiteWords(b+28,8) || !finiteWords(b+48,96))return 0;
   live++;
   for(k=0;k<count;k++){
    const unsigned char *s;
    if(idx>=max || seen[idx])return 0;
    seen[idx]=1;s=pool+idx*BOLT_SEG;
    if(!rd(s) || rd(s)>63 || !finiteWords(s+4,44))return 0;
    idx=rd(s+48);
   }
   if(idx!=NONE)return 0;
  }
  if(live!=rd(w+0xe78))return 0;
  for(j=0;j<20;j++){
   const unsigned char *f=w+0x5b0+j*112;
   if(rd(f) && (rd(f)!=1 || rd(f+4)>255 || rd(f+8)>255 || rd(f+12)>3 ||
       rd(f+16)>1 || !finiteWords(f+20,92)))return 0;
  }
 }
 for(i=0;i<max;i++)if(!seen[i] && rd(pool+i*BOLT_SEG))return 0;
 return 1;
}
static int boltCapture(unsigned char *p,unsigned n){
 unsigned char *m=boltManager(n),*pool=p+8+n*BOLT_WORK;
 unsigned i,j,mask=0,base;
 if(!m)return 0;
 base=rd(m+8);wr(p+4,rd(m+12));
 for(i=0;i<n;i++){
  unsigned char *w=p+8+i*BOLT_WORK,*src=boltTask(m,i);
  if(!src)continue;
  mask|=1u<<i;
  memcpy(w,src,8);memcpy(w+0xe70,src+0xe70,40);memcpy(w+0xea0,src+0xea0,4);
  for(j=0;j<10;j++){
   unsigned off=16+j*144;
   wr(w+off,slot(rd(src+off),base,64,n*100));
   if(!rd(src+off+12))continue;
   memcpy(w+off+4,src+off+4,32);memcpy(w+off+48,src+off+48,96);
  }
  for(j=0;j<20;j++){
   unsigned off=0x5b0+j*112;
   if(rd(src+off))memcpy(w+off,src+off,112);
  }
 }
 wr(p,mask);
 for(i=0;i<n*100;i++){
  unsigned char *s=Port_Ptr(base+64*i);
  if(!rd(s))continue;
  memcpy(pool+BOLT_SEG*i,s,48);
  wr(pool+BOLT_SEG*i+48,slot(rd(s+48),base,64,n*100));
 }
 return boltValid(p,n);
}
static int boltBound(const unsigned char *p,unsigned n){
 unsigned char *m=boltManager(n);unsigned i;
 if(!m)return 0;
 for(i=0;i<n;i++){
  unsigned char *w=boltTask(m,i);
  if((w!=NULL)!=((rd(p)>>i)&1))return 0;
  if(w){
   const unsigned char *src=p+8+i*BOLT_WORK,*pairs=Port_Ptr(rd(m+0x474));
   unsigned j;
   if(!pairs || rd(w+4)!=i || rd(w+0xe70)!=rd(src+0xe70))return 0;
   for(j=0;j<30;j++){
    const unsigned char *b=j<10?src+16+144*j:src+0x5b0+112*(j-10);
    unsigned first=j<10?rd(b+20):rd(b+4),second=j<10?rd(b+24):rd(b+8);
    unsigned k=j<10?rd(b+16):0,end=j<10?k+1:8;
    if(!rd(b+(j<10?12:0)))continue;
    for(;k<end;k++)if(first==rd(pairs+k*20) && second==rd(pairs+k*20+4))break;
    if(k==end)return 0;
   }
  }
 }
 return 1;
}
static int boltRemember(unsigned n){
 unsigned char *m=boltManager(n);unsigned i;
 if(!m || !TcUndo_Remember(m+12,4) || !TcUndo_Remember(Port_Ptr(rd(m+8)),6400*n))return 0;
 for(i=0;i<n;i++){
  unsigned char *w=boltTask(m,i);
  if(w && !TcUndo_Remember(w,0xeb0))return 0;
 }
 return 1;
}
static void boltApply(const unsigned char *p,unsigned n){
 unsigned char *m=boltManager(n);
 const unsigned char *pool=p+8+n*BOLT_WORK;
 unsigned i,j,base=rd(m+8);
 wr(m+12,rd(p+4));
 for(i=0;i<n*100;i++){
  const unsigned char *s=pool+i*BOLT_SEG;
  unsigned char *dst=Port_Ptr(base+i*64);
  memcpy(dst,s,48);wr(dst+48,rd(s)?address(rd(s+48),base,64):0);
 }
 for(i=0;i<n;i++){
  const unsigned char *w=p+8+i*BOLT_WORK;
  unsigned char *dst=boltTask(m,i);
  if(!dst)continue;
  wr(dst,rd(w));memcpy(dst+0xe74,w+0xe74,36);memcpy(dst+0xea0,w+0xea0,4);
  memcpy(dst+0x5b0,w+0x5b0,20*112);
  for(j=0;j<10;j++){
   unsigned off=16+j*144;
   wr(dst+off,address(rd(w+off),base,64));
   memcpy(dst+off+4,w+off+4,32);memcpy(dst+off+48,w+off+48,96);
  }
 }
}
