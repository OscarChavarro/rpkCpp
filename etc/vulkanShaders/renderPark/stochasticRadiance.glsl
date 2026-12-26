#ifndef RPK_STOCHASTIC_RADIANCE_GLSL
#define RPK_STOCHASTIC_RADIANCE_GLSL

#include "renderPark/planarFaces.glsl"
#include "renderPark/shadingTables.glsl"

// The radiance of a stochastic relaxation solution (stochastic Jacobi and
// random walk) at a point of a face: Mcrad::monteCarloRadiosityGetRadiance of
// rpkBase, over the tables of cpp/rpkVulkan (RpkVulkanStochasticTables):
//
//   shadingIntegers[0 .. STOCHASTIC_HEADER_INTEGERS)  what the state of the
//       relaxation shows (STOCHASTIC_*)
//   shadingIntegers[STOCHASTIC_HEADER_INTEGERS + f]   face f (its place in
//       the face table): first integer of its top level element
//   shadingNumbers[STOCHASTIC_FACE_NUMBERS * f ...]   face f: its true
//       diffuse reflectance (Mcrad::monteCarloRadiosityDiffuseReflectanceAtPoint)
//   element: first integer of its regular sub-elements or -1, basis size,
//       first number of its leaf block or -1 (not a leaf)
//   leaf block: reflectance, source radiance, emittance, flat display
//       radiance, radiance and reflectance of the 4 vertices (Gouraud), then
//       the radiance coefficients (three per basis function)

const int STOCHASTIC_SHOWS_TOTAL = 0;     // show is not SHOW_INDIRECT_RADIANCE
const int STOCHASTIC_ADDS_EMITTANCE = 1;  // indirectOnly or doNonDiffuseFirstShot
const int STOCHASTIC_NON_DIFFUSE_FIRST_SHOT = 2;
const int STOCHASTIC_HEADER_INTEGERS = 3;
const int STOCHASTIC_FACE_NUMBERS = 3;

const int LEAF_REFLECTANCE = 0;
const int LEAF_SOURCE_RADIANCE = 3;
const int LEAF_EMITTANCE = 6;
const int LEAF_DISPLAY_RADIANCE = 9;
const int LEAF_VERTEX_RADIANCES = 12;
const int LEAF_VERTEX_REFLECTANCES = 24;
const int LEAF_COEFFICIENTS = 36;

// StochasticRadiosityElement::stochasticRadiosityElementDisplayRadianceAtPoint
rvec3 stochasticDisplayRadianceAtPoint(int leaf, int vertices, real u, real v, bool smoothShading)
{
    int block = shadingIntegers[leaf + 2];
    int basisSize = shadingIntegers[leaf + 1];
    if ( basisSize == 1 ) {
        if ( smoothShading ) {
            return vertexInterpolation(vertices, block + LEAF_VERTEX_RADIANCES, u, v);
        }
        return readNumbers3Shading(block + LEAF_DISPLAY_RADIANCE);
    }
    precise rvec3 radiance = basisRadianceAtPoint(vertices, basisSize, block + LEAF_COEFFICIENTS, u, v);
    if ( shadingIntegers[STOCHASTIC_SHOWS_TOTAL] == 0 ) {
        radiance = radiance - readNumbers3Shading(block + LEAF_SOURCE_RADIANCE);
    }
    return radiance;
}

// Mcrad::monteCarloRadiosityGetRadiance
rvec3 stochasticRadianceAt(int face, real u, real v, bool smoothShading)
{
    rvec3 trueReflectance = readNumbers3Shading(STOCHASTIC_FACE_NUMBERS * face);
    int vertices = faceVertexCount(face);
    int leaf = regularLeafAtPoint(shadingIntegers[STOCHASTIC_HEADER_INTEGERS + face], vertices, u, v);
    int block = shadingIntegers[leaf + 2];
    rvec3 usedReflectance = smoothShading
        ? vertexInterpolation(vertices, block + LEAF_VERTEX_REFLECTANCES, u, v)
        : readNumbers3Shading(block + LEAF_REFLECTANCE);
    precise rvec3 radiance = stochasticDisplayRadianceAtPoint(leaf, vertices, u, v, smoothShading);
    precise rvec3 source = rvec3(real(0.0));
    if ( shadingIntegers[STOCHASTIC_SHOWS_TOTAL] != 0 ) {
        if ( shadingIntegers[STOCHASTIC_NON_DIFFUSE_FIRST_SHOT] == 0 ) {
            source = readNumbers3Shading(block + LEAF_SOURCE_RADIANCE);
        }
        if ( shadingIntegers[STOCHASTIC_ADDS_EMITTANCE] != 0 ) {
            source = source + readNumbers3Shading(block + LEAF_EMITTANCE);
        }
    }
    for ( int i = 0; i < 3; i++ ) {
        radiance[i] = radiance[i] - source[i];
        radiance[i] = radiance[i] * trueReflectance[i];
        radiance[i] = usedReflectance[i] != real(0.0) ? radiance[i] / usedReflectance[i] : radiance[i];
        radiance[i] = radiance[i] + source[i];
    }
    return radiance;
}

#endif
