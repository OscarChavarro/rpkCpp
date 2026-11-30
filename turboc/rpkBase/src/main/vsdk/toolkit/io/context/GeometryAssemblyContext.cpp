#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/io/context/GeometryAssemblyContext.h"

GeometryAssemblyContext::GeometryAssemblyContext():
    currentVertexName(),
    geometryStackHeadIndex(0),
    geometryStack(),
    currentPointList(NULL),
    currentNormalList(NULL),
    currentVertexList(NULL),
    currentFaceList(NULL),
    currentGeometryList(NULL),
    currentObjectName(),
    inSurface(false),
    inComplex(false),
    allGeometries(new ArrayList<RpkGeometry *>()),
    geometries(NULL)
{
}

GeometryAssemblyContext::~GeometryAssemblyContext() {
    if ( allGeometries != NULL ) {
        allGeometries->dispose();
        delete allGeometries;
        allGeometries = NULL;
    }
}
