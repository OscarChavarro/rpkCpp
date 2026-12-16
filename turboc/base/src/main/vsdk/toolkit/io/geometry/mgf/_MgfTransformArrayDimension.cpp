#include "vsdk/toolkit/common/VSDK.h"
#include <stdio.h>
#include <string.h>

#include "vsdk/toolkit/io/geometry/mgf/_MgfTransformArrayDimension.h"

_MgfTransformArrayDimension::_MgfTransformArrayDimension():
    counter(0),
    size(0)
{
    strcpy(counterText, "0");
}

void
_MgfTransformArrayDimension::start(short inSize) {
    strcpy(counterText, "0");
    counter = 0;
    size = inSize;
}

BOOLEAN
_MgfTransformArrayDimension::advance() {
    return ++counter < size;
}

void
_MgfTransformArrayDimension::restart() {
    strcpy(counterText, "0");
    counter = 0;
}

void
_MgfTransformArrayDimension::updateCounterText() {
    snprintf(counterText, COUNTER_TEXT_SIZE, "%d", counter);
}

const char *
_MgfTransformArrayDimension::getCounterText() const {
    return counterText;
}
