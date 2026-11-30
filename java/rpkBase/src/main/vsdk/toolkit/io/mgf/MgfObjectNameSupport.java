package vsdk.toolkit.io.mgf;

import java.util.ArrayList;
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.io.context.GeometryAssemblyContext;
import vsdk.toolkit.io.context.ParseErrorContext;
import vsdk.toolkit.io.context.ParseRuntimeContext;
import vsdk.toolkit.io.context.TokenValidationContext;
import vsdk.toolkit.numericalAnalysis.MeshSurfaceVisitor;
import vsdk.toolkit.skin.Compound;
import vsdk.toolkit.skin.RpkGeometry;
import vsdk.toolkit.material.MaterialColorFlags;
import vsdk.toolkit.skin.MeshSurface;
import vsdk.toolkit.environment.geometry.elements.Patch;
import vsdk.toolkit.environment.geometry.elements.RpkVertex;

/**
Hierarchical object names tracking
*/
public class MgfObjectNameSupport {
    private static void disposeCurrentSurfaceLists(ParseRuntimeContext context) {
        if (context.currentPointList != null) {
            context.currentPointList.clear();
            context.currentPointList = null;
        }
        if (context.currentNormalList != null) {
            context.currentNormalList.clear();
            context.currentNormalList = null;
        }
        if (context.currentVertexList != null) {
            context.currentVertexList.clear();
            context.currentVertexList = null;
        }
        if (context.currentFaceList != null) {
            context.currentFaceList.clear();
            context.currentFaceList = null;
        }
    }

    private static void pushCurrentGeometryList(ParseRuntimeContext context) {
        if (context.geometryStackHeadIndex >= GeometryAssemblyContext.MAXIMUM_GEOMETRY_STACK_DEPTH) {
            MgfEntityControl.doError("Objects are nested too deep for this program. Recompile with larger GeometryAssemblyContext::MAXIMUM_GEOMETRY_STACK_DEPTH constant in read mgf", context);
            return;
        } else {
            context.geometryStack[context.geometryStackHeadIndex] = context.currentGeometryList;
            context.geometryBuildState.geometryStack[context.geometryStackHeadIndex] = context.currentGeometryList;
            context.geometryStackHeadIndex++;
            context.geometryBuildState.geometryStackHeadIndex = context.geometryStackHeadIndex;
            context.currentGeometryList = null;
            context.geometryBuildState.currentGeometryList = null;
        }
    }

    private static void popCurrentGeometryList(ParseRuntimeContext context) {
        if (context.geometryStackHeadIndex < 0) {
            MgfEntityControl.doError("Object stack underflow ... unbalanced 'o' contexts?", context);
            context.currentGeometryList = null;
            context.geometryBuildState.currentGeometryList = null;
            return;
        } else {
            context.geometryStackHeadIndex--;
            context.geometryBuildState.geometryStackHeadIndex = context.geometryStackHeadIndex;
            context.currentGeometryList = context.geometryStack[context.geometryStackHeadIndex];
            context.geometryBuildState.currentGeometryList = context.currentGeometryList;
        }
    }

    public static void mgfObjectNewSurface(ParseRuntimeContext context) {
        // Note: lists created here will be transferred to new MeshSurface,
        // should not be deleted from MgfParseSession
        context.currentPointList = new ArrayList<Vector3Dd>();
        context.currentNormalList = new ArrayList<Vector3Dd>();
        context.currentVertexList = new ArrayList<RpkVertex>();
        context.currentFaceList = new ArrayList<Patch>();
        context.inSurface = true;

        context.geometryBuildState.currentPointList = context.currentPointList;
        context.geometryBuildState.currentNormalList = context.currentNormalList;
        context.geometryBuildState.currentVertexList = context.currentVertexList;
        context.geometryBuildState.currentFaceList = context.currentFaceList;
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

    public static void mgfObjectSurfaceDone(ParseRuntimeContext context, double epsilon) {
        if (context.currentGeometryList == null) {
            context.currentGeometryList = new ArrayList<RpkGeometry>();
            context.geometryBuildState.currentGeometryList = context.currentGeometryList;
        }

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

        if (context.currentFaceList != null && context.currentFaceList.size() > 0) {
            // The mesh gets the object name (null when there is none)
            final String meshObjectName = context.currentObjectName.isEmpty() ? null : context.currentObjectName;
            RpkGeometry newGeometry = new MeshSurface(
                meshObjectName,
                context.currentMaterial,
                context.currentPointList,
                context.currentNormalList,
                null, // null texture coordinate list
                context.currentVertexList,
                context.currentFaceList,
                MaterialColorFlags.NO_COLORS,
                epsilon);
            MeshSurfaceVisitor.initializeFacesDefaults((MeshSurface)newGeometry);
            context.currentGeometryList.add(newGeometry);
            context.allGeometries.add(newGeometry);
            context.geometryBuildState.allGeometries = context.allGeometries;
            context.currentObjectName = "";
            context.currentPointList = null;
            context.currentNormalList = null;
            context.currentVertexList = null;
            context.currentFaceList = null;

            context.geometryBuildState.currentObjectName = "";
            context.geometryBuildState.currentPointList = null;
            context.geometryBuildState.currentNormalList = null;
            context.geometryBuildState.currentVertexList = null;
            context.geometryBuildState.currentFaceList = null;
        } else {
            MgfObjectNameSupport.disposeCurrentSurfaceLists(context);
            context.geometryBuildState.currentPointList = null;
            context.geometryBuildState.currentNormalList = null;
            context.geometryBuildState.currentVertexList = null;
            context.geometryBuildState.currentFaceList = null;
        }
        context.inSurface = false;
        context.geometryBuildState.inSurface = false;
    }

    public static int handleObjectEntity(ArrayList<String> argv, ParseRuntimeContext context) {
        if (argv.size() > 1) {
            // Beginning of a new object
            if (context.inSurface) {
                MgfObjectNameSupport.mgfObjectSurfaceDone(context, VSDK.EPSILON);
            }

            MgfObjectNameSupport.pushCurrentGeometryList(context);

            MgfObjectNameSupport.mgfObjectNewSurface(context);
        } else {
            // End of object definition
            RpkGeometry newGeometry = null;

            if (context.inSurface) {
                MgfObjectNameSupport.mgfObjectSurfaceDone(context, VSDK.EPSILON);
            }

            long listSize = 0;
            if (context.currentGeometryList != null) {
                listSize += context.currentGeometryList.size();
            }

            if (listSize > 0) {
                newGeometry = new Compound(context.currentGeometryList, VSDK.EPSILON);
            }

            MgfObjectNameSupport.popCurrentGeometryList(context);

            if (newGeometry != null && context.currentGeometryList != null) {
                context.currentGeometryList.add(newGeometry);
                context.geometries = context.currentGeometryList;
                context.geometryBuildState.geometries = context.geometries;
                context.allGeometries.add(newGeometry);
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
