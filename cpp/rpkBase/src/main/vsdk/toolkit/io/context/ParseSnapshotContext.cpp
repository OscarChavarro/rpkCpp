#include "vsdk/toolkit/io/context/ParseSnapshotContext.h"

ParseSnapshotContext::ParseSnapshotContext():
    currentColor(nullptr),
    currentFaceList(nullptr),
    currentGeometryList(nullptr),
    currentMaterialName(),
    currentNormalList(nullptr),
    currentObjectName(),
    currentPointList(nullptr),
    currentVertexList(nullptr),
    currentVertexName(),
    geometries(nullptr),
    geometryStackHeadIndex(0),
    inComplex(false),
    inSurface(false),
    materials(nullptr),
    monochrome(false),
    readerContext(nullptr),
    transformContext(nullptr)
{
}
