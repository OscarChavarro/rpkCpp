import { ColorRgb } from "@vitral/base/vsdk/toolkit/common/color/ColorRgb";
import type { ColorRgbMutable } from "@vitral/base/vsdk/toolkit/common/color/ColorRgbMutable";
import { ScatteringComponent } from "@vitral/base/vsdk/toolkit/environment/material/ScatteringComponent";
import type { GalerkinFaceTable } from "@vitral/base/vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinFaceTable";
import { GalerkinGeometryNodeKind } from "@vitral/base/vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinGeometryNodeKind";
import type { GalerkinGeometryTable } from "@vitral/base/vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinGeometryTable";
import { GalerkinRadiometry } from "@vitral/base/vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinRadiometry";
import type { Patch } from "../environment/geometry/elements/Patch";
import { PatchRadiometry } from "../environment/geometry/elements/PatchRadiometry";
import { GeometryClassId } from "../environment/geometry/patchHierarchy/GeometryClassId";
import { RpkGeometry } from "../environment/geometry/patchHierarchy/RpkGeometry";
import type { Scene } from "../scene/Scene";

/**
Fills the tables of a GalerkinSolver from RenderPark's scene: the face table
from its patches (face i of the table is the patch of face index i) and the
geometry table from its geometries (the cluster hierarchy and the scene
hierarchy), and gives the radiometric summary of the scene.

Stateless: static members only.
*/
export class GalerkinSceneTables {
  private constructor() {
  }

  private static toColorRgb(color: ColorRgbMutable): ColorRgb {
    return new ColorRgb(color.getRed(), color.getGreen(), color.getBlue());
  }

  /**
  Adds the face of a patch: its geometry, its diffuse reflectance and
  emittance, whether it is a light source and its twin
  */
  public static addFace(faces: GalerkinFaceTable, patch: Patch): void {
    const material = patch.material;
    faces.addFace(
      patch.getFaceIndex(),
      patch.getFace(),
      GalerkinSceneTables.toColorRgb(PatchRadiometry.averageNormalAlbedo(patch, ScatteringComponent.REFLECTION_DIFFUSE)),
      GalerkinSceneTables.toColorRgb(PatchRadiometry.averageEmittance(patch, ScatteringComponent.DIFFUSE)),
      material !== null && material.hasEmission(),
      patch.twin !== null ? patch.twin.getFaceIndex() : -1,
    );
  }

  /**
  Adds the node of a geometry and, depth first, the nodes of its children to
  the table, and returns the node: an aggregate for a Compound, a face set for
  a PatchSet (or a geometry of another class, without faces), a mesh for a
  MeshSurface
  */
  public static addGeometryNode(table: GalerkinGeometryTable, geometry: RpkGeometry): number {
    let kind = GalerkinGeometryNodeKind.FACE_SET;
    if (geometry.isCompound()) {
      kind = GalerkinGeometryNodeKind.AGGREGATE;
    }
    else if (geometry.className === GeometryClassId.SURFACE_MESH) {
      kind = GalerkinGeometryNodeKind.MESH;
    }
    const node = table.addNode(
      kind,
      geometry.bounded,
      geometry.getBoundingBox(),
      geometry.getFirstFaceIndex(),
      geometry.getLastFaceIndex(),
    );

    const items: number[] = [];
    if (kind === GalerkinGeometryNodeKind.AGGREGATE) {
      const children = RpkGeometry.primitiveListCopy(geometry);
      for (let i = 0; children !== null && i < children.length; i++) {
        items.push(GalerkinSceneTables.addGeometryNode(table, children[i]!));
      }
    }
    else {
      const patches = RpkGeometry.patchListReference(geometry);
      for (let i = 0; patches !== null && i < patches.length; i++) {
        items.push(patches[i]!.getFaceIndex());
      }
    }
    table.setItems(node, items);
    return node;
  }

  /** The radiometric summary of the scene, as the solver takes it */
  public static radiometry(scene: Scene): GalerkinRadiometry {
    const sceneRadiometry = scene.getRadiometry();
    return new GalerkinRadiometry(
      sceneRadiometry.getTotalArea(),
      GalerkinSceneTables.toColorRgb(sceneRadiometry.getMaxSelfEmittedRadiance()),
      GalerkinSceneTables.toColorRgb(sceneRadiometry.getMaxSelfEmittedPower()),
      GalerkinSceneTables.toColorRgb(sceneRadiometry.getEstimatedAverageRadiance()),
    );
  }
}
