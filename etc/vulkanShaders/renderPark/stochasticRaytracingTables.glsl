#ifndef RPK_STOCHASTIC_RAYTRACING_TABLES_GLSL
#define RPK_STOCHASTIC_RAYTRACING_TABLES_GLSL

#include "renderPark/planarFaces.glsl"
#include "renderPark/shadingTables.glsl"
#include "renderPark/phongScattering.glsl"

// The tables of the stochastic raytracer of rpkBase on the device
// (RpkVulkanStochasticRaytracingTables of cpp/rpkVulkan):
//
//   integers: header (PATH_*), the faces of the face table that are lights
//       (LightList, in its order), then for each face of the face table its
//       material (-1 without one), whether its vertices have normals and its
//       twin face (-1 without one)
//   numbers: header (PATH_*), then for each face PATH_FACE_NUMBERS numbers
//       (PATH_FACE_*), then the materials (PHONG_* of phongScattering.glsl)

const int PATH_SAMPLES_PER_PIXEL = 0;
const int PATH_PIXEL_DIVISIONS = 1;    // Two: StratifiedSampling2D of the pixel
const int PATH_LIGHT_SAMPLES = 3;      // Next event samples of each light, 0 without next event estimation
const int PATH_LIGHT_DIVISIONS = 4;    // Two: StratifiedSampling2D of a light
const int PATH_SCATTER_SAMPLES = 6;
const int PATH_MINIMUM_DEPTH = 7;      // Of the Russian roulette
const int PATH_MAXIMUM_DEPTH = 8;
const int PATH_BASE_SEED = 9;
const int PATH_LIGHTS = 10;
const int PATH_LIGHT_LIST = 11;        // First integer of the lights
const int PATH_FACE_INTEGERS = 12;     // First integer of the faces
const int PATH_MATERIAL_NUMBERS = 13;  // First number of the materials
const int PATH_HEADER_INTEGERS = 14;
const int PATH_FACE_MATERIAL = 0;
const int PATH_FACE_VERTEX_NORMALS = 1;
const int PATH_FACE_TWIN = 2;
const int PATH_FACE_INTEGER_COUNT = 3;

const int PATH_EPSILON = 0;            // Numeric::EPSILON of rpkBase
const int PATH_PIXEL_WIDTH = 1;        // Of the view plane: width / horizontal pixels
const int PATH_PIXEL_HEIGHT = 2;
const int PATH_HEADER_NUMBERS = 3;
const int PATH_FACE_VERTICES = 0;      // Four, the fourth 0 in a triangle
const int PATH_FACE_VERTEX_NORMAL = 12;
const int PATH_FACE_NORMAL = 24;
const int PATH_FACE_JACOBIAN = 27;     // Not 0 when the face has the Jacobian of PlanarFace
const int PATH_FACE_JACOBIAN_A = 28;
const int PATH_FACE_JACOBIAN_B = 29;
const int PATH_FACE_JACOBIAN_C = 30;
const int PATH_FACE_AREA = 31;
const int PATH_FACE_INVERSE_AREA = 32; // UniformLightSampler::sample: density of a point
const int PATH_FACE_LIGHT_DENSITY = 33;// UniformLightSampler::evalPDF of a point
const int PATH_FACE_NUMBERS = 34;

// PlanarFace::TOLERANCE of VITRAL
const real PATH_FACE_TOLERANCE = real(1.0e-5LF);

int pathFaceInteger(int face, int field)
{
    return shadingIntegers[shadingIntegers[PATH_FACE_INTEGERS] + PATH_FACE_INTEGER_COUNT * face + field];
}

int pathFaceNumbers(int face)
{
    return PATH_HEADER_NUMBERS + PATH_FACE_NUMBERS * face;
}

// The material record of a face (PHONG_*), or -1
int pathFaceMaterial(int face)
{
    int material = pathFaceInteger(face, PATH_FACE_MATERIAL);
    return material < 0 ? -1 : shadingIntegers[PATH_MATERIAL_NUMBERS] + PHONG_NUMBERS * material;
}

// Patch::interpolatedNormalAtUv: the vertex normals at (u, v), normalized
// (Vector3Dd::normalized(epsilon)), or the normal of the face
rvec3 pathShadingNormal(int face, real u, real v)
{
    int first = pathFaceNumbers(face);
    if ( pathFaceInteger(face, PATH_FACE_VERTEX_NORMALS) == 0 ) {
        return readNumbers3Shading(first + PATH_FACE_NORMAL);
    }
    precise rvec3 interpolated = vertexInterpolation(faceVertexCount(face), first + PATH_FACE_VERTEX_NORMAL, u, v);
    precise real length = sqrt(interpolated.x * interpolated.x + interpolated.y * interpolated.y +
        interpolated.z * interpolated.z);
    real epsilon = shadingNumbers[PATH_EPSILON];
    precise real factor = length < -epsilon || length > epsilon ? real(1.0) / length : real(1.0);
    return rvec3(factor * interpolated.x, factor * interpolated.y, factor * interpolated.z);
}

// PlanarFace::solveQuadraticUnitInterval: the root of A x^2 + B x + C in
// [0, 1], or the nearest to it, clipped
real pathSolveQuadraticUnitInterval(real a, real b, real c)
{
    precise real d = b * b - real(4.0) * a * c;
    precise real x1;
    precise real x2;
    if ( a < PATH_FACE_TOLERANCE && a > -PATH_FACE_TOLERANCE ) {
        x1 = real(-1.0);
        x2 = -c / b;
    } else {
        precise real tolerance2 = PATH_FACE_TOLERANCE * PATH_FACE_TOLERANCE;
        if ( d < -tolerance2 ) {
            precise real vertex = -b / (real(2.0) * a);
            return vertex;
        }
        d = d > tolerance2 ? sqrt(d) : real(0.0);
        precise real inverse = real(1.0) / (real(2.0) * a);
        x1 = (-b + d) * inverse;
        x2 = (-b - d) * inverse;
        if ( x1 > -PATH_FACE_TOLERANCE && x1 < real(1.0) + PATH_FACE_TOLERANCE ) {
            return x1;
        }
    }
    if ( x2 > -PATH_FACE_TOLERANCE && x2 < real(1.0) + PATH_FACE_TOLERANCE ) {
        return x2;
    }
    precise real distance = x1 > real(1.0) ? x1 - real(1.0) : -x1;
    precise real x = x1;
    if ( x2 > real(1.0) ) {
        if ( x2 - real(1.0) < distance ) {
            x = x2;
        }
    } else {
        if ( real(0.0) - x2 < distance ) {
            x = x2;
        }
    }
    if ( x < real(0.0) ) {
        x = real(0.0);
    }
    if ( x > real(1.0) ) {
        x = real(1.0);
    }
    return x;
}

// PlanarFace::pointAt
rvec3 pathFacePoint(int face, real u, real v)
{
    int vertices = faceVertexCount(face);
    if ( vertices == 3 && u + v > real(1.0) ) {
        precise real swappedU = real(1.0) - u;
        precise real swappedV = real(1.0) - v;
        u = swappedU;
        v = swappedV;
    }
    return vertexInterpolation(vertices, pathFaceNumbers(face) + PATH_FACE_VERTICES, u, v);
}

// PlanarFace::uniformPointAt: a point of the face, uniform over its area for
// (u, v) uniform in the unit square
rvec3 pathUniformFacePoint(int face, real u, real v)
{
    int first = pathFaceNumbers(face);
    if ( shadingNumbers[first + PATH_FACE_JACOBIAN] != real(0.0) ) {
        // PlanarFace::uniformToBiLinear
        real a = shadingNumbers[first + PATH_FACE_JACOBIAN_A];
        real b = shadingNumbers[first + PATH_FACE_JACOBIAN_B];
        real c = shadingNumbers[first + PATH_FACE_JACOBIAN_C];
        real area = shadingNumbers[first + PATH_FACE_AREA];
        precise real quadraticU = real(0.5) * b / area;
        precise real linearU = (a + real(0.5) * c) / area;
        precise real bilinearU = pathSolveQuadraticUnitInterval(quadraticU, linearU, -u);
        precise real quadraticV = real(0.5) * c / area;
        precise real linearV = (a + real(0.5) * b) / area;
        precise real bilinearV = pathSolveQuadraticUnitInterval(quadraticV, linearV, -v);
        u = bilinearU;
        v = bilinearV;
    }
    return pathFacePoint(face, u, v);
}

#endif
