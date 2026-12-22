import { ColorRgbMutable } from "../../common/color/ColorRgbMutable";
import { GalerkinElement } from "../hierarchicalModel/GalerkinElement";
import { GalerkinIterationMethod } from "../configuration/GalerkinIterationMethod";
import { GalerkinState } from "../hierarchicalModel/GalerkinState";
import { ElementFlags } from "../../environment/geometry/elements/ElementFlags";
import { RpkGeometry } from "../../skin/RpkGeometry";
import { Patch } from "../../environment/geometry/elements/Patch";
import { RefinementWorkers } from "../refinement/RefinementWorkers";
import { Double } from "@vitral/base/java/lang/Double";

export class ClusterCreationStrategy {
  private static irregularElementsToDelete: GalerkinElement[] | null = null;
  private static hierarchyElements: GalerkinElement[] | null = null;

  private static addElementToIrregularChildrenDeletionCache(galerkinElement: GalerkinElement): void {
    if (ClusterCreationStrategy.irregularElementsToDelete === null) {
      ClusterCreationStrategy.irregularElementsToDelete = [];
    }
    ClusterCreationStrategy.irregularElementsToDelete.push(galerkinElement);
  }

  private static addElementToHierarchiesDeletionCache(galerkinElement: GalerkinElement): void {
    if (ClusterCreationStrategy.hierarchyElements === null) {
      ClusterCreationStrategy.hierarchyElements = [];
    }
    ClusterCreationStrategy.hierarchyElements.push(galerkinElement);
  }

  private static geomAddClusterChild(geometry: RpkGeometry, galerkinElement: GalerkinElement, galerkinState: GalerkinState): void {
    const cluster = ClusterCreationStrategy.createClusterHierarchy(geometry, galerkinState);

    if (galerkinElement.getIrregularSubElements() === null) {
      galerkinElement.setIrregularSubElements([]);
      ClusterCreationStrategy.addElementToIrregularChildrenDeletionCache(galerkinElement);
    }
    galerkinElement.getIrregularSubElements()!.push(cluster);
    if (cluster !== null) {
      cluster.setParent(galerkinElement);
    }
  }

  private static patchAddClusterChild(patch: Patch, galerkinElement: GalerkinElement): void {
    const surfaceElement = patch === null ? null : GalerkinElement.fromPatch(galerkinElement.getGalerkinState(), patch);

    if (galerkinElement.getIrregularSubElements() === null) {
      galerkinElement.setIrregularSubElements([]);
      ClusterCreationStrategy.addElementToIrregularChildrenDeletionCache(galerkinElement);
    }
    if (surfaceElement !== null) {
      galerkinElement.getIrregularSubElements()!.push(surfaceElement);
      surfaceElement.setParent(galerkinElement);
    }
  }

  private static clusterInit(galerkinElement: GalerkinElement, galerkinState: GalerkinState): void {
    galerkinElement.setArea(0.0);
    galerkinElement.setNumberOfPatches(0);
    galerkinElement.setMinimumArea(Double.MAX_VALUE);
    ColorRgbMutable.arrayClear(galerkinElement.getRadiance() as ColorRgbMutable[], galerkinElement.getBasisSize());

    for (let i = 0;
      galerkinElement.getIrregularSubElements() !== null && i < galerkinElement.getIrregularSubElements()!.length;
      i++) {
      const subCluster = galerkinElement.getIrregularSubElements()![i]! as GalerkinElement;
      if (subCluster === null) {
        continue;
      }
      galerkinElement.setArea(galerkinElement.getArea() + (subCluster.getArea()));
      galerkinElement.setNumberOfPatches(galerkinElement.getNumberOfPatches() + (subCluster.getNumberOfPatches()));
      (galerkinElement.getRadiance() as ColorRgbMutable[])[0]!.addScaled((galerkinElement.getRadiance() as ColorRgbMutable[])[0]!, subCluster.getArea(), (subCluster.getRadiance() as ColorRgbMutable[])[0]!);
      if (subCluster.getMinimumArea() < galerkinElement.getMinimumArea()) {
        galerkinElement.setMinimumArea(subCluster.getMinimumArea());
      }
      galerkinElement.setFlags(galerkinElement.getFlags() | ((subCluster.getFlags() & ElementFlags.IS_LIGHT_SOURCE_MASK)));
      galerkinElement.getEd().addScaled(galerkinElement.getEd(), subCluster.getArea(), subCluster.getEd());
    }

    (galerkinElement.getRadiance() as ColorRgbMutable[])[0]!.scale(1.0 / galerkinElement.getArea());
    const emittanceScale = 1.0 / galerkinElement.getArea();
    galerkinElement.getEd().scale(emittanceScale);

    if (galerkinState.galerkinIterationMethod === GalerkinIterationMethod.SOUTH_WELL) {
      ColorRgbMutable.arrayClear(galerkinElement.getUnShotRadiance() as ColorRgbMutable[], galerkinElement.getBasisSize());
      for (let i = 0;
        galerkinElement.getIrregularSubElements() !== null && i < galerkinElement.getIrregularSubElements()!.length;
        i++) {
        const subCluster = galerkinElement.getIrregularSubElements()![i]! as GalerkinElement;
        if (subCluster === null) {
          continue;
        }
        (galerkinElement.getUnShotRadiance() as ColorRgbMutable[])[0]!.addScaled(
          (galerkinElement.getUnShotRadiance() as ColorRgbMutable[])[0]!,
          subCluster.getArea(),
          (subCluster.getUnShotRadiance() as ColorRgbMutable[])[0]!,
        );
      }
      (galerkinElement.getUnShotRadiance() as ColorRgbMutable[])[0]!.scale(1.0 / galerkinElement.getArea());
    }

    galerkinElement.setBlockerSize(galerkinElement.getGeometry()!.boundingBox.maxExtent());
  }

  public static createClusterHierarchy(geometry: RpkGeometry | null, galerkinState: GalerkinState): GalerkinElement {
    if (geometry === null) {
      return null as unknown as GalerkinElement;
    }

    RefinementWorkers.prepareAllocator(galerkinState); // TypeScript, see GalerkinRadianceMethod.createPatchData
    const newGalerkinElement = new GalerkinElement(geometry, galerkinState);
    ClusterCreationStrategy.addElementToHierarchiesDeletionCache(newGalerkinElement);

    geometry.radianceData = newGalerkinElement;

    if (geometry.isCompound()) {
      const geometryList = RpkGeometry.primitiveListCopy(geometry);
      for (let i = 0; geometryList !== null && i < geometryList.length; i++) {
        ClusterCreationStrategy.geomAddClusterChild(geometryList[i]!, newGalerkinElement, galerkinState);
      }
    }
    else {
      const patchList = RpkGeometry.patchListReference(geometry);
      for (let i = 0; patchList !== null && i < patchList.length; i++) {
        ClusterCreationStrategy.patchAddClusterChild(patchList[i]!, newGalerkinElement);
      }
    }

    ClusterCreationStrategy.clusterInit(newGalerkinElement, galerkinState);

    return newGalerkinElement;
  }

  public static freeClusterElements(): void {
    if (ClusterCreationStrategy.irregularElementsToDelete !== null) {
      for (let i = 0; i < ClusterCreationStrategy.irregularElementsToDelete.length; i++) {
        const element = ClusterCreationStrategy.irregularElementsToDelete[i]!;
        if (element !== null) {
          element.setIrregularSubElements(null);
        }
      }

      ClusterCreationStrategy.irregularElementsToDelete = null;
    }

    if (ClusterCreationStrategy.hierarchyElements !== null) {
      ClusterCreationStrategy.hierarchyElements = null;
    }
  }
}
