/* Recipe transport is optional. Only a byte-identical rebuilt full package is
   admitted; unsupported recipes and older generated output use the old stream. */
static void custom_recipe_keep(const unsigned char *hash,unsigned char *recipe,unsigned size){
    unsigned i;if(recipe && size)for(i=0;i<customCatalog.count;i++)if(!memcmp(customCatalog.entries[i].hash,hash,WNT_HASH)){
        if(!customBlobs[i].recipe){customBlobs[i].recipe=recipe;customBlobs[i].recipeSize=size;return;}break;
    }WarriorNetPack_Free(recipe);
}
static int custom_recipe_send(Peer *p,const unsigned char *recipe,unsigned size,unsigned id,unsigned gen,unsigned forms){
    if(!recipe || !size || getenv("BT3_TAG_RECIPE_DISABLE") || p->recipeWait)return 0;
    if(!Wnt_SendBeginRecipe(&p->customTx,recipe,size,id,gen,forms,SDL_GetTicks()))return 0;
    p->recipeSending=1;p->recipeWait=id;p->recipeDeadline=SDL_GetTicks()+WNT_TIMEOUT_MS;
    fprintf(stderr,"custom recipe: sending bytes=%u forms=%u\n",size,forms);return 1;
}
static void custom_recipe_reply(Peer *p,unsigned id,unsigned gen,int ok){
    unsigned char data[12];put32(data,id);put32(data+4,gen);put32(data+8,ok);send_packet(p,TN_CUSTOM_RECIPE_RESULT,data,sizeof(data));
}
static int custom_recipe_packet(Peer *p,int type,const unsigned char *data,unsigned n){
    unsigned id=n>=4?get32(data):0,gen=n>=8?get32(data+4):0;Uint64 now=SDL_GetTicks();
    if(type<TN_CUSTOM_RECIPE_BEGIN || type>TN_CUSTOM_RECIPE_RESULT)return 0;
    if(type==TN_CUSTOM_RECIPE_RESULT && n==12){
        if(!id || id!=p->recipeWait || gen!=(host?p->customGeneration:customSelfGeneration))return 1;
        Wnt_SendCancel(&p->customTx);p->recipeWait=0;p->recipeSending=0;p->recipeDeadline=0;
        if(get32(data+8))return 1;
        fprintf(stderr,"custom recipe: peer requested full-file fallback\n");
        if(host){
            CustomBlob *b;if(id>customCatalog.count)return 1;b=&customBlobs[id-1];
            if(!b->data || !Wnt_SendBegin(&p->customTx,b->data,b->size,id,gen,b->forms,now))failed("Could not start the full character fallback.");
        }else if(customOffer.state==2 && id==customOffer.id){
            customOffer.deadline=now+WNT_TIMEOUT_MS;
            if(!Wnt_SendBegin(&p->customTx,customOffer.data,customOffer.size,id,gen,customOffer.forms,now))failed("Could not start the full character fallback.");
        }return 1;
    }
    if(type==TN_CUSTOM_RECIPE_BEGIN && n==48){
        unsigned forms=get32(data+12),bytes=get32(data+8);
        int expected=host?(p->customRx.state==WNT_RECEIVING && p->customRx.id==id && p->customRx.generation==gen && p->customRx.forms==forms):
            (id && id==p->customRequest && id<=customCatalog.count && gen==customSelfGeneration && customCatalog.entries[id-1].forms==forms && !customWorldLive && !p->customRx.state);
        if(!expected || p->recipeRx.state){failed("An unexpected character recipe was received.");return 1;}
        if(!bytes || bytes>WNR_MAX_BYTES || !Wnt_Begin(&p->recipeRx,&recipeBudget,id,gen,bytes,forms,data+16,now)){failed("The character recipe exceeds transfer limits or could not be received.");return 1;}
        p->customRequestDeadline=now+WNT_TIMEOUT_MS;return 1;
    }
    if(type==TN_CUSTOM_RECIPE_CHUNK && n>12 && n<=12+WNT_CHUNK){
        if(!Wnt_Chunk(&p->recipeRx,id,gen,get32(data+8),data+12,n-12,now)){failed("The character recipe is incomplete or out of order.");return 1;}
        if(host)p->customRx.deadline=now+WNT_TIMEOUT_MS;else p->customRequestDeadline=now+WNT_TIMEOUT_MS;return 1;
    }
    if(type==TN_CUSTOM_RECIPE_END && n==8){
        unsigned char *recipe=NULL,*bytes=NULL,hash[WNT_HASH];unsigned recipeSize=0,size=0,forms=p->recipeRx.forms,expectedSize=0;int built=0;
        if(!p->recipeRx.state || p->recipeRx.id!=id || p->recipeRx.generation!=gen){failed("An unexpected character recipe completion was received.");return 1;}
        if(host){if(p->customRx.id!=id || p->customRx.generation!=gen){failed("The character request changed.");return 1;}memcpy(hash,p->customRx.hash,WNT_HASH);expectedSize=p->customRx.size;}
        else {if(id!=p->customRequest || !id || id>customCatalog.count){failed("The character request changed.");return 1;}memcpy(hash,customCatalog.entries[id-1].hash,WNT_HASH);}
        if(Wnt_FinishRecipe(&p->recipeRx,id,gen,now))recipe=Wnt_Take(&p->recipeRx,&recipeSize);
        if(recipe && !getenv("BT3_TAG_RECIPE_FORCE_FALLBACK"))built=WarriorNetRecipe_Rebuild(recipe,recipeSize,expectedSize,hash,&bytes,&size);
        if(built!=(int)forms){
            WarriorNetPack_Free(recipe);WarriorNetPack_Free(bytes);Wnt_Cancel(&p->recipeRx);
            if(host)p->customRx.deadline=SDL_GetTicks()+WNT_TIMEOUT_MS;else p->customRequestDeadline=SDL_GetTicks()+WNT_TIMEOUT_MS;
            fprintf(stderr,"custom recipe: rebuild unavailable or hash differs; requesting full files\n");custom_recipe_reply(p,id,gen,0);return 1;
        }
        if(host){
            unsigned char reply[16];int ok;Wnt_Cancel(&p->customRx);
            ok=custom_admit((int)(p-peers)+1,gen,p->customFighter,p->customBase,p->customRevision,bytes,size,forms,&p->customSelection,p->customCpu);
            if(ok){custom_recipe_keep(hash,recipe,recipeSize);recipe=NULL;}else WarriorNetPack_Free(bytes);
            put32(reply,id);put32(reply+4,gen);put32(reply+8,ok);put32(reply+12,ok?(unsigned)config.chara[p->customFighter]:0);send_packet(p,TN_CUSTOM_RESULT,reply,sizeof(reply));
        }else{
            if(!custom_install(id-1,bytes,size,forms)){WarriorNetPack_Free(bytes);WarriorNetPack_Free(recipe);failed("Could not load rebuilt custom characters.");return 1;}
            p->customRequest=0;p->customRequestDeadline=0;
            if(Wnc_CanReady(&customCatalog) && !custom_activate())failed("Could not register rebuilt custom characters.");
            custom_recipe_reply(p,id,gen,1);
        }
        WarriorNetPack_Free(recipe);fprintf(stderr,"custom recipe: verified rebuilt package bytes=%u forms=%u\n",size,forms);return 1;
    }
    failed("Invalid character recipe transfer message.");return 1;
}
