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
    static void addSamples(
        ScratchVisibilityWorkspace *scratchWorkspace,
        const GalerkinElement *element,
        int samples,
        const GalerkinState *galerkinState);
    static void transformBoundingBox(const AxisAlignedBoundingBox &sourceBoundingBox, const Matrix4x4d &transform, AxisAlignedBoundingBox *transformedBoundingBox, double epsilon);
    static Matrix4x4d lookAtMatrix(const Vector3Dd &eye, const Vector3Dd &centre, const Vector3Dd &up, double epsilon);
    static Matrix4x4d projectionMatrixFromBoundingBox(const AxisAlignedBoundingBox &boundingBox);

  public:
    static void scratchInit(GalerkinState *galerkinState);
    static void scratchTerminate(GalerkinState *galerkinState);
    static AxisAlignedBoundingBox scratchRenderElements(
        GalerkinElement *cluster, Vector3Dd eye, ScratchVisibilityWorkspace *scratch, GalerkinState *galerkinState, double epsilon);
    static ColorRgb scratchRadiance(const ScratchVisibilityWorkspace *scratch, const GalerkinState *galerkinState);
    static int scratchNonBackgroundPixels(const ScratchVisibilityWorkspace *scratch);
    static void scratchPixelsPerElement(ScratchVisibilityWorkspace *scratch, const GalerkinState *galerkinState);
    static double scratchPixelArea(const AxisAlignedBoundingBox &boundingBox, const ScratchVisibilityWorkspace *scratch);
};

#endif
