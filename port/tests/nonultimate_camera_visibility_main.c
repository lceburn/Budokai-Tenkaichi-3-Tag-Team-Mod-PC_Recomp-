int main(void){
    fighters[0].objId=100;fighters[1].objId=101;
    BtlChars_UpdateObjFlag2();assert((models[0].flags&2) && (models[1].flags&2));
    flags[0][0x12A]=1;
    BtlChars_UpdateObjFlag2();assert((models[0].flags&2) && !(models[1].flags&2));
    blocked[0]=1;BtlChars_UpdateObjFlag2();assert((models[0].flags&2) && (models[1].flags&2));
    flags[1][0x30]=1;BtlChars_UpdateObjFlag2();assert(!(models[1].flags&2));flags[1][0x30]=0;
    flags[1][0xB]=1;BtlChars_UpdateObjFlag2();assert(!(models[1].flags&2));flags[1][0xB]=0;
    /* Ultimate or non-combat policy retains native hiding. */
    blocked[0]=0;BtlChars_UpdateObjFlag2();assert(!(models[1].flags&2));
    blocked[0]=1;flags[1][0x12A]=1;
    BtlChars_UpdateObjFlag2();assert(!(models[0].flags&2) && (models[1].flags&2));flags[1][0x12A]=0;
    tag=1;blocked[0]=0;BtlChars_UpdateObjFlag2();assert((models[0].flags&2) && (models[1].flags&2));
    fighting=0;BtlChars_UpdateObjFlag2();assert(!(models[1].flags&2));
    puts("PASS production visibility: suppressed non-ultimate cuts keep opponents visible, native defaults/ultimates and per-actor vanish flags preserved, tag behavior unchanged.");
}
