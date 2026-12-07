/**
Saves a model as a VRML 2.0 file: the viewpoints of the camera and one
IndexedFaceSet with a color per vertex, taken from a VrmlFaceSet. Building the
face set from the result of a radiance computation is the caller's work
*/

#ifndef __VRML_WRITER__
#define __VRML_WRITER__

#include "java/io/OutputStream.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/render/RendererConfiguration.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/io/wrl/VrmlFaceSet.h"

class VrmlWriter {
  private:
    static constexpr int MAXIMUM_CAMERA_STACK = 20;
    static const char *const RPK_HOME;

    static Camera cameraStack[MAXIMUM_CAMERA_STACK];

    static Camera *nextSavedCamera(Camera *previous);

    static Matrix4x4d transformModel(
        const Camera *camera,
        Vector3Dd *modelRotationAxis,
        double *modelRotationAngle,
        double epsilon);

    static void writeViewPoint(
        java::OutputStream *outputStream,
        const Matrix4x4d *modelTransform,
        const Camera *camera,
        const char *viewPointName,
        double epsilon);

    static void writeViewPoints(
        const Camera *camera,
        java::OutputStream *outputStream,
        const Matrix4x4d *modelTransform,
        double epsilon);

    static void
    writeHeader(
        const Camera *camera,
        java::OutputStream *outputStream,
        const RendererConfiguration *renderOptions,
        double epsilon);

    static void writeCoordinates(java::OutputStream *outputStream, const VrmlFaceSet &faceSet);
    static void writeColors(java::OutputStream *outputStream, const RendererConfiguration *renderOptions, const VrmlFaceSet &faceSet);
    static void writeCoordinateIndex(java::OutputStream *outputStream, int index, int *numberOfWrites);
    static void writeCoordinateIndices(java::OutputStream *outputStream, const VrmlFaceSet &faceSet);
    static void writeTrailer(java::OutputStream *outputStream);
    static void writeFormatted(java::OutputStream *outputStream, const char *format, ...);
    static void recoverRotationParameters(const Matrix4x4d &rotation, double *angle, Vector3Dd *axis, double epsilon);

  public:
    static void
    write(
        const Camera *camera,
        java::OutputStream *outputStream,
        const RendererConfiguration *renderOptions,
        const VrmlFaceSet &faceSet,
        double epsilon);
};

#endif
