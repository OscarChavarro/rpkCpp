#ifndef __SOURCE_POLYGON__
#define __SOURCE_POLYGON__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"

/**
A source of discontinuities (doc/discontinuityMeshing.md, "Sources"): the
union of adjacent coplanar patches of one material and one source level,
as its boundary loops in space (counter clockwise around the normal for an
outer loop), with no collinear vertices, so that its vertices and edges are
the ones that cast discontinuities. Immutable.
*/
class SourcePolygon {
  private:
    int index;
    int level;
    Vector3Dd normal;
    double constant;
    java::ArrayList<Vector3Dd> vertices;
    java::ArrayList<int> loopStarts; // First vertex of each loop
    java::ArrayList<int> members; // Mesh indices of the patches
    Vector3Dd minimum;
    Vector3Dd maximum;

  public:
    SourcePolygon(
        int inIndex,
        int inLevel,
        const Vector3Dd &inNormal,
        double inConstant,
        const java::ArrayList<Vector3Dd> &inVertices,
        const java::ArrayList<int> &inLoopStarts,
        const java::ArrayList<int> &inMembers);

    int getIndex() const;
    int getLevel() const;
    const Vector3Dd &getNormal() const;
    double getConstant() const;
    int getNumberOfVertices() const;
    const Vector3Dd &getVertex(int i) const;

    /** The vertex after vertex i in its loop */
    int nextInLoop(int i) const;

    int getNumberOfMembers() const;
    int getMember(int i) const;
    const Vector3Dd &getMinimum() const;
    const Vector3Dd &getMaximum() const;
};

#endif
