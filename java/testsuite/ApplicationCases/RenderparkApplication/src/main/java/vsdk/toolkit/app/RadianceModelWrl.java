package vsdk.toolkit.app;

import java.util.ArrayList;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.io.geometry.vrml.WriterWrl;
import vsdk.toolkit.io.geometry.vrml.WrlBuiltInNodeTypes;
import vsdk.toolkit.io.geometry.vrml.WrlCameraMapping;
import vsdk.toolkit.io.geometry.vrml.WrlDocument;
import vsdk.toolkit.io.geometry.vrml.WrlFieldDeclaration;
import vsdk.toolkit.io.geometry.vrml.WrlFieldTypeId;
import vsdk.toolkit.io.geometry.vrml.WrlFieldValue;
import vsdk.toolkit.io.geometry.vrml.WrlNode;
import vsdk.toolkit.io.geometry.vrml.WrlNodeField;
import vsdk.toolkit.io.geometry.vrml.WrlPrototype;
import vsdk.toolkit.io.geometry.vrml.WrlRoute;
import vsdk.toolkit.io.geometry.vrml.WrlStatement;

/**
The model of a radiance computation as a VRML 97 document, for VITRAL's
`WriterWrl` (plan doc/wrlWriterAlignmentPlan.md, section 8). It holds
polygonal faces, each with its own vertices (not shared with other faces)
and a display color per vertex, and knows nothing about the radiance method
that produced them.

The document has:
- a `WorldInfo` and a `NavigationInfo` (WALK, no headlight);
- the camera as a `Viewpoint` (`WrlCameraMapping`);
- a `Transform` that turns the camera's up vector onto +Y, the up of VRML,
  with one `Shape` of one `IndexedFaceSet`: the faces, a color per vertex,
  and `solid` set by back-face culling.

The colors keep three significant digits, as RenderPark always wrote them.
*/
public final class RadianceModelWrl {
    private static final String RPK_HOME = "http://www.cs.kuleuven.ac.be/cwis/research/graphics/RENDERPARK/";
    private static final int COLOR_DIGITS = 3;

    private final ArrayList<Vector3Dd> points; // Vertex positions, face after face
    private final ArrayList<ColorRgb> colors; // One display color per vertex position
    private final ArrayList<Integer> faceSizes; // Number of vertices of each face

    public RadianceModelWrl() {
        points = new ArrayList<Vector3Dd>();
        colors = new ArrayList<ColorRgb>();
        faceSizes = new ArrayList<Integer>();
    }

    public void addFace(int numberOfVertices, Vector3Dd[] facePoints, ColorRgb[] faceColors) {
        for ( int i = 0; i < numberOfVertices; i++ ) {
            points.add(facePoints[i]);
            colors.add(faceColors[i]);
        }
        faceSizes.add(numberOfVertices);
    }

    public int getNumberOfFaces() {
        return faceSizes.size();
    }

    private static double roundedColor(double value) {
        return Double.parseDouble(WriterWrl.formatNumber(value, COLOR_DIGITS));
    }

    /**
    The rotation that takes the up vector onto +Y. When up is -Y any axis
    normal to it serves; X is taken
    @param axis one-element output holder
    @param angle one-element output holder
    */
    private static void upToY(Vector3Dd up, double epsilon, Vector3Dd[] axis, double[] angle) {
        final Vector3Dd yAxis = new Vector3Dd(0.0, 1.0, 0.0);
        final double cosA = up.dotProduct(yAxis);
        if ( cosA >= 1.0 - epsilon ) {
            axis[0] = yAxis;
            angle[0] = 0.0;
            return;
        }
        angle[0] = Math.acos(cosA);
        if ( cosA <= -1.0 + epsilon ) {
            axis[0] = new Vector3Dd(1.0, 0.0, 0.0);
            return;
        }
        axis[0] = up.crossProduct(yAxis).normalized(epsilon);
    }

    private static WrlNode addNode(
        String typeName,
        ArrayList<WrlNodeField> fields,
        ArrayList<WrlNode> nodes)
    {
        WrlNode node = new WrlNode(
            WrlBuiltInNodeTypes.find(typeName),
            "",
            fields,
            new ArrayList<WrlFieldDeclaration>(),
            new ArrayList<WrlStatement>(),
            0);
        nodes.add(node);
        return node;
    }

    private static ArrayList<WrlNode> listOf(WrlNode node) {
        ArrayList<WrlNode> list = new ArrayList<WrlNode>();
        list.add(node);
        return list;
    }

    private static ArrayList<Double> numbersOf(double... values) {
        ArrayList<Double> list = new ArrayList<Double>();
        for ( double value : values ) {
            list.add(value);
        }
        return list;
    }

    private static ArrayList<String> stringsOf(String value) {
        ArrayList<String> list = new ArrayList<String>();
        list.add(value);
        return list;
    }

    /**
    The faces, each closed by -1 in coordIndex; their vertices follow one
    another in the coordinate list
    */
    private WrlNode addFaceSet(boolean backfaceCulling, ArrayList<WrlNode> nodes) {
        ArrayList<Double> coordinates = new ArrayList<Double>();
        ArrayList<Double> vertexColors = new ArrayList<Double>();
        for ( int i = 0; i < points.size(); i++ ) {
            coordinates.add(points.get(i).x());
            coordinates.add(points.get(i).y());
            coordinates.add(points.get(i).z());
            vertexColors.add(roundedColor(colors.get(i).getR()));
            vertexColors.add(roundedColor(colors.get(i).getG()));
            vertexColors.add(roundedColor(colors.get(i).getB()));
        }
        ArrayList<Double> indices = new ArrayList<Double>();
        int vertex = 0;
        for ( int face = 0; face < faceSizes.size(); face++ ) {
            for ( int i = 0; i < faceSizes.get(face); i++ ) {
                indices.add((double)vertex);
                vertex++;
            }
            indices.add(-1.0);
        }

        ArrayList<WrlNodeField> coordinateFields = new ArrayList<WrlNodeField>();
        coordinateFields.add(new WrlNodeField("point", WrlFieldValue.ofNumbers(WrlFieldTypeId.WRL_MFVEC3F, coordinates)));
        ArrayList<WrlNodeField> colorFields = new ArrayList<WrlNodeField>();
        colorFields.add(new WrlNodeField("color", WrlFieldValue.ofNumbers(WrlFieldTypeId.WRL_MFCOLOR, vertexColors)));

        ArrayList<WrlNode> coordinate = listOf(addNode("Coordinate", coordinateFields, nodes));
        ArrayList<WrlNode> color = listOf(addNode("Color", colorFields, nodes));

        ArrayList<WrlNodeField> fields = new ArrayList<WrlNodeField>();
        fields.add(new WrlNodeField("solid", WrlFieldValue.ofBoolean(backfaceCulling)));
        fields.add(new WrlNodeField("coord", WrlFieldValue.ofNodes(WrlFieldTypeId.WRL_SFNODE, coordinate)));
        fields.add(new WrlNodeField("colorPerVertex", WrlFieldValue.ofBoolean(true)));
        fields.add(new WrlNodeField("color", WrlFieldValue.ofNodes(WrlFieldTypeId.WRL_SFNODE, color)));
        fields.add(new WrlNodeField("coordIndex", WrlFieldValue.ofNumbers(WrlFieldTypeId.WRL_MFINT32, indices)));
        return addNode("IndexedFaceSet", fields, nodes);
    }

    /**
    The document of the faces seen by the camera.
    @param backfaceCulling true to mark the face set as solid, so that
    viewers may cull its back faces
    */
    public WrlDocument toDocument(Camera camera, boolean backfaceCulling, double epsilon) {
        ArrayList<WrlNode> nodes = new ArrayList<WrlNode>();
        ArrayList<WrlStatement> statements = new ArrayList<WrlStatement>();

        ArrayList<WrlNodeField> worldInfo = new ArrayList<WrlNodeField>();
        worldInfo.add(new WrlNodeField("title", WrlFieldValue.ofString("Some nice model")));
        worldInfo.add(new WrlNodeField("info", WrlFieldValue.ofStrings(WrlFieldTypeId.WRL_MFSTRING,
            stringsOf("Created using RenderPark (" + RPK_HOME + ")"))));
        statements.add(WrlStatement.ofNode(addNode("WorldInfo", worldInfo, nodes)));

        ArrayList<WrlNodeField> navigationInfo = new ArrayList<WrlNodeField>();
        navigationInfo.add(new WrlNodeField("type", WrlFieldValue.ofStrings(WrlFieldTypeId.WRL_MFSTRING, stringsOf("WALK"))));
        navigationInfo.add(new WrlNodeField("headlight", WrlFieldValue.ofBoolean(false)));
        statements.add(WrlStatement.ofNode(addNode("NavigationInfo", navigationInfo, nodes)));

        Vector3Dd[] modelAxis = new Vector3Dd[] {new Vector3Dd()};
        double[] modelAngle = new double[] {0.0};
        upToY(camera.getUp(), epsilon, modelAxis, modelAngle);
        final Matrix4x4d modelRotation = new Matrix4x4d().axisRotation(modelAngle[0], modelAxis[0]);

        // The Viewpoint is a sibling of the Transform: it is placed by the same rotation
        Vector3Dd[] position = new Vector3Dd[] {new Vector3Dd()};
        Vector3Dd[] axis = new Vector3Dd[] {new Vector3Dd()};
        double[] angle = new double[] {0.0};
        double[] fieldOfView = new double[] {0.0};
        WrlCameraMapping.computeViewpoint(camera, modelRotation, position, axis, angle, fieldOfView);
        ArrayList<WrlNodeField> viewpoint = new ArrayList<WrlNodeField>();
        viewpoint.add(new WrlNodeField("position", WrlFieldValue.ofNumbers(WrlFieldTypeId.WRL_SFVEC3F,
            numbersOf(position[0].x(), position[0].y(), position[0].z()))));
        viewpoint.add(new WrlNodeField("orientation", WrlFieldValue.ofNumbers(WrlFieldTypeId.WRL_SFROTATION,
            numbersOf(axis[0].x(), axis[0].y(), axis[0].z(), angle[0]))));
        viewpoint.add(new WrlNodeField("fieldOfView", WrlFieldValue.ofNumber(WrlFieldTypeId.WRL_SFFLOAT, fieldOfView[0])));
        viewpoint.add(new WrlNodeField("description", WrlFieldValue.ofString("ViewPoint 1")));
        statements.add(WrlStatement.ofNode(addNode("Viewpoint", viewpoint, nodes)));

        ArrayList<WrlNode> faceSet = listOf(addFaceSet(backfaceCulling, nodes));
        ArrayList<WrlNodeField> shape = new ArrayList<WrlNodeField>();
        shape.add(new WrlNodeField("geometry", WrlFieldValue.ofNodes(WrlFieldTypeId.WRL_SFNODE, faceSet)));
        ArrayList<WrlNode> children = listOf(addNode("Shape", shape, nodes));

        ArrayList<WrlNodeField> transform = new ArrayList<WrlNodeField>();
        transform.add(new WrlNodeField("rotation", WrlFieldValue.ofNumbers(WrlFieldTypeId.WRL_SFROTATION,
            numbersOf(modelAxis[0].x(), modelAxis[0].y(), modelAxis[0].z(), modelAngle[0]))));
        transform.add(new WrlNodeField("children", WrlFieldValue.ofNodes(WrlFieldTypeId.WRL_MFNODE, children)));
        statements.add(WrlStatement.ofNode(addNode("Transform", transform, nodes)));

        return new WrlDocument(
            "",
            statements,
            nodes,
            new ArrayList<WrlPrototype>(),
            new ArrayList<WrlRoute>());
    }
}
