import { ColorRgbMutable } from "@vitral/base/vsdk/toolkit/common/color/ColorRgbMutable";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd";
import { SimpleRaytracingPathNode } from "../common/SimpleRaytracingPathNode";
import { BidirectionalPathRaytracerConfig } from "./BidirectionalPathRaytracerConfig";
import { MultipleImportanceSampling } from "@vitral/base/vsdk/toolkit/render/sampling/MultipleImportanceSampling";

export class BiPath {
  public eyePath: SimpleRaytracingPathNode | null = null;
  public eyeEndNode: SimpleRaytracingPathNode | null = null;
  public eyeSize = 0;

  public lightPath: SimpleRaytracingPathNode | null = null;
  public lightEndNode: SimpleRaytracingPathNode | null = null;
  public lightSize = 0;

  public pdfLNE = 0.0;

  public dirEL: Vector3Dd;
  public dirLE: Vector3Dd;

  public geomConnect = 0.0;

  public constructor() {
    this.dirEL = new Vector3Dd();
    this.dirLE = new Vector3Dd();
    this.init();
  }

  public init(): void {
    this.lightPath = null;
    this.lightEndNode = null;
    this.eyePath = null;
    this.eyeEndNode = null;
    this.eyeSize = 0;
    this.lightSize = 0;
    this.pdfLNE = 0.0;
    this.geomConnect = 0.0;
  }

  public evalRadiance(): ColorRgbMutable {
    const col = new ColorRgbMutable();
    let factor = 1.0;

    col.setMonochrome(1.0);

    let node = this.eyePath;

    for (let i = 0; i < this.eyeSize; i++) {
      col.selfScalarProduct(node!.getBsdfEval());
      factor *= node!.getGeometricFactor();
      node = node!.next();
    }

    node = this.lightPath;

    for (let i = 0; i < this.lightSize; i++) {
      col.selfScalarProduct(node!.getBsdfEval());
      factor *= node!.getGeometricFactor();
      node = node!.next();
    }

    factor *= this.geomConnect;

    col.scale(factor);

    return col;
  }

  /**
  Product of the geometry factors of all nodes and of the connection
  */
  public computeTotalGeomFactor(): number {
    let factor = 1.0;
    let node = this.eyePath;

    for (let i = 0; i < this.eyeSize; i++) {
      factor *= node!.getGeometricFactor();
      node = node!.next();
    }

    node = this.lightPath;

    for (let i = 0; i < this.lightSize; i++) {
      factor *= node!.getGeometricFactor();
      node = node!.next();
    }

    factor *= this.geomConnect; // Next event ray geometry factor

    return factor;
  }

  public evalPdfAcc(): number {
    let pdfAcc = 1.0;

    let node = this.eyePath;

    for (let i = 0; i < this.eyeSize; i++) {
      pdfAcc *= node!.getPdfFromPrev();
      node = node!.next();
    }

    node = this.lightPath;

    for (let i = 0; i < this.lightSize; i++) {
      pdfAcc *= node!.getPdfFromPrev();
      node = node!.next();
    }

    return pdfAcc;
  }

  public evalPdfAndWeight(
    baseConfig: BidirectionalPathRaytracerConfig,
    pPdf: number[] | null,
    pWeight: number[] | null
  ): number {
    let currentConnect: number;
    const pdfAcc = this.evalPdfAcc();
    let pdfSum: number;
    let currentPdf: number;
    let newPdf: number;
    let c: number;
    let nextNode: SimpleRaytracingPathNode | null;
    let realPdf: number;
    let tmpPdf: number;
    let weight: number;

    currentConnect = this.eyeSize;

    currentPdf = pdfAcc;

    if (this.eyeSize === 1) {
      c = baseConfig.totalSamples;
    }
    else {
      c = baseConfig.samplesPerPixel;
    }

    if (this.lightSize === 1) {
      realPdf = pdfAcc * this.pdfLNE / this.lightEndNode!.getPdfFromPrev();
    }
    else {
      realPdf = pdfAcc;
    }

    weight = MultipleImportanceSampling.power(c * realPdf);
    pdfSum = weight;

    nextNode = this.lightEndNode;

    while (currentConnect < this.eyeSize + this.lightSize) {
      currentConnect++;

      newPdf = currentPdf * nextNode!.getPdfFromNext() / nextNode!.getPdfFromPrev();

      if (currentConnect - 1 >= baseConfig.minimumPathDepth) {
        newPdf *= nextNode!.getRrPdfFromNext();
      }

      if (currentConnect === 1) {
        c = baseConfig.totalSamples;
      }
      else {
        c = baseConfig.samplesPerPixel;
      }

      if (currentConnect === this.eyeSize + this.lightSize - 1) {
        tmpPdf = newPdf * this.pdfLNE / nextNode!.previous()!.getPdfFromPrev();
      }
      else {
        tmpPdf = newPdf;
      }

      pdfSum += MultipleImportanceSampling.power(c * tmpPdf);

      currentPdf = newPdf;
      nextNode = nextNode!.previous();
    }

    nextNode = this.eyeEndNode;
    currentConnect = this.eyeSize;
    currentPdf = pdfAcc;

    while (currentConnect > 1) {
      currentConnect--;

      newPdf = currentPdf * nextNode!.getPdfFromNext() / nextNode!.getPdfFromPrev();

      if (this.eyeSize + this.lightSize - 2 - currentConnect >= baseConfig.minimumPathDepth) {
        newPdf *= nextNode!.getRrPdfFromNext();
      }

      if (currentConnect === 1) {
        c = baseConfig.totalSamples;
      }
      else {
        c = baseConfig.samplesPerPixel;
      }

      if (currentConnect === this.eyeSize + this.lightSize - 1) {
        // A path that ends in the background can not be generated from
        // a light: its pdfFromNext is 0
        tmpPdf = nextNode!.getPdfFromNext() > 0.0 ? newPdf * this.pdfLNE / nextNode!.getPdfFromNext() : 0.0;
      }
      else {
        tmpPdf = newPdf;
      }

      pdfSum += MultipleImportanceSampling.power(c * tmpPdf);

      currentPdf = newPdf;
      nextNode = nextNode!.previous();
    }

    weight = weight / pdfSum;

    if (pWeight !== null && pWeight.length > 0) {
      pWeight[0] = weight;
    }

    if (pPdf !== null && pPdf.length > 0) {
      pPdf[0] = realPdf;
    }

    return weight / realPdf;
  }
}
