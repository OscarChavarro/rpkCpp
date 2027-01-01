#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/io/geometry/vrml/WriterWrl.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlBuiltInNodeTypes.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlCameraMapping.h"
#include "app/RadianceModelWrl.h"

const char *const RadianceModelWrl::RPK_HOME = "http://www.cs.kuleuven.ac.be/cwis/research/graphics/RENDERPARK/";

RadianceModelWrl::RadianceModelWrl():
    points(),
    colors(),
    faceSizes()
{
}

void
RadianceModelWrl::addFace(int numberOfVertices, const Vector3Dd *facePoints, const ColorRgb *faceColors) {
    for ( int i = 0; i < numberOfVertices; i++ ) {
        points.add(facePoints[i]);
        colors.add(faceColors[i]);
    }
    faceSizes.add(numberOfVertices);
}

int
RadianceModelWrl::getNumberOfFaces() const {
    return (int)faceSizes.size();
}

double
RadianceModelWrl::roundedColor(double value) {
    // The text of formatNumber is always a number
    double rounded = value;
    Double::parseDouble(WriterWrl::formatNumber(value, COLOR_DIGITS), &rounded);
    return rounded;
}

/**
The rotation that takes the up vector onto +Y. When up is -Y any axis normal
to it serves; X is taken
*/
void
RadianceModelWrl::upToY(const Vector3Dd &up, double epsilon, Vector3Dd *axis, double *angle) {
    const Vector3Dd yAxis(0.0, 1.0, 0.0);
    const double cosA = up.dotProduct(yAxis);
    if ( cosA >= 1.0 - epsilon ) {
        *axis = yAxis;
        *angle = 0.0;
        return;
    }
    *angle = Math::acos(cosA);
    if ( cosA <= -1.0 + epsilon ) {
        *axis = Vector3Dd(1.0, 0.0, 0.0);
        return;
    }
    *axis = up.crossProduct(yAxis).normalized(epsilon);
}

const WrlNode *
RadianceModelWrl::addNode(
    const char *typeName,
    const ArrayList<WrlNodeField> &fields,
    ArrayList<WrlNode *> *nodes)
{
    WrlNode *node = new WrlNode(
        WrlBuiltInNodeTypes::find(typeName),
        String(),
        fields,
        ArrayList<WrlFieldDeclaration>(),
        ArrayList<WrlStatement>(),
        0);
    nodes->add(node);
    return node;
}

/**
The faces, each closed by -1 in coordIndex; their vertices follow one
another in the coordinate list
*/
const WrlNode *
RadianceModelWrl::addFaceSet(BOOLEAN backfaceCulling, ArrayList<WrlNode *> *nodes) const {
    ArrayList<double> coordinates;
    ArrayList<double> vertexColors;
    long i;
    for ( i = 0; i < points.size(); i++ ) {
        coordinates.add(points.get(i).x());
        coordinates.add(points.get(i).y());
        coordinates.add(points.get(i).z());
        vertexColors.add(roundedColor(colors.get(i).getR()));
        vertexColors.add(roundedColor(colors.get(i).getG()));
        vertexColors.add(roundedColor(colors.get(i).getB()));
    }
    ArrayList<double> indices;
    int vertex = 0;
    long face;
    for ( face = 0; face < faceSizes.size(); face++ ) {
        for ( i = 0; i < faceSizes.get(face); i++ ) {
            indices.add(vertex);
            vertex++;
        }
        indices.add(-1);
    }

    ArrayList<WrlNodeField> coordinateFields;
    coordinateFields.add(WrlNodeField("point", WrlFieldValue::ofNumbers(WRL_MFVEC3F, coordinates)));
    ArrayList<WrlNodeField> colorFields;
    colorFields.add(WrlNodeField("color", WrlFieldValue::ofNumbers(WRL_MFCOLOR, vertexColors)));

    ArrayList<const WrlNode *> coordinate;
    coordinate.add(addNode("Coordinate", coordinateFields, nodes));
    ArrayList<const WrlNode *> color;
    color.add(addNode("Color", colorFields, nodes));

    ArrayList<WrlNodeField> fields;
    fields.add(WrlNodeField("solid", WrlFieldValue::ofBoolean(backfaceCulling)));
    fields.add(WrlNodeField("coord", WrlFieldValue::ofNodes(WRL_SFNODE, coordinate)));
    fields.add(WrlNodeField("colorPerVertex", WrlFieldValue::ofBoolean(TRUE)));
    fields.add(WrlNodeField("color", WrlFieldValue::ofNodes(WRL_SFNODE, color)));
    fields.add(WrlNodeField("coordIndex", WrlFieldValue::ofNumbers(WRL_MFINT32, indices)));
    return addNode("IndexedFaceSet", fields, nodes);
}

WrlDocument *
RadianceModelWrl::toDocument(const Camera &camera, BOOLEAN backfaceCulling, double epsilon) const {
    ArrayList<WrlNode *> nodes;
    ArrayList<WrlStatement> statements;

    ArrayList<WrlNodeField> worldInfo;
    worldInfo.add(WrlNodeField("title", WrlFieldValue::ofString("Some nice model")));
    ArrayList<String> info;
    info.add(String("Created using RenderPark (") + RPK_HOME + ")");
    worldInfo.add(WrlNodeField("info", WrlFieldValue::ofStrings(WRL_MFSTRING, info)));
    statements.add(WrlStatement::ofNode(addNode("WorldInfo", worldInfo, &nodes)));

    ArrayList<WrlNodeField> navigationInfo;
    ArrayList<String> walk;
    walk.add(String("WALK"));
    navigationInfo.add(WrlNodeField("type", WrlFieldValue::ofStrings(WRL_MFSTRING, walk)));
    navigationInfo.add(WrlNodeField("headlight", WrlFieldValue::ofBoolean(FALSE)));
    statements.add(WrlStatement::ofNode(addNode("NavigationInfo", navigationInfo, &nodes)));

    Vector3Dd modelAxis;
    double modelAngle;
    upToY(camera.getUp(), epsilon, &modelAxis, &modelAngle);
    const Matrix4x4d modelRotation = Matrix4x4d().axisRotation(modelAngle, modelAxis);

    // The Viewpoint is a sibling of the Transform: it is placed by the same rotation
    Vector3Dd position;
    Vector3Dd axis;
    double angle;
    double fieldOfView;
    WrlCameraMapping::computeViewpoint(camera, modelRotation, &position, &axis, &angle, &fieldOfView);
    ArrayList<double> rotation;
    rotation.add(axis.x());
    rotation.add(axis.y());
    rotation.add(axis.z());
    rotation.add(angle);
    ArrayList<double> eye;
    eye.add(position.x());
    eye.add(position.y());
    eye.add(position.z());
    ArrayList<WrlNodeField> viewpoint;
    viewpoint.add(WrlNodeField("position", WrlFieldValue::ofNumbers(WRL_SFVEC3F, eye)));
    viewpoint.add(WrlNodeField("orientation", WrlFieldValue::ofNumbers(WRL_SFROTATION, rotation)));
    viewpoint.add(WrlNodeField("fieldOfView", WrlFieldValue::ofNumber(WRL_SFFLOAT, fieldOfView)));
    viewpoint.add(WrlNodeField("description", WrlFieldValue::ofString("ViewPoint 1")));
    statements.add(WrlStatement::ofNode(addNode("Viewpoint", viewpoint, &nodes)));

    ArrayList<const WrlNode *> faceSet;
    faceSet.add(addFaceSet(backfaceCulling, &nodes));
    ArrayList<WrlNodeField> shape;
    shape.add(WrlNodeField("geometry", WrlFieldValue::ofNodes(WRL_SFNODE, faceSet)));
    ArrayList<const WrlNode *> children;
    children.add(addNode("Shape", shape, &nodes));

    ArrayList<double> modelRotationValue;
    modelRotationValue.add(modelAxis.x());
    modelRotationValue.add(modelAxis.y());
    modelRotationValue.add(modelAxis.z());
    modelRotationValue.add(modelAngle);
    ArrayList<WrlNodeField> transform;
    transform.add(WrlNodeField("rotation", WrlFieldValue::ofNumbers(WRL_SFROTATION, modelRotationValue)));
    transform.add(WrlNodeField("children", WrlFieldValue::ofNodes(WRL_MFNODE, children)));
    statements.add(WrlStatement::ofNode(addNode("Transform", transform, &nodes)));

    return new WrlDocument(
        String(),
        statements,
        nodes,
        ArrayList<WrlPrototype *>(),
        ArrayList<WrlRoute *>());
}
