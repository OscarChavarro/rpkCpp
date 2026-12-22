/**
Scratch renderer routines. Used for handling intra-cluster visibility
with a Z-buffer visibility algorithm in software
*/
import { ColorRgbMutable } from "../../common/color/ColorRgbMutable";
import { Numeric } from "../../environment/geometry/elements/Numeric";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import { GalerkinElement } from "../hierarchicalModel/GalerkinElement";
import { GalerkinIterationMethod } from "../configuration/GalerkinIterationMethod";
import { GalerkinState } from "../hierarchicalModel/GalerkinState";
import { ScratchRenderer } from "./ScratchRenderer";
import { Matrix4x4d } from "@vitral/base/vsdk/toolkit/common/linealAlgebra/Matrix4x4d";
import { AxisAlignedBoundingBox } from "@vitral/base/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox";
import { ClusterTraversalStrategy } from "./ClusterTraversalStrategy";
import { ScratchVisibilityWorkspace } from "../hierarchicalModel/ScratchVisibilityWorkspace";
import { VSDK } from "@vitral/base/vsdk/toolkit/common/VSDK";

/**
Every operation works on the scratch workspace it is given, the solver's or a
parallel Jacobi worker's, and reads the solver state only
*/
export class ScratchVisibilityStrategy {
  private constructor() {
  }

  /**
  Box around the eight corners of the source box transformed as points, grown
  by epsilon times its extent on each axis. C++ writes the box through its
  pointer argument; the immutable box of the TypeScript port is returned
  */
  private static transformBoundingBox(
    sourceBoundingBox: AxisAlignedBoundingBox,
    transform: Matrix4x4d,
    epsilon: number
  ): AxisAlignedBoundingBox {
    const corners = new Array<Vector3Dd>(8);
    for (let i = 0; i < 8; i++) {
      corners[i] = new Vector3Dd();
    }
    sourceBoundingBox.corners(corners);

    let transformedBoundingBox = AxisAlignedBoundingBox.empty();
    for (let i = 0; i < 8; i++) {
      // The corners are points: the translation applies too, as in the
      // TRANSFORM_POINT_3D of RenderPark's BoundsTransform
      corners[i] = transform.multiply(corners[i]!);
      transformedBoundingBox = transformedBoundingBox.expandedBy(corners[i]!);
    }

    const xDelta = transformedBoundingBox.extent(0) * epsilon;
    const yDelta = transformedBoundingBox.extent(1) * epsilon;
    const zDelta = transformedBoundingBox.extent(2) * epsilon;
    let minPoint = transformedBoundingBox.getMin();
    let maxPoint = transformedBoundingBox.getMax();
    minPoint = minPoint.withX(minPoint.x() - xDelta);
    minPoint = minPoint.withY(minPoint.y() - yDelta);
    minPoint = minPoint.withZ(minPoint.z() - zDelta);
    maxPoint = maxPoint.withX(maxPoint.x() + xDelta);
    maxPoint = maxPoint.withY(maxPoint.y() + yDelta);
    maxPoint = maxPoint.withZ(maxPoint.z() + zDelta);

    return AxisAlignedBoundingBox.empty().expandedBy(minPoint).expandedBy(maxPoint);
  }

  /**
  Transforms the eye point to the origin and rotates so that the centre lies
  on the negative Z axis and the up direction on the positive Y axis (Y up,
  X right, Z towards the viewer)
  */
  private static lookAtMatrix(eye: Vector3Dd, centre: Vector3Dd, up: Vector3Dd, epsilon: number): Matrix4x4d {
    const Z = eye.subtract(centre).normalized(epsilon); // Z positions towards viewer
    const X = up.crossProduct(Z).normalized(epsilon); // X positions right
    const Y = Z.crossProduct(X); // Y positions up
    const orientation = [
      [X.x(), X.y(), X.z(), 0.0],
      [Y.x(), Y.y(), Y.z(), 0.0],
      [Z.x(), Z.y(), Z.z(), 0.0],
      [0.0, 0.0, 0.0, 1.0]
    ];
    // Translate the eye to the origin, then orient
    return new Matrix4x4d(orientation).multiply(new Matrix4x4d().translation(eye.multiply(-1.0)));
  }

  /**
  Orthogonal projection of a bounding box in eye coordinates (eye looking down -Z)
  */
  private static projectionMatrixFromBoundingBox(boundingBox: AxisAlignedBoundingBox): Matrix4x4d {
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
  public static scratchInit(galerkinState: GalerkinState): void {
    galerkinState.scratchVisibilityWorkspace = new ScratchVisibilityWorkspace(galerkinState.scratchFrameBufferSize);
  }

  /**
  Terminates scratch rendering
  */
  public static scratchTerminate(galerkinState: GalerkinState): void {
    if (galerkinState.scratchVisibilityWorkspace !== null) {
      galerkinState.scratchVisibilityWorkspace = null;
    }
  }

  /**
  Sets up an orthographic projection of the cluster as
  seen from the eye. Renders the element pointers to the elements
  in cluster in the scratch frame buffer of the workspace and returns the bounding
  box containing the size of the virtual screen. The cluster nicely fits
  into the virtual screen.
  TypeScript: the bounding box returned is the workspace's own (C++ returns a
  copy); the box is immutable, so it stays valid after the next rendering
  */
  public static scratchRenderElements(
    cluster: GalerkinElement,
    eye: Vector3Dd,
    scratchWorkspace: ScratchVisibilityWorkspace,
    galerkinState: GalerkinState,
    epsilon: number,
  ): AxisAlignedBoundingBox {
    if (scratchWorkspace.holdsRendering(cluster, eye)) {
      return scratchWorkspace.getBounds();
    }

    // Cache previously rendered cluster and eye point in order to
    // avoid re-rendering the same situation next time
    scratchWorkspace.setRendering(cluster, eye);

    const center = cluster.midPoint();
    let up = new Vector3Dd(0.0, 0.0, 1.0);
    let viewDirection = new Vector3Dd();

    viewDirection = center.subtract(eye);
    viewDirection = viewDirection.normalized(epsilon);
    if (globalThis.Math.abs(up.dotProduct(viewDirection)) > 1.0 - epsilon) {
      up = new Vector3Dd(0.0, 1.0, 0.0);
    }

    const lookAt = ScratchVisibilityStrategy.lookAtMatrix(eye, center, up, epsilon);

    const boundingBox = ScratchVisibilityStrategy.transformBoundingBox(
      (cluster.getGeometry() as NonNullable<GalerkinElement["geometry"]>).getBoundingBox(), lookAt, epsilon);
    scratchWorkspace.setBounds(boundingBox);

    const scratch = scratchWorkspace.getBuffer();
    const projection = ScratchVisibilityStrategy.projectionMatrixFromBoundingBox(boundingBox);
    scratch.setTransform(projection.multiply(lookAt));

    // Choose a viewport based on the smallest surface element in the cluster.
    let viewportSize = globalThis.Math.trunc((boundingBox.extent(0) * boundingBox.extent(1)) / cluster.getMinimumArea());
    if (viewportSize < 32) {
      viewportSize = 32;
    }
    if (viewportSize > scratch.getWidth()) {
      viewportSize = scratch.getWidth();
    }
    scratch.setViewport(0, 0, viewportSize, viewportSize);
    scratch.clear();

    const leafOperation = new ScratchRenderer(eye, scratch);
    ClusterTraversalStrategy.traverseAllLeafElements(leafOperation, cluster, galerkinState, epsilon);

    return boundingBox;
  }

  /**
  After rendering element pointers in the scratch frame buffer, this routine
  computes the average radiance of the virtual screen
  */
  public static scratchRadiance(scratchWorkspace: ScratchVisibilityWorkspace, galerkinState: GalerkinState): ColorRgbMutable {
    let rad0 = 0.0;
    let rad1 = 0.0;
    let rad2 = 0.0;

    const scratch = scratchWorkspace.getBuffer();
    const viewport = scratch.getViewport();

    let nonBackground = 0;
    for (let y = viewport.getMinY(); y <= viewport.getMaxY(); y++) {
      for (let x = viewport.getMinX(); x <= viewport.getMaxX(); x++) {
        const element = scratch.getSample(x, y);
        if (element !== null) {
          if (galerkinState.galerkinIterationMethod === GalerkinIterationMethod.GAUSS_SEIDEL
            || galerkinState.isJacobi()) {
            const radiance = (element.getRadiance() as ColorRgbMutable[])[0]!;
            rad0 += radiance.r;
            rad1 += radiance.g;
            rad2 += radiance.b;
          }
          else {
            const unShotRadiance = (element.getUnShotRadiance() as ColorRgbMutable[])[0]!;
            rad0 += unShotRadiance.r;
            rad1 += unShotRadiance.g;
            rad2 += unShotRadiance.b;
          }
          nonBackground++;
        }
      }
    }
    if (nonBackground > 0) {
      const scale = 1.0 / (scratch.getViewportWidth() * scratch.getViewportHeight());
      rad0 *= scale;
      rad1 *= scale;
      rad2 *= scale;
    }
    return new ColorRgbMutable(rad0, rad1, rad2);
  }

  /** Computes the number of covered samples in the scratch viewport. */
  public static scratchNonBackgroundPixels(scratchWorkspace: ScratchVisibilityWorkspace): number {
    const scratch = scratchWorkspace.getBuffer();
    const viewport = scratch.getViewport();
    let nonBackground = 0;

    for (let y = viewport.getMinY(); y <= viewport.getMaxY(); y++) {
      for (let x = viewport.getMinX(); x <= viewport.getMaxX(); x++) {
        if (scratch.getSample(x, y) !== null) {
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
  public static scratchPixelsPerElement(scratchWorkspace: ScratchVisibilityWorkspace, galerkinState: GalerkinState): void {
    const scratch = scratchWorkspace.getBuffer();
    const viewport = scratch.getViewport();

    scratchWorkspace.startCounting();
    // Neighbouring samples mostly show the same element: count runs of equal
    // samples and add each run to its element at once
    let runElement: GalerkinElement | null = null;
    let runLength = 0;
    for (let y = viewport.getMinY(); y <= viewport.getMaxY(); y++) {
      for (let x = viewport.getMinX(); x <= viewport.getMaxX(); x++) {
        const element = scratch.getSample(x, y);
        if (element === runElement) {
          runLength++;
        }
        else {
          ScratchVisibilityStrategy.addSamples(scratchWorkspace, runElement, runLength, galerkinState);
          runElement = element;
          runLength = 1;
        }
      }
    }
    ScratchVisibilityStrategy.addSamples(scratchWorkspace, runElement, runLength, galerkinState);
  }

  /** Adds the samples of a run showing the element (none for the background) */
  private static addSamples(
    scratchWorkspace: ScratchVisibilityWorkspace,
    element: GalerkinElement | null,
    samples: number,
    galerkinState: GalerkinState,
  ): void {
    if (element === null || samples === 0) {
      return;
    }
    // Cluster leaves are the same top-level elements bound to the scene faces.
    const topLevel = galerkinState.topLevelElement(element.getPatch()!);
    scratchWorkspace.addSamples(topLevel, topLevel.getId(), samples);
  }

  /** Area of the virtual screen that one sample of the last rendering covers */
  public static scratchPixelArea(boundingBox: AxisAlignedBoundingBox, scratchWorkspace: ScratchVisibilityWorkspace): number {
    const scratch = scratchWorkspace.getBuffer();
    return boundingBox.extent(0) * boundingBox.extent(1)
      / (scratch.getViewportWidth() * scratch.getViewportHeight());
  }
}
