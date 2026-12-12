#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/geometry/SourcePolygon.h"

SourcePolygon::SourcePolygon(
    int inIndex,
    int inLevel,
    const Vector3Dd &inNormal,
    double inConstant,
    const java::ArrayList<Vector3Dd> &inVertices,
    const java::ArrayList<int> &inLoopStarts,
    const java::ArrayList<int> &inMembers):
    index(inIndex),
    level(inLevel),
    normal(inNormal),
    constant(inConstant),
    vertices(),
    loopStarts(),
    members(),
    minimum(),
    maximum()
{
    for ( long i = 0; i < inVertices.size(); i++ ) {
        vertices.add(inVertices.get(i));
    }
    for ( long i = 0; i < inLoopStarts.size(); i++ ) {
        loopStarts.add(inLoopStarts.get(i));
    }
    for ( long i = 0; i < inMembers.size(); i++ ) {
        members.add(inMembers.get(i));
    }
    if ( vertices.size() > 0 ) {
        double lo[3] = {vertices.get(0).x(), vertices.get(0).y(), vertices.get(0).z()};
        double hi[3] = {lo[0], lo[1], lo[2]};
        for ( long i = 1; i < vertices.size(); i++ ) {
            for ( int k = 0; k < 3; k++ ) {
                const double c = vertices.get(i).component(k);
                lo[k] = c < lo[k] ? c : lo[k];
                hi[k] = c > hi[k] ? c : hi[k];
            }
        }
        minimum = Vector3Dd(lo[0], lo[1], lo[2]);
        maximum = Vector3Dd(hi[0], hi[1], hi[2]);
    }
}

int
SourcePolygon::getIndex() const {
    return index;
}

int
SourcePolygon::getLevel() const {
    return level;
}

const Vector3Dd &
SourcePolygon::getNormal() const {
    return normal;
}

double
SourcePolygon::getConstant() const {
    return constant;
}

int
SourcePolygon::getNumberOfVertices() const {
    return static_cast<int>(vertices.size());
}

const Vector3Dd &
SourcePolygon::getVertex(int i) const {
    return vertices.get(i);
}

int
SourcePolygon::nextInLoop(int i) const {
    for ( long l = 0; l < loopStarts.size(); l++ ) {
        const int start = loopStarts.get(l);
        const int end = l + 1 < loopStarts.size() ? loopStarts.get(l + 1) : static_cast<int>(vertices.size());
        if ( i >= start && i < end ) {
            return i + 1 < end ? i + 1 : start;
        }
    }
    return i;
}

int
SourcePolygon::getNumberOfMembers() const {
    return static_cast<int>(members.size());
}

int
SourcePolygon::getMember(int i) const {
    return members.get(i);
}

const Vector3Dd &
SourcePolygon::getMinimum() const {
    return minimum;
}

const Vector3Dd &
SourcePolygon::getMaximum() const {
    return maximum;
}
