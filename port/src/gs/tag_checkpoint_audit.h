/* Private, local-only checkpoint feasibility diagnostic. These memory dumps
   are NOT a network format and must never be accepted from another machine.
   Capture at an agreed simulation frame to identify process-local data that
   a future portable battle checkpoint must exclude or reconstruct. */
void Port_CheckpointAudit(unsigned frame,unsigned long long semantic) {
    static int captured;
    const char *path=getenv("BT3_CHECKPOINT_AUDIT");
    const char *target=getenv("BT3_CHECKPOINT_AUDIT_FRAME");
    unsigned at=target?(unsigned)strtoul(target,NULL,10):360;
    void *extra[8];size_t lengths[8];int i,count;FILE *f;Uint64 start;
    if(!path || !*path || captured || frame!=at || gPortResim)return;
    captured=1;
    if(sRegions<0)regions_init();
    if(!sListed){fprintf(stderr,"checkpoint audit: missing state layout\n");return;}
    count=Port_StateExtra(extra,lengths,8);
    start=SDL_GetTicksNS();f=fopen(path,"wb");
    if(!f){fprintf(stderr,"checkpoint audit: output unavailable\n");return;}
    fprintf(f,"TCJAUD1 %u %016llx %d %d\n",frame,semantic,sRegions,count);
    for(i=0;i<sRegions+count;i++) {
        const void *p=i<sRegions?(const void *)sRegion[i].p:extra[i-sRegions];
        size_t size=i<sRegions?sRegion[i].n:lengths[i-sRegions];
        const char *kind=i<sRegions?sRegion[i].what:"port-extra";
        fprintf(f,"%s %llx %llx %016llx\n",kind,(unsigned long long)(uintptr_t)p,
                (unsigned long long)size,(unsigned long long)XXH3_64bits(p,size));
        if(fwrite(p,1,size,f)!=size){fclose(f);fprintf(stderr,"checkpoint audit: output incomplete\n");return;}
    }
    if(fclose(f)){fprintf(stderr,"checkpoint audit: output incomplete\n");return;}
    fprintf(stderr,"checkpoint audit: frame=%u semantic=%016llx regions=%d extras=%d write_us=%llu\n",
            frame,semantic,sRegions,count,(unsigned long long)((SDL_GetTicksNS()-start)/1000));
}
