#ifndef __SHADING_CONTEXT__
#define __SHADING_CONTEXT__

#include "vsdk/toolkit/common/linealAlgebra/CoordinateSystem.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/material/ShadingContextFlag.h"

class RpkMaterial;

/**
Immutable shading input data used by material evaluation.
Phase 1: introduced but not yet wired into BSDF/EDF APIs.
*/
class ShadingContext {
  private:
    const Vector3Dd point;
    const Vector3Dd geometricNormal;
    const Vector3Dd shadingNormal;
    const Vector3Dd texCoord;
    const Vector2Dd uv;
    const CoordinateSystem shadingFrame;
    const RpkMaterial * const material;
    const unsigned int flags;

  public:
    ShadingContext(
        const Vector3Dd &inPoint,
        const Vector3Dd &inGeometricNormal,
        const Vector3Dd &inShadingNormal,
        const Vector3Dd &inTexCoord,
        const Vector2Dd &inUv,
        const CoordinateSystem &inShadingFrame,
        const RpkMaterial *inMaterial,
        unsigned int inFlags);

    const Vector3Dd &getPoint() const;
    const Vector3Dd &getGeometricNormal() const;
    const Vector3Dd &getShadingNormal() const;
    const Vector3Dd &getTexCoord() const;
    const Vector2Dd &getUv() const;
    const CoordinateSystem &getShadingFrame() const;
    const RpkMaterial *getMaterial() const;
    unsigned int getFlags() const;
    bool hasFlag(unsigned int mask) const;
};

inline
ShadingContext::ShadingContext(
        const Vector3Dd &inPoint,
        const Vector3Dd &inGeometricNormal,
        const Vector3Dd &inShadingNormal,
        const Vector3Dd &inTexCoord,
        const Vector2Dd &inUv,
        const CoordinateSystem &inShadingFrame,
        const RpkMaterial *inMaterial,
        unsigned int inFlags) : point(inPoint), geometricNormal(inGeometricNormal), shadingNormal(inShadingNormal), texCoord(inTexCoord), uv(inUv), shadingFrame(inShadingFrame), material(inMaterial), flags(inFlags) {
}

inline const Vector3Dd &
ShadingContext::getPoint() const {
    return point;
}

inline const Vector3Dd &
ShadingContext::getGeometricNormal() const {
    return geometricNormal;
}

inline const Vector3Dd &
ShadingContext::getShadingNormal() const {
    return shadingNormal;
}

inline const Vector3Dd &
ShadingContext::getTexCoord() const {
    return texCoord;
}

inline const Vector2Dd &
ShadingContext::getUv() const {
    return uv;
}

inline const CoordinateSystem &
ShadingContext::getShadingFrame() const {
    return shadingFrame;
}

inline const RpkMaterial *
ShadingContext::getMaterial() const {
    return material;
}

inline unsigned int
ShadingContext::getFlags() const {
    return flags;
}

inline bool
ShadingContext::hasFlag(unsigned int mask) const {
    return (flags & mask) == mask;
}

#endif
