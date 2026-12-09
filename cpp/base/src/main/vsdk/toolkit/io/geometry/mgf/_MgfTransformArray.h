#ifndef __MGF_TRANSFORM_ARRAY__
#define __MGF_TRANSFORM_ARRAY__

#include "vsdk/toolkit/io/geometry/mgf/_MgfTransformArrayDimension.h"

/**
The arrays "-a n" of an "xf" entity, and where the array body starts: the
input (_MgfInput id) and the line number of its "xf" line
*/
class _MgfTransformArray {
  public:
    static constexpr int TRANSFORM_MAXIMUM_DIMENSIONS = 8;

  private:
    int startingInputId;
    int startingLineNumber;
    int numberOfDimensions;
    _MgfTransformArrayDimension dimensions[TRANSFORM_MAXIMUM_DIMENSIONS];

  public:
    _MgfTransformArray(int inStartingInputId, int inStartingLineNumber);

    int getStartingInputId() const;
    int getStartingLineNumber() const;

    // Adds a dimension of the given size, its counter at 0; at most
    // TRANSFORM_MAXIMUM_DIMENSIONS
    void addDimension(short size);
    int getNumberOfDimensions() const;
    _MgfTransformArrayDimension &getDimension(int index);
    const _MgfTransformArrayDimension &getDimension(int index) const;
};

#endif
