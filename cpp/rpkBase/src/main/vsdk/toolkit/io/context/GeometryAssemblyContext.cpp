#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/io/context/GeometryAssemblyContext.h"

GeometryAssemblyContext::GeometryAssemblyContext():
    currentVertexName(),
    geometryStackHeadIndex(0),
    geometryStack(),
    currentPointList(nullptr),
    currentNormalList(nullptr),
    currentVertexList(nullptr),
    currentFaceList(nullptr),
    currentGeometryList(nullptr),
    currentObjectName(),
    inSurface(false),
    inComplex(false),
    allGeometries(new java::ArrayList<RpkGeometry *>()),
    geometries(nullptr)
{
}

GeometryAssemblyContext::~GeometryAssemblyContext() {
    if ( allGeometries != nullptr ) {
        allGeometries->dispose();
        delete allGeometries;
        allGeometries = nullptr;
    }
}
