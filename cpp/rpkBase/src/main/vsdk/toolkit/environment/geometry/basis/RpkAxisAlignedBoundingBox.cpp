#include "vsdk/toolkit/environment/geometry/basis/RpkAxisAlignedBoundingBox.h"

RpkAxisAlignedBoundingBox::RpkAxisAlignedBoundingBox(): min(0.0, 0.0, 0.0), max(0.0, 0.0, 0.0)
{
}

/**
Returns true if the bounding box is behind the plane defined by norm and d
see F. Tampieri, "Fast Vertex Radiosity Update", Graphics Gems II, p 303
*/
bool
RpkAxisAlignedBoundingBox::behindPlane(const Vector3Dd &normal, double distance) const {
    const Vector3Dd P(
        normal.x() > 0.0 ? max.x() : min.x(),
        normal.y() > 0.0 ? max.y() : min.y(),
        normal.z() > 0.0 ? max.z() : min.z());

    return normal.dotProduct(P) + distance <= 0.0;
}

void
RpkAxisAlignedBoundingBox::enlargeTinyBit(double epsilon) {
    double Dx = (max.x() - min.x()) * 1e-4;
    double Dy = (max.y() - min.y()) * 1e-4;
    double Dz = (max.z() - min.z()) * 1e-4;
    if ( Dx < epsilon ) {
        Dx = epsilon;
    }
    if ( Dy < epsilon ) {
        Dy = epsilon;
    }
    if ( Dz < epsilon ) {
        Dz = epsilon;
    }
    min = Vector3Dd(min.x() - Dx, min.y() - Dy, min.z() - Dz);
    max = Vector3Dd(max.x() + Dx, max.y() + Dy, max.z() + Dz);
}
