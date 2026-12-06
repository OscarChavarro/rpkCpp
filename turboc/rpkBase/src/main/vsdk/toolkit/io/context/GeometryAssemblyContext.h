#ifndef CONSTEXPR
#define CONSTEXPR const
#endif

#ifndef __GEOMETRY_ASSEMBLY_CONTEXT__
#define __GEOMETRY_ASSEMBLY_CONTEXT__

#include "java/lang/String.h"
#include "vsdk/toolkit/io/mgfBuilder/MgfSceneBuilder.h"

class GeometryAssemblyContext {
  public:
    String currentVertexName; // Empty when the current vertex is unnamed
    String currentObjectName; // Empty when there is none
    bool inSurface;
    bool inComplex;

    // Receives the vertices, faces, surfaces and objects read (not owned)
    MgfSceneBuilder *sceneBuilder;

    GeometryAssemblyContext();
};

#endif
