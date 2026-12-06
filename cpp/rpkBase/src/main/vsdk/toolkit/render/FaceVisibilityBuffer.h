#ifndef __FACE_VISIBILITY_BUFFER__
#define __FACE_VISIBILITY_BUFFER__

#include "vsdk/toolkit/render/raster/polygonScanConverter/PolygonVisibilityBuffer.h"

/** A visible face in the scene's current face table. The default is background. */
class FaceIndexSample {
  private:
    int index;

  public:
    explicit FaceIndexSample(int faceIndex = -1);

    bool isBackground() const;
    int getIndex() const;
};

inline
FaceIndexSample::FaceIndexSample(int faceIndex) : index(faceIndex) {
}

inline bool
FaceIndexSample::isBackground() const {
    return index < 0;
}

inline int
FaceIndexSample::getIndex() const {
    return index;
}

// Instantiated once, in FaceVisibilityBuffer.cpp
extern template class PolygonVisibilityBuffer<FaceIndexSample>;
using FaceVisibilityBuffer = PolygonVisibilityBuffer<FaceIndexSample>;

#endif
