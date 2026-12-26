#ifndef RPK_GALERKIN_RADIANCE_GLSL
#define RPK_GALERKIN_RADIANCE_GLSL

#include "renderPark/planarFaces.glsl"
#include "renderPark/shadingTables.glsl"

// The radiance of a Galerkin solution at a point of a face: VITRAL's
// GalerkinSolver::radianceAt, over the tables of cpp/rpkVulkan
// (RpkVulkanGalerkinTables), in the shading tables:
//
//   shadingIntegers[GALERKIN_FACE_INTEGERS * f ...]  face f (its place in the
//       face table): first integer of its top level element, whether it has
//       a Jacobian, whether the ambient radiance is added
//   shadingNumbers[GALERKIN_FACE_NUMBERS * f ...]    face f: Jacobian a, b,
//       c and area of PlanarFace, then reflectance times ambient radiance
//   element (at the integer given by its parent or its face): first integer
//       of its four regular sub-elements (each GALERKIN_ELEMENT_INTEGERS
//       long, in their order) or -1, basis size, first number of its
//       radiance coefficients (three per basis function) or -1

const int GALERKIN_FACE_INTEGERS = 3;
const int GALERKIN_FACE_NUMBERS = 7;
const int GALERKIN_ELEMENT_INTEGERS = REGULAR_ELEMENT_INTEGERS;

// PlanarFace::biLinearToUniform
void galerkinBiLinearToUniform(int face, inout real u, inout real v)
{
    int n = GALERKIN_FACE_NUMBERS * face;
    real a = shadingNumbers[n];
    real b = shadingNumbers[n + 1];
    real c = shadingNumbers[n + 2];
    real area = shadingNumbers[n + 3];
    precise real uniformU = ((a + real(0.5) * c) + real(0.5) * b * u) * u / area;
    precise real uniformV = ((a + real(0.5) * b) + real(0.5) * c * v) * v / area;
    u = uniformU;
    v = uniformV;
}

// GalerkinBasis::radianceAtPoint
rvec3 galerkinRadianceAtPoint(int element, int vertices, real u, real v)
{
    int coefficients = shadingIntegers[element + 2];
    if ( coefficients < 0 ) {
        return rvec3(real(0.0));
    }
    return basisRadianceAtPoint(vertices, shadingIntegers[element + 1], coefficients, u, v);
}

// GalerkinSolver::radianceAt
rvec3 galerkinRadianceAt(int face, real u, real v)
{
    int f = GALERKIN_FACE_INTEGERS * face;
    if ( shadingIntegers[f + 1] != 0 ) {
        galerkinBiLinearToUniform(face, u, v);
    }
    int vertices = faceVertexCount(face);
    int leaf = regularLeafAtPoint(shadingIntegers[f], vertices, u, v);
    precise rvec3 radiance = galerkinRadianceAtPoint(leaf, vertices, u, v);
    if ( shadingIntegers[f + 2] != 0 ) {
        int n = GALERKIN_FACE_NUMBERS * face + 4;
        radiance = rvec3(radiance.x + shadingNumbers[n], radiance.y + shadingNumbers[n + 1],
            radiance.z + shadingNumbers[n + 2]);
    }
    return radiance;
}

#endif
