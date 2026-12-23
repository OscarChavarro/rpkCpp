#ifndef __GALERKIN_FACE_LOCATOR__
#define __GALERKIN_FACE_LOCATOR__

class IndirectIlluminationQuery;

/**
Tells a GalerkinIndirectIlluminationProvider which face of the solve
(GalerkinFaceTable) a shaded point lies on. The solver only knows its faces
by index; the program that built the face table from its scene knows how
the meshes and triangles of a hit relate to those faces, so it gives the
locator.

Like the provider that uses it, a locator has no state that changes while
rendering, so it can be read from many threads.
*/
class GalerkinFaceLocator {
  public:
    virtual ~GalerkinFaceLocator() {}

    /** @return the index of the face of the solve hit in the query, or -1 when there is none */
    virtual int locateFace(const IndirectIlluminationQuery &query) const = 0;
};

#endif
