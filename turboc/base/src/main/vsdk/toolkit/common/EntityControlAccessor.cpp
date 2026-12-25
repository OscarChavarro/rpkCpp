
#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Double.h"
#include "java/lang/Float.h"
#include "java/lang/Integer.h"
#include "java/lang/Long.h"
#include "vsdk/toolkit/common/Entity.h"
#include "vsdk/toolkit/common/EntityControlAccessor.h"
#include <limits.h>

BOOLEAN
EntityControlAccessor::isInstance(const Entity &entity, const Class &type)
{
    return entity.instanceOf(type);
}

BOOLEAN
EntityControlValue::parse(const String &text, double *outValueRef)
{
    return Double::parseDouble(text, outValueRef);
}

String
EntityControlValue::toString(double value)
{
    return Double::toString(value);
}

BOOLEAN
EntityControlValue::parse(const String &text, float *outValueRef)
{
    return Float::parseFloat(text, outValueRef);
}

String
EntityControlValue::toString(float value)
{
    return Float::toString(value);
}

BOOLEAN
EntityControlValue::parse(const String &text, int *outValueRef)
{
    return Integer::parseInt(text, outValueRef);
}

String
EntityControlValue::toString(int value)
{
    return String::valueOf(value);
}

#ifdef VSDK_HAS_LONG_LONG
BOOLEAN
EntityControlValue::parse(const String &text, long long *outValueRef)
{
    return Long::parseLong(text, outValueRef);
}

String
EntityControlValue::toString(long long value)
{
    return String::valueOf(value);
}
#endif

BOOLEAN
EntityControlValue::parse(const String &text, long *outValueRef)
{
    long long value = 0;
    if ( !Long::parseLong(text, &value) ||
         value < LONG_MIN ||
         value > LONG_MAX ) {
        return FALSE;
    }
    *outValueRef = ((long)(value));
    return TRUE;
}

String
EntityControlValue::toString(long value)
{
    return String::valueOf(value);
}
