#ifndef CONSTEXPR
#define CONSTEXPR const
#endif

/**
Saves a model as a VRML 2.0 file: the viewpoints of the camera and one
IndexedFaceSet with a color per vertex, taken from a VrmlFaceSet. Building the
face set from the result of a radiance computation is the caller's work
*/

#ifndef __VRML_WRITER__
#define __VRML_WRITER__

#include "java/io/OutputStream.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/io/wrl/VrmlFaceSet.h"

class VrmlWriter {
  private:
    enum{
        MAXIMUM_CAMERA_STACK = 20
    };
    static const char *const RPK_HOME;

    static Camera cameraStack[MAXIMUM_CAMERA_STACK];

    static Camera *nextSavedCamera(Camera *previous);

    static Matrix4x4d transformModel(
        const Camera *camera,
        Vector3Dd *modelRotationAxis,
        double *modelRotationAngle,
        double epsilon);

    static void writeViewPoint(
        OutputStream *outputStream,
        const Matrix4x4d *modelTransform,
        const Camera *camera,
        const char *viewPointName,
        double epsilon);

    static void writeViewPoints(
        const Camera *camera,
        OutputStream *outputStream,
        const Matrix4x4d *modelTransform,
        double epsilon);

    static void
    writeHeader(
        const Camera *camera,
        OutputStream *outputStream,
        bool backfaceCulling,
        double epsilon);

    static void writeCoordinates(OutputStream *outputStream, const VrmlFaceSet &faceSet);
    static void writeColors(OutputStream *outputStream, bool smoothShading, const VrmlFaceSet &faceSet);
    static void writeCoordinateIndex(OutputStream *outputStream, int index, int *numberOfWrites);
    static void writeCoordinateIndices(OutputStream *outputStream, const VrmlFaceSet &faceSet);
    static void writeTrailer(OutputStream *outputStream);
    static void writeFormatted(OutputStream *outputStream, const char *format, ...);
    static void recoverRotationParameters(const Matrix4x4d &rotation, double *angle, Vector3Dd *axis, double epsilon);

  public:
    /**
    @param backfaceCulling true to mark the face set as solid, so that viewers
    may cull its back faces
    @param smoothShading false only to warn that the vertex colors are
    written anyway (the model is always smooth shaded)
    */
    static void
    write(
        const Camera *camera,
        OutputStream *outputStream,
        bool backfaceCulling,
        bool smoothShading,
        const VrmlFaceSet &faceSet,
        double epsilon);
};

#endif
