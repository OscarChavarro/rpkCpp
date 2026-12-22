import { AxisAlignedBoundingBox } from "@vitral/base/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox";
import type { Patch } from "../environment/geometry/elements/Patch";

/**
Conservative bounds of every face of a scene, in one contiguous array indexed
by the dense face index (Patch.getFaceIndex()). Built once by the scene after
the face indices are assigned, from Patch.computeBounds, and read-only
afterwards: the voxel grid, the scene query and shaft culling (its patch
tests and the bounds of the patch sets it creates) read it.
*/
export class FaceBoundsTable {
  private readonly bounds: AxisAlignedBoundingBox[];
  private readonly numberOfFaces: number;

  public constructor(faces: Patch[], inNumberOfFaces: number) {
    this.numberOfFaces = inNumberOfFaces;
    this.bounds = [];
    for (let i = 0; i < this.numberOfFaces; i++) {
      this.bounds.push(faces[i]!.computeBounds());
    }
  }

  public getNumberOfFaces(): number {
    return this.numberOfFaces;
  }

  public get(faceIndex: number): AxisAlignedBoundingBox {
    return this.bounds[faceIndex]!;
  }
}
