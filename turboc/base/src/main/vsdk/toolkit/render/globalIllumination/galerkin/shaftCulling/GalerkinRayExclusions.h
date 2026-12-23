#ifndef __GALERKIN_RAY_EXCLUSIONS__
#define __GALERKIN_RAY_EXCLUSIONS__

/**
Faces and geometry nodes that a visibility test of a Galerkin solve must
ignore, typically the source and receiver of a form factor (and their twins),
to avoid immediate self-intersections.

Up to four faces (face indices of the GalerkinFaceTable, -1 for none) and up
to two nodes of the GalerkinGeometryTable (-1 for none), each one with the
interval of the face indices below it (empty when first > last): a face of
that interval is excluded wherever the visibility test finds it.

Shared, read-only: it has no setters, and every query is const.
*/
class GalerkinRayExclusions {
  private:
    static const int MAXIMUM_EXCLUDED_FACES = 4;

    int excludedFace[MAXIMUM_EXCLUDED_FACES];
    int excludedNode1;
    int excludedNode2;
    // Face index intervals of the excluded nodes, empty when first > last
    int excludedFirstFace1;
    int excludedLastFace1;
    int excludedFirstFace2;
    int excludedLastFace2;

    inline void clearExcludedFaces();

  public:
    /** Excludes nothing */
    inline GalerkinRayExclusions();
    inline GalerkinRayExclusions(
        int face0,
        int face1,
        int face2,
        int face3,
        int node1,
        int firstFace1,
        int lastFace1,
        int node2,
        int firstFace2,
        int lastFace2);

    /** True when the face is one of the excluded faces or lies below an excluded node */
    inline BOOLEAN excludesFace(int faceIndex) const;
    /** True when the node is one of the excluded nodes */
    inline BOOLEAN excludesNode(int node) const;

    static inline int getMaximumExcludedFaces();
    /** The excluded face at the index (0 to 3), or -1 */
    inline int getExcludedFace(int index) const;
    inline int getExcludedNode1() const;
    inline int getExcludedNode2() const;
    inline int getExcludedFirstFace1() const;
    inline int getExcludedLastFace1() const;
    inline int getExcludedFirstFace2() const;
    inline int getExcludedLastFace2() const;
};

inline
GalerkinRayExclusions::GalerkinRayExclusions():
    excludedFace(),
    excludedNode1(-1),
    excludedNode2(-1),
    excludedFirstFace1(0),
    excludedLastFace1(-1),
    excludedFirstFace2(0),
    excludedLastFace2(-1)
{
    clearExcludedFaces();
}

/**
Turbo C++ port: Turbo C++ 3.0 rejects a loop in an inline constructor defined
out of its class, so the constructor calls this
*/
inline void
GalerkinRayExclusions::clearExcludedFaces() {
    for ( int i = 0; i < MAXIMUM_EXCLUDED_FACES; i++ ) {
        excludedFace[i] = -1;
    }
}

inline
GalerkinRayExclusions::GalerkinRayExclusions(
    const int face0,
    const int face1,
    const int face2,
    const int face3,
    const int node1,
    const int firstFace1,
    const int lastFace1,
    const int node2,
    const int firstFace2,
    const int lastFace2):
    excludedFace(),
    excludedNode1(node1),
    excludedNode2(node2),
    excludedFirstFace1(firstFace1),
    excludedLastFace1(lastFace1),
    excludedFirstFace2(firstFace2),
    excludedLastFace2(lastFace2)
{
    excludedFace[0] = face0;
    excludedFace[1] = face1;
    excludedFace[2] = face2;
    excludedFace[3] = face3;
}

inline BOOLEAN
GalerkinRayExclusions::excludesFace(const int faceIndex) const {
    for ( int i = 0; i < MAXIMUM_EXCLUDED_FACES; i++ ) {
        if ( excludedFace[i] == faceIndex ) {
            return TRUE;
        }
    }
    return (faceIndex >= excludedFirstFace1 && faceIndex <= excludedLastFace1)
        || (faceIndex >= excludedFirstFace2 && faceIndex <= excludedLastFace2);
}

inline BOOLEAN
GalerkinRayExclusions::excludesNode(const int node) const {
    return node >= 0 && (node == excludedNode1 || node == excludedNode2);
}

inline int
GalerkinRayExclusions::getMaximumExcludedFaces() {
    return MAXIMUM_EXCLUDED_FACES;
}

inline int
GalerkinRayExclusions::getExcludedFace(const int index) const {
    return excludedFace[index];
}

inline int
GalerkinRayExclusions::getExcludedNode1() const {
    return excludedNode1;
}

inline int
GalerkinRayExclusions::getExcludedNode2() const {
    return excludedNode2;
}

inline int
GalerkinRayExclusions::getExcludedFirstFace1() const {
    return excludedFirstFace1;
}

inline int
GalerkinRayExclusions::getExcludedLastFace1() const {
    return excludedLastFace1;
}

inline int
GalerkinRayExclusions::getExcludedFirstFace2() const {
    return excludedFirstFace2;
}

inline int
GalerkinRayExclusions::getExcludedLastFace2() const {
    return excludedLastFace2;
}

#endif
