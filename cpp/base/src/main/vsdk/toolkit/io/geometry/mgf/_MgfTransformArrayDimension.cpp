#include <cstdio>
#include <cstring>

#include "vsdk/toolkit/io/geometry/mgf/_MgfTransformArrayDimension.h"

_MgfTransformArrayDimension::_MgfTransformArrayDimension():
    counter(0),
    size(0),
    counterText()
{
    std::strcpy(counterText, "0");
}

void
_MgfTransformArrayDimension::start(short inSize) {
    std::strcpy(counterText, "0");
    counter = 0;
    size = inSize;
}

bool
_MgfTransformArrayDimension::advance() {
    return ++counter < size;
}

void
_MgfTransformArrayDimension::restart() {
    std::strcpy(counterText, "0");
    counter = 0;
}

void
_MgfTransformArrayDimension::updateCounterText() {
    std::snprintf(counterText, COUNTER_TEXT_SIZE, "%d", counter);
}

const char *
_MgfTransformArrayDimension::getCounterText() const {
    return counterText;
}
