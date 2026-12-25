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
    /// BORROW: scene builder of the caller of `MgfReader::read`; must outlive the read; never
    /// deleted here.
    MgfSceneBuilder *sceneBuilderRef;
    String currentObjectName;
    BOOLEAN inSurface;
    BOOLEAN inComplex;

  public:
    /// BORROW: `inSceneBuilderRef`: scene builder of the caller of `MgfReader::read`; must outlive
    /// the read; never deleted here.
    explicit _MgfGeometryAssembly(MgfSceneBuilder *inSceneBuilderRef);

    // Receives the vertices, faces, surfaces and objects read (not owned)
    /// BORROW (return): scene builder of the caller of `MgfReader::read`; never deleted here.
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
