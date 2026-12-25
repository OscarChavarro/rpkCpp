#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/material/IndirectIlluminationModel.h"

IndirectIlluminationModel::Value IndirectIlluminationModelUtil::fromCode(int code)
{
    switch ( code ) {
        case 0: return IndirectIlluminationModel::CONSTANT_AMBIENT;
        default: return IndirectIlluminationModel::CONSTANT_AMBIENT;
    }
}

int IndirectIlluminationModelUtil::bit(IndirectIlluminationModel::Value value)
{
    return 1 << ((int)value);
}

const char *IndirectIlluminationModelUtil::name(IndirectIlluminationModel::Value value)
{
    switch ( value ) {
        case IndirectIlluminationModel::CONSTANT_AMBIENT: return "constantAmbient";
        default: return "constantAmbient";
    }
}

BOOLEAN IndirectIlluminationModelUtil::fromName(const char *nameRef, IndirectIlluminationModel::Value &outValue)
{
    if ( nameRef == 0 ) {
        return FALSE;
    }
    for ( int i = 0; i < COUNT; i++ ) {
        IndirectIlluminationModel::Value candidate = fromCode(i);
        if ( strcmp(nameRef, IndirectIlluminationModelUtil::name(candidate)) == 0 ) {
            outValue = candidate;
            return TRUE;
        }
    }
    return FALSE;
}
