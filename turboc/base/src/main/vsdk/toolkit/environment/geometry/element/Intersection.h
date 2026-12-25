#ifndef __INTERSECTION__
#define __INTERSECTION__

#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
class Intersection
{
private:
    double t;
    Vector3Dd point;
    Vector3Dd normal;

public:
    inline Intersection() : t(0.0), point(0, 0, 0), normal(0, 0, 0) {}
    inline Intersection(double t, const Vector3Dd& point, const Vector3Dd& normal)
        : t(t), point(point), normal(normal) {}

    double getT() const { return t; }
    void setT(double value) { t = value; }
    const Vector3Dd &getPoint() const { return point; }
    void setPoint(const Vector3Dd &value) { point = value; }
    const Vector3Dd &getNormal() const { return normal; }
    void setNormal(const Vector3Dd &value) { normal = value; }
};

#endif
