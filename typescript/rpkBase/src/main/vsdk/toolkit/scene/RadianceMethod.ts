import { OutputStream } from "@vitral/base/java/io/OutputStream";
import { ColorRgbMutable } from "@vitral/base/vsdk/toolkit/common/color/ColorRgbMutable";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd";
import { RpkElement } from "../environment/geometry/elements/RpkElement";
import { Patch } from "../environment/geometry/elements/Patch";
import { ToneMappingContext } from "@vitral/base/vsdk/toolkit/common/color/toneMapping/ToneMappingContext";
import { CameraRaySampler } from "@vitral/base/vsdk/toolkit/environment/camera/CameraRaySampler";
import { RadianceMethodAlgorithm } from "./RadianceMethodAlgorithm";
import { Scene } from "./Scene";

export abstract class RadianceMethod {
  public className!: RadianceMethodAlgorithm;

  public constructor() {
  }

  public abstract getRadianceMethodName(): string;

  public abstract initialize(scene: Scene, toneMapOptions: ToneMappingContext): void;

  /**
  Does one step or iteration of the radiance computation, typically a unit
  of computations after which the scene is to be redrawn. Returns true when
  done. backfaceCulling tells the methods that compute view importance
  whether the patches seen from behind are visible
  */
  public abstract doStep(scene: Scene, backfaceCulling: boolean, epsilon: number): boolean;

  public abstract terminate(scenePatches: Patch[]): void;

  /**
  Returns the radiance being emitted from the specified patch, at the point
  with given (u,v) parameters and into the given direction. smoothShading
  asks for the radiance interpolated over the element (Gouraud) instead of
  the element's constant value, in the methods that make that distinction
  */
  public abstract getRadiance(
    camera: CameraRaySampler,
    patch: Patch,
    u: number,
    v: number,
    dir: Vector3Dd,
    smoothShading: boolean,
    epsilon: number
  ): ColorRgbMutable;

  public abstract createPatchData(patch: Patch): RpkElement | null;

  public abstract destroyPatchData(patch: Patch): void;

  public abstract getStats(): string;
}
