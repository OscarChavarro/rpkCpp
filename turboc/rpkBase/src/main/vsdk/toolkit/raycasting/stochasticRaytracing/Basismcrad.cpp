#include <stdio.h>
#include "vsdk/toolkit/mathCore/numericalAnalysis/cubatureRules/QuadrilateralCubatureRule.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/cubatureRules/TriangleCubatureRule.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/Basismcrad.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/Basistrimcrad.h"

#ifdef RAYTRACING_ENABLED

#include <string.h>

#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/common/logging/LoggerFormat.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRaytracingApproximation.h"

double
Basismcrad::oneBasis(double /*u*/, double /*v*/) {
    return 1;
}

StochasticRadiosityBasisState::BasisFunction StochasticRadiosityBasisState::oneBasisTable[1] = {
    Basismcrad::oneBasis
};

StochasticRadiosityBasisState::StochasticRadiosityBasisState():
    approxDesc(),
    basis(),
    triBasis(Basistrimcrad::createBasis()),
    quadBasis(StochasticRadiosityBasisState::stchsRadCreateQuadBasis()),
    dummyBasis(),
    clusterBasis(),
    quadUpTransform(),
    triangleUpTransform(),
    inited(false)
{
    approxDesc[0].name = "constant";
    approxDesc[0].basisSize = 1;
    approxDesc[1].name = "linear";
    approxDesc[1].basisSize = 3;
    approxDesc[2].name = "bilinear";
    approxDesc[2].basisSize = 4;
    approxDesc[3].name = "quadratic";
    approxDesc[3].basisSize = 6;
    approxDesc[4].name = "cubic";
    approxDesc[4].basisSize = 10;

    dummyBasis.description = "dummy basis";
    dummyBasis.size = 0;
    dummyBasis.function = NULL;
    dummyBasis.dualFunction = NULL;
    dummyBasis.regularFilter = NULL;

    clusterBasis.description = "cluster basis";
    clusterBasis.size = 1;
    clusterBasis.function = StochasticRadiosityBasisState::oneBasisTable;
    clusterBasis.dualFunction = StochasticRadiosityBasisState::oneBasisTable;
    clusterBasis.regularFilter = NULL;

    quadUpTransform[0] = createTransform(0.5, 0.0, 0.0, 0.5, 0.0, 0.0);
    quadUpTransform[1] = createTransform(0.5, 0.0, 0.0, 0.5, 0.5, 0.0);
    quadUpTransform[2] = createTransform(0.5, 0.0, 0.0, 0.5, 0.0, 0.5);
    quadUpTransform[3] = createTransform(0.5, 0.0, 0.0, 0.5, 0.5, 0.5);

    triangleUpTransform[0] = createTransform(0.5, 0.0, 0.0, 0.5, 0.0, 0.0);
    triangleUpTransform[1] = createTransform(0.5, 0.0, 0.0, 0.5, 0.5, 0.0);
    triangleUpTransform[2] = createTransform(0.5, 0.0, 0.0, 0.5, 0.0, 0.5);
    triangleUpTransform[3] = createTransform(-0.5, 0.0, 0.0, -0.5, 0.5, 0.5);
}

void
StochasticRadiosityBasisState::setActiveState(StochasticRadiosityBasisState &state) {
    activeStatePtr() = &state;
}

StochasticRadiosityBasisState &
StochasticRadiosityBasisState::activeState() {
    StochasticRadiosityBasisState *state = activeStatePtr();
    if ( state == NULL ) {
        Logger::reportMessage("Basismcrad", Logger::FATAL_ERROR, "StochasticRadiosityBasisState::activeState", "Stochastic radiosity basis state was not initialized");
    }
    return *state;
}

StochasticRadiosityBasisState *&
StochasticRadiosityBasisState::activeStatePtr() {
    static StochasticRadiosityBasisState *activeState = NULL;
    return activeState;
}

Matrix2x2
StochasticRadiosityBasisState::createTransform(double m00, double m01, double m10, double m11, double t0, double t1) {
    return Matrix2x2(m00, m01, m10, m11, t0, t1);
}

StochasticRadiosityBasis
Basismcrad::makeBasis(StochasticRadiosityElementType et, StochRaytrApprx at) {
    StochasticRadiosityBasisState &basisState = StochasticRadiosityBasisState::activeState();
    StochasticRadiosityBasis basis = basisState.quadBasis;
    char desc[100];
    const char *elem = "elements";

    switch ( et ) {
        case ET_TRIANGLE:
            basis = basisState.triBasis;
            elem = "triangles";
            break;
        case ET_QUAD:
            basis = basisState.quadBasis;
            elem = "quadrilaterals";
            break;
        default:
            Logger::reportMessage("Basismcrad", Logger::FATAL_ERROR, "Basismcrad::makeBasis", LoggerFormat::format("Invalid element type %d", et));
    }

    basis.size = basisState.approxDesc[at].basisSize;

    snprintf(
        desc, 100, "%s orthonormal basis for %s", basisState.approxDesc[at].name, elem);
    basis.description = strdup(desc);

    return basis;
}

/**
Computes the filter coefficients for push-pull operations between a
parent and child with given basis and nr of basis functions. 'upxfm' is
the transform to be used to find the point on the parent corresponding
to a given point on the child. 'cr' is the cubature rule to be used
for computing the coefficients. The order should be at least the highest
product of the order of a parent and a child basis function. The filter
coefficients are filled in in the table 'filter'. The filter coefficients are:

H_{\alpha\,\beta} = int _S phi_\alpha(u',v') phi_\beta(u,v) du dv

with S the domain on which the basis functions are defined (unit square or
standard triangle), and (u',v') the result of "up-transforming" (u,v).
*/
void
Basismcrad::computeFilterCoefficients(
    const StochasticRadiosityBasis *parent_basis,
    const int parent_size,
    const StochasticRadiosityBasis *child_basis,
    const int child_size,
    const Matrix2x2 *upxfm,
    const CubatureRule *cr,
    StochasticRadiosityBasis::FILTER *filter)
{
    for ( int a = 0; a < parent_size; a++ ) {
        for ( int b = 0; b < child_size; b++ ) {
            double x = 0.0;
            for ( int k = 0; k < cr->getNumberOfNodes(); k++ ) {
                Vector2Dd up;
                up = Vector2Dd(((double)(cr->getU(k))), ((double)(cr->getV(k))));
                up = upxfm->transformPoint(up);
                x += cr->getWeight(k) * parent_basis->function[a](up.x(), up.y()) *
                     child_basis->function[b](cr->getU(k), cr->getV(k));
            }
            (*filter)[a][b] = x;
        }
    }
}

/**
Computes the push-pull filter coefficients for regular subdivision for
elements with given basis and uptransform. The cubature rule 'cr' is used
to compute the coefficients. The coefficients are filled in the
basis->regular_filter table
*/
void
Basismcrad::bssGalCompRegFiltCoeff(
    StochasticRadiosityBasis *basis,
    const Matrix2x2 *upxfm,
    const CubatureRule *cr)
{
    for ( int s = 0; s < 4; s++ ) {
        computeFilterCoefficients(
            basis,
            basis->size,
            basis,
            basis->size,
            &upxfm[s],
            cr,
            &(*basis->regularFilter)[s]);
    }
}

/**
Initialises table of bases
*/
void
Basismcrad::monteCarloRadiosityInitBasis() {
    StochasticRadiosityBasisState &basisState = StochasticRadiosityBasisState::activeState();
    if ( basisState.inited ) {
        return;
    }

    const TriangleCubatureRule triangleRule(CubatureDegree::DEGREE_8, CubatureFamily::NON_PRODUCT);
    const QuadrilateralCubatureRule quadrilateralRule(CubatureDegree::DEGREE_8, CubatureFamily::NON_PRODUCT);
    bssGalCompRegFiltCoeff(
        &basisState.triBasis,
        basisState.triangleUpTransform,
        &triangleRule);
    bssGalCompRegFiltCoeff(
        &basisState.quadBasis,
        basisState.quadUpTransform,
        &quadrilateralRule);

    for ( int et = 0; et < StochRadElemTypeInfo::NUMBER_OF_ELEMENT_TYPES; et++ ) {
        for ( int at = 0; at < STOCH_RAD_BASIS_NUMBER_OF_APPROXIMATION_TYPES; at++ )
            basisState.basis[et][at] = makeBasis(((StochasticRadiosityElementType)(et)), ((StochRaytrApprx)(at)));
    }
    basisState.inited = true;
}

/**
Returns color at a given point, with parameters (u,v)
*/
ColorRgbMutable
Basismcrad::colorAtUv(const StochasticRadiosityBasis *basis, const ColorRgbMutable *rad, double u, double v) {
    double r = 0.0;
    double g = 0.0;
    double b = 0.0;
    for ( int i = 0; i < basis->size; i++ ) {
        double s = basis->function[i](u, v);
        r += ((double)(s)) * rad[i].getRed();
        g += ((double)(s)) * rad[i].getGreen();
        b += ((double)(s)) * rad[i].getBlue();
    }
    return ColorRgbMutable(r, g, b);
}

/**
These routine filter the source coefficients down/up and add
the result to the destination coefficients
*/
void
Basismcrad::filterColorDown(const ColorRgbMutable *parent, StochasticRadiosityBasis::FILTER *h, ColorRgbMutable *child, int n) {
    for ( int i = 0; i < n; i++ ) {
        double r = child[i].getRed();
        double g = child[i].getGreen();
        double b = child[i].getBlue();
        for ( int j = 0; j < n; j++ ) {
            double w = ((double)((*h)[j][i]));
            r += w * parent[j].getRed();
            g += w * parent[j].getGreen();
            b += w * parent[j].getBlue();
        }
        child[i] = ColorRgbMutable(r, g, b);
    }
}

void
Basismcrad::filterColorUp(const ColorRgbMutable *child, StochasticRadiosityBasis::FILTER *h, ColorRgbMutable *parent, int n, double areaFactor) {
    for ( int i = 0; i < n; i++ ) {
        double r = parent[i].getRed();
        double g = parent[i].getGreen();
        double b = parent[i].getBlue();
        for ( int j = 0; j < n; j++ ) {
            double H = (*h)[i][j] * areaFactor;
            double w = ((double)(H));
            r += w * child[j].getRed();
            g += w * child[j].getGreen();
            b += w * child[j].getBlue();
        }
        parent[i] = ColorRgbMutable(r, g, b);
    }
}

#endif
