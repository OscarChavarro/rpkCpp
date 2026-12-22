import { Vector3Dd } from "@vitral/base/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import { GalerkinElement } from "../hierarchicalModel/GalerkinElement";
import { GalerkinState } from "../hierarchicalModel/GalerkinState";
import type { ScratchVisibilityBuffer } from "../hierarchicalModel/ScratchVisibilityWorkspace";
import { ClusterLeafOperation } from "./ClusterLeafOperation";
import { VSDK } from "@vitral/base/vsdk/toolkit/common/VSDK";

export class ScratchRenderer implements ClusterLeafOperation {
  private readonly eyePoint: Vector3Dd;
  private readonly target: ScratchVisibilityBuffer;
  // TypeScript: the vertices of the element drawn, reused from one call to the next
  private readonly v: Vector3Dd[];

  public constructor(inEyePoint: Vector3Dd, inTarget: ScratchVisibilityBuffer) {
    this.eyePoint = inEyePoint;
    this.target = inTarget;
    this.v = new Array<Vector3Dd>(4);
  }

  public apply(
    galerkinElement: GalerkinElement,
    _galerkinState: GalerkinState,
    epsilon: number,
  ): void {
    const patch = galerkinElement.getPatch()!;

    // Backface culling test: only render the element if it is turned towards
    // the current eye point
    if (patch.getNormal().dotProduct(this.eyePoint) + patch.getPlaneConstant() < epsilon) {
      return;
    }

    for (let i = 0; i < patch.numberOfVertices; i++) {
      this.v[i] = patch.vertex[i]!.point;
    }

    this.target.drawPolygon(patch.numberOfVertices, this.v, galerkinElement);
  }
}
