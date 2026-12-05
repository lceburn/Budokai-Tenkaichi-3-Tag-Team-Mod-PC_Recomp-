#ifndef WARRIOR_NET_RECIPE_H
#define WARRIOR_NET_RECIPE_H
#ifdef __cplusplus
extern "C" {
#endif
enum { WNR_MAX_BYTES=65536 };
/* Optional bounded recipes and playback metadata. Generated resources remain
   authoritative: a reconstructed full package must match the advertised hash.
   No peer filenames are used and no saved library is changed. */
int WarriorNetRecipe_ExportLocal(int selected,const void *package,unsigned packageSize,unsigned char **bytes,unsigned *size);
int WarriorNetRecipe_Check(const void *,unsigned);
int WarriorNetRecipe_Rebuild(const void *,unsigned,unsigned expectedSize,const unsigned char hash[32],unsigned char **package,unsigned *packageSize);
#ifdef __cplusplus
}
#endif
#endif
