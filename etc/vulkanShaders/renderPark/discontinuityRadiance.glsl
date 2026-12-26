#ifndef RPK_DISCONTINUITY_RADIANCE_GLSL
#define RPK_DISCONTINUITY_RADIANCE_GLSL

#include "renderPark/shadingTables.glsl"

// The radiance of a discontinuity meshing solution at a point of a face:
// DiscontinuityMeshingRadianceMethod::getRadiance of rpkBase, over the
// tables of cpp/rpkVulkan (RpkVulkanDiscontinuityTables):
//
//   shadingIntegers[f]: the first integer of the record of face f (its place
//       in the face table), or -1 without a mesh
//   face record: first number of its block, number of roots, first integer
//       of its local mesh or -1, then the first integer of each root
//   face block: the 4 vertices of the face, the origin and the axes of the
//       frame of its mesh (PatchFrame), its length tolerance
//   element (TriangleElement): number of children, first number of its block
//       (3 plane vertices, radiance), then the first integer of each child
//   local mesh (LocalMesh): number of triangles, grid columns and rows,
//       first number of the grid block (minimum x and y, cell width and
//       height), first number of the triangles, first integer of the cell
//       triangles, then the cell starts (rows * columns + 1)
//   triangle (QuadraticTriangle): 3 vertices, twice its area, 6 node values

const int MESH_FACE_VERTICES = 0;
const int MESH_FACE_ORIGIN = 12;
const int MESH_FACE_X_AXIS = 15;
const int MESH_FACE_Y_AXIS = 18;
const int MESH_FACE_TOLERANCE = 21;
const int QUADRATIC_TRIANGLE_NUMBERS = 25;
const real TOLERANCE_WIDENING = real(1.0e3LF);

rvec2 meshPlaneVertex(int element, int i)
{
    int block = shadingIntegers[element + 1] + 2 * i;
    return rvec2(shadingNumbers[block], shadingNumbers[block + 1]);
}

// TriangleElement::contains
bool meshElementContains(int element, rvec2 point, real tolerance)
{
    for ( int i = 0; i < 3; i++ ) {
        rvec2 p = meshPlaneVertex(element, i);
        rvec2 q = meshPlaneVertex(element, (i + 1) % 3);
        precise rvec2 edge = q - p;
        precise rvec2 toPoint = point - p;
        precise real cross = edge.x * toPoint.y - edge.y * toPoint.x;
        precise real length = sqrt(edge.x * edge.x + edge.y * edge.y);
        if ( cross < -tolerance * length ) {
            return false;
        }
    }
    return true;
}

// TriangleElement::leafAt: the leaf, or -1 when the root does not hold the point
int meshLeafBelow(int element, rvec2 point, real tolerance)
{
    if ( !meshElementContains(element, point, tolerance) ) {
        return -1;
    }
    while ( shadingIntegers[element] > 0 ) {
        int next = -1;
        for ( int i = 0; i < shadingIntegers[element] && next < 0; i++ ) {
            int child = shadingIntegers[element + 2 + i];
            if ( meshElementContains(child, point, tolerance) ) {
                next = child;
            }
        }
        // On a shared edge, out by rounding: the first child is as good as any
        element = next >= 0 ? next : shadingIntegers[element + 2];
    }
    return element;
}

// PatchMesh::leafAt
int meshLeafAt(int record, rvec2 point)
{
    real tolerance = shadingNumbers[shadingIntegers[record] + MESH_FACE_TOLERANCE];
    int roots = shadingIntegers[record + 1];
    for ( int i = 0; i < roots; i++ ) {
        int leaf = meshLeafBelow(shadingIntegers[record + 3 + i], point, tolerance);
        if ( leaf >= 0 ) {
            return leaf;
        }
    }
    for ( int i = 0; i < roots; i++ ) {
        int leaf = meshLeafBelow(shadingIntegers[record + 3 + i], point, TOLERANCE_WIDENING * tolerance);
        if ( leaf >= 0 ) {
            return leaf;
        }
    }
    int element = shadingIntegers[record + 3];
    while ( shadingIntegers[element] > 0 ) {
        element = shadingIntegers[element + 2];
    }
    return element;
}

rvec3 meshLeafRadiance(int record, rvec2 point)
{
    int leaf = meshLeafAt(record, point);
    int block = shadingIntegers[leaf + 1] + 6;
    return rvec3(shadingNumbers[block], shadingNumbers[block + 1], shadingNumbers[block + 2]);
}

// LocalMesh::cellRange of one coordinate
int meshCell(real x, real minimum, real width, int count)
{
    int cell = int(floor((x - minimum) / width));
    return cell < 0 ? 0 : (cell >= count ? count - 1 : cell);
}

// QuadraticTriangle::barycentric: the smallest coordinate
real meshBarycentric(int triangle, rvec2 point, out real lambda[3])
{
    precise real doubleArea = shadingNumbers[triangle + 6];
    if ( doubleArea <= real(0.0) ) {
        lambda[0] = real(1.0) / real(3.0);
        lambda[1] = lambda[0];
        lambda[2] = lambda[0];
        return real(-1.0);
    }
    precise real smallest = real(1.0);
    for ( int i = 0; i < 3; i++ ) {
        int p = triangle + 2 * ((i + 1) % 3);
        int q = triangle + 2 * ((i + 2) % 3);
        precise real px = shadingNumbers[p];
        precise real py = shadingNumbers[p + 1];
        precise real qx = shadingNumbers[q];
        precise real qy = shadingNumbers[q + 1];
        precise real value = ((qx - px) * (point.y - py) - (point.x - px) * (qy - py)) / doubleArea;
        lambda[i] = value;
        if ( value < smallest ) {
            smallest = value;
        }
    }
    return smallest;
}

// QuadraticTriangle::valueAt
rvec3 meshQuadraticValue(int triangle, real lambda[3])
{
    precise rvec3 value = rvec3(real(0.0));
    for ( int i = 0; i < 3; i++ ) {
        precise real vertexWeight = lambda[i] * (real(2.0) * lambda[i] - real(1.0));
        precise real edgeWeight = real(4.0) * lambda[i] * lambda[(i + 1) % 3];
        int vertexNode = triangle + 7 + 3 * i;
        int edgeNode = triangle + 7 + 3 * (3 + i);
        value = value + vertexWeight * rvec3(shadingNumbers[vertexNode], shadingNumbers[vertexNode + 1],
            shadingNumbers[vertexNode + 2]);
        value = value + edgeWeight * rvec3(shadingNumbers[edgeNode], shadingNumbers[edgeNode + 1],
            shadingNumbers[edgeNode + 2]);
    }
    return rvec3(value.x > real(0.0) ? value.x : real(0.0), value.y > real(0.0) ? value.y : real(0.0),
        value.z > real(0.0) ? value.z : real(0.0));
}

// LocalMesh::radianceAt
rvec3 meshLocalRadiance(int record, int local, rvec2 point)
{
    if ( shadingIntegers[local] == 0 ) {
        return meshLeafRadiance(record, point);
    }
    int columns = shadingIntegers[local + 1];
    int rows = shadingIntegers[local + 2];
    int grid = shadingIntegers[local + 3];
    int triangles = shadingIntegers[local + 4];
    int cellTriangles = shadingIntegers[local + 5];
    int column = meshCell(point.x, shadingNumbers[grid], shadingNumbers[grid + 2], columns);
    int row = meshCell(point.y, shadingNumbers[grid + 1], shadingNumbers[grid + 3], rows);
    int cell = local + 6 + row * columns + column;
    int best = -1;
    real bestSmallest = real(0.0);
    real lambda[3];
    for ( int i = shadingIntegers[cell]; i < shadingIntegers[cell + 1]; i++ ) {
        int candidate = shadingIntegers[cellTriangles + i];
        real smallest = meshBarycentric(triangles + QUADRATIC_TRIANGLE_NUMBERS * candidate, point, lambda);
        if ( best < 0 || smallest > bestSmallest ) {
            best = candidate;
            bestSmallest = smallest;
            if ( smallest >= real(0.0) ) {
                break;
            }
        }
    }
    if ( best < 0 ) {
        return meshLeafRadiance(record, point);
    }
    int triangle = triangles + QUADRATIC_TRIANGLE_NUMBERS * best;
    meshBarycentric(triangle, point, lambda);
    // A point just outside, by round off: the nearest point of the triangle
    precise real sum = real(0.0);
    for ( int k = 0; k < 3; k++ ) {
        lambda[k] = lambda[k] > real(0.0) ? lambda[k] : real(0.0);
        sum += lambda[k];
    }
    for ( int k = 0; k < 3; k++ ) {
        lambda[k] = sum > real(0.0) ? lambda[k] / sum : real(1.0) / real(3.0);
    }
    return meshQuadraticValue(triangle, lambda);
}

// DiscontinuityMeshingRadianceMethod::getRadiance
rvec3 discontinuityRadianceAt(int face, real u, real v, bool smoothShading)
{
    int record = shadingIntegers[face];
    if ( record < 0 ) {
        return rvec3(real(0.0));
    }
    int block = shadingIntegers[record];
    int vertices = faceVertexCount(face);
    // PlanarFace::pointAt
    if ( vertices == 3 && u + v > real(1.0) ) {
        u = real(1.0) - u;
        v = real(1.0) - v;
    }
    precise rvec3 point = vertexInterpolation(vertices, block + MESH_FACE_VERTICES, u, v);
    // PatchFrame::toPlane
    precise rvec3 d = point - readNumbers3Shading(block + MESH_FACE_ORIGIN);
    precise rvec3 xAxis = readNumbers3Shading(block + MESH_FACE_X_AXIS);
    precise rvec3 yAxis = readNumbers3Shading(block + MESH_FACE_Y_AXIS);
    precise rvec2 planePoint = rvec2(d.x * xAxis.x + d.y * xAxis.y + d.z * xAxis.z,
        d.x * yAxis.x + d.y * yAxis.y + d.z * yAxis.z);
    int local = shadingIntegers[record + 2];
    if ( smoothShading && local >= 0 ) {
        return meshLocalRadiance(record, local, planePoint);
    }
    return meshLeafRadiance(record, planePoint);
}

#endif
