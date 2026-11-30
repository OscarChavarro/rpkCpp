#ifndef __VRML_FACE_SET__
#define __VRML_FACE_SET__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"

/**
The model saved by VrmlWriter: a list of polygonal faces, each with its own
vertices (not shared with other faces) and a display color per vertex. It knows
nothing about the radiance method that produced it
*/
class VrmlFaceSet {
  private:
    java::ArrayList<Vector3Dd> points; // Vertex positions, face after face
    java::ArrayList<ColorRgb> colors; // One display color per vertex position
    java::ArrayList<int> faceSizes; // Number of vertices of each face

  public:
    VrmlFaceSet();

    void addFace(int numberOfVertices, const Vector3Dd *facePoints, const ColorRgb *faceColors);

    int getNumberOfFaces() const;
    int getFaceSize(int face) const;
    int getNumberOfVertices() const;
    const Vector3Dd &getPoint(int vertex) const;
    const ColorRgb &getColor(int vertex) const;
};

#endif
