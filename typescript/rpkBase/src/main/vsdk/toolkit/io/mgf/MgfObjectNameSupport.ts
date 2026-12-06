import { ParseErrorContext } from "../context/ParseErrorContext";
import { ParseRuntimeContext } from "../context/ParseRuntimeContext";
import { TokenValidationContext } from "../context/TokenValidationContext";
import { MgfEntityControl } from "./MgfEntityControl";
import { MgfSceneBuilder } from "../mgfBuilder/MgfSceneBuilder";

/**
Hierarchical object names tracking.
*/
export class MgfObjectNameSupport {
  private constructor() {
  }

  public static mgfObjectNewSurface(context: ParseRuntimeContext): void {
    (context.geometryBuildState.sceneBuilder as MgfSceneBuilder).beginSurface();
    context.inSurface = true;
    context.geometryBuildState.inSurface = true;
  }

  /**
  Handle object entity statement.
  */
  private static handleObject2Entity(av: string[], context: ParseRuntimeContext): number {
    const ac = av.length;
    if (ac === 1) {
      // Just pop top object
      return context.objectHierarchyState.popName();
    }
    if (ac !== 2) {
      return ParseErrorContext.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
    }
    if (!TokenValidationContext.isName(av[1]!)) {
      return ParseErrorContext.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
    }
    return context.objectHierarchyState.pushName(av[1]!);
  }

  public static mgfObjectSurfaceDone(context: ParseRuntimeContext): void {
    if (context.readerContext !== null && context.readerContext.inputLine !== null) {
      const head = context.readerContext.inputLine;
      if (head.length >= 2 && head.charAt(0) === "o" && head.charAt(1) === " ") {
        let tail = head.substring(2);
        if (tail.length > 0) {
          tail = tail.trim();
          context.currentObjectName = tail;
          context.geometryBuildState.currentObjectName = tail;
        }
      }
    }

    if ((context.geometryBuildState.sceneBuilder as MgfSceneBuilder).endSurface(context.currentObjectName)) {
      context.currentObjectName = "";
      context.geometryBuildState.currentObjectName = "";
    }
    context.inSurface = false;
    context.geometryBuildState.inSurface = false;
  }

  /**
  Reports each object still open at the end of the input as an error,
  innermost first, and closes it as an "o" line would: the geometry read is
  kept, as after any other error of the input
  */
  public static closeObjectsOpenAtEnd(context: ParseRuntimeContext): void {
    const endOfObject: string[] = ["o"];
    while (context.objectHierarchyState.getNumberOfOpenObjects() > 0) {
      const message =
        "Object '" + context.objectHierarchyState.getInnermostName() + "' is not closed at the end of the file";
      MgfEntityControl.doError(message, context);
      MgfObjectNameSupport.handleObjectEntity(endOfObject, context);
    }
  }

  public static handleObjectEntity(argv: string[], context: ParseRuntimeContext): number {
    const builder = context.geometryBuildState.sceneBuilder as MgfSceneBuilder;
    if (argv.length > 1) {
      // Beginning of a new object
      if (context.inSurface) {
        MgfObjectNameSupport.mgfObjectSurfaceDone(context);
      }

      if (!builder.beginObject()) {
        MgfEntityControl.doError("Objects are nested too deep for this program. Recompile with larger MgfRpkSceneBuilder::MAXIMUM_GEOMETRY_STACK_DEPTH constant", context);
      }

      MgfObjectNameSupport.mgfObjectNewSurface(context);
    }
    else {
      // End of object definition
      if (context.inSurface) {
        MgfObjectNameSupport.mgfObjectSurfaceDone(context);
      }

      const result = builder.endObject();
      if (result === MgfSceneBuilder.OBJECT_STACK_UNDERFLOW) {
        MgfEntityControl.doError("Object stack underflow ... unbalanced 'o' contexts?", context);
      }
      else if (result === MgfSceneBuilder.OBJECT_CLOSED_WITH_GEOMETRY) {
        MgfObjectNameSupport.mgfObjectNewSurface(context);
      }
    }

    return MgfObjectNameSupport.handleObject2Entity(argv, context);
  }

  public static mgfObjectFreeMemory(context: ParseRuntimeContext): void {
    if (context !== null) {
      context.objectHierarchyState.clear();
    }
  }
}
