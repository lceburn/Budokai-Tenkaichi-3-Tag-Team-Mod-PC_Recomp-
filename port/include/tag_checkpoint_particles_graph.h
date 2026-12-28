#ifndef TAG_CHECKPOINT_PARTICLES_GRAPH_H
#define TAG_CHECKPOINT_PARTICLES_GRAPH_H
#include "tag_checkpoint_particles.h"
/* Shared integer-only validation, compiled independently on each side of the
   native game/host ABI. No native addresses occur in this graph. */
static int TcParticles_Graph(const TcParticles *s){
    unsigned i,j,active=0,walked=0;unsigned char seen[TC_PARTICLES_CAPACITY]={0};
    if(!s || s->emitters>TC_PARTICLES_EMITTERS || s->cursor>=TC_PARTICLES_CAPACITY || s->used>TC_PARTICLES_CAPACITY)return 0;
    for(i=0;i<TC_PARTICLES_CAPACITY;i++){
        const TcParticle *p=&s->particle[i];uint32_t flags=p->word[40];
        if(!flags){
            if(p->next!=TC_PARTICLES_NONE || p->prev!=TC_PARTICLES_NONE)return 0;
            for(j=0;j<TC_PARTICLES_WORDS;j++)if(p->word[j])return 0;
            continue;
        }
        if(!(flags&1) || (flags&~0x5ffu) || (p->next!=TC_PARTICLES_NONE && p->next>=TC_PARTICLES_CAPACITY) || (p->prev!=TC_PARTICLES_NONE && p->prev>=TC_PARTICLES_CAPACITY))return 0;
        for(j=0;j<TC_PARTICLES_WORDS;j++)if(j!=40 && (p->word[j]&0x7f800000u)==0x7f800000u)return 0;
        active++;
    }
    for(i=0;i<TC_PARTICLES_EMITTERS;i++){
        uint32_t at=s->head[i],last=TC_PARTICLES_NONE;unsigned count=0;
        if(i>=s->emitters){if(at!=TC_PARTICLES_NONE || s->tail[i]!=TC_PARTICLES_NONE || s->count[i])return 0;continue;}
        if(s->count[i]>TC_PARTICLES_CAPACITY || (at==TC_PARTICLES_NONE)!=(s->tail[i]==TC_PARTICLES_NONE))return 0;
        while(at!=TC_PARTICLES_NONE){
            const TcParticle *p;if(at>=TC_PARTICLES_CAPACITY || seen[at])return 0;p=&s->particle[at];
            if(!p->word[40] || p->prev!=last)return 0;
            seen[at]=1;count++;walked++;last=at;at=p->next;
        }
        if(last!=s->tail[i] || count!=s->count[i])return 0;
    }
    return active==s->used && walked==active;
}
#endif
