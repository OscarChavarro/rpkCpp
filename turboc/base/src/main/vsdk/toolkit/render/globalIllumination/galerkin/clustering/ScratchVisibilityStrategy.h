/**
Scratch renderer routines. Used for handling intra-cluster visibility
with a Z-buffer visibility algorithm in software
*/

#ifndef __SCRATCH_VISIBILITY_STRATEGY__
#define __SCRATCH_VISIBILITY_STRATEGY__

#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinState.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/ScratchVisibilityWorkspace.h"

/**
Every operation works on the scratch workspace it is given and reads the
solver state only
*/
class ScratchVisibilityStrategy {
  private:
    /// BORROW: `scratchWorkspaceRef`, `elementRef`, `galerkinStateRef`: valid during the call;
    /// never deleted here.
    static void addSamples(
        ScratchVisibilityWorkspace *scratchWorkspaceRef,
        const GalerkinElement *elementRef,
        int samples,
        const GalerkinState *galerkinStateRef);
    /// BORROW: `transformedBoundingBoxRef`: valid during the call; never deleted here.
    static void transformBoundingBox(const AxisAlignedBoundingBox &sourceBoundingBox, const Matrix4x4d &transform, AxisAlignedBoundingBox *transformedBoundingBoxRef, double epsilon);
    static Matrix4x4d lookAtMatrix(const Vector3Dd &eye, const Vector3Dd &centre, const Vector3Dd &up, double epsilon);
    static Matrix4x4d projectionMatrixFromBoundingBox(const AxisAlignedBoundingBox &boundingBox);

  public:
    /// BORROW: `galerkinStateRef`: valid during the call; never deleted here.
    static void scratchInit(GalerkinState *galerkinStateRef);
    /// BORROW: `galerkinStateRef`: valid during the call; never deleted here.
    static void scratchTerminate(GalerkinState *galerkinStateRef);
    /// ARENA: `clusterRef`: element of the `GalerkinElementTable` of the state; deleted with its
    /// tree by the solver.
    /// BORROW: `scratchRef`, `galerkinStateRef`: valid during the call; never deleted here.
    static AxisAlignedBoundingBox scratchRenderElements(
        GalerkinElement *clusterRef, Vector3Dd eye, ScratchVisibilityWorkspace *scratchRef, GalerkinState *galerkinStateRef, double epsilon);
    /// BORROW: `scratchRef`, `galerkinStateRef`: valid during the call; never deleted here.
    static ColorRgb scratchRadiance(const ScratchVisibilityWorkspace *scratchRef, const GalerkinState *galerkinStateRef);
    /// BORROW: `scratchRef`: valid during the call; never deleted here.
    static int scratchNonBackgroundPixels(const ScratchVisibilityWorkspace *scratchRef);
    /// BORROW: `scratchRef`, `galerkinStateRef`: valid during the call; never deleted here.
    static void scratchPixelsPerElement(ScratchVisibilityWorkspace *scratchRef, const GalerkinState *galerkinStateRef);
    /// BORROW: `scratchRef`: valid during the call; never deleted here.
    static double scratchPixelArea(const AxisAlignedBoundingBox &boundingBox, const ScratchVisibilityWorkspace *scratchRef);
};

#endif
