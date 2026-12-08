#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/vrml/WrlFieldType.h"

const char *const WrlFieldType::NAMES[] = {
    "SFBool", "SFColor", "SFFloat", "SFImage", "SFInt32", "SFNode",
    "SFRotation", "SFString", "SFTime", "SFVec2f", "SFVec3f",
    "MFColor", "MFFloat", "MFInt32", "MFNode", "MFRotation", "MFString",
    "MFTime", "MFVec2f", "MFVec3f", "unknown"
};

const int WrlFieldType::COMPONENTS[] = {
    1, 3, 1, 0, 1, 0, 4, 0, 1, 2, 3,
    3, 1, 1, 0, 4, 0, 1, 2, 3, 0
};

const WrlFieldTypeId WrlFieldType::SINGLE_TYPES[] = {
    WRL_SFBOOL, WRL_SFCOLOR, WRL_SFFLOAT, WRL_SFIMAGE, WRL_SFINT32,
    WRL_SFNODE, WRL_SFROTATION, WRL_SFSTRING, WRL_SFTIME, WRL_SFVEC2F,
    WRL_SFVEC3F,
    WRL_SFCOLOR, WRL_SFFLOAT, WRL_SFINT32, WRL_SFNODE, WRL_SFROTATION,
    WRL_SFSTRING, WRL_SFTIME, WRL_SFVEC2F, WRL_SFVEC3F,
    WRL_UNKNOWN_FIELD_TYPE
};

const char *
WrlFieldType::getName(WrlFieldTypeId type)
{
    return NAMES[type];
}

WrlFieldTypeId
WrlFieldType::fromName(const String &name)
{
    for ( int i = 0; i < WRL_UNKNOWN_FIELD_TYPE; i++ ) {
        if ( name.equals(NAMES[i]) ) {
            return ((WrlFieldTypeId)(i));
        }
    }
    return WRL_UNKNOWN_FIELD_TYPE;
}

BOOLEAN
WrlFieldType::isMultiple(WrlFieldTypeId type)
{
    return type >= WRL_MFCOLOR && type <= WRL_MFVEC3F;
}

WrlFieldTypeId
WrlFieldType::getSingleType(WrlFieldTypeId type)
{
    return SINGLE_TYPES[type];
}

int
WrlFieldType::getComponents(WrlFieldTypeId type)
{
    return COMPONENTS[type];
}
