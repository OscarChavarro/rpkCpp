import { ColorRgbMutable } from "@vitral/base/vsdk/toolkit/common/color/ColorRgbMutable";
import { Rand48 } from "@vitral/base/vsdk/toolkit/mathCore/numericalAnalysis/pseudoRandomNumberGeneration/Rand48";
import { Logger as VsdkLogger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { Numeric } from "../../environment/geometry/elements/Numeric";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd";
import { Niederreiter31 } from "@vitral/base/vsdk/toolkit/mathCore/numericalAnalysis/lowDiscrepancySequences/Niederreiter31";
import { RpkBackground } from "../../scene/RpkBackground";
import { CameraRaySampler } from "@vitral/base/vsdk/toolkit/environment/camera/CameraRaySampler";
import { SceneQuery } from "../../scene/SceneQuery";
import type { SceneQueryWorkspace } from "../../scene/SceneQuery";
import { PathRayType } from "@vitral/base/vsdk/toolkit/render/sampling/PathRayType";
import { SimpleRaytracingPathNode } from "../common/SimpleRaytracingPathNode";
import { NextEventSampler } from "./NextEventSampler";
import { SampleConnectionFlags } from "./SampleConnectionFlags";
import { Sampler } from "./Sampler";
import { SurfaceSampler } from "./SurfaceSampler";
import { ScatteringComponent } from "@vitral/base/vsdk/toolkit/environment/material/ScatteringComponent";

export class SamplerConfig {
  public pointSampler: Sampler | null;
  public dirSampler: Sampler | null;
  public surfaceSampler: SurfaceSampler | null;
  public neSampler: NextEventSampler | null;

  public useQMC: boolean;
  public qmcDepth: number;
  public qmcSeed: number[] | null;

  public minDepth: number;
  public maxDepth: number;

  public constructor() {
    this.useQMC = false;
    this.qmcDepth = 0;
    this.minDepth = 0;
    this.maxDepth = 0;
    this.pointSampler = null;
    this.dirSampler = null;
    this.surfaceSampler = null;
    this.neSampler = null;
    this.qmcSeed = null;

    this.clearVars();
    this.init();
  }

  public clearVars(): void {
    this.pointSampler = null;
    this.dirSampler = null;
    this.surfaceSampler = null;
    this.neSampler = null;
    this.qmcSeed = null;
  }

  public releaseVars(): void {
    this.pointSampler = null;
    this.dirSampler = null;
    this.surfaceSampler = null;
    this.neSampler = null;
    this.qmcSeed = null;
  }

  public init(): void;
  public init(useQMC: boolean, qmcDepth: number): void;
  public init(useQMC?: boolean, qmcDepth?: number): void {
    this.useQMC = useQMC ?? false;
    this.qmcDepth = qmcDepth ?? 0;

    if (this.useQMC) {
      this.qmcSeed = new Array<number>(this.qmcDepth);

      for (let i = 0; i < this.qmcDepth; i++) {
        this.qmcSeed[i] = globalThis.Math.floor(Rand48.drand48() * 2147483647.0);
        process.stdout.write(`Seed ${this.qmcSeed[i]}\n`);
      }
    }
    else {
      this.qmcSeed = null;
    }
  }

  public getRand(depth: number, x1: number[], x2: number[]): void {
    if (x1.length === 0 || x2.length === 0) {
      return;
    }

    if (!this.useQMC || depth >= this.qmcDepth || this.qmcSeed === null) {
      x1[0] = Rand48.drand48();
      x2[0] = Rand48.drand48();
    }
    else {
      if (depth === 0 || depth === 2) {
        x1[0] = Rand48.drand48();
        x2[0] = Rand48.drand48();
      }
      else if (depth === 1) {
        const niederreiter = new Niederreiter31();
        const nrs: Niederreiter31.Point = [0, 0, 0, 0];
        niederreiter.getPoint(this.qmcSeed[1]!++, nrs);
        x1[0] = niederreiter.toUnitInterval(nrs[0]);
        x2[0] = niederreiter.toUnitInterval(nrs[1]);
      }
      else {
        process.stdout.write(`Hmmmm MD ${this.qmcDepth} D${depth}\n`);
        x1[0] = Rand48.drand48();
        x2[0] = Rand48.drand48();
      }
    }
  }

  public traceNode(
    camera: CameraRaySampler,
    sceneQuery: SceneQuery,
    sceneSceneQueryWorkspace: SceneQueryWorkspace,
    sceneBackground: RpkBackground | null,
    nextNode: SimpleRaytracingPathNode | null,
    x1: number,
    x2: number,
    flags: number,
    epsilon: number
  ): SimpleRaytracingPathNode | null {
    if (nextNode === null) {
      nextNode = new SimpleRaytracingPathNode();
    }

    const lastNode = nextNode.previous();

    if (lastNode === null) {
      if (this.pointSampler === null) {
        VsdkLogger.reportMessage(this, VsdkLogger.WARNING, "SamplerConfig::traceNode", "Point sampler not configured");
        return null;
      }
      if (!this.pointSampler.sample(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, null, null, nextNode, x1, x2, epsilon)) {
        VsdkLogger.reportMessage(this, VsdkLogger.WARNING, "SamplerConfig::traceNode", "Point sampler failed");
        return null;
      }
    }
    else if (lastNode.getDepth() === 0) {
      if (lastNode.getDepth() + 1 < this.maxDepth) {
        if (this.dirSampler === null) {
          VsdkLogger.reportMessage(this, VsdkLogger.WARNING, "SamplerConfig::traceNode", "Direction sampler not configured");
          lastNode.setRayType(PathRayType.STOPS);
          return null;
        }
        if (!this.dirSampler.sample(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, null, lastNode, nextNode, x1, x2, epsilon)) {
          lastNode.setRayType(PathRayType.STOPS);
          return null;
        }
      }
      else {
        lastNode.setRayType(PathRayType.STOPS);
        return null;
      }
    }
    else {
      if (lastNode.getDepth() + 1 < this.maxDepth) {
        if (this.surfaceSampler === null) {
          VsdkLogger.reportMessage(this, VsdkLogger.WARNING, "SamplerConfig::traceNode", "Surface sampler not configured");
          lastNode.setRayType(PathRayType.STOPS);
          return null;
        }
        if (!this.surfaceSampler.sample(
          camera,
          sceneQuery,
          sceneSceneQueryWorkspace,
          sceneBackground,
          lastNode.previous(),
          lastNode,
          nextNode,
          x1,
          x2,
          epsilon,
          lastNode.getDepth() >= this.minDepth,
          flags
        )) {
          lastNode.setRayType(PathRayType.STOPS);
          return null;
        }
      }
      else {
        lastNode.setRayType(PathRayType.STOPS);
        return null;
      }
    }

    if (nextNode.getDepth() > 0) {
      nextNode.assignBsdfAndNormal();
    }

    return nextNode;
  }

  public tracePath(
    camera: CameraRaySampler,
    sceneQuery: SceneQuery,
    sceneSceneQueryWorkspace: SceneQueryWorkspace,
    sceneBackground: RpkBackground | null,
    nextNode: SimpleRaytracingPathNode | null,
    epsilon: number,
    flags: number
  ): SimpleRaytracingPathNode | null {
    const x1 = [0.0];
    const x2 = [0.0];

    if (nextNode === null || nextNode.previous() === null) {
      this.getRand(0, x1, x2);
    }
    else {
      this.getRand(nextNode.previous()!.getDepth() + 1, x1, x2);
    }

    const sampledNode = this.traceNode(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, nextNode, x1[0]!, x2[0]!, flags, epsilon);

    let continueTrace = sampledNode !== null;
    if (continueTrace && sceneBackground !== null && sampledNode!.ends()) {
      continueTrace = false;
    }

    if (continueTrace) {
      sampledNode!.ensureNext();
      this.tracePath(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, sampledNode!.next(), epsilon, flags);
    }

    return sampledNode;
  }

  public tracePathDefault(
    camera: CameraRaySampler,
    sceneQuery: SceneQuery,
    sceneSceneQueryWorkspace: SceneQueryWorkspace,
    sceneBackground: RpkBackground | null,
    nextNode: SimpleRaytracingPathNode | null,
    epsilon: number
  ): SimpleRaytracingPathNode | null {
    return this.tracePath(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, nextNode, epsilon, ScatteringComponent.SCATTERING_ALL);
  }

  public static pathNodeConnect(
    camera: CameraRaySampler,
    nodeX: SimpleRaytracingPathNode,
    nodeY: SimpleRaytracingPathNode,
    eyeConfig: SamplerConfig,
    lightConfig: SamplerConfig,
    flags: number,
    epsilon: number,
    bsdfFlagsE: number,
    bsdfFlagsL: number,
    pDirEl: Vector3Dd | null
  ): number;
  public static pathNodeConnect(
    camera: CameraRaySampler,
    nodeX: SimpleRaytracingPathNode,
    nodeY: SimpleRaytracingPathNode,
    eyeConfig: SamplerConfig,
    lightConfig: SamplerConfig,
    flags: number,
    epsilon: number,
    pDirEl: Vector3Dd | null
  ): number;
  public static pathNodeConnect(
    camera: CameraRaySampler,
    nodeX: SimpleRaytracingPathNode,
    nodeY: SimpleRaytracingPathNode,
    eyeConfig: SamplerConfig,
    lightConfig: SamplerConfig,
    flags: number,
    epsilon: number,
    bsdfFlagsEOrDir: number | Vector3Dd | null,
    bsdfFlagsL?: number,
    pDirEl?: Vector3Dd | null
  ): number {
    let bsdfFlagsE: number;
    let bsdfFlagsLValue: number;
    let outDirEl: Vector3Dd | null;

    if (typeof bsdfFlagsEOrDir === "number") {
      bsdfFlagsE = bsdfFlagsEOrDir;
      bsdfFlagsLValue = bsdfFlagsL ?? ScatteringComponent.SCATTERING_ALL;
      outDirEl = pDirEl ?? null;
    }
    else {
      bsdfFlagsE = ScatteringComponent.SCATTERING_ALL;
      bsdfFlagsLValue = ScatteringComponent.SCATTERING_ALL;
      outDirEl = bsdfFlagsEOrDir as Vector3Dd | null;
    }

    const nodeEP = nodeX.previous();
    const nodeLP = nodeY.previous();
    const pdf = [0.0];
    const pdfRR = [0.0];

    let dirLE = new Vector3Dd();
    let dirEL = new Vector3Dd();

    dirEL = nodeY.hit.getPoint().subtract(nodeX.hit.getPoint());
    const dist2 = dirEL.lengthSquared();
    const dist = globalThis.Math.sqrt(dist2);
    dirEL = dirEL.multiplyByInverse(dist, epsilon);
    dirLE = dirEL.multiply(-1.0);

    if (outDirEl !== null) {
      outDirEl = dirEL;
    }

    if ((flags & SampleConnectionFlags.CONNECT_EL) !== 0) {
      if (nodeX.getDepth() < eyeConfig.maxDepth - 1) {
        if (nodeEP === null) {
          if (eyeConfig.dirSampler === null) {
            pdf[0] = 0.0;
          }
          else {
            pdf[0] = eyeConfig.dirSampler.evalPDF(camera, nodeX, nodeY, epsilon);
          }
          pdfRR[0] = 1.0;
        }
        else if (eyeConfig.surfaceSampler === null) {
          pdf[0] = 0.0;
          pdfRR[0] = 0.0;
        }
        else {
          eyeConfig.surfaceSampler.evalPDF(camera, nodeX, nodeY, epsilon, bsdfFlagsE, pdf, pdfRR);
        }
      }
      else {
        pdf[0] = 0.0;
        pdfRR[0] = 0.0;
      }

      nodeY.setPdfFromNext(pdf[0]!);
      nodeY.setRrPdfFromNext(pdfRR[0]!);

      if ((flags & SampleConnectionFlags.FILL_OTHER_PDF) !== 0 && nodeLP !== null) {
        if (nodeX.getDepth() < eyeConfig.maxDepth - 2 && lightConfig.surfaceSampler !== null) {
          lightConfig.surfaceSampler.EvalPDFPrev(nodeX, nodeY, nodeLP, bsdfFlagsE, pdf, pdfRR, epsilon);
        }
        else {
          pdf[0] = 0.0;
          pdfRR[0] = 0.0;
        }

        nodeLP.setPdfFromNext(pdf[0]!);
        nodeLP.setRrPdfFromNext(pdfRR[0]!);
      }
    }

    if ((flags & SampleConnectionFlags.CONNECT_LE) !== 0) {
      if (nodeY.getDepth() < lightConfig.maxDepth - 1) {
        if (nodeLP === null) {
          if (lightConfig.dirSampler === null) {
            pdf[0] = 0.0;
          }
          else {
            pdf[0] = lightConfig.dirSampler.evalPDF(camera, nodeY, nodeX, epsilon);
          }
          pdfRR[0] = 1.0;
        }
        else if (lightConfig.surfaceSampler === null) {
          pdf[0] = 0.0;
          pdfRR[0] = 0.0;
        }
        else {
          lightConfig.surfaceSampler.evalPDF(camera, nodeY, nodeX, epsilon, bsdfFlagsLValue, pdf, pdfRR);
        }
      }
      else {
        pdf[0] = 0.0;
        pdfRR[0] = 0.0;
      }

      nodeX.setPdfFromNext(pdf[0]!);
      nodeX.setRrPdfFromNext(pdfRR[0]!);

      if ((flags & SampleConnectionFlags.FILL_OTHER_PDF) !== 0 && nodeEP !== null) {
        if (nodeY.getDepth() < lightConfig.maxDepth - 2 && lightConfig.surfaceSampler !== null) {
          lightConfig.surfaceSampler.EvalPDFPrev(nodeY, nodeX, nodeEP, bsdfFlagsLValue, pdf, pdfRR, epsilon);
        }
        else {
          pdf[0] = 0.0;
          pdfRR[0] = 0.0;
        }

        nodeEP.setPdfFromNext(pdf[0]!);
        nodeEP.setRrPdfFromNext(pdfRR[0]!);
      }
    }

    if (nodeEP === null) {
      nodeX.getBsdfEval().setMonochrome(1.0);
      nodeX.bsdfComp.Clear();
      nodeX.bsdfComp.Fill(nodeX.getBsdfEval(), ScatteringComponent.REFLECTION_DIFFUSE);
    }
    else if (eyeConfig.surfaceSampler !== null) {
      nodeX.setBsdfEval(eyeConfig.surfaceSampler.DoBsdfEval(
        nodeX.useBsdf,
        nodeX.hit,
        nodeX.inBsdf,
        nodeX.outBsdf,
        nodeX.getInDirF(),
        dirEL,
        bsdfFlagsE,
        nodeX.bsdfComp, epsilon
      ));
    }
    else {
      nodeX.getBsdfEval().clear();
      nodeX.bsdfComp.Clear();
    }

    if (nodeLP === null) {
      if (nodeY.hit.getMaterial() === null || !nodeY.hit.getMaterial()!.hasEmission()) {
        nodeY.getBsdfEval().clear();
      }
      else {
        const lightContextOk = [false];
        const lightContext = nodeY.hit.shadingPoint(lightContextOk, epsilon);
        if (!lightContextOk[0]) {
          nodeY.getBsdfEval().clear();
        }
        else {
          nodeY.setBsdfEval(new ColorRgbMutable(nodeY.hit.getMaterial()!.emissionEvaluate(lightContext, dirLE, bsdfFlagsLValue, null)));
        }
      }
      nodeY.bsdfComp.Clear();
      nodeY.bsdfComp.Fill(nodeY.getBsdfEval(), ScatteringComponent.REFLECTION_DIFFUSE);
    }
    else if (lightConfig.surfaceSampler !== null) {
      nodeY.setBsdfEval(lightConfig.surfaceSampler.DoBsdfEval(
        nodeY.useBsdf,
        nodeY.hit,
        nodeY.inBsdf,
        nodeY.outBsdf,
        nodeY.getInDirF(),
        dirLE,
        bsdfFlagsLValue,
        nodeY.bsdfComp, epsilon
      ));
    }
    else {
      nodeY.getBsdfEval().clear();
      nodeY.bsdfComp.Clear();
    }

    const cosA = -dirEL.dotProduct(nodeY.getNormal());
    const geom = globalThis.Math.abs(cosA * nodeX.getNormal().dotProduct(dirEL) / dist2);

    return geom;
  }
}
