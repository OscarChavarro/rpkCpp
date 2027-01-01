#ifndef CONSTEXPR
#define CONSTEXPR const
#endif

/**
Higher order approximations for Galerkin radiosity
*/

#ifndef __BASISMCRAD__
#define __BASISMCRAD__

#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/color/ColorRgbMutable.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix2x2.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/cubatureRules/CubatureRule.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/Mcrad.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRadiosityBasis.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/ApproximationTypeDescription.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRadiosityElementType.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRaytracingApproximation.h"

#define STOCH_RAD_BASIS_NUMBER_OF_APPROXIMATION_TYPES 5

class StochasticRadiosityBasisState{
  private:
    typedef double (*BasisFunction)(double, double);
    static BasisFunction oneBasisTable[1];
    static StochasticRadiosityBasis stchsRadCreateQuadBasis();
    static StochasticRadiosityBasisState *&activeStatePtr();
    static Matrix2x2 createTransform(double m00, double m01, double m10, double m11, double t0, double t1);

  public:
    ApproximationTypeDescription approxDesc[STOCH_RAD_BASIS_NUMBER_OF_APPROXIMATION_TYPES];
    StochasticRadiosityBasis basis[StochRadElemTypeInfo::NUMBER_OF_ELEMENT_TYPES][STOCH_RAD_BASIS_NUMBER_OF_APPROXIMATION_TYPES];
    StochasticRadiosityBasis triBasis;
    StochasticRadiosityBasis quadBasis;
    StochasticRadiosityBasis dummyBasis;
    StochasticRadiosityBasis clusterBasis;
    Matrix2x2 quadUpTransform[4];
    Matrix2x2 triangleUpTransform[4];
    bool inited;

    StochasticRadiosityBasisState();
    static void setActiveState(StochasticRadiosityBasisState &state);
    static StochasticRadiosityBasisState &activeState();
};

class Basismcrad{
  private:
    static StochasticRadiosityBasis makeBasis(StochasticRadiosityElementType et, StochRaytrApprx at);
    static void computeFilterCoefficients( const StochasticRadiosityBasis *parentBasis, int parentSize, const StochasticRadiosityBasis *childBasis, int childSize, const Matrix2x2 *upTransform, const CubatureRule *cubatureRule, StochasticRadiosityBasis::FILTER *filter);
    static void bssGalCompRegFiltCoeff( StochasticRadiosityBasis *basis, const Matrix2x2 *upTransform, const CubatureRule *cubatureRule);

  public:
    static void monteCarloRadiosityInitBasis();
    static ColorRgbMutable colorAtUv(const StochasticRadiosityBasis *basis, const ColorRgbMutable *rad, double u, double v);
    static void filterColorDown(const ColorRgbMutable *parent, StochasticRadiosityBasis::FILTER *h, ColorRgbMutable *child, int n);
    static void filterColorUp(const ColorRgbMutable *child, StochasticRadiosityBasis::FILTER *h, ColorRgbMutable *parent, int n, double areaFactor);
    static double oneBasis(double u, double v);
};

#endif
