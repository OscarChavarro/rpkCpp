#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/cubatureRules/QuadrilateralCubatureRule.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/cubatureRules/TriangleCubatureRule.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/Basismcrad.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/Basistrimcrad.h"

#ifdef RAYTRACING_ENABLED

#include <cstdio>
#include <cstring>

#include "vsdk/toolkit/common/logging/Logger.h"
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
    quadBasis(StochasticRadiosityBasisState::stochasticRadiosityCreateQuadBasis()),
    dummyBasis(),
    clusterBasis(),
    quadUpTransform(),
    triangleUpTransform(),
    inited(false)
{
    approxDesc[0] = {"constant", 1};
    approxDesc[1] = {"linear", 3};
    approxDesc[2] = {"bilinear", 4};
    approxDesc[3] = {"quadratic", 6};
    approxDesc[4] = {"cubic", 10};

    dummyBasis = {
        "dummy basis",
        0,
        nullptr,
        nullptr,
        nullptr
    };

    clusterBasis = {
        "cluster basis",
        1,
        StochasticRadiosityBasisState::oneBasisTable,
        StochasticRadiosityBasisState::oneBasisTable,
        nullptr
    };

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
    if ( state == nullptr ) {
        Logger::reportMessage("Basismcrad", Logger::FATAL_ERROR, "StochasticRadiosityBasisState::activeState", "Stochastic radiosity basis state was not initialized");
    }
    return *state;
}

StochasticRadiosityBasisState *&
StochasticRadiosityBasisState::activeStatePtr() {
    static StochasticRadiosityBasisState *activeState = nullptr;
    return activeState;
}

Matrix2x2
StochasticRadiosityBasisState::createTransform(double m00, double m01, double m10, double m11, double t0, double t1) {
    return Matrix2x2(m00, m01, m10, m11, t0, t1);
}

StochasticRadiosityBasis
Basismcrad::makeBasis(StochasticRadiosityElementType et, StochasticRaytracingApproximation at) {
    StochasticRadiosityBasisState &basisState = StochasticRadiosityBasisState::activeState();
    StochasticRadiosityBasis basis = basisState.quadBasis;
    char desc[100];
    const char *elem = "";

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
            Logger::reportMessage("Basismcrad", Logger::FATAL_ERROR, "Basismcrad::makeBasis", java::String::format("Invalid element type %d", et));
    }

    basis.size = basisState.approxDesc[at].basisSize;

    std::snprintf(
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
                up = Vector2Dd(static_cast<double>(cr->getU(k)), static_cast<double>(cr->getV(k)));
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
Basismcrad::basisGalerkinComputeRegularFilterCoefficients(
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
    basisGalerkinComputeRegularFilterCoefficients(
        &basisState.triBasis,
        basisState.triangleUpTransform,
        &triangleRule);
    basisGalerkinComputeRegularFilterCoefficients(
        &basisState.quadBasis,
        basisState.quadUpTransform,
        &quadrilateralRule);

    for ( int et = 0; et < StochasticRadiosityElementTypeInfo::NUMBER_OF_ELEMENT_TYPES; et++ ) {
        for ( int at = 0; at < StochasticRadiosityBasisState::NUMBER_OF_APPROXIMATION_TYPES; at++ )
            basisState.basis[et][at] = makeBasis(static_cast<StochasticRadiosityElementType>(et), static_cast<StochasticRaytracingApproximation>(at));
    }
    basisState.inited = true;
}

/**
Returns color at a given point, with parameters (u,v)
*/
ColorRgb
Basismcrad::colorAtUv(const StochasticRadiosityBasis *basis, const ColorRgb *rad, double u, double v) {
    double res[3] = {0.0, 0.0, 0.0};
    for ( int i = 0; i < basis->size; i++ ) {
        const double s = static_cast<double>(basis->function[i](u, v));
        res[0] += s * rad[i].getR();
        res[1] += s * rad[i].getG();
        res[2] += s * rad[i].getB();
    }
    return ColorRgb(res[0], res[1], res[2]);
}

/**
These routine filter the source coefficients down/up and add
the result to the destination coefficients
*/
void
Basismcrad::filterColorDown(const ColorRgb *parent, StochasticRadiosityBasis::FILTER *h, ColorRgb *child, int n) {
    for ( int i = 0; i < n; i++ ) {
        for ( int j = 0; j < n; j++ ) {
            child[i] = child[i].addScaled(static_cast<double>((*h)[j][i]), parent[j]);
        }
    }
}

void
Basismcrad::filterColorUp(const ColorRgb *child, StochasticRadiosityBasis::FILTER *h, ColorRgb *parent, int n, double areaFactor) {
    for ( int i = 0; i < n; i++ ) {
        for ( int j = 0; j < n; j++ ) {
            double H = (*h)[i][j] * areaFactor;
            parent[i] = parent[i].addScaled(static_cast<double>(H), child[j]);
        }
    }
}

#endif
