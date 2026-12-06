package vsdk.toolkit.io.mgf;

import java.util.ArrayList;
import vsdk.toolkit.io.context.ParseErrorContext;
import vsdk.toolkit.io.context.ParseRuntimeContext;
import vsdk.toolkit.io.context.TokenValidationContext;
import vsdk.toolkit.io.mgfBuilder.MgfSceneBuilder;

/**
Hierarchical object names tracking
*/
public class MgfObjectNameSupport {
    public static void mgfObjectNewSurface(ParseRuntimeContext context) {
        context.geometryBuildState.sceneBuilder.beginSurface();
        context.inSurface = true;
        context.geometryBuildState.inSurface = true;
    }

    /**
    Handle an object entity statement
    */
    private static int handleObject2Entity(ArrayList<String> av, ParseRuntimeContext context) {
        final long ac = av.size();
        if (ac == 1) {
            // Just pop top object
            return context.objectHierarchyState.popName();
        }
        if (ac != 2) {
            return ParseErrorContext.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
        }
        if (!TokenValidationContext.isName(av.get(1))) {
            return ParseErrorContext.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        return context.objectHierarchyState.pushName(av.get(1));
    }

    public static void mgfObjectSurfaceDone(ParseRuntimeContext context) {
        if (context.readerContext != null && context.readerContext.inputLine != null) {
            String head = context.readerContext.inputLine;
            if (head.length() >= 2 && head.charAt(0) == 'o' && head.charAt(1) == ' ') {
                final String tail = head.substring(2);
                if (tail.length() > 0) {
                    // The line keeps its end of line character
                    context.currentObjectName = tail.substring(0, tail.length() - 1);
                    context.geometryBuildState.currentObjectName = context.currentObjectName;
                }
            }
        }

        if (context.geometryBuildState.sceneBuilder.endSurface(context.currentObjectName)) {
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
    public static void closeObjectsOpenAtEnd(ParseRuntimeContext context) {
        ArrayList<String> endOfObject = new ArrayList<>();
        endOfObject.add("o");
        while (context.objectHierarchyState.getNumberOfOpenObjects() > 0) {
            String message = String.format(
                "Object '%s' is not closed at the end of the file",
                context.objectHierarchyState.getInnermostName());
            MgfEntityControl.doError(message, context);
            handleObjectEntity(endOfObject, context);
        }
    }

    public static int handleObjectEntity(ArrayList<String> argv, ParseRuntimeContext context) {
        MgfSceneBuilder builder = context.geometryBuildState.sceneBuilder;
        if (argv.size() > 1) {
            // Beginning of a new object
            if (context.inSurface) {
                MgfObjectNameSupport.mgfObjectSurfaceDone(context);
            }

            if (!builder.beginObject()) {
                MgfEntityControl.doError("Objects are nested too deep for this program. Recompile with larger MgfRpkSceneBuilder::MAXIMUM_GEOMETRY_STACK_DEPTH constant", context);
            }

            MgfObjectNameSupport.mgfObjectNewSurface(context);
        } else {
            // End of object definition
            if (context.inSurface) {
                MgfObjectNameSupport.mgfObjectSurfaceDone(context);
            }

            final int result = builder.endObject();
            if (result == MgfSceneBuilder.OBJECT_STACK_UNDERFLOW) {
                MgfEntityControl.doError("Object stack underflow ... unbalanced 'o' contexts?", context);
            } else if (result == MgfSceneBuilder.OBJECT_CLOSED_WITH_GEOMETRY) {
                MgfObjectNameSupport.mgfObjectNewSurface(context);
            }
        }

        return MgfObjectNameSupport.handleObject2Entity(argv, context);
    }

    public static void mgfObjectFreeMemory(ParseRuntimeContext context) {
        if (context != null) {
            context.objectHierarchyState.clear();
        }
    }
}
