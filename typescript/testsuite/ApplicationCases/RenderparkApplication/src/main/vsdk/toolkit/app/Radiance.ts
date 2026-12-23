import { GeneralOptions } from "./options/GeneralOptions";
import { DiscontinuityMeshingRadianceMethod } from "rpk-base/dist/vsdk/toolkit/galerkin/DiscontinuityMeshingRadianceMethod";
import { GalerkinRadianceMethod } from "rpk-base/dist/vsdk/toolkit/galerkin/GalerkinRadianceMethod";
import { PhotonMapConfig } from "rpk-base/dist/vsdk/toolkit/raycasting/photonMap/PhotonMapConfig";
import { PhotonMapRadianceMethod } from "rpk-base/dist/vsdk/toolkit/raycasting/photonMap/PhotonMapRadianceMethod";
import { PhotonMapState } from "rpk-base/dist/vsdk/toolkit/raycasting/photonMap/PhotonMapState";
import { ElementHierarchyState } from "rpk-base/dist/vsdk/toolkit/raycasting/stochasticRaytracing/ElementHierarchyState";
import { RandomWalkRadianceMethod } from "rpk-base/dist/vsdk/toolkit/raycasting/stochasticRaytracing/RandomWalkRadianceMethod";
import { StochasticJacobiRadianceMethod } from "rpk-base/dist/vsdk/toolkit/raycasting/stochasticRaytracing/StochasticJacobiRadianceMethod";
import { StochasticRadiosityBasisState } from "rpk-base/dist/vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRadiosityBasisState";
import { StochasticRelaxation } from "rpk-base/dist/vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRelaxation";
import { RadianceMethod } from "rpk-base/dist/vsdk/toolkit/scene/RadianceMethod";
import { Scene } from "rpk-base/dist/vsdk/toolkit/scene/Scene";
import { ToneMappingContext } from "@vitral/base/vsdk/toolkit/common/color/toneMapping/ToneMappingContext";

/**
Stuff common to all radiance methods
*/
export class Radiance {
  private constructor() {
  }

  /**
  This routine sets the current radiance method to be used + initializes
  */
  public static setRadianceMethod(
    radianceMethod: RadianceMethod | null,
    scene: Scene,
    toneMapOptions: ToneMappingContext
  ): void {
    if (radianceMethod !== null) {
      radianceMethod.terminate(scene.patchList ?? []);
      // Until we have radiance data convertors, we dispose of the old data and
      // allocate new data for the new method
      const radianceElements = scene.getRadianceElements()!;
      for (let i = 0; scene.patchList !== null && i < scene.patchList.length; i++) {
        const patch = scene.patchList[i];
        if (patch !== null && patch !== undefined) {
          radianceMethod.destroyPatchData(patch!);
          radianceElements.set(patch!.getFaceIndex(), null);
        }
      }
      for (let i = 0; scene.patchList !== null && i < scene.patchList.length; i++) {
        const patch = scene.patchList[i];
        if (patch !== null && patch !== undefined) {
          radianceElements.set(patch!.getFaceIndex(), radianceMethod.createPatchData(patch!));
        }
      }
      radianceMethod.initialize(scene, toneMapOptions);
    }
  }

  /**
  Creates the radiance method of --radiance-method (a value of
  GeneralOptions)
  */
  public static createRadianceMethod(
    method: number,
    stochasticRelaxationState: StochasticRelaxation,
    elementHierarchyState: ElementHierarchyState,
    stochasticRadiosityBasisState: StochasticRadiosityBasisState,
    photonMapState: PhotonMapState,
    photonMapConfig: PhotonMapConfig
  ): RadianceMethod {
    switch (method) {
      case GeneralOptions.STOCHASTIC_JACOBI:
        return new StochasticJacobiRadianceMethod(
          stochasticRelaxationState,
          elementHierarchyState,
          stochasticRadiosityBasisState
        );
      case GeneralOptions.RANDOM_WALK:
        return new RandomWalkRadianceMethod(
          stochasticRelaxationState,
          elementHierarchyState,
          stochasticRadiosityBasisState
        );
      case GeneralOptions.PHOTON_MAP:
        return new PhotonMapRadianceMethod(photonMapState, photonMapConfig);
      case GeneralOptions.DISCONTINUITY_MESHING:
        return new DiscontinuityMeshingRadianceMethod();
      default:
        return new GalerkinRadianceMethod();
    }
  }
}
