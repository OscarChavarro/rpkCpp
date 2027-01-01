package vsdk.toolkit.scene.builder;

import java.util.ArrayList;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.elements.Patch;
import vsdk.toolkit.environment.geometry.elements.RpkVertex;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.environment.material.PhongLobe;
import vsdk.toolkit.environment.material.PhongMaterial;
import vsdk.toolkit.io.geometry.mgf.MgfMaterialConverter;
import vsdk.toolkit.io.geometry.mgf.MgfMaterialDefinition;
import vsdk.toolkit.io.geometry.mgf.MgfSceneBuilder;
import vsdk.toolkit.io.geometry.mgf.MgfWarningReporter;
import vsdk.toolkit.environment.geometry.patchHierarchy.MaterialColorFlags;
import vsdk.toolkit.environment.geometry.patchHierarchy.Compound;
import vsdk.toolkit.environment.geometry.patchHierarchy.GeometryClassId;
import vsdk.toolkit.environment.geometry.patchHierarchy.MeshSurface;
import vsdk.toolkit.environment.geometry.patchHierarchy.RpkGeometry;

/**
Builds RenderPark's scene model from the MGF reader: RpkVertex, Patch and
its back face twin, MeshSurface per surface and Compound per object. It owns
every geometry and material it creates. Materials are converted by its
MgfMaterialConverter, whose color space and monochrome option the application
sets before reading.
*/
public final class MgfRpkSceneBuilder implements MgfSceneBuilder {
    public static final int MAXIMUM_GEOMETRY_STACK_DEPTH = 100;

    private final double epsilon;
    private final MgfMaterialConverter materialConverter;

    // Materials defined, in definition order (handles), and the selected one:
    // null (no material) for the faces read before any material is selected
    private ArrayList<PhongMaterial> materials;
    private PhongMaterial currentMaterial;

    // Vertex handles: every front vertex created, in creation order
    private final ArrayList<RpkVertex> vertices;

    // Lists of the open surface: they go to its MeshSurface
    private ArrayList<Vector3Dd> currentPointList;
    private ArrayList<Vector3Dd> currentNormalList;
    private ArrayList<RpkVertex> currentVertexList;
    private ArrayList<Patch> currentFaceList;

    // Geometry lists of the open objects
    private int geometryStackHeadIndex;
    private final ArrayList<ArrayList<RpkGeometry>> geometryStack;
    private ArrayList<RpkGeometry> currentGeometryList;

    // Every geometry created, for deletion
    private ArrayList<RpkGeometry> allGeometries;

    // Scene output
    private ArrayList<RpkGeometry> geometries;

    public MgfRpkSceneBuilder(double inEpsilon) {
        epsilon = inEpsilon;
        materialConverter = new MgfMaterialConverter();
        materials = null;
        currentMaterial = null;
        vertices = new ArrayList<>();
        currentPointList = null;
        currentNormalList = null;
        currentVertexList = null;
        currentFaceList = null;
        geometryStackHeadIndex = 0;
        geometryStack = new ArrayList<>(MAXIMUM_GEOMETRY_STACK_DEPTH);
        for ( int i = 0; i < MAXIMUM_GEOMETRY_STACK_DEPTH; i++ ) {
            geometryStack.add(null);
        }
        currentGeometryList = null;
        allGeometries = new ArrayList<>();
        geometries = null;
    }

    @Override
    public void beginScene() {
        currentGeometryList = new ArrayList<>();
        if ( materials == null ) {
            materials = new ArrayList<>();
        }
        geometryStackHeadIndex = 0;
    }

    public MgfMaterialConverter getMaterialConverter() {
        return materialConverter;
    }

    @Override
    public int defineMaterial(MgfMaterialDefinition definition, MgfWarningReporter warnings) {
        PhongMaterial material = materialConverter.convert(definition, warnings);
        PhongLobe emission = material.getEmission();
        if ( emission != null && !emission.getNonDiffuse().isBlack() ) {
            Logger.reportMessage("MgfRpkSceneBuilder", Logger.WARNING, "defineMaterial", "Non-diffuse light sources not yet implemented");
        }
        materials.add(material);
        return materials.size() - 1;
    }

    @Override
    public void selectMaterial(int materialHandle) {
        currentMaterial = materialHandle < 0 ? null : materials.get(materialHandle);
    }

    private Vector3Dd installPoint(Vector3Dd point) {
        Vector3Dd coord = new Vector3Dd(point.x(), point.y(), point.z());
        currentPointList.add(coord);
        return coord;
    }

    private Vector3Dd installNormal(double x, double y, double z) {
        Vector3Dd norm = new Vector3Dd(x, y, z);
        currentNormalList.add(norm);
        return norm;
    }

    private RpkVertex installVertex(Vector3Dd point, Vector3Dd normal) {
        ArrayList<Patch> newPatchList = new ArrayList<>();
        RpkVertex vertex = new RpkVertex(point, normal, newPatchList);
        currentVertexList.add(vertex);
        return vertex;
    }

    @Override
    public int addVertex(Vector3Dd point, Vector3Dd normal) {
        Vector3Dd thePoint = installPoint(point);
        Vector3Dd theNormal = null;
        if ( normal != null ) {
            theNormal = installNormal(normal.x(), normal.y(), normal.z());
        }
        vertices.add(installVertex(thePoint, theNormal));
        return vertices.size() - 1;
    }

    /**
    Creates the vertex at the same position as the given one, with the reversed
    normal, for the back faces of two-sided surfaces
    */
    @Override
    public void addBackVertex(int vertexHandle) {
        RpkVertex vertex = vertices.get(vertexHandle);
        if ( vertex.back == null ) {
            Vector3Dd normal = vertex.normal;
            if ( normal != null ) {
                normal = installNormal(-normal.x(), -normal.y(), -normal.z());
            }
            RpkVertex back = installVertex(vertex.point, normal);
            vertex.back = back;
            back.back = vertex;
        }
    }

    private RpkVertex backVertexOf(int vertexHandle) {
        return vertices.get(vertexHandle).back;
    }

    private Patch newFace(RpkVertex v1, RpkVertex v2, RpkVertex v3, RpkVertex v4, boolean reversed) {
        if ( v1 == null || v2 == null || v3 == null ) {
            return null;
        }

        final int numberOfVertices = v4 != null ? 4 : 3;
        Patch theFace;
        if ( reversed ) {
            theFace = new Patch(numberOfVertices, v3, v2, v1, v4, epsilon);
        } else {
            theFace = new Patch(numberOfVertices, v1, v2, v3, v4, epsilon);
        }

        currentFaceList.add(theFace);

        return theFace;
    }

    @Override
    public void addFace(int numberOfVertices, int[] vertexHandles, boolean reversed, boolean withBackFace) {
        RpkVertex v4 = numberOfVertices == 4 ? vertices.get(vertexHandles[3]) : null;
        Patch face = newFace(
            vertices.get(vertexHandles[0]),
            vertices.get(vertexHandles[1]),
            vertices.get(vertexHandles[2]),
            v4,
            reversed);

        if ( withBackFace && face != null ) {
            Patch twin;
            if ( numberOfVertices == 4 ) {
                twin = newFace(
                    backVertexOf(vertexHandles[3]),
                    backVertexOf(vertexHandles[2]),
                    backVertexOf(vertexHandles[1]),
                    backVertexOf(vertexHandles[0]),
                    reversed);
            } else {
                twin = newFace(
                    backVertexOf(vertexHandles[2]),
                    backVertexOf(vertexHandles[1]),
                    backVertexOf(vertexHandles[0]),
                    null,
                    reversed);
            }
            face.setTwin(twin);
            if ( twin != null ) {
                twin.setTwin(face);
            }
        }
    }

    @Override
    public void beginSurface() {
        // The lists created here go to the MeshSurface of the surface
        currentPointList = new ArrayList<>();
        currentNormalList = new ArrayList<>();
        currentVertexList = new ArrayList<>();
        currentFaceList = new ArrayList<>();
    }

    private void disposeCurrentSurfaceLists() {
        if ( currentPointList != null ) {
            currentPointList.clear();
            currentPointList = null;
        }
        if ( currentNormalList != null ) {
            currentNormalList.clear();
            currentNormalList = null;
        }
        if ( currentVertexList != null ) {
            currentVertexList.clear();
            currentVertexList = null;
        }
        if ( currentFaceList != null ) {
            currentFaceList.clear();
            currentFaceList = null;
        }
    }

    @Override
    public boolean endSurface(String objectName) {
        if ( currentGeometryList == null ) {
            currentGeometryList = new ArrayList<>();
        }

        if ( currentFaceList == null || currentFaceList.size() == 0 ) {
            disposeCurrentSurfaceLists();
            return false;
        }

        // The mesh gets the object name (null when there is none)
        final String meshObjectName = objectName.isEmpty() ? null : objectName;
        MeshSurface newGeometry = new MeshSurface(
            meshObjectName,
            currentMaterial,
            currentPointList,
            currentNormalList,
            currentVertexList,
            currentFaceList,
            MaterialColorFlags.NO_COLORS,
            epsilon);
        MeshSurfaceInitializer.initializeFacesDefaults(newGeometry);
        currentGeometryList.add(newGeometry);
        allGeometries.add(newGeometry);
        currentPointList = null;
        currentNormalList = null;
        currentVertexList = null;
        currentFaceList = null;
        return true;
    }

    @Override
    public boolean beginObject() {
        if ( geometryStackHeadIndex >= MAXIMUM_GEOMETRY_STACK_DEPTH ) {
            return false;
        }
        geometryStack.set(geometryStackHeadIndex, currentGeometryList);
        geometryStackHeadIndex++;
        currentGeometryList = null;
        return true;
    }

    @Override
    public int endObject() {
        RpkGeometry newGeometry = null;
        if ( currentGeometryList != null && currentGeometryList.size() > 0 ) {
            newGeometry = new Compound(currentGeometryList, epsilon);
        }

        if ( geometryStackHeadIndex <= 0 ) {
            currentGeometryList = null;
            return OBJECT_STACK_UNDERFLOW;
        }
        geometryStackHeadIndex--;
        currentGeometryList = geometryStack.get(geometryStackHeadIndex);

        if ( newGeometry != null && currentGeometryList != null ) {
            currentGeometryList.add(newGeometry);
            geometries = currentGeometryList;
            allGeometries.add(newGeometry);
            return OBJECT_CLOSED_WITH_GEOMETRY;
        }
        return OBJECT_CLOSED_EMPTY;
    }

    @Override
    public void endScene() {
        geometries = currentGeometryList;
    }

    /**
    Top-level geometries of the scene, null before endScene
    */
    public ArrayList<RpkGeometry> getGeometries() {
        return geometries;
    }

    /**
    Drops the mesh surfaces without vertices from the list and frees them
    */
    public void removeEmptyMeshSurfaces(ArrayList<RpkGeometry> geometryList) {
        if ( geometryList == null ) {
            return;
        }

        for ( int i = 0; i < geometryList.size(); i++ ) {
            RpkGeometry geometry = geometryList.get(i);
            if ( geometry.className == GeometryClassId.SURFACE_MESH ) {
                MeshSurface mesh = (MeshSurface)geometry;
                if ( mesh.vertices != null && mesh.vertices.size() == 0 ) {
                    for ( int j = 0; j < allGeometries.size(); j++ ) {
                        RpkGeometry deletionCandidate = allGeometries.get(j);
                        if ( deletionCandidate == geometry ) {
                            allGeometries.remove(j);
                            break;
                        }
                    }
                    RpkGeometry.destroy(geometry);
                    geometryList.remove(i);
                    i--;
                }
            }
        }
    }

    /**
    Prints the geometry counts and frees every geometry and material
    */
    public void freeModel() {
        if ( currentGeometryList != null ) {
            System.out.printf("Freeing %d geometries\n", currentGeometryList.size());
            long surfaces = 0;
            long patchSets = 0;
            long compounds = 0;
            long compoundChildren = 0;
            long innerCompoundChildren = 0;
            long unknowns = 0;
            for ( int i = 0; i < currentGeometryList.size(); i++ ) {
                RpkGeometry geometry = currentGeometryList.get(i);
                if ( geometry.className == GeometryClassId.SURFACE_MESH ) {
                    surfaces++;
                } else if ( geometry.className == GeometryClassId.PATCH_SET ) {
                    patchSets++;
                } else if ( geometry.className == GeometryClassId.COMPOUND ) {
                    Compound compound = (Compound)geometry;
                    if ( compound.children != null ) {
                        compoundChildren += compound.children.size();
                    }
                    compounds++;
                } else {
                    unknowns++;
                }
            }
            System.out.printf("  - MeshSurfaces: %d\n", surfaces);
            System.out.printf("  - Patch sets: %d\n", patchSets);
            System.out.printf("  - Compounds: %d\n", compounds);
            System.out.printf("    . Children: %d\n", compoundChildren);
            System.out.printf("    . Inner children: %d\n", innerCompoundChildren);
            System.out.printf("  - Unknowns: %d\n", unknowns);
        }

        if ( allGeometries != null ) {
            allGeometries.clear();
        }

        if ( currentGeometryList != null ) {
            currentGeometryList.clear();
            currentGeometryList = null;
            geometries = null;
        }

        if ( materials != null ) {
            materials.clear();
            materials = null;
        }
        currentMaterial = null;
    }
}
