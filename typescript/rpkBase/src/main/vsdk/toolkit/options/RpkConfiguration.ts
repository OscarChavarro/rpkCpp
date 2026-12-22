import { ColorRgb } from "@vitral/base/vsdk/toolkit/common/color/ColorRgb";
import { RendererConfiguration } from "@vitral/base/vsdk/toolkit/environment/material/RendererConfiguration";

/**
Display options of the RenderPark application and its OpenGL viewer.

The options that VITRAL's RendererConfiguration models are kept in one:
the shading type (smooth shading is Gouraud, flat shading is flat, no
shading is SHADING_TYPE_NOLIGHT), the drawing of surfaces, the patch
outlines (wires, with the wire color) and the bounding boxes (bounding
volumes, with their color). The rest are RenderPark's own.

The radiance methods, the raytracers and the writers do not read this
class: their callers pass them the values they need (smooth shading,
backface culling).
*/
export class RpkConfiguration {
  private static readonly DEFAULT_OUTLINE_COLOR = new ColorRgb(0.5, 0.0, 0.0);
  private static readonly DEFAULT_BOUNDING_BOX_COLOR = new ColorRgb(0.5, 0.0, 1.0);
  private static readonly DEFAULT_CLUSTER_COLOR = new ColorRgb(1.0, 0.5, 0.0);

  private readonly rendererConfiguration: RendererConfiguration;
  private backfaceCulling: boolean;
  private drawClusters: boolean; // Show the cluster hierarchy
  private readonly clusterColor: ColorRgb; // Color of the cluster bounding boxes
  private readonly lineWidth: number;
  private renderRayTracedImage: boolean; // Keeps a ray-traced image on the screen instead of the radiance view

  /**
  Smooth shading, surfaces drawn, no outlines, no bounding boxes (the defaults
  of RendererConfiguration), backface culling, no clusters, line width 1 and
  RenderPark's outline, bounding box and cluster colors.
  */
  public constructor() {
    this.rendererConfiguration = new RendererConfiguration();
    this.backfaceCulling = true;
    this.drawClusters = false;
    this.clusterColor = RpkConfiguration.DEFAULT_CLUSTER_COLOR;
    this.lineWidth = 1.0;
    this.renderRayTracedImage = false;

    this.rendererConfiguration.setShadingType(RendererConfiguration.SHADING_TYPE_GOURAUD);
    this.rendererConfiguration.setSurfaces(true);
    this.rendererConfiguration.setWires(false);
    this.rendererConfiguration.setBoundingVolume(false);
    this.rendererConfiguration.setWireColor(RpkConfiguration.DEFAULT_OUTLINE_COLOR);
    this.rendererConfiguration.setBoundingVolumeColor(RpkConfiguration.DEFAULT_BOUNDING_BOX_COLOR);
  }

  public getRendererConfiguration(): RendererConfiguration {
    return this.rendererConfiguration;
  }

  /**
  @return true when the shading type interpolates across faces (Gouraud
  or finer), false for flat shading and for no shading
  */
  public isSmoothShading(): boolean {
    const shadingType = this.rendererConfiguration.getShadingType();
    return shadingType !== RendererConfiguration.SHADING_TYPE_NOLIGHT &&
      shadingType !== RendererConfiguration.SHADING_TYPE_FLAT;
  }

  public isBackfaceCulling(): boolean {
    return this.backfaceCulling;
  }

  public isDrawClusters(): boolean {
    return this.drawClusters;
  }

  public getClusterColor(): ColorRgb {
    return this.clusterColor;
  }

  public getLineWidth(): number {
    return this.lineWidth;
  }

  public isRenderRayTracedImage(): boolean {
    return this.renderRayTracedImage;
  }

  public setBackfaceCulling(enabled: boolean): void {
    this.backfaceCulling = enabled;
  }

  public setDrawClusters(enabled: boolean): void {
    this.drawClusters = enabled;
  }

  public setRenderRayTracedImage(enabled: boolean): void {
    this.renderRayTracedImage = enabled;
  }
}
