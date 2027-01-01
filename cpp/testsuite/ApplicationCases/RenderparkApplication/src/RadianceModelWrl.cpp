#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/io/geometry/vrml/WriterWrl.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlBuiltInNodeTypes.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlCameraMapping.h"
#include "RadianceModelWrl.h"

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
    return static_cast<int>(faceSizes.size());
}

double
RadianceModelWrl::roundedColor(double value) {
    return java::Double::parseDouble(WriterWrl::formatNumber(value, COLOR_DIGITS));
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
    *angle = java::Math::acos(cosA);
    if ( cosA <= -1.0 + epsilon ) {
        *axis = Vector3Dd(1.0, 0.0, 0.0);
        return;
    }
    *axis = up.crossProduct(yAxis).normalized(epsilon);
}

const WrlNode *
RadianceModelWrl::addNode(
    const char *typeName,
    const java::ArrayList<WrlNodeField> &fields,
    java::ArrayList<WrlNode *> *nodes)
{
    WrlNode *node = new WrlNode(
        WrlBuiltInNodeTypes::find(typeName),
        java::String(),
        fields,
        java::ArrayList<WrlFieldDeclaration>(),
        java::ArrayList<WrlStatement>(),
        0);
    nodes->add(node);
    return node;
}

/**
The faces, each closed by -1 in coordIndex; their vertices follow one
another in the coordinate list
*/
const WrlNode *
RadianceModelWrl::addFaceSet(bool backfaceCulling, java::ArrayList<WrlNode *> *nodes) const {
    java::ArrayList<double> coordinates;
    java::ArrayList<double> vertexColors;
    for ( long i = 0; i < points.size(); i++ ) {
        coordinates.add(points.get(i).x());
        coordinates.add(points.get(i).y());
        coordinates.add(points.get(i).z());
        vertexColors.add(roundedColor(colors.get(i).getR()));
        vertexColors.add(roundedColor(colors.get(i).getG()));
        vertexColors.add(roundedColor(colors.get(i).getB()));
    }
    java::ArrayList<double> indices;
    int vertex = 0;
    for ( long face = 0; face < faceSizes.size(); face++ ) {
        for ( int i = 0; i < faceSizes.get(face); i++ ) {
            indices.add(vertex);
            vertex++;
        }
        indices.add(-1);
    }

    java::ArrayList<WrlNodeField> coordinateFields;
    coordinateFields.add(WrlNodeField("point", WrlFieldValue::ofNumbers(WRL_MFVEC3F, coordinates)));
    java::ArrayList<WrlNodeField> colorFields;
    colorFields.add(WrlNodeField("color", WrlFieldValue::ofNumbers(WRL_MFCOLOR, vertexColors)));

    java::ArrayList<const WrlNode *> coordinate;
    coordinate.add(addNode("Coordinate", coordinateFields, nodes));
    java::ArrayList<const WrlNode *> color;
    color.add(addNode("Color", colorFields, nodes));

    java::ArrayList<WrlNodeField> fields;
    fields.add(WrlNodeField("solid", WrlFieldValue::ofBoolean(backfaceCulling)));
    fields.add(WrlNodeField("coord", WrlFieldValue::ofNodes(WRL_SFNODE, coordinate)));
    fields.add(WrlNodeField("colorPerVertex", WrlFieldValue::ofBoolean(true)));
    fields.add(WrlNodeField("color", WrlFieldValue::ofNodes(WRL_SFNODE, color)));
    fields.add(WrlNodeField("coordIndex", WrlFieldValue::ofNumbers(WRL_MFINT32, indices)));
    return addNode("IndexedFaceSet", fields, nodes);
}

WrlDocument *
RadianceModelWrl::toDocument(const Camera &camera, bool backfaceCulling, double epsilon) const {
    java::ArrayList<WrlNode *> nodes;
    java::ArrayList<WrlStatement> statements;

    java::ArrayList<WrlNodeField> worldInfo;
    worldInfo.add(WrlNodeField("title", WrlFieldValue::ofString("Some nice model")));
    java::ArrayList<java::String> info;
    info.add(java::String("Created using RenderPark (") + RPK_HOME + ")");
    worldInfo.add(WrlNodeField("info", WrlFieldValue::ofStrings(WRL_MFSTRING, info)));
    statements.add(WrlStatement::ofNode(addNode("WorldInfo", worldInfo, &nodes)));

    java::ArrayList<WrlNodeField> navigationInfo;
    java::ArrayList<java::String> walk;
    walk.add(java::String("WALK"));
    navigationInfo.add(WrlNodeField("type", WrlFieldValue::ofStrings(WRL_MFSTRING, walk)));
    navigationInfo.add(WrlNodeField("headlight", WrlFieldValue::ofBoolean(false)));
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
    java::ArrayList<double> rotation;
    rotation.add(axis.x());
    rotation.add(axis.y());
    rotation.add(axis.z());
    rotation.add(angle);
    java::ArrayList<double> eye;
    eye.add(position.x());
    eye.add(position.y());
    eye.add(position.z());
    java::ArrayList<WrlNodeField> viewpoint;
    viewpoint.add(WrlNodeField("position", WrlFieldValue::ofNumbers(WRL_SFVEC3F, eye)));
    viewpoint.add(WrlNodeField("orientation", WrlFieldValue::ofNumbers(WRL_SFROTATION, rotation)));
    viewpoint.add(WrlNodeField("fieldOfView", WrlFieldValue::ofNumber(WRL_SFFLOAT, fieldOfView)));
    viewpoint.add(WrlNodeField("description", WrlFieldValue::ofString("ViewPoint 1")));
    statements.add(WrlStatement::ofNode(addNode("Viewpoint", viewpoint, &nodes)));

    java::ArrayList<const WrlNode *> faceSet;
    faceSet.add(addFaceSet(backfaceCulling, &nodes));
    java::ArrayList<WrlNodeField> shape;
    shape.add(WrlNodeField("geometry", WrlFieldValue::ofNodes(WRL_SFNODE, faceSet)));
    java::ArrayList<const WrlNode *> children;
    children.add(addNode("Shape", shape, &nodes));

    java::ArrayList<double> modelRotationValue;
    modelRotationValue.add(modelAxis.x());
    modelRotationValue.add(modelAxis.y());
    modelRotationValue.add(modelAxis.z());
    modelRotationValue.add(modelAngle);
    java::ArrayList<WrlNodeField> transform;
    transform.add(WrlNodeField("rotation", WrlFieldValue::ofNumbers(WRL_SFROTATION, modelRotationValue)));
    transform.add(WrlNodeField("children", WrlFieldValue::ofNodes(WRL_MFNODE, children)));
    statements.add(WrlStatement::ofNode(addNode("Transform", transform, &nodes)));

    return new WrlDocument(
        java::String(),
        statements,
        nodes,
        java::ArrayList<WrlPrototype *>(),
        java::ArrayList<WrlRoute *>());
}
