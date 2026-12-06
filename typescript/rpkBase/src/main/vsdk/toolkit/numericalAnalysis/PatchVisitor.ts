import { ColorRgbMutable } from "../common/color/ColorRgbMutable";
import { Vector3Dd } from "vitral/dist/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import { Patch } from "../environment/geometry/elements/Patch";
import { RpkRayHit } from "../environment/geometry/elements/RpkRayHit";
import { Niederreiter31 } from "./quasiMonteCarlo/Niederreiter31";

/**
Use next function (with PatchListIterate) to close any open files of the patch use for recording
Computes average scattered power and emittance of the Patch
*/
export class PatchVisitor {
  private static getNumberOfSamples(patch: Patch): number {
    let numberOfSamples = 1;
    if (patch.material!.getSurfaceMaterial().isTextured()) {
      if (patch.vertex[0]!.textureCoordinates === patch.vertex[1]!.textureCoordinates
        && patch.vertex[0]!.textureCoordinates === patch.vertex[2]!.textureCoordinates
        && (patch.numberOfVertices === 3 || patch.vertex[0]!.textureCoordinates === patch.vertex[3]!.textureCoordinates)
        && patch.vertex[0]!.textureCoordinates !== null) {
        // All vertices have same texture coordinates (important special case)
        numberOfSamples = 1;
      }
      else {
        numberOfSamples = 100;
      }
    }
    return numberOfSamples;
  }

  /**
  Use next function (with PatchListIterate) to close any open files of the patch use for recording
  Computes average scattered power and emittance of the Patch
  */
  public static averageNormalAlbedo(patch: Patch, components: number): ColorRgbMutable {
    const albedo = new ColorRgbMutable();
    const material = patch.material!.getSurfaceMaterial();
    const hit = new RpkRayHit();

    hit.init(patch, patch.midPoint(), patch.getNormal(), patch.material);

    const numberOfSamples = PatchVisitor.getNumberOfSamples(patch);
    albedo.clear();
    for (let i = 0; i < numberOfSamples; i++) {
      let sample: ColorRgbMutable;
      const xi = Niederreiter31.niederreiter31(i);
      hit.setUv(xi[0]! * Niederreiter31.RECIP, xi[1]! * Niederreiter31.RECIP);
      if (material.isTextured()) {
        const texCoord = [new Vector3Dd()];
        if (hit.getTexCoord(texCoord)) {
          const textureCoordinate = texCoord[0]!;
          sample = new ColorRgbMutable(material.scatteredPower(components, textureCoordinate));
        }
        else {
          sample = new ColorRgbMutable(material.scatteredPower(components, null));
        }
      }
      else {
        sample = new ColorRgbMutable(material.scatteredPower(components, null));
      }
      albedo.add(albedo, sample);
    }
    albedo.scaleInverse(numberOfSamples, albedo);

    return albedo;
  }

  public static averageEmittance(patch: Patch, components: number): ColorRgbMutable {
    const emittance = new ColorRgbMutable();
    const material = patch.material!.getSurfaceMaterial();

    const numberOfSamples = PatchVisitor.getNumberOfSamples(patch);
    emittance.clear();
    for (let i = 0; i < numberOfSamples; i++) {
      const sample = new ColorRgbMutable(material.emittance(components));
      emittance.add(emittance, sample);
    }
    emittance.scaleInverse(numberOfSamples, emittance);

    return emittance;
  }
}
