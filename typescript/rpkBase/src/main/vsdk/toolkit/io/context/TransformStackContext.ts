import { TransformContext } from "./TransformContext";
import { TransformSequenceContext } from "./TransformSequenceContext";

export class TransformStackContext {
  public xid: number; // Unique transform id
  public xac: number; // Context argument count
  public rev: number; // Boolean true if vertices reversed
  public xf: TransformContext; // Cumulative transformation
  public transformationArray: TransformSequenceContext | null;
  // The arguments of this "xf" entity (without the entity name), as written;
  // an array "-a n" is applied as the iteration "-i counter"
  public arguments: string[];
  public prev: TransformStackContext | null; // Previous transformation context

  public constructor() {
    this.xid = 0;
    this.xac = 0;
    this.rev = 0;
    this.xf = new TransformContext();
    this.transformationArray = null;
    this.arguments = [];
    this.prev = null;
  }
}
