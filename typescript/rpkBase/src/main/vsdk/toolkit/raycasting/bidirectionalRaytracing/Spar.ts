import { ColorRgbMutable } from "../../common/color/ColorRgbMutable";
import { RadianceMethod } from "../../scene/RadianceMethod";
import { BsdfComp } from "../common/BsdfComp";
import { SimpleRaytracingPathNode } from "../common/SimpleRaytracingPathNode";
import { BiPath } from "./BiPath";
import { ContribHandler } from "./ContribHandler";
import { SparConfig } from "./SparConfig";
import { SparList } from "./SparList";
import { SparPathGroupInfo } from "./SparPathGroupInfo";

export class Spar {
  // Contributions not above this average are taken as zero
  protected static readonly ZERO_EPSILON = 1e-12;

  public m_contrib: ContribHandler[];
  public m_sparList: SparList[];

  public constructor() {
    this.m_contrib = new Array<ContribHandler>(SparPathGroupInfo.MAX_PATH_GROUPS);
    this.m_sparList = new Array<SparList>(SparPathGroupInfo.MAX_PATH_GROUPS);

    for (let i = 0; i < SparPathGroupInfo.MAX_PATH_GROUPS; i++) {
      this.m_contrib[i] = new ContribHandler();
      this.m_sparList[i] = new SparList();
    }
  }

  public init(config: SparConfig, radianceMethod: RadianceMethod | null): void {
    void radianceMethod;
    for (let i = 0; i < SparPathGroupInfo.MAX_PATH_GROUPS; i++) {
      this.m_contrib[i]!.init(config.baseConfig!.maximumPathDepth);
      this.m_sparList[i]!.clear();
    }
  }

  public parseAndInit(group: number, regExp: string | null): void {
    if (regExp === null) {
      return;
    }

    let beginPos = 0;
    let endPos = 0;

    while (endPos < regExp.length) {
      if (regExp.charAt(endPos) === ",") {
        this.m_contrib[group]!.addRegExp(regExp.substring(beginPos, endPos));
        beginPos = endPos + 1;
      }

      endPos++;
    }

    if (beginPos !== endPos) {
      this.m_contrib[group]!.addRegExp(regExp.substring(beginPos, endPos));
    }
  }

  /**
  Handles a bidirectional path. Image contribution
  is returned. Normally this is a contribution for the pixel
  affected by the path
  */
  public handlePath(config: SparConfig, path: BiPath): ColorRgbMutable {
    void config;
    void path;
    return new ColorRgbMutable(0.0, 0.0, 0.0);
  }

  /**
  Evaluates the radiance function with a certain contrib handler
  */
  public evalFunction(config: SparConfig, contrib: ContribHandler, path: BiPath): ColorRgbMutable {
    // First readout is filled in the path
    const readoutNode = (path.m_lightSize === 0 ? path.m_eyeEndNode : path.m_lightPath)!;
    const oldComp = new BsdfComp(readoutNode.m_bsdfComp);

    this.getStoredRadiance(config, readoutNode);

    const color = contrib.compute(path);

    // Restore
    readoutNode.m_bsdfComp = oldComp;

    return color;
  }

  /**
  Standard bi-path pdf evaluation, with weight 1. Returns weight / pdf
  */
  public evalPdfAndWeight(config: SparConfig, path: BiPath): number {
    void config;
    let pdf = path.evalPdfAcc();

    if (path.m_lightSize === 1) {
      // Account for the importance sampling of the light point
      pdf = pdf * path.m_pdfLNE / path.m_lightEndNode!.m_pdfFromPrev;
    }

    return 1.0 / pdf;
  }

  /**
  Replaces the bsdf components of the readout node by the stored radiance
  */
  public getStoredRadiance(config: SparConfig, node: SimpleRaytracingPathNode): void {
    void config;
    node.m_bsdfComp.Clear();
  }
}
