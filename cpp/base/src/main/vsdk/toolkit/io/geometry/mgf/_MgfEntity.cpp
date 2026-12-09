#include "vsdk/toolkit/io/geometry/mgf/_MgfEntity.h"

const char *const _MgfEntity::NAMES[TOTAL_NUMBER_OF_ENTITIES] = {
    "#", "c", "cct", "cone", "cmix", "cspec", "cxy", "cyl", "ed", "f", "i", "ies", "ir", "m",
    "n", "o", "p", "prism", "rd", "ring", "rs", "sides", "sph", "td", "torus", "ts", "v", "xf"
};

java::String
_MgfEntity::name(int number) {
    return java::String(NAMES[number]);
}

int
_MgfEntity::number(const java::String &name) {
    for ( int i = 0; i < TOTAL_NUMBER_OF_ENTITIES; i++ ) {
        if ( name.equals(NAMES[i]) ) {
            return i;
        }
    }
    return -1;
}
