/**
Scratch renderer routines. Used for handling intra-cluster visibility
with a Z-buffer visibility algorithm in software
*/

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/clustering/ClusterTraversalStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/clustering/ScratchVisibilityStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/clustering/ScratchRenderer.h"

/**
Axis aligned bounds of a transformed bounding box, enlarged by epsilon times
its extent on each axis
*/
void
ScratchVisibilityStrategy::transformBoundingBox(
    const AxisAlignedBoundingBox &sourceBoundingBox,
    const Matrix4x4d &transform,
    AxisAlignedBoundingBox *transformedBoundingBoxRef,
    double epsilon)
{
    if ( transformedBoundingBoxRef == NULL ) {
        return;
    }

    Vector3Dd corners[8];
    sourceBoundingBox.corners(corners);

    *transformedBoundingBoxRef = AxisAlignedBoundingBox::empty();
    for ( int i = 0; i < 8; i++ ) {
        // The corners are points: the translation applies too, as in the
        // TRANSFORM_POINT_3D of RenderPark's BoundsTransform
        corners[i] = transform.multiply(corners[i]);
        *transformedBoundingBoxRef = transformedBoundingBoxRef->expandedBy(corners[i]);
    }

    const double xDelta = transformedBoundingBoxRef->extent(0) * epsilon;
    const double yDelta = transformedBoundingBoxRef->extent(1) * epsilon;
    const double zDelta = transformedBoundingBoxRef->extent(2) * epsilon;
    Vector3Dd minPoint = transformedBoundingBoxRef->getMin();
    Vector3Dd maxPoint = transformedBoundingBoxRef->getMax();
    minPoint = minPoint.withX(minPoint.x() - (xDelta));
    minPoint = minPoint.withY(minPoint.y() - (yDelta));
    minPoint = minPoint.withZ(minPoint.z() - (zDelta));
    maxPoint = maxPoint.withX(maxPoint.x() + (xDelta));
    maxPoint = maxPoint.withY(maxPoint.y() + (yDelta));
    maxPoint = maxPoint.withZ(maxPoint.z() + (zDelta));

    *transformedBoundingBoxRef = AxisAlignedBoundingBox::empty().expandedBy(minPoint).expandedBy(maxPoint);
}

/**
Transforms the eye point to the origin and rotates so that the centre lies
on the negative Z axis and the up direction on the positive Y axis (Y up,
X right, Z towards the viewer)
*/
Matrix4x4d
ScratchVisibilityStrategy::lookAtMatrix(const Vector3Dd &eye, const Vector3Dd &centre, const Vector3Dd &up, double epsilon) {
    const Vector3Dd Z = eye.subtract(centre).normalized(epsilon); // Z positions towards viewer
    const Vector3Dd X = up.crossProduct(Z).normalized(epsilon); // X positions right
    const Vector3Dd Y = Z.crossProduct(X); // Y positions up
    const double orientation[4][4] = {
        {X.x(), X.y(), X.z(), 0.0},
        {Y.x(), Y.y(), Y.z(), 0.0},
        {Z.x(), Z.y(), Z.z(), 0.0},
        {0.0, 0.0, 0.0, 1.0}
    };
    // Translate the eye to the origin, then orient
    return Matrix4x4d(orientation).multiply(Matrix4x4d().translation(eye.multiply(-1.0)));
}

/**
Orthogonal projection of a bounding box in eye coordinates (eye looking down -Z)
*/
Matrix4x4d
ScratchVisibilityStrategy::projectionMatrixFromBoundingBox(const AxisAlignedBoundingBox &boundingBox) {
    return Matrix4x4d().orthogonalProjection(
        boundingBox.getMin().x(),
        boundingBox.getMax().x(),
        boundingBox.getMin().y(),
        boundingBox.getMax().y(),
        -boundingBox.getMax().z(),
        -boundingBox.getMin().z()
    );
}

/**
Create a scratch software renderer for various operations on clusters; it
replaces the one of the state, if any
*/
void
ScratchVisibilityStrategy::scratchInit(GalerkinState *galerkinStateRef) {
    scratchTerminate(galerkinStateRef);
    galerkinStateRef->setScratchVisibilityWorkspace(new ScratchVisibilityWorkspace(galerkinStateRef->getScratchFrameBufferSize()));
}

/**
Terminates scratch rendering
*/
void
ScratchVisibilityStrategy::scratchTerminate(GalerkinState *galerkinStateRef) {
    galerkinStateRef->deleteScratchVisibilityWorkspace();
}

/**
Sets up an orthographic projection of the cluster as
seen from the eye. Renders the element pointers to the elements
in cluster in the scratch frame buffer of the workspace and returns the bounding
box containing the size of the virtual screen. The cluster nicely fits
into the virtual screen
*/
AxisAlignedBoundingBox
ScratchVisibilityStrategy::scratchRenderElements(
    GalerkinElement *clusterRef,
    Vector3Dd eye,
    ScratchVisibilityWorkspace *scratchWorkspaceRef,
    GalerkinState *galerkinStateRef,
    double epsilon)
{
    AxisAlignedBoundingBox &boundingBox = scratchWorkspaceRef->getBounds();

    if ( scratchWorkspaceRef->holdsRendering(clusterRef, eye) ) {
        return boundingBox;
    }

    // Cache previously rendered cluster and eye point in order to
    // avoid re-rendering the same situation next time
    scratchWorkspaceRef->setRendering(clusterRef, eye);

    const Vector3Dd center = clusterRef->midPoint();
    Vector3Dd up(0.0, 0.0, 1.0);
    Vector3Dd viewDirection;

    viewDirection = center.subtract(eye);
    viewDirection = viewDirection.normalized(epsilon);
    if ( Math::abs(up.dotProduct(viewDirection)) > 1.0 - epsilon ) {
        up = Vector3Dd(0.0, 1.0, 0.0);
    }

    const Matrix4x4d lookAt = lookAtMatrix(eye, center, up, epsilon);

    transformBoundingBox(clusterRef->getClusterBounds(), lookAt, &boundingBox, epsilon);

    ScratchVisibilityBuffer &scratch = scratchWorkspaceRef->getBuffer();
    const Matrix4x4d projection = projectionMatrixFromBoundingBox(boundingBox);
    scratch.setTransform(projection.multiply(lookAt));

    // Choose a viewport based on the smallest surface element in the cluster.
    int viewportSize = ((int)((boundingBox.extent(0) * boundingBox.extent(1)) / clusterRef->getMinimumArea()));
    if ( viewportSize < 32 ) {
        viewportSize = 32;
    }
    if ( viewportSize > scratch.getWidth() ) {
        viewportSize = scratch.getWidth();
    }
    scratch.setViewport(0, 0, viewportSize, viewportSize);
    scratch.clear();

    ScratchRenderer leafOperation(eye, scratch);
    ClusterTraversalStrategy::traverseAllLeafElements(&leafOperation, clusterRef, galerkinStateRef, epsilon);

    return boundingBox;
}

/**
After rendering element pointers in the scratch frame buffer, this routine
computes the average radiance of the virtual screen
*/
ColorRgb
ScratchVisibilityStrategy::scratchRadiance(const ScratchVisibilityWorkspace *scratchWorkspaceRef, const GalerkinState *galerkinStateRef) {
    double rad[3] = {0.0, 0.0, 0.0};

    const ScratchVisibilityBuffer &scratch = scratchWorkspaceRef->getBuffer();
    const RasterRectangle2D &viewport = scratch.getViewport();

    int nonBackground = 0;
    for ( int y = viewport.getMinY(); y <= viewport.getMaxY(); y++ ) {
        for ( int x = viewport.getMinX(); x <= viewport.getMaxX(); x++ ) {
            /// BORROW: result of `PolygonVisibilityBuffer::getSample`; valid in this function;
            /// never deleted here.
            const GalerkinElement *elementRef = scratch.getSample(x, y);
            if ( elementRef != NULL ) {
                if ( galerkinStateRef->getGalerkinIterationMethod() == GAUSS_SEIDEL ||
                     galerkinStateRef->isJacobi() ) {
                    rad[0] += elementRef->getRadiance()[0].getR();
                    rad[1] += elementRef->getRadiance()[0].getG();
                    rad[2] += elementRef->getRadiance()[0].getB();
                } else {
                    rad[0] += elementRef->getUnShotRadiance()[0].getR();
                    rad[1] += elementRef->getUnShotRadiance()[0].getG();
                    rad[2] += elementRef->getUnShotRadiance()[0].getB();
                }
                nonBackground++;
            }
        }
    }
    if ( nonBackground > 0 ) {
        const double scale = 1.0 / ((double)(scratch.getViewportWidth() * scratch.getViewportHeight()));
        rad[0] *= scale;
        rad[1] *= scale;
        rad[2] *= scale;
    }
    return ColorRgb(rad[0], rad[1], rad[2]);
}

/** Computes the number of covered samples in the scratch viewport. */
int
ScratchVisibilityStrategy::scratchNonBackgroundPixels(const ScratchVisibilityWorkspace *scratchWorkspaceRef) {
    const ScratchVisibilityBuffer &scratch = scratchWorkspaceRef->getBuffer();
    const RasterRectangle2D &viewport = scratch.getViewport();
    int nonBackground = 0;

    for ( int y = viewport.getMinY(); y <= viewport.getMaxY(); y++ ) {
        for ( int x = viewport.getMinX(); x <= viewport.getMaxX(); x++ ) {
            if ( scratch.getSample(x, y) != NULL ) {
                nonBackground++;
            }
        }
    }
    return nonBackground;
}

/**
Counts, in the workspace, the samples covered by each of the solver's
top-level surface elements in the last rendering
*/
void
ScratchVisibilityStrategy::scratchPixelsPerElement(ScratchVisibilityWorkspace *scratchWorkspaceRef, const GalerkinState *galerkinStateRef) {
    const ScratchVisibilityBuffer &scratch = scratchWorkspaceRef->getBuffer();
    const RasterRectangle2D &viewport = scratch.getViewport();

    scratchWorkspaceRef->startCounting();
    // Neighbouring samples mostly show the same element: count runs of equal
    // samples and add each run to its element at once
    /// BORROW: `elementRef`; valid in this function; never deleted here.
    const GalerkinElement *runElementRef = NULL;
    int runLength = 0;
    for ( int y = viewport.getMinY(); y <= viewport.getMaxY(); y++ ) {
        for ( int x = viewport.getMinX(); x <= viewport.getMaxX(); x++ ) {
            /// BORROW: result of `PolygonVisibilityBuffer::getSample`; valid in this function;
            /// never deleted here.
            const GalerkinElement *elementRef = scratch.getSample(x, y);
            if ( elementRef == runElementRef ) {
                runLength++;
            } else {
                addSamples(scratchWorkspaceRef, runElementRef, runLength, galerkinStateRef);
                runElementRef = elementRef;
                runLength = 1;
            }
        }
    }
    addSamples(scratchWorkspaceRef, runElementRef, runLength, galerkinStateRef);
}

/** Adds the samples of a run showing the element (none for the background) */
void
ScratchVisibilityStrategy::addSamples(
    ScratchVisibilityWorkspace *scratchWorkspaceRef,
    const GalerkinElement *elementRef,
    int samples,
    const GalerkinState *galerkinStateRef)
{
    if ( elementRef == NULL || samples == 0 ) {
        return;
    }
    // Cluster leaves are the same top-level elements bound to the scene faces.
    /// BORROW: result of `GalerkinState::topLevelElement`; valid in this function; never deleted
    /// here.
    GalerkinElement *topLevelRef = galerkinStateRef->topLevelElement(elementRef->getFaceIndex());
    scratchWorkspaceRef->addSamples(topLevelRef, topLevelRef->getId(), samples);
}

/** Area of the virtual screen that one sample of the last rendering covers */
double
ScratchVisibilityStrategy::scratchPixelArea(const AxisAlignedBoundingBox &boundingBox, const ScratchVisibilityWorkspace *scratchWorkspaceRef) {
    const ScratchVisibilityBuffer &scratch = scratchWorkspaceRef->getBuffer();
    return boundingBox.extent(0) * boundingBox.extent(1) /
        ((double)(scratch.getViewportWidth() * scratch.getViewportHeight()));
}
