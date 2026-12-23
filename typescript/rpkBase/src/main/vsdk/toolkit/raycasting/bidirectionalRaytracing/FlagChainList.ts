import { ColorRgbMutable } from "@vitral/base/vsdk/toolkit/common/color/ColorRgbMutable";
import { Logger as VsdkLogger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { BiPath } from "./BiPath";
import { FlagChain } from "./FlagChain";

/**
List of flag chains, in insertion order. All chains in a list have the same
length. The list owns copies of the chains added to it.
*/
export class FlagChainList {
  private chains: FlagChain[];
  public length: number;
  public count: number;

  public constructor() {
    this.chains = [];
    this.length = 0;
    this.count = 0;
  }

  public getLength(): number {
    return this.length;
  }

  public getCount(): number {
    return this.count;
  }

  public clear(): void {
    this.chains.length = 0;
    this.count = 0;
    this.length = 0;
  }

  public add(list: FlagChainList): void;
  public add(chain: FlagChain): void;
  public add(listOrChain: FlagChainList | FlagChain): void {
    if (listOrChain instanceof FlagChainList) {
      // Add all chains in 'list' (the size is read once, so a list may be
      // added to itself)
      const list = listOrChain;
      const listSize = list.chains.length;

      for (let i = 0; i < listSize; i++) {
        this.add(list.chains[i]!);
      }
      return;
    }

    const chain = listOrChain;
    if (this.count > 0) {
      if (chain.length !== this.length) {
        VsdkLogger.reportMessage(this, VsdkLogger.ERROR, "CChainList::add", "Wrong length flag chain inserted!");
        return;
      }
    }
    else {
      this.length = chain.length;
    }

    this.count++;
    this.chains.push(new FlagChain(chain));
  }

  public addDisjoint(chain: FlagChain): void {
    if (this.count > 0) {
      if (chain.length !== this.length) {
        VsdkLogger.reportMessage(this, VsdkLogger.ERROR, "CChainList::add", "Wrong length flag chain inserted!");
        return;
      }
    }
    else {
      this.length = chain.length;
    }

    let found = false;

    for (let i = 0; i < this.chains.length && !found; i++) {
      found = FlagChain.compare(this.chains[i]!, chain);
    }

    if (!found) {
      this.count++;
      this.chains.push(new FlagChain(chain));
    }
  }

  public compute(path: BiPath): ColorRgbMutable {
    const result = new ColorRgbMutable();
    result.clear();

    for (let i = 0; i < this.chains.length; i++) {
      const tmpCol = this.chains[i]!.compute(path);
      result.add(tmpCol, result);
    }

    return result;
  }

  /**
  The caller owns the returned list.
  */
  public simplify(): FlagChainList {
    // Try a simple simplification scheme, just comparing pair wise chains
    const newList = new FlagChainList();
    const listSize = this.chains.length;

    if (listSize > 0) {
      let c1 = this.chains[0]!;

      for (let i = 1; i < listSize; i++) {
        const c2 = this.chains[i]!;
        const cCombined = FlagChain.combine(c1, c2);
        if (cCombined !== null) {
          // Combined
          c1 = cCombined;
        }
        else {
          newList.add(c1);
          c1 = c2;
        }
      }

      // Add final chain still in c1
      newList.add(c1);
    }

    return newList;
  }
}
