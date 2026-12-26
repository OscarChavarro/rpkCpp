#ifndef RPK_SHADING_TABLES_GLSL
#define RPK_SHADING_TABLES_GLSL

#include "renderPark/sceneTables.glsl"
#include "globalIllumination/galerkinBasis.glsl"

// The tables of the radiance method of an image, in the bindings that follow
// the scene (VulkanTableBuffers of VITRAL: numbers, integers, words). Each
// radiance method module says its layout.

layout(std430, set = GEOMETRY_SET, binding = 5) readonly buffer ShadingNumberTable {
    real shadingNumbers[];
};
layout(std430, set = GEOMETRY_SET, binding = 6) readonly buffer ShadingIntegerTable {
    int shadingIntegers[];
};

// The radiance methods of RenderPark (GeneralOptions), as the specialization
// constant RADIANCE_METHOD of the shaders that evaluate them
const int RADIANCE_GALERKIN = 0;
const int RADIANCE_STOCHASTIC_RELAXATION = 1; // Stochastic Jacobi and random walk
const int RADIANCE_DISCONTINUITY_MESHING = 2;
const int RADIANCE_PHOTON_MAP = 3;

// The records of a regular element hierarchy start with the first integer of
// its four regular sub-elements (each REGULAR_ELEMENT_INTEGERS long, in their
// order), or -1 in a leaf
const int REGULAR_ELEMENT_INTEGERS = 3;

// GalerkinElement::regularLeafAtPoint and its copy for stochastic relaxation
// (StochasticRadiosityElement::stochasticRadiosityElementRegularLeafElementAtPoint):
// the leaf of the regular subdivision that holds (u, v), with (u, v) in its
// own parameters
int regularLeafAtPoint(int element, int vertices, inout real u, inout real v)
{
    while ( shadingIntegers[element] >= 0 ) {
        int children = shadingIntegers[element];
        int child;
        precise real nextU;
        precise real nextV;
        if ( vertices == 3 ) {
            precise real sum = u + v;
            if ( sum <= real(0.5) ) {
                child = 0;
                nextU = u * real(2.0);
                nextV = v * real(2.0);
            } else if ( u > real(0.5) ) {
                child = 1;
                nextU = (u - real(0.5)) * real(2.0);
                nextV = v * real(2.0);
            } else if ( v > real(0.5) ) {
                child = 2;
                nextU = u * real(2.0);
                nextV = (v - real(0.5)) * real(2.0);
            } else {
                child = 3;
                nextU = (real(0.5) - u) * real(2.0);
                nextV = (real(0.5) - v) * real(2.0);
            }
        } else {
            if ( v <= real(0.5) ) {
                if ( u < real(0.5) ) {
                    child = 0;
                    nextU = u * real(2.0);
                } else {
                    child = 1;
                    nextU = (u - real(0.5)) * real(2.0);
                }
                nextV = v * real(2.0);
            } else {
                if ( u < real(0.5) ) {
                    child = 2;
                    nextU = u * real(2.0);
                } else {
                    child = 3;
                    nextU = (u - real(0.5)) * real(2.0);
                }
                nextV = (v - real(0.5)) * real(2.0);
            }
        }
        u = nextU;
        v = nextV;
        element = children + REGULAR_ELEMENT_INTEGERS * child;
    }
    return element;
}

rvec3 readNumbers3Shading(int i)
{
    return rvec3(shadingNumbers[i], shadingNumbers[i + 1], shadingNumbers[i + 2]);
}

// Interpolation of the values at the vertices of an element, as the Gouraud
// shading of RenderPark: v0 + u (v1 - v0) + v (v2 - v0) on a triangle, the
// bilinear form with c = u v on a quadrilateral
rvec3 vertexInterpolation(int vertices, int first, real u, real v)
{
    precise rvec3 v0 = rvec3(shadingNumbers[first], shadingNumbers[first + 1], shadingNumbers[first + 2]);
    precise rvec3 v1 = rvec3(shadingNumbers[first + 3], shadingNumbers[first + 4], shadingNumbers[first + 5]);
    precise rvec3 v2 = rvec3(shadingNumbers[first + 6], shadingNumbers[first + 7], shadingNumbers[first + 8]);
    precise rvec3 value;
    if ( vertices == 3 ) {
        value = v0 + u * (v1 - v0) + v * (v2 - v0);
    } else {
        precise rvec3 v3 = rvec3(shadingNumbers[first + 9], shadingNumbers[first + 10], shadingNumbers[first + 11]);
        precise real c = u * v;
        precise real b = u - c;
        precise real d = v - c;
        value = v0 + b * (v1 - v0) + c * (v2 - v0) + d * (v3 - v0);
    }
    return value;
}

// The sum of basis times coefficients of GalerkinBasis::radianceAtPoint and
// Basismcrad::colorAtUv (the same orthonormal bases)
rvec3 basisRadianceAtPoint(int vertices, int basisSize, int coefficients, real u, real v)
{
    precise real red = real(0.0);
    precise real green = real(0.0);
    precise real blue = real(0.0);
    for ( int i = 0; i < basisSize; i++ ) {
        precise real term = vertices == 3 ? galerkinTriangleBasis(i, u, v) : galerkinQuadrilateralBasis(i, u, v);
        int c = coefficients + 3 * i;
        red += term * shadingNumbers[c];
        green += term * shadingNumbers[c + 1];
        blue += term * shadingNumbers[c + 2];
    }
    return rvec3(red, green, blue);
}

#endif
