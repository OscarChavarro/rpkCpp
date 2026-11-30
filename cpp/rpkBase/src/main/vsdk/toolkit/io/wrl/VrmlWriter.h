/**
Saves the result of a radiosity computation as a VRML file
*/

#ifndef __VRML_WRITER__
#define __VRML_WRITER__

#include "java/io/OutputStream.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/material/RendererConfiguration.h"
#include "vsdk/toolkit/scene/Camera.h"

class VrmlWriter {
  public:
    static void
    writeHeader(
        const Camera *camera,
        java::OutputStream *outputStream,
        const RendererConfiguration *renderOptions,
        double epsilon);

    static void writeTrailer(java::OutputStream *outputStream);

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

    static void writeFormatted(java::OutputStream *outputStream, const char *format, ...);
    static void recoverRotationParameters(const Matrix4x4d &rotation, double *angle, Vector3Dd *axis, double epsilon);
};

#endif
