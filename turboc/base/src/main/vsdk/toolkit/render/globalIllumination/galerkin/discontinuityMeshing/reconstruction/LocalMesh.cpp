#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/TriangulationConstraints.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/geometry/PlanarClipping.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/reconstruction/LocalMesh.h"

const double LocalMesh::SIDE_OFFSET = 1.0e-3;

/** The corners of the leaves of an element tree, in tree order */
void
LocalMesh::collectCorners(const TriangleElement *elementRef, ArrayList<Vector2Dd> *cornersRef) {
    if ( elementRef->isLeaf() ) {
        for ( int k = 0; k < 3; k++ ) {
            cornersRef->add(elementRef->getPlaneVertex(k));
        }
        return;
    }
    for ( int i = 0; i < elementRef->getNumberOfChildren(); i++ ) {
        collectCorners(elementRef->getChild(i), cornersRef);
    }
}

LocalMesh::LocalMesh(const PatchMesh *inMeshRef, const PolygonTriangulator &triangulator):
    meshRef(inMeshRef),
    triangles(),
    minimumX(0.0),
    minimumY(0.0),
    cellWidth(1.0),
    cellHeight(1.0),
    columns(0),
    rows(0),
    cellStart(),
    cellTriangles(),
    nodePoint(),
    nodeLeaf(),
    nodeShared(),
    nodeValue(),
    triangleNodes(),
    triangleCorners()
{
    Polygon2D polygon;
    PlanarClipping::setPolygon(meshRef->getOutline(), &polygon);
    TriangulationConstraints constraints;
    const DiscontinuityTable &table = meshRef->getDiscontinuities();
    int i;
    for ( i = 0; i < table.getNumberOfSegments(); i++ ) {
        const DiscontinuitySegment &segment = table.getSegment(i);
        constraints.addSegment(segment.getStart().x(), segment.getStart().y(), segment.getEnd().x(), segment.getEnd().y());
    }
    ArrayList<Vector2Dd> corners;
    for ( i = 0; i < meshRef->getNumberOfRoots(); i++ ) {
        collectCorners(meshRef->getRoot(i), &corners);
    }
    for ( i = 0; i < corners.size(); i++ ) {
        constraints.addPoint(corners.get(i).x(), corners.get(i).y());
    }
    const PolygonTriangulation triangulation = triangulator.triangulate(polygon, constraints);
    const long numberOfTriangles = triangulation.getTriangleCount();
    const long numberOfVertices = triangulation.getVertexCount();

    // Nodes: one per vertex and one per edge, but per triangle when on a D0 segment
    ArrayList<BOOLEAN> vertexOnContact;
    ArrayList<int> vertexNode;
    // Edges from a vertex to a higher one: the other vertex and the node of the midpoint
    ArrayList<ArrayList<int> *> edgeOther;
    ArrayList<ArrayList<int> *> edgeNode;
    long v;
    for ( v = 0; v < numberOfVertices; v++ ) {
        vertexOnContact.add(FALSE);
        vertexNode.add(-1);
        edgeOther.add(new ArrayList<int>());
        edgeNode.add(new ArrayList<int>());
    }
    long t;
    for ( t = 0; t < numberOfTriangles; t++ ) {
        for ( int k = 0; k < 3; k++ ) {
            const int segment = triangulation.getTriangleEdgeSegment(t, k);
            if ( segment >= 0 && table.getSegment(segment).getType() == DiscontinuitySegment::D0 ) {
                vertexOnContact.set(triangulation.getTriangleVertexIndex(t, k), TRUE);
                vertexOnContact.set(triangulation.getTriangleVertexIndex(t, (k + 1) % 3), TRUE);
            }
        }
    }
    const double tolerance = meshRef->getLengthTolerance();
    for ( t = 0; t < numberOfTriangles; t++ ) {
        Vector2Dd centroid(0.0, 0.0);
        int k;
        for ( k = 0; k < 3; k++ ) {
            centroid = centroid.add(triangulation.getTriangleVertex(t, k));
            triangleCorners.add(triangulation.getTriangleVertex(t, k));
        }
        centroid = centroid.multiply(1.0 / 3.0);
        for ( k = 0; k < 6; k++ ) {
            const int a = triangulation.getTriangleVertexIndex(t, k % 3);
            const int b = triangulation.getTriangleVertexIndex(t, (k + 1) % 3);
            Vector2Dd point = triangulation.getVertex(a);
            BOOLEAN shared;
            int found = -1;
            if ( k < 3 ) {
                shared = !vertexOnContact.get(a);
                if ( shared ) {
                    found = vertexNode.get(a);
                }
            } else {
                point = point.add(triangulation.getVertex(b)).multiply(0.5);
                const int segment = triangulation.getTriangleEdgeSegment(t, k - 3);
                shared = segment < 0 || table.getSegment(segment).getType() != DiscontinuitySegment::D0;
                if ( shared ) {
                    const int low = a < b ? a : b;
                    const int high = a < b ? b : a;
                    for ( int e = 0; e < edgeOther.get(low)->size(); e++ ) {
                        if ( edgeOther.get(low)->get(e) == high ) {
                            found = edgeNode.get(low)->get(e);
                        }
                    }
                }
            }
            if ( found < 0 ) {
                found = ((int)(nodePoint.size()));
                nodePoint.add(point);
                nodeShared.add(shared);
                const Vector2Dd lookup = shared ? point : point.add(centroid.subtract(point).multiply(SIDE_OFFSET));
                /// BORROW: result of `PatchMesh::leafAt`, result of `TriangleElement::leafAt`;
                /// valid in this function; never deleted here.
                const TriangleElement *leafRef = NULL;
                for ( int r = 0; r < meshRef->getNumberOfRoots() && leafRef == NULL; r++ ) {
                    leafRef = meshRef->getRoot(r)->leafAt(lookup, tolerance);
                }
                if ( leafRef == NULL ) {
                    leafRef = meshRef->leafAt(lookup);
                }
                nodeLeaf.add(leafRef);
                if ( shared ) {
                    if ( k < 3 ) {
                        vertexNode.set(a, found);
                    } else {
                        const int low = a < b ? a : b;
                        edgeOther.get(low)->add(a < b ? b : a);
                        edgeNode.get(low)->add(found);
                    }
                }
            }
            triangleNodes.add(found);
        }
    }
    for ( v = 0; v < numberOfVertices; v++ ) {
        delete edgeOther.get(v);
        delete edgeNode.get(v);
    }

    for ( int n = 0; n < nodePoint.size(); n++ ) {
        nodeValue.add(ColorRgb());
    }
}

int
LocalMesh::getNumberOfNodes() const {
    return ((int)(nodePoint.size()));
}

void
LocalMesh::shadeNodes(
    int first,
    int last,
    LinkShader::Method method,
    BOOLEAN recomputeVisibility,
    const GalerkinVisibilityQuery *visibilityQueryRef,
    WorkerScratch *scratchRef,
    double epsilon)
{
    for ( int n = first; n < last; n++ ) {
        if ( method == LinkShader::METHOD_A && !nodeShared.get(n) ) {
            nodeValue.set(n, nodeLeaf.get(n)->getRadiance());
        } else {
            nodeValue.set(n, LinkShader::radianceAt(
                method, meshRef, nodeLeaf.get(n), nodePoint.get(n), recomputeVisibility, visibilityQueryRef, scratchRef, epsilon));
        }
    }
}

void
LocalMesh::finish() {
    const long numberOfTriangles = triangleNodes.size() / 6;
    for ( long t = 0; t < numberOfTriangles; t++ ) {
        ColorRgb values[6];
        for ( int k = 0; k < 6; k++ ) {
            values[k] = nodeValue.get(triangleNodes.get(((int)(6 * t + k))));
        }
        triangles.add(new QuadraticTriangle(
            triangleCorners.get(3 * t),
            triangleCorners.get(3 * t + 1),
            triangleCorners.get(3 * t + 2),
            values));
    }
    buildGrid();
    // Fresh empty lists release the memory (clear keeps the capacity)
    nodePoint = ArrayList<Vector2Dd>();
    nodeLeaf = ArrayList<const TriangleElement *>();
    nodeShared = ArrayList<BOOLEAN>();
    nodeValue = ArrayList<ColorRgb>();
    triangleNodes = ArrayList<int>();
    triangleCorners = ArrayList<Vector2Dd>();
}

LocalMesh::~LocalMesh() {
    for ( int i = 0; i < triangles.size(); i++ ) {
        delete triangles.get(i);
    }
}

int
LocalMesh::getNumberOfTriangles() const {
    return ((int)(triangles.size()));
}

void
LocalMesh::cellRange(double x0, double x1, double y0, double y1, int *c0Ref, int *c1Ref, int *r0Ref, int *r1Ref) const {
    *c0Ref = ((int)(Math::floor((x0 - minimumX) / cellWidth)));
    *c1Ref = ((int)(Math::floor((x1 - minimumX) / cellWidth)));
    *r0Ref = ((int)(Math::floor((y0 - minimumY) / cellHeight)));
    *r1Ref = ((int)(Math::floor((y1 - minimumY) / cellHeight)));
    *c0Ref = *c0Ref < 0 ? 0 : (*c0Ref >= columns ? columns - 1 : *c0Ref);
    *c1Ref = *c1Ref < 0 ? 0 : (*c1Ref >= columns ? columns - 1 : *c1Ref);
    *r0Ref = *r0Ref < 0 ? 0 : (*r0Ref >= rows ? rows - 1 : *r0Ref);
    *r1Ref = *r1Ref < 0 ? 0 : (*r1Ref >= rows ? rows - 1 : *r1Ref);
}

void
LocalMesh::buildGrid() {
    if ( triangles.size() == 0 ) {
        return;
    }
    double maximumX = triangles.get(0)->getVertex(0).x();
    double maximumY = triangles.get(0)->getVertex(0).y();
    minimumX = maximumX;
    minimumY = maximumY;
    for ( int t = 0; t < triangles.size(); t++ ) {
        for ( int k = 0; k < 3; k++ ) {
            const Vector2Dd &p = triangles.get(t)->getVertex(k);
            minimumX = p.x() < minimumX ? p.x() : minimumX;
            minimumY = p.y() < minimumY ? p.y() : minimumY;
            maximumX = p.x() > maximumX ? p.x() : maximumX;
            maximumY = p.y() > maximumY ? p.y() : maximumY;
        }
    }
    const int side = ((int)(Math::ceil(Math::sqrt(((double)(triangles.size()))))));
    columns = side;
    rows = side;
    cellWidth = (maximumX - minimumX) / columns;
    cellHeight = (maximumY - minimumY) / rows;
    cellWidth = cellWidth > 0.0 ? cellWidth : 1.0;
    cellHeight = cellHeight > 0.0 ? cellHeight : 1.0;
    ArrayList<int> counts;
    for ( int c = 0; c <= rows * columns; c++ ) {
        counts.add(0);
    }
    // Two passes: count, then fill
    for ( int pass = 0; pass < 2; pass++ ) {
        for ( int t = 0; t < triangles.size(); t++ ) {
            /// BORROW: element of `triangles`; valid in this function; never deleted here.
            const QuadraticTriangle *triangleRef = triangles.get(t);
            double x0 = triangleRef->getVertex(0).x();
            double x1 = x0;
            double y0 = triangleRef->getVertex(0).y();
            double y1 = y0;
            for ( int k = 1; k < 3; k++ ) {
                const Vector2Dd &p = triangleRef->getVertex(k);
                x0 = p.x() < x0 ? p.x() : x0;
                x1 = p.x() > x1 ? p.x() : x1;
                y0 = p.y() < y0 ? p.y() : y0;
                y1 = p.y() > y1 ? p.y() : y1;
            }
            int c0, c1, r0, r1;
            cellRange(x0, x1, y0, y1, &c0, &c1, &r0, &r1);
            for ( int r = r0; r <= r1; r++ ) {
                for ( int c = c0; c <= c1; c++ ) {
                    const int cell = r * columns + c;
                    if ( pass == 0 ) {
                        counts.set(cell, counts.get(cell) + 1);
                    } else {
                        cellTriangles.set(counts.get(cell), t);
                        counts.set(cell, counts.get(cell) + 1);
                    }
                }
            }
        }
        if ( pass == 0 ) {
            int offset = 0;
            for ( int c = 0; c < rows * columns; c++ ) {
                cellStart.add(offset);
                offset += counts.get(c);
                counts.set(c, cellStart.get(c));
            }
            cellStart.add(offset);
            for ( int i = 0; i < offset; i++ ) {
                cellTriangles.add(-1);
            }
        }
    }
}

ColorRgb
LocalMesh::radianceAt(const Vector2Dd &point) const {
    if ( triangles.size() == 0 ) {
        return meshRef->leafAt(point)->getRadiance();
    }
    int c0, c1, r0, r1;
    cellRange(point.x(), point.x(), point.y(), point.y(), &c0, &c1, &r0, &r1);
    const int cell = r0 * columns + c0;
    int best = -1;
    double bestSmallest = 0.0;
    double lambda[3];
    for ( int i = cellStart.get(cell); i < cellStart.get(cell + 1); i++ ) {
        const double smallest = triangles.get(cellTriangles.get(i))->barycentric(point, lambda);
        if ( best < 0 || smallest > bestSmallest ) {
            best = cellTriangles.get(i);
            bestSmallest = smallest;
            if ( smallest >= 0.0 ) {
                break;
            }
        }
    }
    if ( best < 0 ) {
        return meshRef->leafAt(point)->getRadiance();
    }
    triangles.get(best)->barycentric(point, lambda);
    // A point just outside, by round off: the nearest point of the triangle
    double sum = 0.0;
    int k;
    for ( k = 0; k < 3; k++ ) {
        lambda[k] = lambda[k] > 0.0 ? lambda[k] : 0.0;
        sum += lambda[k];
    }
    for ( k = 0; k < 3; k++ ) {
        lambda[k] = sum > 0.0 ? lambda[k] / sum : 1.0 / 3.0;
    }
    return triangles.get(best)->valueAt(lambda);
}
