#define _GNU_SOURCE
#include "../include/tag_checkpoint_aura.h"
#include "../include/tag_checkpoint_glow.h"
#include "../include/tag_checkpoint_undo.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
extern int Port_CheckpointWholeFx(unsigned,unsigned,unsigned);
static unsigned char *packet;static size_t bytes;
int TcBattleAudit_View(unsigned kind,const unsigned char **p,size_t *n){if(kind!=1)return 0;*p=packet;*n=bytes;return 1;}
static void put(unsigned char *p,unsigned v){memcpy(p,&v,4);}
static unsigned addr(void *p){assert((uintptr_t)p<=UINT32_MAX);return (unsigned)(uintptr_t)p;}
int main(void){
 unsigned counts[]={1,4,10,15},k,n,i;unsigned char *mem=mmap(NULL,0x40000,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_32BIT,-1,0),before[15][18];unsigned *rows=(unsigned *)mem;
 assert(mem!=MAP_FAILED);packet=calloc(1,TC_AURA_MAX+TC_GLOW_FRAME_MAX);assert(packet);
 for(k=0;k<4;k++){
  unsigned char *g,*numeric,*wire;size_t a;n=counts[k];a=TcAura_Bytes(n);bytes=a+TcGlowFrame_Bytes(n);memset(packet,0,bytes);g=packet+a;
  memcpy(g,"TCGF0002",8);put(g+8,TcGlowFrame_Bytes(n));put(g+12,n);put(g+20,TcGlow_Bytes(n));
  for(i=0;i<n;i++){put(g+32+64*i,UINT32_MAX);put(g+32+64*n+4*i,i);rows[8*i]=i;rows[8*i+4]=addr(mem+0x1000+i*0x2000);memset(mem+0x1000+i*0x2000+0x1262,0x55,18);memset(before[i],0x55,18);}
  numeric=g+32+86*n;memcpy(numeric,"TCGL0001",8);put(numeric+8,TcGlow_Bytes(n));put(numeric+12,n);put(numeric+16,n*70);put(numeric+24,UINT32_MAX);put(numeric+28,UINT32_MAX);
  wire=g+32+68*n;for(i=0;i<n*18;i++)wire[i]=(unsigned char)(i*7+4);assert(TcGlowFrame_Validate(g,TcGlowFrame_Bytes(n)));
  assert(!Port_CheckpointWholeFx(n,addr(rows),1));assert(TcUndo_Begin(1024*1024,64));
  rows[8*(n-1)+4]=0;assert(!Port_CheckpointWholeFx(n,addr(rows),1));rows[8*(n-1)+4]=addr(mem+0x1000+(n-1)*0x2000);
  for(i=0;i<n;i++)assert(!memcmp(mem+0x1000+i*0x2000+0x1262,before[i],18));
  assert(!Port_CheckpointWholeFx(n,addr(rows),3));assert(Port_CheckpointWholeFx(n,addr(rows),4));assert(Port_CheckpointWholeFx(n,addr(rows),1));assert(Port_CheckpointWholeFx(n,addr(rows),3));
  for(i=0;i<n;i++)assert(!memcmp(mem+0x1000+i*0x2000+0x1262,wire+18*i,18));
  assert(TcUndo_Rollback());for(i=0;i<n;i++)assert(!memcmp(mem+0x1000+i*0x2000+0x1262,before[i],18));
  assert(TcUndo_Begin(1024*1024,64));assert(Port_CheckpointWholeFx(n,addr(rows),4));assert(Port_CheckpointWholeFx(n,addr(rows),1));assert(TcUndo_Commit());
  assert(TcUndo_Begin(1024*1024,64));assert(Port_CheckpointWholeFx(n,addr(rows),0));assert(TcUndo_Rollback());
  assert(TcUndo_Begin(1024*1024,64));bytes--;assert(!Port_CheckpointWholeFx(n,addr(rows),1));bytes++;put(g+12,n+1);assert(!Port_CheckpointWholeFx(n,addr(rows),1));put(g+12,n);assert(!Port_CheckpointWholeFx(0,addr(rows),1));assert(!Port_CheckpointWholeFx(16,addr(rows),1));
  if(n>1){rows[8*(n-1)+4]=rows[4];assert(!Port_CheckpointWholeFx(n,addr(rows),1));rows[8*(n-1)+4]=addr(mem+0x1000+(n-1)*0x2000);}
  assert(TcUndo_Rollback());
 }
 free(packet);assert(!munmap(mem,0x40000));puts("PASS whole FX requests: 1/4/10/15 fighters, current/previous bytes, late binding refusal without writes, no apply outside undo, rollback and commit");return 0;
}
