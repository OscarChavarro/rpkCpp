/**
Scratch renderer routines. Used for handling intra-cluster visibility
with a Z-buffer visibility algorithm in software
*/

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "vsdk/toolkit/galerkin/processing/ClusterTraversalStrategy.h"
#include "vsdk/toolkit/galerkin/processing/ScratchVisibilityStrategy.h"
#include "vsdk/toolkit/galerkin/processing/visitors/ScratchRendererVisitor.h"

/**
Axis aligned bounds of a transformed bounding box, enlarged by epsilon times
its extent on each axis
*/
void
ScratchVisibilityStrategy::transformBoundingBox(
    const AxisAlignedBoundingBox &sourceBoundingBox,
    const Matrix4x4d &transform,
    AxisAlignedBoundingBox *transformedBoundingBox,
    double epsilon)
{
    if ( transformedBoundingBox == nullptr ) {
        return;
    }

    Vector3Dd corners[8];
    sourceBoundingBox.corners(corners);

    *transformedBoundingBox = AxisAlignedBoundingBox::empty();
    for ( int i = 0; i < 8; i++ ) {
        // The corners are points: the translation applies too, as in the
        // TRANSFORM_POINT_3D of RenderPark's BoundsTransform
        corners[i] = transform.multiply(corners[i]);
        *transformedBoundingBox = transformedBoundingBox->expandedBy(corners[i]);
    }

    const double xDelta = transformedBoundingBox->extent(0) * epsilon;
    const double yDelta = transformedBoundingBox->extent(1) * epsilon;
    const double zDelta = transformedBoundingBox->extent(2) * epsilon;
    Vector3Dd minPoint = transformedBoundingBox->getMin();
    Vector3Dd maxPoint = transformedBoundingBox->getMax();
    minPoint = minPoint.withX(minPoint.x() - (xDelta));
    minPoint = minPoint.withY(minPoint.y() - (yDelta));
    minPoint = minPoint.withZ(minPoint.z() - (zDelta));
    maxPoint = maxPoint.withX(maxPoint.x() + (xDelta));
    maxPoint = maxPoint.withY(maxPoint.y() + (yDelta));
    maxPoint = maxPoint.withZ(maxPoint.z() + (zDelta));

    *transformedBoundingBox = AxisAlignedBoundingBox::empty().expandedBy(minPoint).expandedBy(maxPoint);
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
Create a scratch software renderer for various operations on clusters
*/
void
ScratchVisibilityStrategy::scratchInit(GalerkinState *galerkinState) {
    galerkinState->scratchVisibilityWorkspace = new ScratchVisibilityWorkspace(galerkinState->scratchFrameBufferSize);
}

/**
Terminates scratch rendering
*/
void
ScratchVisibilityStrategy::scratchTerminate(GalerkinState *galerkinState) {
    if ( galerkinState->scratchVisibilityWorkspace != nullptr ) {
        delete galerkinState->scratchVisibilityWorkspace;
        galerkinState->scratchVisibilityWorkspace = nullptr;
    }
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
    GalerkinElement *cluster,
    Vector3Dd eye,
    ScratchVisibilityWorkspace *scratchWorkspace,
    GalerkinState *galerkinState,
    double epsilon)
{
    AxisAlignedBoundingBox &boundingBox = scratchWorkspace->getBounds();

    if ( scratchWorkspace->holdsRendering(cluster, eye) ) {
        return boundingBox;
    }

    // Cache previously rendered cluster and eye point in order to
    // avoid re-rendering the same situation next time
    scratchWorkspace->setRendering(cluster, eye);

    const Vector3Dd center = cluster->midPoint();
    Vector3Dd up = {0.0, 0.0, 1.0};
    Vector3Dd viewDirection;

    viewDirection = center.subtract(eye);
    viewDirection = viewDirection.normalized(epsilon);
    if ( java::Math::abs(up.dotProduct(viewDirection)) > 1.0 - epsilon ) {
        up = Vector3Dd(0.0, 1.0, 0.0);
    }

    const Matrix4x4d lookAt = lookAtMatrix(eye, center, up, epsilon);

    transformBoundingBox(cluster->getGeometry()->getBoundingBox(), lookAt, &boundingBox, epsilon);

    ScratchVisibilityBuffer &scratch = scratchWorkspace->getBuffer();
    const Matrix4x4d projection = projectionMatrixFromBoundingBox(boundingBox);
    scratch.setTransform(projection.multiply(lookAt));

    // Choose a viewport based on the smallest surface element in the cluster.
    int viewportSize = static_cast<int>((boundingBox.extent(0) * boundingBox.extent(1)) / cluster->getMinimumArea());
    if ( viewportSize < 32 ) {
        viewportSize = 32;
    }
    if ( viewportSize > scratch.getWidth() ) {
        viewportSize = scratch.getWidth();
    }
    scratch.setViewport(0, 0, viewportSize, viewportSize);
    scratch.clear();

    ScratchRendererVisitor leafVisitor(eye, scratch);
    ClusterTraversalStrategy::traverseAllLeafElements(&leafVisitor, cluster, galerkinState, epsilon);

    return boundingBox;
}

/**
After rendering element pointers in the scratch frame buffer, this routine
computes the average radiance of the virtual screen
*/
ColorRgb
ScratchVisibilityStrategy::scratchRadiance(const ScratchVisibilityWorkspace *scratchWorkspace, const GalerkinState *galerkinState) {
    double rad[3] = {0.0, 0.0, 0.0};

    const ScratchVisibilityBuffer &scratch = scratchWorkspace->getBuffer();
    const RasterRectangle2D &viewport = scratch.getViewport();

    int nonBackground = 0;
    for ( int y = viewport.getMinY(); y <= viewport.getMaxY(); y++ ) {
        for ( int x = viewport.getMinX(); x <= viewport.getMaxX(); x++ ) {
            const GalerkinElement *element = scratch.getSample(x, y);
            if ( element != nullptr ) {
                if ( galerkinState->galerkinIterationMethod == GalerkinIterationMethod::GAUSS_SEIDEL ||
                     galerkinState->isJacobi() ) {
                    rad[0] += element->getRadiance()[0].getR();
                    rad[1] += element->getRadiance()[0].getG();
                    rad[2] += element->getRadiance()[0].getB();
                } else {
                    rad[0] += element->getUnShotRadiance()[0].getR();
                    rad[1] += element->getUnShotRadiance()[0].getG();
                    rad[2] += element->getUnShotRadiance()[0].getB();
                }
                nonBackground++;
            }
        }
    }
    if ( nonBackground > 0 ) {
        const double scale = 1.0 / static_cast<double>(scratch.getViewportWidth() * scratch.getViewportHeight());
        rad[0] *= scale;
        rad[1] *= scale;
        rad[2] *= scale;
    }
    return ColorRgb(rad[0], rad[1], rad[2]);
}

/** Computes the number of covered samples in the scratch viewport. */
int
ScratchVisibilityStrategy::scratchNonBackgroundPixels(const ScratchVisibilityWorkspace *scratchWorkspace) {
    const ScratchVisibilityBuffer &scratch = scratchWorkspace->getBuffer();
    const RasterRectangle2D &viewport = scratch.getViewport();
    int nonBackground = 0;

    for ( int y = viewport.getMinY(); y <= viewport.getMaxY(); y++ ) {
        for ( int x = viewport.getMinX(); x <= viewport.getMaxX(); x++ ) {
            if ( scratch.getSample(x, y) != nullptr ) {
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
ScratchVisibilityStrategy::scratchPixelsPerElement(ScratchVisibilityWorkspace *scratchWorkspace, const GalerkinState *galerkinState) {
    const ScratchVisibilityBuffer &scratch = scratchWorkspace->getBuffer();
    const RasterRectangle2D &viewport = scratch.getViewport();

    scratchWorkspace->startCounting();
    // Neighbouring samples mostly show the same element: count runs of equal
    // samples and add each run to its element at once
    const GalerkinElement *runElement = nullptr;
    int runLength = 0;
    for ( int y = viewport.getMinY(); y <= viewport.getMaxY(); y++ ) {
        for ( int x = viewport.getMinX(); x <= viewport.getMaxX(); x++ ) {
            const GalerkinElement *element = scratch.getSample(x, y);
            if ( element == runElement ) {
                runLength++;
            } else {
                addSamples(scratchWorkspace, runElement, runLength, galerkinState);
                runElement = element;
                runLength = 1;
            }
        }
    }
    addSamples(scratchWorkspace, runElement, runLength, galerkinState);
}

/** Adds the samples of a run showing the element (none for the background) */
void
ScratchVisibilityStrategy::addSamples(
    ScratchVisibilityWorkspace *scratchWorkspace,
    const GalerkinElement *element,
    int samples,
    const GalerkinState *galerkinState)
{
    if ( element == nullptr || samples == 0 ) {
        return;
    }
    // Cluster leaves are the same top-level elements bound to the scene faces.
    GalerkinElement *topLevel = galerkinState->topLevelElement(element->getPatch());
    scratchWorkspace->addSamples(topLevel, topLevel->getId(), samples);
}

/** Area of the virtual screen that one sample of the last rendering covers */
double
ScratchVisibilityStrategy::scratchPixelArea(const AxisAlignedBoundingBox &boundingBox, const ScratchVisibilityWorkspace *scratchWorkspace) {
    const ScratchVisibilityBuffer &scratch = scratchWorkspace->getBuffer();
    return boundingBox.extent(0) * boundingBox.extent(1) /
        static_cast<double>(scratch.getViewportWidth() * scratch.getViewportHeight());
}
