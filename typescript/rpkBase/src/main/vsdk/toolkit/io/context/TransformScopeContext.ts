import { TransformStackContext } from "./TransformStackContext";

/**
The stack of open "xf" transforms: transformContext is the innermost one,
each context owns its arguments and its array, and prev links the
enclosing ones.
*/
export class TransformScopeContext {
  public transformContext: TransformStackContext | null;

  public constructor() {
    this.transformContext = null;
  }

  // Cumulative argument count of a context and the enclosing ones
  public argumentCountFor(context: TransformStackContext | null): number {
    return context === null ? 0 : context.xac;
  }

  public freeTransformContext(context: TransformStackContext | null): void {
    if (context === null) {
      return;
    }
    context.transformationArray = null;
  }
}
