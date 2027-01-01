#ifndef __RADIANCE_MODEL_WRL__
#define __RADIANCE_MODEL_WRL__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlDocument.h"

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
class RadianceModelWrl {
  private:
    static const char *const RPK_HOME;
    enum {
        COLOR_DIGITS = 3
    };

    ArrayList<Vector3Dd> points; // Vertex positions, face after face
    ArrayList<ColorRgb> colors; // One display color per vertex position
    ArrayList<int> faceSizes; // Number of vertices of each face

    static double roundedColor(double value);
    static void upToY(const Vector3Dd &up, double epsilon, Vector3Dd *axis, double *angle);
    static const WrlNode *addNode(
        const char *typeName,
        const ArrayList<WrlNodeField> &fields,
        ArrayList<WrlNode *> *nodes);
    const WrlNode *addFaceSet(BOOLEAN backfaceCulling, ArrayList<WrlNode *> *nodes) const;

  public:
    RadianceModelWrl();

    void addFace(int numberOfVertices, const Vector3Dd *facePoints, const ColorRgb *faceColors);
    int getNumberOfFaces() const;

    /**
    The document of the faces seen by the camera; the caller deletes it.
    @param backfaceCulling true to mark the face set as solid, so that
    viewers may cull its back faces
    */
    WrlDocument *toDocument(const Camera &camera, BOOLEAN backfaceCulling, double epsilon) const;
};

#endif
