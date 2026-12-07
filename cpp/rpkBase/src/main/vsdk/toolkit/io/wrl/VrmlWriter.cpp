#include <cstdarg>
#include <cstdio>
/**
Saves a model as a VRML 2.0 file
*/

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/wrl/VrmlWriter.h"

const char *const VrmlWriter::RPK_HOME = "http://www.cs.kuleuven.ac.be/cwis/research/graphics/RENDERPARK/";
Camera VrmlWriter::cameraStack[VrmlWriter::MAXIMUM_CAMERA_STACK];

void
VrmlWriter::writeFormatted(java::OutputStream *outputStream, const char *format, ...) {
    if ( outputStream == nullptr || format == nullptr ) {
        return;
    }

    va_list arguments;
    va_start(arguments, format);
    char localBuffer[256];
    va_list argumentsCopy;
    va_copy(argumentsCopy, arguments);
    const int required = std::vsnprintf(localBuffer, static_cast<int>(sizeof(localBuffer)), format, argumentsCopy);
    va_end(argumentsCopy);

    java::String text;
    if ( required >= 0 ) {
        if ( required < static_cast<int>(sizeof(localBuffer)) ) {
            text = java::String(localBuffer);
        } else {
            char *dynamicBuffer = new char[required + 1];
            va_copy(argumentsCopy, arguments);
            std::vsnprintf(dynamicBuffer, required + 1, format, argumentsCopy);
            va_end(argumentsCopy);
            text = java::String(dynamicBuffer);
            delete[] dynamicBuffer;
        }
    }
    va_end(arguments);

    if ( text.isEmpty() ) {
        return;
    }

    FilePersistenceElement::writeBytes(
        *outputStream,
        reinterpret_cast<const unsigned char *>(text.c_str()),
        text.length());
}

/**
Returns pointer to the next saved camera. If previous==nullptr, the first saved
camera is returned. In subsequent calls, the previous camera returned
by this function should be passed as the parameter. If all saved cameras
have been iterated over, nullptr is returned
*/
Camera *
VrmlWriter::nextSavedCamera(Camera *previous) {
    Camera *cam = previous ? previous : cameraStack;
    cam--;
    return (cam < cameraStack) ? nullptr : cam;
}

/**
Compute a rotation that will rotate the current "up"-direction to the Y axis.
Y-axis positions up in VRML2.0
*/
Matrix4x4d
VrmlWriter::transformModel(const Camera *camera, Vector3Dd *modelRotationAxis, double *modelRotationAngle, double epsilon) {
    Vector3Dd upAxis;

    upAxis = Vector3Dd(0.0, 1.0, 0.0);
    const double cosA = camera->getUp().dotProduct(upAxis);
    if ( cosA < 1.0 - epsilon ) {
        *modelRotationAngle = static_cast<double>(java::Math::acos(cosA));
        *modelRotationAxis = camera->getUp().crossProduct(upAxis);
        *modelRotationAxis = modelRotationAxis->normalized(epsilon);
        return Matrix4x4d().axisRotation(*modelRotationAngle, *modelRotationAxis);
    }

    *modelRotationAxis = Vector3Dd(0.0, 1.0, 0.0);
    *modelRotationAngle = 0.0;
    Matrix4x4d identity;
    return identity;
}

/**
Recovers the rotation axis and angle from the given rotation matrix.
There is no check whether the transform really is a rotation.
*/
void
VrmlWriter::recoverRotationParameters(const Matrix4x4d &rotation, double *angle, Vector3Dd *axis, double epsilon) {
    const double c = (rotation.get(0, 0) + rotation.get(1, 1) + rotation.get(2, 2) - 1.0) * 0.5;
    if ( c > 1.0 - epsilon ) {
        *angle = 0.0;
        *axis = Vector3Dd(0.0, 0.0, 1.0);
    } else if ( c < -1.0 + epsilon ) {
        *angle = static_cast<double>(M_PI);
        double x = java::Math::sqrt((rotation.get(0, 0) + 1.0) * 0.5);
        double y = java::Math::sqrt((rotation.get(1, 1) + 1.0) * 0.5);
        double z = java::Math::sqrt((rotation.get(2, 2) + 1.0) * 0.5);

        // Assume x positive, determine sign of y and z
        if ( rotation.get(1, 0) < 0.0 ) {
            y = -y;
        }
        if ( rotation.get(2, 0) < 0.0 ) {
            z = -z;
        }
        *axis = Vector3Dd(x, y, z);
    } else {
        *angle = java::Math::acos(c);
        const double s = java::Math::sqrt(1.0 - c * c);
        const double r = 1.0 / (2.0 * s);
        *axis = Vector3Dd(
            (rotation.get(2, 1) - rotation.get(1, 2)) * r,
            (rotation.get(0, 2) - rotation.get(2, 0)) * r,
            (rotation.get(1, 0) - rotation.get(0, 1)) * r);
    }
}

/**
Write VRML ViewPoint node for the given camera position
*/
void
VrmlWriter::writeViewPoint(
    java::OutputStream *outputStream,
    const Matrix4x4d *modelTransform,
    const Camera *camera,
    const char *viewPointName,
    double epsilon)
{
    Vector3Dd X;
    Vector3Dd Y;
    Vector3Dd Z;
    Vector3Dd viewRotationAxis;
    Vector3Dd eyePosition;
    double viewRotationAngle;

    X = camera->getLeft().multiply(-1.0); // Right in window
    Y = camera->getUp(); // VRML wants y up
    Z = camera->getFront().multiply(-1.0); // VRML wants Z to point towards viewer

    // Apply model transform (its rotation part)
    const Matrix4x4d modelRotation = modelTransform->withoutTranslation();
    X = modelRotation.multiply(X);
    Y = modelRotation.multiply(Y);
    Z = modelRotation.multiply(Z);

    // Construct view orientation transform and recover axis and angle
    const double orientation[4][4] = {
        {X.x(), Y.x(), Z.x(), 0.0},
        {X.y(), Y.y(), Z.y(), 0.0},
        {X.z(), Y.z(), Z.z(), 0.0},
        {0.0, 0.0, 0.0, 1.0}
    };
    recoverRotationParameters(Matrix4x4d(orientation), &viewRotationAngle, &viewRotationAxis, epsilon);

    // Apply model transform to eye point
    eyePosition = modelRotation.multiply(camera->getPosition());

    // VRML field of view is the full angle of the smaller window side;
    // the camera's is the full vertical angle
    double fieldOfView = camera->getFov() * java::Math::PI / 180.0;
    const double aspect = camera->getViewportXSize() / camera->getViewportYSize();
    if ( aspect < 1.0 ) {
        fieldOfView = 2.0 * java::Math::atan(aspect * java::Math::tan(fieldOfView / 2.0));
    }

    writeFormatted(
        outputStream,
        "Viewpoint {\n  position %g %g %g\n  orientation %g %g %g %g\n  fieldOfView %g\n  description \"%s\"\n}\n\n",
        eyePosition.x(),
        eyePosition.y(),
        eyePosition.z(),
        viewRotationAxis.x(),
        viewRotationAxis.y(),
        viewRotationAxis.z(),
        viewRotationAngle,
        fieldOfView,
        viewPointName);
}

void
VrmlWriter::writeViewPoints(
    const Camera *camera,
    java::OutputStream *outputStream,
    const Matrix4x4d *modelTransform,
    double epsilon)
{
    Camera *localCamera = nullptr;
    int count = 1;
    writeViewPoint(outputStream, modelTransform, camera, "ViewPoint 1", epsilon);
    while ( (localCamera = nextSavedCamera(localCamera)) != nullptr ) {
        count++;
        char viewPointNameBuffer[32];
        std::snprintf(viewPointNameBuffer, static_cast<int>(sizeof(viewPointNameBuffer)), "ViewPoint %d", count);
        const java::String viewPointName(viewPointNameBuffer);
        writeViewPoint(outputStream, modelTransform, localCamera, viewPointName.c_str(), epsilon);
    }
}

void
VrmlWriter::writeHeader(
    const Camera *camera,
    java::OutputStream *outputStream,
    const RendererConfiguration *renderOptions,
    double epsilon)
{
    Vector3Dd modelRotationAxis;
    double modelRotationAngle;

    writeFormatted(outputStream, "#VRML V2.0 utf8\n\n");

    writeFormatted(
        outputStream,
        "WorldInfo {\n  title \"%s\"\n  info [ \"Created using RenderPark (%s)\" ]\n}\n\n",
        "Some nice model",
        RPK_HOME);

    writeFormatted(outputStream, "NavigationInfo {\n type \"WALK\"\n headlight FALSE\n}\n\n");

    const Matrix4x4d modelTransform = transformModel(camera, &modelRotationAxis, &modelRotationAngle, epsilon);
    writeViewPoints(camera, outputStream, &modelTransform, epsilon);

    writeFormatted(
        outputStream,
        "Transform {\n  rotation %g %g %g %g\n  children [\n    Shape {\n      geometry IndexedFaceSet {\n",
        modelRotationAxis.x(),
        modelRotationAxis.y(),
        modelRotationAxis.z(),
        modelRotationAngle);

    writeFormatted(outputStream, "\tsolid %s\n", renderOptions->isBackfaceCulling() ? "TRUE" : "FALSE");
}

void
VrmlWriter::writeTrailer(java::OutputStream *outputStream) {
    writeFormatted(outputStream, "      }\n    }\n  ]\n}\n\n");
}

/**
Writes the vertex positions, four per line
*/
void
VrmlWriter::writeCoordinates(java::OutputStream *outputStream, const VrmlFaceSet &faceSet) {
    writeFormatted(outputStream, "%s", "\tcoord Coordinate {\n\t  point [ ");
    for ( int i = 0; i < faceSet.getNumberOfVertices(); i++ ) {
        if ( i > 0 ) {
            writeFormatted(outputStream, "%s", ", ");
        }
        if ( (i + 1) % 4 == 0 ) {
            writeFormatted(outputStream, "%s", "\n\t  ");
        }
        const Vector3Dd &point = faceSet.getPoint(i);
        writeFormatted(outputStream, "%g %g %g", point.x(), point.y(), point.z());
    }
    writeFormatted(outputStream, "%s", " ] ");
    writeFormatted(outputStream, "%s", "\n\t}\n");
}

/**
Writes the color of each vertex, four per line
*/
void
VrmlWriter::writeColors(java::OutputStream *outputStream, const RendererConfiguration *renderOptions, const VrmlFaceSet &faceSet) {
    if ( !renderOptions->isSmoothShading() ) {
        Logger::reportMessage("VrmlWriter", Logger::WARNING, "", "I assume you want a smooth shaded model ...");
    }
    writeFormatted(outputStream, "\tcolorPerVertex %s\n", "TRUE");
    writeFormatted(outputStream, "%s", "\tcolor Color {\n\t  color [ ");
    for ( int i = 0; i < faceSet.getNumberOfVertices(); i++ ) {
        if ( i > 0 ) {
            writeFormatted(outputStream, "%s", ", ");
        }
        if ( (i + 1) % 4 == 0 ) {
            writeFormatted(outputStream, "%s", "\n\t  ");
        }
        const ColorRgb &color = faceSet.getColor(i);
        writeFormatted(outputStream, "%.3g %.3g %.3g", color.getR(), color.getG(), color.getB());
    }
    writeFormatted(outputStream, "%s", " ] ");
    writeFormatted(outputStream, "%s", "\n\t}\n");
}

/**
Writes one entry of the coordIndex list, twenty per line
*/
void
VrmlWriter::writeCoordinateIndex(java::OutputStream *outputStream, int index, int *numberOfWrites) {
    (*numberOfWrites)++;
    if ( *numberOfWrites % 20 == 0 ) {
        writeFormatted(outputStream, "%s", "\n\t  ");
    }
    writeFormatted(outputStream, "%d ", index);
}

/**
Writes the faces: the indices of their vertices, which follow one another in
the coordinate list, each face closed by -1
*/
void
VrmlWriter::writeCoordinateIndices(java::OutputStream *outputStream, const VrmlFaceSet &faceSet) {
    int numberOfWrites = 0;
    int vertex = 0;
    writeFormatted(outputStream, "%s", "\tcoordIndex [ ");
    for ( int face = 0; face < faceSet.getNumberOfFaces(); face++ ) {
        for ( int i = 0; i < faceSet.getFaceSize(face); i++ ) {
            writeCoordinateIndex(outputStream, vertex, &numberOfWrites);
            vertex++;
        }
        writeCoordinateIndex(outputStream, -1, &numberOfWrites);
    }
    writeFormatted(outputStream, "%s", " ]\n");
}

void
VrmlWriter::write(
    const Camera *camera,
    java::OutputStream *outputStream,
    const RendererConfiguration *renderOptions,
    const VrmlFaceSet &faceSet,
    double epsilon)
{
    if ( outputStream == nullptr ) {
        return;
    }
    writeHeader(camera, outputStream, renderOptions, epsilon);
    writeCoordinates(outputStream, faceSet);
    writeColors(outputStream, renderOptions, faceSet);
    writeCoordinateIndices(outputStream, faceSet);
    writeTrailer(outputStream);
}
