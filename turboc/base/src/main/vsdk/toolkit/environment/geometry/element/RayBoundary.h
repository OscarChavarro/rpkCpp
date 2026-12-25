#ifndef __RAY_BOUNDARY__
#define __RAY_BOUNDARY__

#include "vsdk/toolkit/common/VSDK.h"

#include "vsdk/toolkit/environment/geometry/element/RayInstancePath.h"
class Geometry;

// Mathematical provenance only. Scene resolves appearance from the borrowed leaf.
class RayBoundary {
private:
    double t;
    /// BORROW: geometry of the scene that was hit; valid while the scene lives; never deleted here.
    const Geometry* geometryRef;
    BOOLEAN normalReversed;
    // Face/element within the leaf geometry, or -1 when not applicable.
    long surfaceIndex;
private:
    // Ordered from the leaf instance outward. Values are snapshots, identities borrowed.
    RayInstancePath path;
public:
    RayInstancePath& getProvenance();
    const RayInstancePath& getProvenance() const;
    BOOLEAN appendInstance(const RayInstanceStep& step);
    long getInstanceCount() const;
    BOOLEAN getInstance(long index, RayInstanceStep& result) const;
    void clearInstances();

    RayBoundary();
    RayBoundary(const RayBoundary& other);
    RayBoundary& operator=(const RayBoundary& other);
    ~RayBoundary();
    /// BORROW: `geometryRef`: kept in attribute `geometryRef` (see its owner); never deleted here.
    RayBoundary(double t, const Geometry* geometryRef, BOOLEAN normalReversed = FALSE,
        long surfaceIndex = -1);

    double getT() const { return t; }
    void setT(double value) { t = value; }
    /// BORROW (return): attribute `geometryRef`; never deleted by the caller.
    const Geometry *getGeometry() const { return geometryRef; }
    /// BORROW: `valueRef`: kept in attribute `geometryRef` (see its owner); never deleted here.
    void setGeometry(const Geometry *valueRef) { geometryRef = valueRef; }
    BOOLEAN isNormalReversed() const { return normalReversed; }
    void setNormalReversed(BOOLEAN value) { normalReversed = value; }
    long getSurfaceIndex() const { return surfaceIndex; }
    void setSurfaceIndex(long value) { surfaceIndex = value; }
};

#endif
