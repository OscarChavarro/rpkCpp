#ifndef __MGF_GEOMETRY_ASSEMBLY__
#define __MGF_GEOMETRY_ASSEMBLY__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfSceneBuilder.h"

/**
Where the geometry read goes: the scene builder, and the surface and object
being built
*/
class _MgfGeometryAssembly {
  private:
    MgfSceneBuilder *sceneBuilder;
    String currentObjectName;
    BOOLEAN inSurface;
    BOOLEAN inComplex;

  public:
    explicit _MgfGeometryAssembly(MgfSceneBuilder *inSceneBuilder);

    // Receives the vertices, faces, surfaces and objects read (not owned)
    MgfSceneBuilder *getSceneBuilder() const;

    // The name given to the surface being built; empty when there is none
    const String &getCurrentObjectName() const;
    void setCurrentObjectName(const String &name);

    // A surface is open in the scene builder
    BOOLEAN isInSurface() const;
    void setInSurface(BOOLEAN value);

    // The faces of a primitive are being given
    BOOLEAN isInComplex() const;
    void setInComplex(BOOLEAN value);
};

#endif
