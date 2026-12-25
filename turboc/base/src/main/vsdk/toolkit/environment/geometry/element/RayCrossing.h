#ifndef __RAY_CROSSING__
#define __RAY_CROSSING__

#include "vsdk/toolkit/environment/geometry/element/RayCrossingKind.h"
#include "vsdk/toolkit/environment/geometry/element/RayBoundary.h"

class Geometry;
class SceneSolid;
class Material;

// Leaf identity and optional instance/material attribution; pointers are borrowed.
class RayCrossing : public RayBoundary {
public:
    typedef RayCrossingKind::Value Kind;
private:
    Kind kind;
    /// BORROW: body of the scene that was hit; valid while the scene lives; never deleted here.
    const SceneSolid* bodyRef;
    /// BORROW: material of the body that was hit; valid while the scene lives; never deleted here.
    Material* materialRef;

public:
    /// BORROW: `geometryRef`: kept in attribute `geometryRef` (see its owner); never deleted here.
    RayCrossing(double t, const Geometry* geometryRef, Kind kind);

    Kind getKind() const { return kind; }
    void setKind(Kind value) { kind = value; }
    /// BORROW (return): attribute `bodyRef`; never deleted by the caller.
    const SceneSolid *getBody() const { return bodyRef; }
    /// BORROW: `valueRef`: kept in attribute `bodyRef` (see its owner); never deleted here.
    void setBody(const SceneSolid *valueRef) { bodyRef = valueRef; }
    /// BORROW (return): attribute `materialRef`; never deleted by the caller.
    Material *getMaterial() const { return materialRef; }
    /// BORROW: `valueRef`: kept in attribute `materialRef` (see its owner); never deleted here.
    void setMaterial(Material *valueRef) { materialRef = valueRef; }
};

#endif
