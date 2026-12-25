#ifndef __MGF_ENTITY__
#define __MGF_ENTITY__

#include "java/lang/String.h"

/**
The MGF entities (doc/references/mgfFileFormatSpecs/entcont.html): their
numbers and their names
*/
class _MgfEntity {
  public:
    enum Number {
        COMMENT = 0, // #
        COLOR = 1, // c
        CCT = 2, // cct
        CONE = 3, // cone
        C_MIX = 4, // cmix
        C_SPEC = 5, // cspec
        CXY = 6, // cxy
        CYLINDER = 7, // cyl
        ED = 8, // ed
        FACE = 9, // f
        INCLUDE = 10, // i
        IES = 11, // ies
        IR = 12, // ir
        MGF_MATERIAL = 13, // m
        MGF_NORMAL = 14, // n
        OBJECT = 15, // o
        MGF_POINT = 16, // p
        PRISM = 17, // prism
        RD = 18, // rd
        RING = 19, // ring
        RS = 20, // rs
        SIDES = 21, // sides
        SPHERE = 22, // sph
        TD = 23, // td
        TORUS = 24, // torus
        TS = 25, // ts
        VERTEX = 26, // v
        TRANSFORM = 27, // xf
        TOTAL_NUMBER_OF_ENTITIES = 28
    };

  private:
    /// BORROW: string constant; never deleted.
    static const char *const NAMES[TOTAL_NUMBER_OF_ENTITIES];

  public:
    static String name(int number);
    /// The number of an entity name, or -1 when it is not an MGF entity
    static int number(const String &name);
};

#endif
