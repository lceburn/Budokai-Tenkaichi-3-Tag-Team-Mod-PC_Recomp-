#ifndef SYS_MDL_SHADING_H
#define SYS_MDL_SHADING_H

/* GS blocks: keep the normal 64x64 CLUT tint target [0x3C00,0x3C40)
   and the lighting/fade texture beginning at 0x3D40 intact. Stock models
   retain their original 0x3D00 shading base. Expanded banks grow down. */
#define MDL_SHADING_CAPACITY 64u
static inline int MdlShading_Base(unsigned shadeEnd, unsigned paletteEnd) {
    unsigned base, protectedEnd;
    if (shadeEnd > MDL_SHADING_CAPACITY * 4u || paletteEnd > 0x140u) return -1;
    base = shadeEnd <= 0x40u ? 0x3D00u : 0x3D40u - ((shadeEnd + 3u) & ~3u);
    protectedEnd = 0x3C00u + (paletteEnd > 0x40u ? paletteEnd : 0x40u);
    return base < protectedEnd ? -1 : (int)base;
}
#endif
