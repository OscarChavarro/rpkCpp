#ifndef __PARSE_SNAPSHOT_CONTEXT__
#define __PARSE_SNAPSHOT_CONTEXT__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/io/context/ColorContext.h"
#include "vsdk/toolkit/io/context/ReaderContext.h"
#include "vsdk/toolkit/io/context/TransformStackContext.h"
#include "vsdk/toolkit/material/RpkMaterial.h"
#include "vsdk/toolkit/skin/RpkGeometry.h"
#include "vsdk/toolkit/environment/geometry/elements/Patch.h"
#include "vsdk/toolkit/environment/geometry/elements/RpkVertex.h"

class ParseSnapshotContext {
  public:
    // Snapshot of MGF parsing state and outputs: non-owning references, and
    // copies of the current names (empty when there is none)
    ColorContext *currentColor;
    ArrayList<Patch *> *currentFaceList;
    ArrayList<RpkGeometry *> *currentGeometryList;
    String currentMaterialName;
    ArrayList<Vector3Dd *> *currentNormalList;
    String currentObjectName;
    ArrayList<Vector3Dd *> *currentPointList;
    ArrayList<RpkVertex *> *currentVertexList;
    String currentVertexName;
    ArrayList<RpkGeometry *> *geometries;
    int geometryStackHeadIndex;
    bool inComplex;
    bool inSurface;
    ArrayList<RpkMaterial *> *materials;
    bool monochrome;
    ReaderContext *readerContext;
    TransformStackContext *transformContext;

    ParseSnapshotContext();
};

#endif
