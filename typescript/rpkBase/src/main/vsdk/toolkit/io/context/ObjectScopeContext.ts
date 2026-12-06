import { ParseErrorContext } from "./ParseErrorContext";

export class ObjectScopeContext {
  private readonly objectNamesList: string[]; // Innermost object last

  public constructor() {
    this.objectNamesList = [];
  }

  public destroy(): void {
    this.clear();
  }

  public pushName(name: string): number {
    this.objectNamesList.push(name);
    return ParseErrorContext.MGF_OK;
  }

  public popName(): number {
    const count = this.objectNamesList.length;
    if (count < 1) {
      return ParseErrorContext.MGF_ERROR_UNMATCHED_CONTEXT_CLOSE;
    }
    this.objectNamesList.splice(count - 1, 1);
    return ParseErrorContext.MGF_OK;
  }

  public clear(): void {
    this.objectNamesList.length = 0;
  }

  public getNumberOfOpenObjects(): number {
    return this.objectNamesList.length;
  }

  /**
  @return the name of the innermost open object; there must be one
  */
  public getInnermostName(): string {
    return this.objectNamesList[this.objectNamesList.length - 1]!;
  }
}
