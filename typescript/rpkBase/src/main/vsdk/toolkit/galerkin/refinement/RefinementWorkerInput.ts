import type { WorkerTransferValue } from "@vitral/base/java/concurrent/WorkerProtocol";
import { Logger as VsdkLogger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { SharedArrayAllocator } from "@vitral/base/vsdk/toolkit/common/memoryManagement/SharedArrayAllocator";
import { SharedRegion } from "@vitral/base/vsdk/toolkit/common/memoryManagement/SharedRegion";
import type { Scene } from "../../scene/Scene";
import { SharedSceneInput, type SharedSceneInputData } from "../../scene/SharedSceneInput";
import type { RpkGeometry } from "../../skin/RpkGeometry";
import { GalerkinElement } from "../hierarchicalModel/GalerkinElement";
import type { GalerkinElementTable } from "../hierarchicalModel/GalerkinElementTable";
import type { GalerkinLinkListTable } from "../hierarchicalModel/GalerkinLinkListTable";
import type { GalerkinLinkTable } from "../hierarchicalModel/GalerkinLinkTable";
import { GalerkinState } from "../hierarchicalModel/GalerkinState";

/**
What a parallel Jacobi worker receives once, with the first table layout
(see RefinementWorkers), instead of importing the scene and initializing the
method: the shared scene input, the options of the Galerkin state, and the
bindings of the elements the initialization made (the top-level element of
every face and the cluster elements) to their scene objects.
*/
export interface RefinementWorkerInputData {
  readonly [key: string]: WorkerTransferValue;
  readonly scene: SharedSceneInputData;
  readonly options: { readonly [key: string]: number | boolean | string | number[] };
  readonly faceElements: Int32Array; // Element number of the top-level element of each face
  readonly faceElementIds: Int32Array;
  readonly clusterElements: Int32Array; // Element numbers of the clusters
  readonly clusterElementIds: Int32Array;
  readonly clusterNodes: Int32Array; // Node of the geometry of each cluster (SharedSceneInput)
  readonly clusterFirstChildren: Int32Array; // Into clusterChildren
  readonly clusterChildCounts: Int32Array; // -1 for no list
  readonly clusterChildren: Int32Array; // Element numbers of the irregular sub-elements
  readonly topCluster: number; // Element number, or -1
}

/** A worker's scene and Galerkin state, over the attached tables */
export interface RefinementWorkerSetup {
  readonly scene: Scene;
  readonly galerkinState: GalerkinState;
  readonly epsilon: number; // The main thread's tolerance
}

/**
Capture (main thread) and restore (worker) of the RefinementWorkerInputData
(step 10 of `doc/typeScriptSharedMemoryAllocationPlan.md`). TypeScript
adaptation, without C++ counterpart (C++ threads share one heap).

The worker's handles of the elements of the initialization are
GalerkinElement.ATTACHED_SCENE_OBJECT handles, made once, with the ids the
main thread gave them; all the other elements (the regular sub-elements) get
ATTACHED handles on demand, from their parents.
*/
export class RefinementWorkerInput {
  private constructor() {
  }

  /** Main thread, first parallel Jacobi iteration: the input of the workers */
  public static capture(scene: Scene, galerkinState: GalerkinState, epsilon: number): RefinementWorkerInputData {
    const allocator = new SharedArrayAllocator(new SharedRegion());
    const nodeNumbers = new Map<RpkGeometry, number>();
    const sceneData = SharedSceneInput.capture(scene, allocator, nodeNumbers, epsilon);

    const radianceElements = galerkinState.getRadianceElements();
    const numberOfFaces = scene.getNumberOfFaces();
    const faceElements = allocator.allocateInt32(numberOfFaces);
    const faceElementIds = allocator.allocateInt32(numberOfFaces);
    for (let f = 0; f < numberOfFaces; f++) {
      const element = radianceElements === null ? null : radianceElements.get(f);
      if (!(element instanceof GalerkinElement)) {
        VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "RefinementWorkerInput::capture", "A face without Galerkin element");
      }
      faceElements[f] = (element as GalerkinElement).getNumber();
      faceElementIds[f] = (element as GalerkinElement).getId();
    }

    // The clusters, from the top cluster down, children first
    const clusters: GalerkinElement[] = [];
    const visit = (cluster: GalerkinElement): void => {
      const children = cluster.getIrregularSubElements();
      for (let i = 0; children !== null && i < children.length; i++) {
        const child = children[i] as GalerkinElement;
        if (child.isCluster()) {
          visit(child);
        }
      }
      clusters.push(cluster);
    };
    const topCluster = galerkinState.topCluster;
    if (topCluster !== null && topCluster.isCluster()) {
      visit(topCluster);
    }
    const numberOfClusters = clusters.length;
    let numberOfChildren = 0;
    for (let c = 0; c < numberOfClusters; c++) {
      const children = clusters[c]!.getIrregularSubElements();
      numberOfChildren += children === null ? 0 : children.length;
    }
    const clusterElements = allocator.allocateInt32(numberOfClusters);
    const clusterElementIds = allocator.allocateInt32(numberOfClusters);
    const clusterNodes = allocator.allocateInt32(numberOfClusters);
    const clusterFirstChildren = allocator.allocateInt32(numberOfClusters);
    const clusterChildCounts = allocator.allocateInt32(numberOfClusters);
    const clusterChildren = allocator.allocateInt32(numberOfChildren);
    let k = 0;
    for (let c = 0; c < numberOfClusters; c++) {
      const cluster = clusters[c]!;
      clusterElements[c] = cluster.getNumber();
      clusterElementIds[c] = cluster.getId();
      const geometry = cluster.getGeometry();
      const node = geometry === null ? undefined : nodeNumbers.get(geometry);
      if (node === undefined) {
        VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "RefinementWorkerInput::capture", "A cluster outside the cluster hierarchy");
      }
      clusterNodes[c] = node!;
      const children = cluster.getIrregularSubElements();
      clusterFirstChildren[c] = k;
      clusterChildCounts[c] = children === null ? -1 : children.length;
      for (let i = 0; children !== null && i < children.length; i++) {
        clusterChildren[k++] = (children[i] as GalerkinElement).getNumber();
      }
    }

    return {
      scene: sceneData,
      options: galerkinState.describeOptions(),
      faceElements,
      faceElementIds,
      clusterElements,
      clusterElementIds,
      clusterNodes,
      clusterFirstChildren,
      clusterChildCounts,
      clusterChildren,
      topCluster: topCluster === null ? -1 : topCluster.getNumber(),
    };
  }

  /**
  Worker, first table layout: its scene and Galerkin state, over the attached
  tables of the main thread's state
  */
  public static restore(
    data: RefinementWorkerInputData,
    elements: GalerkinElementTable,
    links: GalerkinLinkTable,
    lists: GalerkinLinkListTable,
  ): RefinementWorkerSetup {
    const nodes: RpkGeometry[] = [];
    const scene = SharedSceneInput.restore(data.scene, nodes);

    const galerkinState = new GalerkinState();
    galerkinState.restoreOptions(data.options);
    galerkinState.setAttachedTables(elements, links, lists);
    galerkinState.setRadianceElements(scene.getRadianceElements());
    galerkinState.setSceneRadiometry(scene.getRadiometry());
    galerkinState.setDirectPotentials(scene.getDirectPotentials());
    GalerkinElement.initializeBasis();

    // The handles of the elements of the initialization
    const made: GalerkinElement[] = [];
    const numberOfFaces = data.faceElements.length;
    for (let f = 0; f < numberOfFaces; f++) {
      const element = new GalerkinElement(galerkinState, data.faceElements[f]!, elements, GalerkinElement.ATTACHED_SCENE_OBJECT);
      element.attachSceneObject(data.faceElementIds[f]!, scene.getFace(f), null);
      scene.getRadianceElements()!.set(f, element);
      made.push(element);
    }
    const numberOfClusters = data.clusterElements.length;
    const clusters: GalerkinElement[] = [];
    for (let c = 0; c < numberOfClusters; c++) {
      const geometry = nodes[data.clusterNodes[c]!]!;
      const element = new GalerkinElement(galerkinState, data.clusterElements[c]!, elements, GalerkinElement.ATTACHED_SCENE_OBJECT);
      element.attachSceneObject(data.clusterElementIds[c]!, null, geometry);
      geometry.radianceData = element;
      clusters.push(element);
      made.push(element);
    }
    for (let i = 0; i < made.length; i++) {
      made[i]!.attachParentFromColumn();
    }
    for (let c = 0; c < numberOfClusters; c++) {
      const count = data.clusterChildCounts[c]!;
      if (count < 0) {
        continue;
      }
      const first = data.clusterFirstChildren[c]!;
      const children: GalerkinElement[] = [];
      for (let i = 0; i < count; i++) {
        children.push(elements.getElement(data.clusterChildren[first + i]!)!);
      }
      clusters[c]!.setIrregularSubElements(children);
    }
    galerkinState.topCluster = data.topCluster < 0 ? null : elements.getElement(data.topCluster);
    return { scene, galerkinState, epsilon: data.scene.epsilon };
  }
}
