#ifndef __MGF_VITRAL_PRIM_TESSELLATOR__
#define __MGF_VITRAL_PRIM_TESSELLATOR__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfBoundaryFaceEmitter.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfReaderState.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfSurfaceNormalModel.h"

/**
Handlers of the MGF surface primitives (`sph`, `cyl`, `cone`, `torus`,
`ring` and `prism`) that build each one as the matching VITRAL geometry
(`Sphere`, `Cone`, `Torus`, `Tube::createWasherLamina` and `Prism`),
export it to a `PolyhedralBoundedSolid` and turn its faces into MGF faces
(see `_MgfBoundaryFaceEmitter`).

The tessellation follows the classic MGF one: 4 * n divisions around each
circle and 2 * n along the meridians of the sphere, for n quarter circle
divisions, quadrilaterals with triangle fans at the poles and apexes, open
cones and cylinders, and the vertex normals of `_MgfSurfaceNormalModel`.
The local frame of each primitive is the one of the classic tessellation
(`_MgfTessellationMath::mgfMakeAxes` on the axis of the primitive), so the
vertices are at the same angles.

VITRAL primitives have positive sizes: an MGF primitive with negative radii
(whose surface faces inwards) is built with the absolute values and its
faces are turned inside out.

The primitives of an emitting material (lights) take the quarter circle
divisions of the lights, the others (reflectors) the ones of the
reflectors. A light tessellated with other divisions than the reflectors
keeps the power it has with those: its faces get a material of their own,
the current one with the emittance scaled by the area of the faces with the
reflectors' divisions over the area of its faces, named after it with
LIGHT_MATERIAL_SUFFIX. With equal divisions nothing changes.
*/
class _MgfVitralPrimitiveTessellator {
  private:
    /// BORROW: string constant; never deleted.
    static const char *const LIGHT_MATERIAL_SUFFIX;

    /// BORROW: `stateRef`: valid during the call; never deleted here.
    static BOOLEAN currentMaterialEmits(const _MgfReaderState *stateRef);
    /// BORROW: `stateRef`: valid during the call; never deleted here.
    static int circleDivisions(const _MgfReaderState *stateRef);
    /// BORROW: `stateRef`: valid during the call; never deleted here.
    static int referenceDivisions(const _MgfReaderState *stateRef);
    /// BORROW: `solidRef`, `referenceRef`, `stateRef`: valid during the call; never deleted here.
    static int emitPrimitive(const _MgfBoundaryFaceEmitter &emitter, PolyhedralBoundedSolid *solidRef, PolyhedralBoundedSolid *referenceRef, const _MgfSurfaceNormalModel &model, _MgfReaderState *stateRef, double epsilon);
    /// BORROW: `stateRef`: valid during the call; never deleted here.
    static int emitCone(const Vector3Dd &bottomCenter, double bottomRadius, const Vector3Dd &topCenter, double topRadius, _MgfReaderState *stateRef, double epsilon);

  public:
    /// BORROW: `stateRef`: valid during the call; never deleted here.
    static int handleSphere(const ArrayList<String> &argumentValues, _MgfReaderState *stateRef);
    /// BORROW: `stateRef`: valid during the call; never deleted here.
    static int handleCylinder(const ArrayList<String> &argumentValues, _MgfReaderState *stateRef);
    /// BORROW: `stateRef`: valid during the call; never deleted here.
    static int handleCone(const ArrayList<String> &argumentValues, _MgfReaderState *stateRef);
    /// BORROW: `stateRef`: valid during the call; never deleted here.
    static int handleTorus(const ArrayList<String> &argumentValues, _MgfReaderState *stateRef);
    /// BORROW: `stateRef`: valid during the call; never deleted here.
    static int handleRing(const ArrayList<String> &argumentValues, _MgfReaderState *stateRef);
    /// BORROW: `stateRef`: valid during the call; never deleted here.
    static int handlePrism(const ArrayList<String> &argumentValues, _MgfReaderState *stateRef);
};

#endif
