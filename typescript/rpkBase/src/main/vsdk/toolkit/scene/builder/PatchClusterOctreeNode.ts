import { Numeric } from "../../environment/geometry/elements/Numeric";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd";
import { AxisAlignedBoundingBox } from "@vitral/base/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox";
import { Compound } from "../../environment/geometry/patchHierarchy/Compound";
import { RpkGeometry } from "../../environment/geometry/patchHierarchy/RpkGeometry";
import { Patch } from "../../environment/geometry/elements/Patch";
import { PatchSet } from "../../environment/geometry/patchHierarchy/PatchSet";

export class PatchClusterOctreeNode {
  private static readonly XYZ_EQUAL_MASK = 0x08;
  private static readonly MINIMUM_NUMBER_OF_PATCHES_PER_CLUSTER = 3;

  private patches: Patch[] | null;
  private children: Array<PatchClusterOctreeNode | null>;
  private boundingBox: AxisAlignedBoundingBox;
  private boundingBoxCentroid: Vector3Dd;
  private static clusterNodeGeometriesToDelete: RpkGeometry[] | null = null;

  public constructor(inPatches?: Patch[] | null) {
    this.boundingBox = AxisAlignedBoundingBox.empty();
    this.boundingBoxCentroid = new Vector3Dd();
    this.boundingBoxCentroid = new Vector3Dd(0.0, 0.0, 0.0);
    this.patches = [];

    this.children = new Array<PatchClusterOctreeNode | null>(8);
    for (let i = 0; i < 8; i++) {
      this.children[i] = null;
    }

    for (let i = 0; inPatches !== undefined && inPatches !== null && i < inPatches.length; i++) {
      this.clusterAddPatch(inPatches[i]!);
    }

    if (inPatches !== undefined) {
      this.boundingBoxCentroid = this.boundingBox.centroid();
    }
  }

  public destroy(): void {
    for (let i = 0; i < 8; i++) {
      if (this.children[i] !== null) {
        this.children[i]!.destroy();
        this.children[i] = null;
      }
    }
    this.patches = null;
  }

  private static addToDeletionCache(geometry: RpkGeometry): void {
    if (PatchClusterOctreeNode.clusterNodeGeometriesToDelete === null) {
      PatchClusterOctreeNode.clusterNodeGeometriesToDelete = [];
    }
    PatchClusterOctreeNode.clusterNodeGeometriesToDelete.push(geometry);
  }

  public static deleteCachedGeometries(): void {
    if (PatchClusterOctreeNode.clusterNodeGeometriesToDelete === null) {
      return;
    }
    for (let i = 0; i < PatchClusterOctreeNode.clusterNodeGeometriesToDelete.length; i++) {
      const geometry = PatchClusterOctreeNode.clusterNodeGeometriesToDelete[i]!;
      if (geometry !== null) {
        geometry.isDuplicate = false;
        geometry.radianceData = null;
        RpkGeometry.destroy(geometry);
      }
    }
    PatchClusterOctreeNode.clusterNodeGeometriesToDelete.length = 0;
    PatchClusterOctreeNode.clusterNodeGeometriesToDelete = null;
  }

  private clusterAddPatch(patch: Patch | null): void {
    if (patch !== null && this.patches !== null) {
      this.patches.push(patch);

      const patchBoundingBox = patch.computeBounds();
      this.boundingBox = this.boundingBox.enclosing(patchBoundingBox);
    }
  }

  private octantIndex(p: Vector3Dd): number {
    const c = this.boundingBox.centroid();
    let index = 0;

    if (p.x() > c.x()) {
      index |= 1;
    }
    if (p.y() > c.y()) {
      index |= 2;
    }
    if (p.z() > c.z()) {
      index |= 4;
    }
    return index;
  }

  private movePatchToSubOctantCluster(patchIndexOnParent: number, epsilon: number): boolean {
    // All patches that were added to the top cluster, which is being split now,
    // have a bounding box computed for them
    const patch = (this.patches as Patch[])[patchIndexOnParent]!;
    const patchBoundingBox = patch.computeBounds();

    const smallestBoxDimension = 10.0 * epsilon;
    if (
      (patchBoundingBox.extent(0) > smallestBoxDimension && patchBoundingBox.extent(0) > this.boundingBox.extent(0) * 0.5) ||
      (patchBoundingBox.extent(1) > smallestBoxDimension && patchBoundingBox.extent(1) > this.boundingBox.extent(1) * 0.5) ||
      (patchBoundingBox.extent(2) > smallestBoxDimension && patchBoundingBox.extent(2) > this.boundingBox.extent(2) * 0.5)
    ) {
      return false;
    }

    const midPatch = patchBoundingBox.centroid();
    const selectedChildOctantIndex = this.octantIndex(midPatch);

    if (selectedChildOctantIndex === PatchClusterOctreeNode.XYZ_EQUAL_MASK) {
      return false;
    }

    const selectedChildCluster = this.children[selectedChildOctantIndex] as PatchClusterOctreeNode;

    (this.patches as Patch[]).splice(patchIndexOnParent, 1);
    (selectedChildCluster.patches as Patch[]).push(patch);
    selectedChildCluster.boundingBox = selectedChildCluster.boundingBox.enclosing(patchBoundingBox);
    return true;
  }

  public splitCluster(epsilon: number): void {
    if (this.patches !== null && this.patches.length <= PatchClusterOctreeNode.MINIMUM_NUMBER_OF_PATCHES_PER_CLUSTER) {
      return;
    }

    for (let i = 0; i < 8; i++) {
      this.children[i] = new PatchClusterOctreeNode();
    }

    for (let i = 0; this.patches !== null && i < this.patches.length; i++) {
      if (this.movePatchToSubOctantCluster(i, epsilon)) {
        i--;
      }
    }

    for (let i = 0; i < 8; i++) {
      if ((this.children[i] as PatchClusterOctreeNode).patches!.length === 0) {
        this.children[i] = null;
      }
      else {
        (this.children[i] as PatchClusterOctreeNode).boundingBoxCentroid =
          (this.children[i] as PatchClusterOctreeNode).boundingBox.centroid();
        (this.children[i] as PatchClusterOctreeNode).splitCluster(epsilon);
      }
    }
  }

  public convertClusterToGeometry(epsilon: number): RpkGeometry {
    let parentPatchesGeometry: RpkGeometry | null = null;
    if (this.patches !== null && this.patches.length > 0) {
      parentPatchesGeometry = new PatchSet(this.patches, epsilon);
      PatchClusterOctreeNode.addToDeletionCache(parentPatchesGeometry);
    }

    const patchesGeometryList: RpkGeometry[] = [];
    if (parentPatchesGeometry !== null) {
      patchesGeometryList.push(parentPatchesGeometry);
    }

    for (let i = 0; i < 8; i++) {
      let child: RpkGeometry | null = null;
      if (this.children[i] !== null) {
        child = this.children[i]!.convertClusterToGeometry(epsilon);
      }
      if (child !== null) {
        patchesGeometryList.push(child);
      }
    }

    const newGeometry = new Compound(patchesGeometryList, epsilon);
    PatchClusterOctreeNode.addToDeletionCache(newGeometry);
    return newGeometry;
  }

  public print(level: number): void {
    switch (level) {
      case 0:
        process.stdout.write("= PatchClusterOctreeNode ================================================================\n");
        break;
      case 1:
        process.stdout.write("  - ");
        break;
      case 2:
        process.stdout.write("    . ");
        break;
      default:
        process.stdout.write(`      (${level}) `);
        for (let i = 3; i < level; i++) {
          process.stdout.write(" ");
        }
        process.stdout.write("-> ");
        break;
    }

    process.stdout.write(`${(this.patches as Patch[]).length} patches: `);
    for (let i = 0; i < (this.patches as Patch[]).length; i++) {
      process.stdout.write(`[${(this.patches as Patch[])[i]!.id}]`);
    }
    process.stdout.write("\n");

    for (let i = 0; i < 8; i++) {
      if (this.children[i] !== null) {
        this.children[i]!.print(level + 1);
      }
    }
  }
}
