import { OutputStream } from "@vitral/base/java/io/OutputStream";
import { ArrayList } from "@vitral/base/java/util/ArrayList";
import { ImageOutputTarget } from "../../render/ImageOutputTarget";
import { RadianceMethod } from "../../scene/RadianceMethod";
import { Scene } from "../../scene/Scene";
import { Patch } from "../../environment/geometry/elements/Patch";
import { ToneMappingContext } from "@vitral/base/vsdk/toolkit/common/color/toneMapping/ToneMappingContext";

export abstract class RayTracer {
  public abstract defaults(): void;

  public abstract getName(): string;

  public abstract initialize(lightPatches: ArrayList<Patch>): void;

  /**
  Raytrace the current scene as seen with the current camera. If 'ip' is not
  null, write the ray-traced image using the image output handle pointed by
  'ip'. smoothShading is passed to RadianceMethod.getRadiance,
  backfaceCulling to the patch visibility rendering of the ray casters
  */
  public abstract execute(
    ip: ImageOutputTarget | null,
    scene: Scene,
    radianceMethod: RadianceMethod,
    toneMapOptions: ToneMappingContext,
    smoothShading: boolean,
    backfaceCulling: boolean,
    epsilon: number
  ): void;

  public abstract saveImage(imageOutputTarget: ImageOutputTarget): boolean;

  public abstract terminate(): void;

  public static rayTrace(
    fileName: string,
    stream: OutputStream | null,
    isPipe: number,
    rayTracer: RayTracer | null,
    scene: Scene,
    radianceMethod: RadianceMethod,
    toneMapOptions: ToneMappingContext,
    smoothShading: boolean,
    backfaceCulling: boolean,
    epsilon: number
  ): void {
    let img: ImageOutputTarget | null = null;

    if (stream !== null) {
      if (scene.camera === null) {
        return;
      }
      img = ImageOutputTarget.create(fileName, stream, isPipe);
      if (img === null) {
        return;
      }
    }

    if (rayTracer !== null) {
      rayTracer.execute(img, scene, radianceMethod, toneMapOptions, smoothShading, backfaceCulling, epsilon);
    }
  }
}
