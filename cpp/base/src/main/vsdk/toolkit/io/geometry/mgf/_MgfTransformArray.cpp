#include "vsdk/toolkit/io/geometry/mgf/_MgfTransformArray.h"

_MgfTransformArray::_MgfTransformArray(int inStartingInputId, int inStartingLineNumber):
    startingInputId(inStartingInputId),
    startingLineNumber(inStartingLineNumber),
    numberOfDimensions(0),
    dimensions()
{
}

int
_MgfTransformArray::getStartingInputId() const {
    return startingInputId;
}

int
_MgfTransformArray::getStartingLineNumber() const {
    return startingLineNumber;
}

void
_MgfTransformArray::addDimension(short size) {
    dimensions[numberOfDimensions++].start(size);
}

int
_MgfTransformArray::getNumberOfDimensions() const {
    return numberOfDimensions;
}

_MgfTransformArrayDimension &
_MgfTransformArray::getDimension(int index) {
    return dimensions[index];
}

const _MgfTransformArrayDimension &
_MgfTransformArray::getDimension(int index) const {
    return dimensions[index];
}
