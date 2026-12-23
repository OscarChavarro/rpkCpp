#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/geometry/SourcePolygonBuilder.h"

const double SourcePolygonBuilder::RELATIVE_TOLERANCE = 1.0e-6;
const double SourcePolygonBuilder::COLLINEAR_SINE = 1.0e-9;

double
SourcePolygonBuilder::toleranceOf(const PatchMesh *a, const PatchMesh *b) {
    const double size = Math::sqrt(a->getFace().getArea() + b->getFace().getArea());
    return RELATIVE_TOLERANCE * size;
}

BOOLEAN
SourcePolygonBuilder::samePoint(const Vector3Dd &a, const Vector3Dd &b, double tolerance) {
    return a.distance(b) <= tolerance;
}

BOOLEAN
SourcePolygonBuilder::mergeable(const PatchMesh *a, const PatchMesh *b) {
    const PlanarFace *p = &a->getFace();
    const PlanarFace *q = &b->getFace();
    if ( a->getMaterialId() != b->getMaterialId() ) {
        return FALSE;
    }
    const double tolerance = toleranceOf(a, b);
    if ( p->getNormal().dotProduct(q->getNormal()) < 1.0 - COLLINEAR_SINE ) {
        return FALSE;
    }
    int i;
    for ( i = 0; i < q->getNumberOfVertices(); i++ ) {
        const double distance = p->getNormal().dotProduct(q->getPosition(i)) + p->getPlaneConstant();
        if ( Math::abs(distance) > tolerance ) {
            return FALSE;
        }
    }
    // A shared edge: two consecutive vertices of p on two vertices of q
    int shared = 0;
    for ( i = 0; i < p->getNumberOfVertices(); i++ ) {
        for ( int j = 0; j < q->getNumberOfVertices(); j++ ) {
            if ( samePoint(p->getPosition(i), q->getPosition(j), tolerance) ) {
                shared++;
            }
        }
    }
    return shared >= 2;
}

/**
Same material and a shared vertex
*/
BOOLEAN
SourcePolygonBuilder::touching(const PatchMesh *a, const PatchMesh *b) {
    const PlanarFace *p = &a->getFace();
    const PlanarFace *q = &b->getFace();
    if ( a->getMaterialId() != b->getMaterialId() ) {
        return FALSE;
    }
    const double tolerance = toleranceOf(a, b);
    for ( int i = 0; i < p->getNumberOfVertices(); i++ ) {
        for ( int j = 0; j < q->getNumberOfVertices(); j++ ) {
            if ( samePoint(p->getPosition(i), q->getPosition(j), tolerance) ) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

int
SourcePolygonBuilder::findRoot(ArrayList<int> *parent, int i) {
    while ( parent->get(i) != i ) {
        parent->set(i, parent->get(parent->get(i)));
        i = parent->get(i);
    }
    return i;
}

BOOLEAN
SourcePolygonBuilder::buildBoundary(
    const ArrayList<PatchMesh *> &members,
    ArrayList<Vector3Dd> *vertices,
    ArrayList<int> *loopStarts)
{
    const double tolerance = toleranceOf(members.get(0), members.get(0));
    ArrayList<Vector3Dd> edgeStart;
    ArrayList<Vector3Dd> edgeEnd;
    for ( long m = 0; m < members.size(); m++ ) {
        const PlanarFace *patch = &members.get(m)->getFace();
        const int n = patch->getNumberOfVertices();
        for ( int i = 0; i < n; i++ ) {
            edgeStart.add(patch->getPosition(i));
            edgeEnd.add(patch->getPosition((i + 1) % n));
        }
    }
    const long numberOfEdges = edgeStart.size();
    ArrayList<int> used;
    long e;
    for ( e = 0; e < numberOfEdges; e++ ) {
        used.add(0);
    }
    // Cancel the shared edges
    for ( e = 0; e < numberOfEdges; e++ ) {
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
    ArrayList<Vector3Dd> loop;
    for ( e = 0; e < numberOfEdges; e++ ) {
        if ( used.get(e) != 0 ) {
            continue;
        }
        loop.clear();
        long current = e;
        while ( TRUE ) {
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
                return FALSE;
            }
            current = next;
        }
        // Without the collinear vertices
        const long n = loop.size();
        const int start = ((int)(vertices->size()));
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
        if ( ((int)(vertices->size())) - start < 3 ) {
            return FALSE;
        }
        loopStarts->add(start);
    }
    return loopStarts->size() > 0;
}

void
SourcePolygonBuilder::addPolygon(
    const ArrayList<PatchMesh *> &members,
    int level,
    ArrayList<SourcePolygon *> *sources)
{
    ArrayList<Vector3Dd> vertices;
    ArrayList<int> loopStarts;
    ArrayList<int> memberIndices;
    long m;
    for ( m = 0; m < members.size(); m++ ) {
        memberIndices.add(members.get(m)->getIndex());
    }
    const PlanarFace *first = &members.get(0)->getFace();
    if ( !buildBoundary(members, &vertices, &loopStarts) ) {
        if ( members.size() > 1 ) {
            for ( long m = 0; m < members.size(); m++ ) {
                ArrayList<PatchMesh *> single;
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
            vertices.add(first->getPosition(i));
        }
    }
    const int index = ((int)(sources->size()));
    sources->add(new SourcePolygon(
        index, level, first->getNormal(), first->getPlaneConstant(), vertices, loopStarts, memberIndices));
    for ( m = 0; m < members.size(); m++ ) {
        members.get(m)->setSourcePolygonIndex(index);
    }
}

void
SourcePolygonBuilder::build(
    const ArrayList<PatchMesh *> *meshes,
    int maximumLevel,
    ArrayList<SourcePolygon *> *sources)
{
    for ( int level = 1; level <= maximumLevel; level++ ) {
        ArrayList<PatchMesh *> candidates;
        long i;
        for ( i = 0; i < meshes->size(); i++ ) {
            if ( meshes->get(i)->getSourceLevel() == level ) {
                candidates.add(meshes->get(i));
            }
        }
        const long n = candidates.size();
        ArrayList<int> parent;
        for ( i = 0; i < n; i++ ) {
            parent.add(((int)(i)));
        }
        for ( i = 0; i < n; i++ ) {
            for ( long j = i + 1; j < n; j++ ) {
                if ( mergeable(candidates.get(i), candidates.get(j)) ) {
                    const int a = findRoot(&parent, ((int)(i)));
                    const int b = findRoot(&parent, ((int)(j)));
                    if ( a != b ) {
                        parent.set(a < b ? b : a, a < b ? a : b);
                    }
                }
            }
        }
        // Luminaires of the emitters, and the number of polygons (groups) of each
        ArrayList<int> luminaire;
        ArrayList<int> polygonsOfLuminaire;
        for ( i = 0; i < n; i++ ) {
            luminaire.add(((int)(i)));
            polygonsOfLuminaire.add(0);
        }
        if ( level == 1 ) {
            for ( long i = 0; i < n; i++ ) {
                for ( long j = i + 1; j < n; j++ ) {
                    const int a = findRoot(&luminaire, ((int)(i)));
                    const int b = findRoot(&luminaire, ((int)(j)));
                    if ( a != b && touching(candidates.get(i), candidates.get(j)) ) {
                        luminaire.set(a < b ? b : a, a < b ? a : b);
                    }
                }
            }
        }
        for ( i = 0; i < n; i++ ) {
            if ( findRoot(&parent, ((int)(i))) == i ) {
                const int root = findRoot(&luminaire, ((int)(i)));
                polygonsOfLuminaire.set(root, polygonsOfLuminaire.get(root) + 1);
            }
        }
        // Groups in the order of their first member
        for ( i = 0; i < n; i++ ) {
            if ( findRoot(&parent, ((int)(i))) != i
              || polygonsOfLuminaire.get(findRoot(&luminaire, ((int)(i)))) > MAXIMUM_POLYGONS_PER_LUMINAIRE ) {
                continue;
            }
            ArrayList<PatchMesh *> members;
            for ( long j = i; j < n; j++ ) {
                if ( findRoot(&parent, ((int)(j))) == i ) {
                    members.add(candidates.get(j));
                }
            }
            addPolygon(members, level, sources);
        }
    }
}
