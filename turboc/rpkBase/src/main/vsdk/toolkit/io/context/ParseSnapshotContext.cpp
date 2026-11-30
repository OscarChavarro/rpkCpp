#include "vsdk/toolkit/io/context/ParseSnapshotContext.h"

ParseSnapshotContext::ParseSnapshotContext():
    currentColor(NULL),
    currentFaceList(NULL),
    currentGeometryList(NULL),
    currentMaterialName(),
    currentNormalList(NULL),
    currentObjectName(),
    currentPointList(NULL),
    currentVertexList(NULL),
    currentVertexName(),
    geometries(NULL),
    geometryStackHeadIndex(0),
    inComplex(false),
    inSurface(false),
    materials(NULL),
    monochrome(false),
    readerContext(NULL),
    transformContext(NULL)
{
}
