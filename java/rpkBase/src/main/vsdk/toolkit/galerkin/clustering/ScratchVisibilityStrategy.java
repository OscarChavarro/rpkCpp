/**
Scratch renderer routines. Used for handling intra-cluster visibility
with a Z-buffer visibility algorithm in software
*/

package vsdk.toolkit.galerkin.clustering;

import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.galerkin.hierarchicalModel.GalerkinElement;
import vsdk.toolkit.galerkin.configuration.GalerkinIterationMethod;
import vsdk.toolkit.galerkin.hierarchicalModel.GalerkinState;
import vsdk.toolkit.galerkin.hierarchicalModel.ScratchVisibilityWorkspace;
import vsdk.toolkit.render.raster.polygonScanConverter.PolygonVisibilityBuffer;
import vsdk.toolkit.render.raster.polygonScanConverter.RasterRectangle2D;

/**
Every operation works on the scratch workspace it is given, the solver's or a
parallel Jacobi worker's, and reads the solver state only
*/
public class ScratchVisibilityStrategy {
    /**
    Returns the box of the transformed corners of sourceBoundingBox, enlarged by
    epsilon times its extent on each axis (AxisAlignedBoundingBox is an immutable
    value, so the result is returned instead of written through a pointer)
    */
    private static AxisAlignedBoundingBox transformBoundingBox(
        AxisAlignedBoundingBox sourceBoundingBox,
        Matrix4x4d transform,
        double epsilon) {
        Vector3Dd[] corners = new Vector3Dd[8];
        for (int i = 0; i < 8; i++) {
            corners[i] = new Vector3Dd();
        }
        sourceBoundingBox.corners(corners);

        AxisAlignedBoundingBox transformedBoundingBox = AxisAlignedBoundingBox.empty();
        for (int i = 0; i < 8; i++) {
            // The corners are points: the translation applies too, as in the
            // TRANSFORM_POINT_3D of RenderPark's BoundsTransform
            corners[i] = transform.multiply(corners[i]);
            transformedBoundingBox = transformedBoundingBox.expandedBy(corners[i]);
        }

        final double xDelta = transformedBoundingBox.extent(0) * epsilon;
        final double yDelta = transformedBoundingBox.extent(1) * epsilon;
        final double zDelta = transformedBoundingBox.extent(2) * epsilon;
        Vector3Dd minPoint = transformedBoundingBox.getMin();
        Vector3Dd maxPoint = transformedBoundingBox.getMax();
        minPoint = minPoint.withX(minPoint.x() - (xDelta));
        minPoint = minPoint.withY(minPoint.y() - (yDelta));
        minPoint = minPoint.withZ(minPoint.z() - (zDelta));
        maxPoint = maxPoint.withX(maxPoint.x() + (xDelta));
        maxPoint = maxPoint.withY(maxPoint.y() + (yDelta));
        maxPoint = maxPoint.withZ(maxPoint.z() + (zDelta));

        return AxisAlignedBoundingBox.empty().expandedBy(minPoint).expandedBy(maxPoint);
    }

    /**
    Transforms the eye point to the origin and rotates so that the centre lies
    on the negative Z axis and the up direction on the positive Y axis (Y up,
    X right, Z towards the viewer)
    */
    private static Matrix4x4d lookAtMatrix(Vector3Dd eye, Vector3Dd centre, Vector3Dd up, double epsilon) {
        final Vector3Dd Z = eye.subtract(centre).normalized(epsilon); // Z positions towards viewer
        final Vector3Dd X = up.crossProduct(Z).normalized(epsilon); // X positions right
        final Vector3Dd Y = Z.crossProduct(X); // Y positions up
        final double[][] orientation = {
            {X.x(), X.y(), X.z(), 0.0},
            {Y.x(), Y.y(), Y.z(), 0.0},
            {Z.x(), Z.y(), Z.z(), 0.0},
            {0.0, 0.0, 0.0, 1.0}
        };
        // Translate the eye to the origin, then orient
        return new Matrix4x4d(orientation).multiply(new Matrix4x4d().translation(eye.multiply(-1.0)));
    }

    /**
    Orthogonal projection of a bounding box in eye coordinates (eye looking down -Z)
    */
    private static Matrix4x4d projectionMatrixFromBoundingBox(AxisAlignedBoundingBox boundingBox) {
        return new Matrix4x4d().orthogonalProjection(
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
    public static void scratchInit(GalerkinState galerkinState) {
        galerkinState.scratchVisibilityWorkspace = new ScratchVisibilityWorkspace(galerkinState.scratchFrameBufferSize);
    }

    /**
Terminates scratch rendering
*/
    public static void scratchTerminate(GalerkinState galerkinState) {
        if ( galerkinState.scratchVisibilityWorkspace != null ) {
            galerkinState.scratchVisibilityWorkspace = null;
        }
    }

    /**
Sets up an orthographic projection of the cluster as
seen from the eye. Renders the element pointers to the elements
in cluster in the scratch frame buffer of the workspace and returns the bounding
box containing the size of the virtual screen. The cluster nicely fits
into the virtual screen.
Java adaptation: the C++ port returns a copy of the bounding box; here it is
the workspace's own, valid until the workspace renders again
*/
    public static AxisAlignedBoundingBox scratchRenderElements(
        GalerkinElement cluster,
        Vector3Dd eye,
        ScratchVisibilityWorkspace scratchWorkspace,
        GalerkinState galerkinState,
        double epsilon)
    {
        AxisAlignedBoundingBox boundingBox = scratchWorkspace.getBounds();

        if ( scratchWorkspace.holdsRendering(cluster, eye) ) {
            return boundingBox;
        }

        // Cache previously rendered cluster and eye point in order to
        // avoid re-rendering the same situation next time
        scratchWorkspace.setRendering(cluster, eye);

        final Vector3Dd center = cluster.midPoint();
        Vector3Dd up = new Vector3Dd(0.0, 0.0, 1.0);
        Vector3Dd viewDirection;

        viewDirection = center.subtract(eye);
        viewDirection = viewDirection.normalized(epsilon);
        if ( Math.abs(up.dotProduct(viewDirection)) > 1.0 - epsilon ) {
            up = new Vector3Dd(0.0, 1.0, 0.0);
        }

        final Matrix4x4d lookAt = lookAtMatrix(eye, center, up, epsilon);

        boundingBox = transformBoundingBox(cluster.getGeometry().getBoundingBox(), lookAt, epsilon);
        scratchWorkspace.setBounds(boundingBox);

        PolygonVisibilityBuffer<GalerkinElement> scratch = scratchWorkspace.getBuffer();
        final Matrix4x4d projection = projectionMatrixFromBoundingBox(boundingBox);
        scratch.setTransform(projection.multiply(lookAt));

        // Choose a viewport based on the smallest surface element in the cluster.
        int viewportSize = (int)((boundingBox.extent(0) * boundingBox.extent(1)) / cluster.getMinimumArea());
        if ( viewportSize < 32 ) {
            viewportSize = 32;
        }
        if ( viewportSize > scratch.getWidth() ) {
            viewportSize = scratch.getWidth();
        }
        scratch.setViewport(0, 0, viewportSize, viewportSize);
        scratch.clear();

        ScratchRenderer leafOperation = new ScratchRenderer(eye, scratch);
        ClusterTraversalStrategy.traverseAllLeafElements(leafOperation, cluster, galerkinState, epsilon);

        return boundingBox;
    }

    /**
After rendering element pointers in the scratch frame buffer, this routine
computes the average radiance of the virtual screen
*/
    public static ColorRgb scratchRadiance(ScratchVisibilityWorkspace scratchWorkspace, GalerkinState galerkinState) {
        double[] rad = {0.0, 0.0, 0.0};

        final PolygonVisibilityBuffer<GalerkinElement> scratch = scratchWorkspace.getBuffer();
        final RasterRectangle2D viewport = scratch.getViewport();

        int nonBackground = 0;
        for ( int y = viewport.getMinY(); y <= viewport.getMaxY(); y++ ) {
            for ( int x = viewport.getMinX(); x <= viewport.getMaxX(); x++ ) {
                final GalerkinElement element = scratch.getSample(x, y);
                if ( element != null ) {
                    if ( galerkinState.galerkinIterationMethod == GalerkinIterationMethod.GAUSS_SEIDEL ||
                         galerkinState.isJacobi() ) {
                        rad[0] += element.getRadiance()[0].getR();
                        rad[1] += element.getRadiance()[0].getG();
                        rad[2] += element.getRadiance()[0].getB();
                    } else {
                        rad[0] += element.getUnShotRadiance()[0].getR();
                        rad[1] += element.getUnShotRadiance()[0].getG();
                        rad[2] += element.getUnShotRadiance()[0].getB();
                    }
                    nonBackground++;
                }
            }
        }
        if ( nonBackground > 0 ) {
            final double scale = 1.0 / (double)(scratch.getViewportWidth() * scratch.getViewportHeight());
            rad[0] *= scale;
            rad[1] *= scale;
            rad[2] *= scale;
        }
        return new ColorRgb(rad[0], rad[1], rad[2]);
    }

    /** Computes the number of covered samples in the scratch viewport. */
    public static int scratchNonBackgroundPixels(ScratchVisibilityWorkspace scratchWorkspace) {
        final PolygonVisibilityBuffer<GalerkinElement> scratch = scratchWorkspace.getBuffer();
        final RasterRectangle2D viewport = scratch.getViewport();
        int nonBackground = 0;

        for ( int y = viewport.getMinY(); y <= viewport.getMaxY(); y++ ) {
            for ( int x = viewport.getMinX(); x <= viewport.getMaxX(); x++ ) {
                if ( scratch.getSample(x, y) != null ) {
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
    public static void scratchPixelsPerElement(ScratchVisibilityWorkspace scratchWorkspace, GalerkinState galerkinState) {
        final PolygonVisibilityBuffer<GalerkinElement> scratch = scratchWorkspace.getBuffer();
        final RasterRectangle2D viewport = scratch.getViewport();

        scratchWorkspace.startCounting();
        // Neighbouring samples mostly show the same element: count runs of equal
        // samples and add each run to its element at once
        GalerkinElement runElement = null;
        int runLength = 0;
        for ( int y = viewport.getMinY(); y <= viewport.getMaxY(); y++ ) {
            for ( int x = viewport.getMinX(); x <= viewport.getMaxX(); x++ ) {
                final GalerkinElement element = scratch.getSample(x, y);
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
    private static void addSamples(
        ScratchVisibilityWorkspace scratchWorkspace,
        GalerkinElement element,
        int samples,
        GalerkinState galerkinState)
    {
        if ( element == null || samples == 0 ) {
            return;
        }
        // Cluster leaves are the same top-level elements bound to the scene faces.
        GalerkinElement topLevel = galerkinState.topLevelElement(element.getPatch());
        scratchWorkspace.addSamples(topLevel, topLevel.getId(), samples);
    }

    /** Area of the virtual screen that one sample of the last rendering covers */
    public static double scratchPixelArea(AxisAlignedBoundingBox boundingBox, ScratchVisibilityWorkspace scratchWorkspace) {
        final PolygonVisibilityBuffer<GalerkinElement> scratch = scratchWorkspace.getBuffer();
        return boundingBox.extent(0) * boundingBox.extent(1) /
            (double)(scratch.getViewportWidth() * scratch.getViewportHeight());
    }
}
