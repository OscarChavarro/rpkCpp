#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/elements/RpkVertex.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/geometry/SourcePolygonBuilder.h"

double
SourcePolygonBuilder::toleranceOf(const PatchMesh *a, const PatchMesh *b) {
    const double size = java::Math::sqrt(a->getPatch()->getArea() + b->getPatch()->getArea());
    return RELATIVE_TOLERANCE * size;
}

bool
SourcePolygonBuilder::samePoint(const Vector3Dd &a, const Vector3Dd &b, double tolerance) {
    return a.distance(b) <= tolerance;
}

bool
SourcePolygonBuilder::mergeable(const PatchMesh *a, const PatchMesh *b) {
    const Patch *p = a->getPatch();
    const Patch *q = b->getPatch();
    if ( p->getMaterial() != q->getMaterial() ) {
        return false;
    }
    const double tolerance = toleranceOf(a, b);
    if ( p->getNormal().dotProduct(q->getNormal()) < 1.0 - COLLINEAR_SINE ) {
        return false;
    }
    for ( int i = 0; i < q->getNumberOfVertices(); i++ ) {
        const double distance = p->getNormal().dotProduct(*q->getVertices()[i]->point) + p->getPlaneConstant();
        if ( java::Math::abs(distance) > tolerance ) {
            return false;
        }
    }
    // A shared edge: two consecutive vertices of p on two vertices of q
    int shared = 0;
    for ( int i = 0; i < p->getNumberOfVertices(); i++ ) {
        for ( int j = 0; j < q->getNumberOfVertices(); j++ ) {
            if ( samePoint(*p->getVertices()[i]->point, *q->getVertices()[j]->point, tolerance) ) {
                shared++;
            }
        }
    }
    return shared >= 2;
}

/**
Same material and a shared vertex
*/
bool
SourcePolygonBuilder::touching(const PatchMesh *a, const PatchMesh *b) {
    const Patch *p = a->getPatch();
    const Patch *q = b->getPatch();
    if ( p->getMaterial() != q->getMaterial() ) {
        return false;
    }
    const double tolerance = toleranceOf(a, b);
    for ( int i = 0; i < p->getNumberOfVertices(); i++ ) {
        for ( int j = 0; j < q->getNumberOfVertices(); j++ ) {
            if ( samePoint(*p->getVertices()[i]->point, *q->getVertices()[j]->point, tolerance) ) {
                return true;
            }
        }
    }
    return false;
}

int
SourcePolygonBuilder::findRoot(java::ArrayList<int> *parent, int i) {
    while ( parent->get(i) != i ) {
        parent->set(i, parent->get(parent->get(i)));
        i = parent->get(i);
    }
    return i;
}

bool
SourcePolygonBuilder::buildBoundary(
    const java::ArrayList<PatchMesh *> &members,
    java::ArrayList<Vector3Dd> *vertices,
    java::ArrayList<int> *loopStarts)
{
    const double tolerance = toleranceOf(members.get(0), members.get(0));
    java::ArrayList<Vector3Dd> edgeStart;
    java::ArrayList<Vector3Dd> edgeEnd;
    for ( long m = 0; m < members.size(); m++ ) {
        const Patch *patch = members.get(m)->getPatch();
        const int n = patch->getNumberOfVertices();
        for ( int i = 0; i < n; i++ ) {
            edgeStart.add(*patch->getVertices()[i]->point);
            edgeEnd.add(*patch->getVertices()[(i + 1) % n]->point);
        }
    }
    const long numberOfEdges = edgeStart.size();
    java::ArrayList<int> used;
    for ( long e = 0; e < numberOfEdges; e++ ) {
        used.add(0);
    }
    // Cancel the shared edges
    for ( long e = 0; e < numberOfEdges; e++ ) {
        for ( long f = e + 1; f < numberOfEdges && used.get(e) == 0; f++ ) {
            if ( used.get(f) == 0
              && samePoint(edgeStart.get(e), edgeEnd.get(f), tolerance)
              && samePoint(edgeEnd.get(e), edgeStart.get(f), tolerance) ) {
                used.set(e, 1);
                used.set(f, 1);
            }
        }
    }
    // Chain the boundary edges into loops
    java::ArrayList<Vector3Dd> loop;
    for ( long e = 0; e < numberOfEdges; e++ ) {
        if ( used.get(e) != 0 ) {
            continue;
        }
        loop.clear();
        long current = e;
        while ( true ) {
            used.set(current, 1);
            loop.add(edgeStart.get(current));
            if ( samePoint(edgeEnd.get(current), loop.get(0), tolerance) ) {
                break;
            }
            long next = -1;
            for ( long f = 0; f < numberOfEdges && next < 0; f++ ) {
                if ( used.get(f) == 0 && samePoint(edgeStart.get(f), edgeEnd.get(current), tolerance) ) {
                    next = f;
                }
            }
            if ( next < 0 ) {
                return false;
            }
            current = next;
        }
        // Without the collinear vertices
        const long n = loop.size();
        const int start = static_cast<int>(vertices->size());
        for ( long i = 0; i < n; i++ ) {
            const Vector3Dd &previous = loop.get((i + n - 1) % n);
            const Vector3Dd &vertex = loop.get(i);
            const Vector3Dd &next = loop.get((i + 1) % n);
            const Vector3Dd in = vertex.subtract(previous);
            const Vector3Dd out = next.subtract(vertex);
            if ( in.crossProduct(out).length() > COLLINEAR_SINE * in.length() * out.length() ) {
                vertices->add(vertex);
            }
        }
        if ( static_cast<int>(vertices->size()) - start < 3 ) {
            return false;
        }
        loopStarts->add(start);
    }
    return loopStarts->size() > 0;
}

void
SourcePolygonBuilder::addPolygon(
    const java::ArrayList<PatchMesh *> &members,
    int level,
    java::ArrayList<SourcePolygon *> *sources)
{
    java::ArrayList<Vector3Dd> vertices;
    java::ArrayList<int> loopStarts;
    java::ArrayList<int> memberIndices;
    for ( long m = 0; m < members.size(); m++ ) {
        memberIndices.add(members.get(m)->getIndex());
    }
    const Patch *first = members.get(0)->getPatch();
    if ( !buildBoundary(members, &vertices, &loopStarts) ) {
        if ( members.size() > 1 ) {
            for ( long m = 0; m < members.size(); m++ ) {
                java::ArrayList<PatchMesh *> single;
                single.add(members.get(m));
                addPolygon(single, level, sources);
            }
            return;
        }
        // A single patch: its own vertices
        vertices.clear();
        loopStarts.clear();
        loopStarts.add(0);
        for ( int i = 0; i < first->getNumberOfVertices(); i++ ) {
            vertices.add(*first->getVertices()[i]->point);
        }
    }
    const int index = static_cast<int>(sources->size());
    sources->add(new SourcePolygon(
        index, level, first->getNormal(), first->getPlaneConstant(), vertices, loopStarts, memberIndices));
    for ( long m = 0; m < members.size(); m++ ) {
        members.get(m)->setSourcePolygonIndex(index);
    }
}

void
SourcePolygonBuilder::build(
    const java::ArrayList<PatchMesh *> *meshes,
    int maximumLevel,
    java::ArrayList<SourcePolygon *> *sources)
{
    for ( int level = 1; level <= maximumLevel; level++ ) {
        java::ArrayList<PatchMesh *> candidates;
        for ( long i = 0; i < meshes->size(); i++ ) {
            if ( meshes->get(i)->getSourceLevel() == level ) {
                candidates.add(meshes->get(i));
            }
        }
        const long n = candidates.size();
        java::ArrayList<int> parent;
        for ( long i = 0; i < n; i++ ) {
            parent.add(static_cast<int>(i));
        }
        for ( long i = 0; i < n; i++ ) {
            for ( long j = i + 1; j < n; j++ ) {
                if ( mergeable(candidates.get(i), candidates.get(j)) ) {
                    const int a = findRoot(&parent, static_cast<int>(i));
                    const int b = findRoot(&parent, static_cast<int>(j));
                    if ( a != b ) {
                        parent.set(a < b ? b : a, a < b ? a : b);
                    }
                }
            }
        }
        // Luminaires of the emitters, and the number of polygons (groups) of each
        java::ArrayList<int> luminaire;
        java::ArrayList<int> polygonsOfLuminaire;
        for ( long i = 0; i < n; i++ ) {
            luminaire.add(static_cast<int>(i));
            polygonsOfLuminaire.add(0);
        }
        if ( level == 1 ) {
            for ( long i = 0; i < n; i++ ) {
                for ( long j = i + 1; j < n; j++ ) {
                    const int a = findRoot(&luminaire, static_cast<int>(i));
                    const int b = findRoot(&luminaire, static_cast<int>(j));
                    if ( a != b && touching(candidates.get(i), candidates.get(j)) ) {
                        luminaire.set(a < b ? b : a, a < b ? a : b);
                    }
                }
            }
        }
        for ( long i = 0; i < n; i++ ) {
            if ( findRoot(&parent, static_cast<int>(i)) == i ) {
                const int root = findRoot(&luminaire, static_cast<int>(i));
                polygonsOfLuminaire.set(root, polygonsOfLuminaire.get(root) + 1);
            }
        }
        // Groups in the order of their first member
        for ( long i = 0; i < n; i++ ) {
            if ( findRoot(&parent, static_cast<int>(i)) != i
              || polygonsOfLuminaire.get(findRoot(&luminaire, static_cast<int>(i))) > MAXIMUM_POLYGONS_PER_LUMINAIRE ) {
                continue;
            }
            java::ArrayList<PatchMesh *> members;
            for ( long j = i; j < n; j++ ) {
                if ( findRoot(&parent, static_cast<int>(j)) == i ) {
                    members.add(candidates.get(j));
                }
            }
            addPolygon(members, level, sources);
        }
    }
}
