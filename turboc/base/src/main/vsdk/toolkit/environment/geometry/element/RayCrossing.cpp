#include "vsdk/toolkit/environment/geometry/element/RayCrossing.h"
RayCrossing::RayCrossing(double t, const Geometry* geometryRef, Kind kind)
    : RayBoundary(t, geometryRef), kind(kind), bodyRef(NULL), materialRef(NULL) {}
