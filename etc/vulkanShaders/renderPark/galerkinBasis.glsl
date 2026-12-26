#ifndef RPK_GALERKIN_BASIS_GLSL
#define RPK_GALERKIN_BASIS_GLSL

#include "common/real.glsl"

// The orthonormal bases of the Galerkin radiance on a quadrilateral and on a
// triangle, written by cpp/rpkVulkan/scripts/galerkinBasis.py from the C++ of
// VITRAL: same constants, same operations in the same order. Do not edit: run
// the script.

// From BasisQuadGalerkin.cpp
real galerkinQuadrilateralBasis(int i, real u, real v)
{
    precise real value = real(0.0);
    switch ( i ) {
        case 0: value = real(1.000000000000000LF); break;
        case 1: value = -real(1.732050807568877LF) + real(3.464101615137753LF) * u; break;
        case 2: value = -real(1.732050807568877LF) + real(3.464101615137753LF) * v; break;
        case 3: value = real(3.000000000000003LF) + -real(6.000000000000006LF) * u + -real(6.000000000000009LF) * v + real(12.000000000000021LF) * u * v; break;
        case 4: value = real(2.236067977499749LF) + -real(13.416407864998552LF) * u + real(13.416407864998591LF) * u * u; break;
        case 5: value = real(2.236067977499781LF) + -real(13.416407864998723LF) * v + real(13.416407864998760LF) * v * v; break;
        case 6: value = -real(2.645751311064023LF) + real(31.749015732770424LF) * u + -real(79.372539331927356LF) * u * u + real(52.915026221285316LF) * u * u * u; break;
        case 7: value = -real(3.872983346207165LF) + real(23.237900077242056LF) * u + real(7.745966692414697LF) * v + -real(46.475800154488844LF) * u * v + -real(23.237900077239200LF) * u * u + real(46.475800154488617LF) * u * u * v; break;
        case 8: value = -real(3.872983346207866LF) + real(7.745966692416303LF) * u + real(23.237900077246348LF) * v + -real(46.475800154495623LF) * u * v + -real(23.237900077245619LF) * v * v + real(46.475800154491409LF) * u * v * v; break;
        case 9: value = -real(2.645751311064409LF) + real(31.749015732781054LF) * v + -real(79.372539331951486LF) * v * v + real(52.915026221299712LF) * v * v * v; break;
    }
    return value;
}

// From BasisTriGalerkin.cpp
real galerkinTriangleBasis(int i, real u, real v)
{
    precise real value = real(0.0);
    switch ( i ) {
        case 0: value = real(1.000000000000000LF); break;
        case 1: value = -real(1.414213562373095LF) * real(1.0) + real(4.242640687119287LF) * u; break;
        case 2: value = -real(2.449489742783179LF) * real(1.0) + real(2.449489742783180LF) * u + real(4.898979485566360LF) * v; break;
        case 3: value = real(1.133893419027696LF) * real(1.0) + -real(4.535573676110755LF) * u + -real(4.535573676110757LF) * v + real(22.677868380553690LF) * u * v; break;
        case 4: value = real(3.273268353539930LF) * real(1.0) + -real(22.258224804071368LF) * u + -real(3.927922024247956LF) * v + real(19.639610121239613LF) * u * v + real(22.912878474779255LF) * u * u; break;
        case 5: value = real(3.872983346207630LF) * real(1.0) + -real(7.745966692415757LF) * u + -real(23.237900077245097LF) * v + real(23.237900077245847LF) * u * v + real(3.872983346208171LF) * u * u + real(23.237900077244831LF) * v * v; break;
        case 6: value = -real(1.999999999999970LF) * real(1.0) + real(30.000000000000028LF) * u + real(0.000000000000188LF) * v + real(0.000000000000721LF) * u * v + -real(90.000000000002487LF) * u * u + -real(0.000000000000351LF) * v * v + real(70.000000000003141LF) * u * u * u; break;
        case 7: value = -real(3.464101615137785LF) * real(1.0) + real(45.033320996788269LF) * u + real(6.928203230276860LF) * v + -real(83.138438763305757LF) * u * v + -real(114.315353299539055LF) * u * u + -real(0.000000000001427LF) * v * v + real(72.746133917888613LF) * u * u * u + real(145.492267835783281LF) * u * u * v; break;
        case 8: value = -real(4.472135955000763LF) * real(1.0) + real(40.249223595002263LF) * u + real(26.832815730003585LF) * v + -real(214.662525840012592LF) * u * v + -real(67.082039324999926LF) * u * u + -real(26.832815730002483LF) * v * v + real(31.304951684997551LF) * u * u * u + real(187.829710110013110LF) * u * u * v + real(187.829710110001940LF) * u * v * v; break;
        case 9: value = -real(5.291502622131427LF) * real(1.0) + real(15.874507866401922LF) * u + real(63.498031465565624LF) * v + -real(126.996062931158960LF) * u * v + -real(15.874507866410964LF) * u * u + -real(158.745078663906781LF) * v * v + real(5.291502622139829LF) * u * u * u + real(63.498031465601095LF) * u * u * v + real(158.745078663922413LF) * u * v * v + real(105.830052442603559LF) * v * v * v; break;
    }
    return value;
}

#endif
