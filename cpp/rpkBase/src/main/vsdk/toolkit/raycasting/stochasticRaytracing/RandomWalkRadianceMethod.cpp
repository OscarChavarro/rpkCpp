#include <cstdarg>
#include <cstdio>
#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "java/lang/System.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/RendererConfiguration.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/Basismcrad.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/ElementHierarchyState.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/McradP.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/RandomWalkRadianceMethod.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRelaxation.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/Stochjacobi.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/Tracepath.h"

#ifdef RAYTRACING_ENABLED

 void
RandomWalkRadianceMethod::appendRandomWalkStatsText(char *buffer, int *offset, const char *format, ...) {
    if ( *offset >= STRING_LENGTH - 1 ) {
        return;
    }

    va_list arguments;
    va_start(arguments, format);
    const int available = STRING_LENGTH - *offset;
    const int written = std::vsnprintf(&buffer[*offset], available, format, arguments);
    va_end(arguments);

    if ( written <= 0 ) {
        return;
    }
    if ( written >= available ) {
        *offset = STRING_LENGTH - 1;
    } else {
        *offset += written;
    }
}

RandomWalkRadianceMethod::RandomWalkRadianceMethod(
    StochasticRelaxation &inStochasticRelaxationState,
    ElementHierarchyState &inElementHierarchyState,
    StochasticRadiosityBasisState &inStochasticRadiosityBasisState):
    stochasticRelaxationState(inStochasticRelaxationState),
    elementHierarchyState(inElementHierarchyState),
    stochasticRadiosityBasisState(inStochasticRadiosityBasisState)
{
    StochasticRelaxation::setActiveState(stochasticRelaxationState);
    ElementHierarchyState::setActiveState(elementHierarchyState);
    StochasticRadiosityBasisState::setActiveState(stochasticRadiosityBasisState);
    Mcrad::monteCarloRadiosityDefaults();
    className = RANDOM_WALK;
}

RandomWalkRadianceMethod::~RandomWalkRadianceMethod() {
}

const char *
RandomWalkRadianceMethod::getRadianceMethodName() const {
    return "Random walk";
}

void
RandomWalkRadianceMethod::parseOptions(int */*argc*/, char **/*argv*/) {
}

ColorRgb
RandomWalkRadianceMethod::getRadiance(
    const CameraRaySampler */*camera*/,
    const Patch *patch,
    double u,
    double v,
    Vector3Dd dir,
    const RendererConfiguration *renderOptions,
    double epsilon) const
{
    StochasticRelaxation::setActiveState(const_cast<StochasticRelaxation &>(stochasticRelaxationState));
    ElementHierarchyState::setActiveState(const_cast<ElementHierarchyState &>(elementHierarchyState));
    StochasticRadiosityBasisState::setActiveState(const_cast<StochasticRadiosityBasisState &>(stochasticRadiosityBasisState));
    return Mcrad::monteCarloRadiosityGetRadiance(patch, u, v, dir, renderOptions, epsilon);
}

Element *
RandomWalkRadianceMethod::createPatchData(Patch *patch) {
    return Mcrad::monteCarloRadiosityCreatePatchData(patch);
}

void
RandomWalkRadianceMethod::destroyPatchData(Patch *patch) {
    Mcrad::monteCarloRadiosityDestroyPatchData(patch);
}

void
RandomWalkRadianceMethod::initialize(Scene *scene, ToneMappingContext *toneMapOptions) {
    StochasticRelaxation::setActiveState(stochasticRelaxationState);
    stochasticRelaxationState.setSceneRadiometry(&scene->getRadiometry());
    ElementHierarchyState::setActiveState(elementHierarchyState);
    StochasticRadiosityBasisState::setActiveState(stochasticRadiosityBasisState);
    ElementHierarchyState::activeState().setRadianceElements(scene->getRadianceElements());
    StochasticRelaxation::activeState().toneMapOptions = toneMapOptions;
    if ( StochasticRelaxation::activeState().toneMapOptions == nullptr ) {
        Logger::reportMessage("RandomWalkRadianceMethod", Logger::FATAL_ERROR, "RandomWalkRadianceMethod::initialize", "Tone mapping context not provided");
    }
    StochasticRelaxation::activeState().method = StochasticRaytracingMethod::RANDOM_WALK_RADIOSITY_METHOD;
    Mcrad::monteCarloRadiosityInit();
}

 void
RandomWalkRadianceMethod::randomWalkRadiosityPrintStats() {
    java::System::err.printf("%g secs., total radiance rays = %ld",
            StochasticRelaxation::activeState().cpuSeconds, StochasticRelaxation::activeState().tracedRays);
    java::System::err.printf(", total flux = ");
    java::System::err.printf("%g %g %g", StochasticRelaxation::activeState().totalFlux.getR(), StochasticRelaxation::activeState().totalFlux.getG(), StochasticRelaxation::activeState().totalFlux.getB());
    if ( StochasticRelaxation::activeState().importanceDriven ) {
        java::System::err.printf("\ntotal importance rays = %ld, total importance = %g, total area = %g",
                StochasticRelaxation::activeState().importanceTracedRays, StochasticRelaxation::activeState().totalYmp, StochasticRelaxation::activeState().getSceneRadiometry().getTotalArea());
    }
    java::System::err.printf("\n");
}

/**
Used as un-normalised stochasticJacobiProbability for mimicking global lines
*/
 double
RandomWalkRadianceMethod::randomWalkRadiosityPatchArea(const Patch *P) {
    return P->getArea();
}

/**
stochasticJacobiProbability proportional to power to be propagated
*/
 double
RandomWalkRadianceMethod::randomWalkRadiosityScalarSourcePower(const Patch *P) {
    ColorRgb radiance = McradP::topLevelStochasticRadiosityElement(P)->sourceRad;
    return P->getArea() * radiance.sumAbsComponents();
}

/**
Returns a double instead of a double in order to make it useful as
a survival stochasticJacobiProbability function
*/
 double
RandomWalkRadianceMethod::randomWalkRadiosityScalarReflectance(const Patch *P) {
    return Mcrad::monteCarloRadiosityScalarReflectance(P, Numeric::EPSILON);
}

 ColorRgb *
RandomWalkRadianceMethod::randomWalkRadiosityGetSelfEmittedRadiance(const StochasticRadiosityElement *elem) {
    static ColorRgb Ed[StochasticRadiosityBasis::MAX_BASIS_SIZE];
    Coefficientsmcrad::stochasticRadiosityClearCoefficients(Ed, elem->basis);
    Ed[0] = McradP::topLevelStochasticRadiosityElement(elem->patch)->getEd(); // Emittance
    return Ed;
}

/**
Subtracts (1 - rho) * control radiosity from the source radiosity of each patch
*/
 void
RandomWalkRadianceMethod::randomWalkRadiosityReduceSource(const java::ArrayList<Patch *> *scenePatches) {
    for ( int i = 0; scenePatches != nullptr && i < scenePatches->size(); i++ ) {
        const Patch *patch = scenePatches->get(i);
        ColorRgb newSourceRadiance(0.0, 0.0, 0.0);
        ColorRgb rho(0.0, 0.0, 0.0);

        newSourceRadiance = ColorRgb(1.0, 1.0, 1.0);
        rho = McradP::topLevelStochasticRadiosityElement(patch)->getRd(); // Reflectance
        newSourceRadiance = newSourceRadiance.subtract(rho); // 1 - rho
        newSourceRadiance = newSourceRadiance.multiply(StochasticRelaxation::activeState().controlRadiance); // (1-rho) * beta
        newSourceRadiance = McradP::topLevelStochasticRadiosityElement(patch)->sourceRad.subtract(newSourceRadiance); // E - (1-rho) * beta
        McradP::topLevelStochasticRadiosityElement(patch)->sourceRad = newSourceRadiance;
    }
}

 double
RandomWalkRadianceMethod::randomWalkRadiosityScoreWeight(const StochasticRaytracingPath *path, int n) {
    double w = 0.0;
    int t = path->numberOfNodes - ((StochasticRelaxation::activeState().randomWalkNumLast > 0) ? StochasticRelaxation::activeState().randomWalkNumLast : 1);

    switch ( StochasticRelaxation::activeState().randomWalkEstimatorKind ) {
        case RandomWalkEstimatorKind::RW_COLLISION:
            w = 1.0;
            break;
        case RandomWalkEstimatorKind::RW_ABSORPTION:
            if ( n == path->numberOfNodes - 1 ) {
                // Last node
                w = 1.0 / (1.0 - path->nodes[n].probability);
            }
            break;
        case RandomWalkEstimatorKind::RW_SURVIVAL:
            if ( n < path->numberOfNodes - 1 ) {
                // Not last node
                w = 1.0 / path->nodes[n].probability;
            }
            break;
        case RandomWalkEstimatorKind::RW_LAST_BUT_NTH:
            if ( n == t - 1 ) {
                const int lastNodeIndex = path->numberOfNodes - 1;
                w = 1.0 / (1.0 - path->nodes[lastNodeIndex].probability);
                // Absorption prob of the last node
                for ( int nodeIndex = lastNodeIndex - 1; nodeIndex >= n; nodeIndex-- ) {
                    // Survival prob of n...numberOfNodes-2th node
                    w /= path->nodes[nodeIndex].probability;
                }
            }
            break;
        case RandomWalkEstimatorKind::RW_N_LAST:
            if ( n == t ) {
                // 1 / absorption probability of the last path node
                w = 1.0 / (1.0 - path->nodes[path->numberOfNodes - 1].probability);
            } else if ( n > t ) {
                w = 1.0;
            }
            break;
        default:
            Logger::reportMessage("RandomWalkRadianceMethod", Logger::FATAL_ERROR, "randomWalkRadiosityScoreWeight", java::String::format("Unknown random walk estimator kind %d", StochasticRelaxation::activeState().randomWalkEstimatorKind));
    }
    return w;
}

 void
RandomWalkRadianceMethod::randomWalkRadiosityShootingScore(const StochasticRaytracingPath *path, long nr_paths, double (* /*birthProb*/)(const Patch *)) {
    ColorRgb accumPow(0.0, 0.0, 0.0);
    const StochasticRaytracingPathNode &firstNode = path->nodes[0];

    // path->nodes[0].probability is birth probability of the path
    accumPow = McradP::topLevelStochasticRadiosityElement(firstNode.patch)->sourceRad.multiply(static_cast<double>(firstNode.patch->getArea() / firstNode.probability));
    for ( int n = 1; n < path->numberOfNodes; n++ ) {
        const StochasticRaytracingPathNode &node = path->nodes[n];
        double uin = 0.0;
        double vin = 0.0;
        double uOut = 0.0;
        double vOut = 0.0;
        double r = 1.0;
        double w;
        const Patch *P = node.patch;
        ColorRgb Rd = McradP::topLevelStochasticRadiosityElement(P)->getRd();
        accumPow = accumPow.multiply(Rd);

        P->uniformUv(&node.inPoint, &uin, &vin);
        if ( !StochasticRelaxation::activeState().continuousRandomWalk ) {
            r = 0.0;
            if ( n < path->numberOfNodes - 1 ) {
                // Not continuous random walk and not node of absorption
                P->uniformUv(&node.outpoint, &uOut, &vOut);
            }
        }

        w = randomWalkRadiosityScoreWeight(path, n);

        for ( int i = 0; i < McradP::getTopLevelPatchBasis(P)->size; i++ ) {
            double dual = McradP::getTopLevelPatchBasis(P)->dualFunction[i](uin, vin) / P->getArea();
            McradP::getTopLevelPatchReceivedRad(P)[i] = McradP::getTopLevelPatchReceivedRad(P)[i].addScaled(static_cast<double>(w * dual / static_cast<double>(nr_paths)), accumPow);

            if ( !StochasticRelaxation::activeState().continuousRandomWalk ) {
                double basf = McradP::getTopLevelPatchBasis(P)->function[i](uOut, vOut);
                r += dual * P->getArea() * basf;
            }
        }

        accumPow = accumPow.multiply(static_cast<double>(r / node.probability));
    }
}

 void
RandomWalkRadianceMethod::randomWalkRadiosityShootingUpdate(const Patch *P, double w) {
    double k;
    double oldQuality;
    oldQuality = McradP::topLevelStochasticRadiosityElement(P)->quality;
    McradP::topLevelStochasticRadiosityElement(P)->quality += static_cast<double>(w);
    if ( McradP::topLevelStochasticRadiosityElement(P)->quality < VSDK::EPSILON ) {
        return;
    }
    k = oldQuality / McradP::topLevelStochasticRadiosityElement(P)->quality;

    // Subtract self-emitted rad
    McradP::getTopLevelPatchRad(P)[0] = McradP::getTopLevelPatchRad(P)[0].subtract(McradP::topLevelStochasticRadiosityElement(P)->sourceRad);

    // Weight with previous results
    Coefficientsmcrad::stochasticRadiosityScaleCoefficients(static_cast<double>(k), McradP::getTopLevelPatchRad(P), McradP::getTopLevelPatchBasis(P));
    Coefficientsmcrad::stochasticRadiosityScaleCoefficients((1.0 - static_cast<double>(k)), McradP::getTopLevelPatchReceivedRad(P), McradP::getTopLevelPatchBasis(P));
    Coefficientsmcrad::stochasticRadiosityAddCoefficients(McradP::getTopLevelPatchRad(P), McradP::getTopLevelPatchReceivedRad(P), McradP::getTopLevelPatchBasis(P));

    // Re-add self-emitted rad
    McradP::getTopLevelPatchRad(P)[0] = McradP::getTopLevelPatchRad(P)[0].add(McradP::topLevelStochasticRadiosityElement(P)->sourceRad);

    // Clear un-shot and received radiance
    Coefficientsmcrad::stochasticRadiosityClearCoefficients(McradP::getTopLevelPatchUnShotRad(P), McradP::getTopLevelPatchBasis(P));
    Coefficientsmcrad::stochasticRadiosityClearCoefficients(McradP::getTopLevelPatchReceivedRad(P), McradP::getTopLevelPatchBasis(P));
}

 void
RandomWalkRadianceMethod::randomWalkRadiosityDoShootingIteration(
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneWorldSceneQueryWorkspace,
    const java::ArrayList<Patch *> *scenePatches,
    double epsilon)
{
    long numberOfWalks;

    numberOfWalks = StochasticRelaxation::activeState().initialNumberOfRays;
    if ( StochasticRelaxation::activeState().continuousRandomWalk ) {
        numberOfWalks *= StochasticRadiosityBasisState::activeState().approxDesc[StochasticRelaxation::activeState().approximationOrderType].basis_size;
    } else {
        numberOfWalks *= static_cast<long>(java::Math::pow(
            StochasticRadiosityBasisState::activeState().approxDesc[StochasticRelaxation::activeState().approximationOrderType].
            basis_size, 1. / (1. -
                              StochasticRelaxation::activeState().getSceneRadiometry().getAverageReflectivity().maximumComponent())));
    }

    java::System::err.printf("Shooting iteration %d (%ld paths, approximately %ld rays)\n",
            StochasticRelaxation::activeState().currentIteration,
            numberOfWalks, static_cast<long>(java::Math::floor(static_cast<double>(numberOfWalks) /
                                                               (1.0 - StochasticRelaxation::activeState().getSceneRadiometry().getAverageReflectivity().maximumComponent()))));

    Tracepath::tracePaths(
        sceneQuery,
        sceneWorldSceneQueryWorkspace,
        numberOfWalks,
        randomWalkRadiosityScalarSourcePower,
        randomWalkRadiosityScalarReflectance,
        randomWalkRadiosityShootingScore,
        randomWalkRadiosityShootingUpdate,
        scenePatches,
        epsilon);
}

/**
Determines control radiosity value for collision gathering estimator
*/
 ColorRgb
RandomWalkRadianceMethod::randomWalkRadiosityDetermineGatheringControlRadiosity(const java::ArrayList<Patch *> *scenePatches) {
    ColorRgb c1(0.0, 0.0, 0.0);
    ColorRgb c2(0.0, 0.0, 0.0);
    ColorRgb cr(0.0, 0.0, 0.0);

    c1 = ColorRgb(0.0, 0.0, 0.0);
    c2 = ColorRgb(0.0, 0.0, 0.0);

    for ( int i = 0; scenePatches != nullptr && i < scenePatches->size(); i++ ) {
        ColorRgb absorb(0.0, 0.0, 0.0);
        ColorRgb rho(0.0, 0.0, 0.0);
        ColorRgb Ed(0.0, 0.0, 0.0);
        ColorRgb num(0.0, 0.0, 0.0);
        ColorRgb denominator(0.0, 0.0, 0.0);
        const Patch *patch = scenePatches->get(i);

        absorb = ColorRgb(1.0, 1.0, 1.0);
        rho = McradP::topLevelStochasticRadiosityElement(patch)->getRd();
        absorb = absorb.subtract(rho); // 1-rho

        Ed = McradP::topLevelStochasticRadiosityElement(patch)->sourceRad;
        num = absorb.multiply(Ed);
        c1 = c1.addScaled(patch->getArea(), num); // A_P (1-rho_P) E_P

        denominator = absorb.multiply(absorb);
        c2 = c2.addScaled(patch->getArea(), denominator); // A_P (1-rho_P)^2
    }

    cr = c1.divide(c2);
    java::System::err.printf("Control radiosity value = ");
    java::System::err.printf("%g %g %g", cr.getR(), cr.getG(), cr.getB());
    java::System::err.printf(", luminosity = %g\n", StochasticRelaxation::activeState().toneMapOptions->getColorSpace().spectrumLuminance(cr.getR(), cr.getG(), cr.getB()));

    return cr;
}

 void
RandomWalkRadianceMethod::randomWalkRadiosityCollisionGatheringScore(const StochasticRaytracingPath *path, long /*nr_paths*/, double (* /*birthProb*/)(const Patch *)) {
    ColorRgb accumRad(0.0, 0.0, 0.0);
    const int lastNodeIndex = path->numberOfNodes - 1;
    accumRad = McradP::topLevelStochasticRadiosityElement(path->nodes[lastNodeIndex].patch)->sourceRad;
    for ( int n = lastNodeIndex - 1; n >= 0; n-- ) {
        const StochasticRaytracingPathNode &node = path->nodes[n];
        double uin = 0.0;
        double vin = 0.0;
        double uOut = 0.0;
        double vOut = 0.0;
        double r = 1.0;
        const Patch *P = node.patch;
        ColorRgb Rd = McradP::topLevelStochasticRadiosityElement(P)->getRd();
        accumRad = accumRad.multiply(Rd);

        P->uniformUv(&node.outpoint, &uOut, &vOut);
        if ( !StochasticRelaxation::activeState().continuousRandomWalk ) {
            r = 0.0;
            if ( n > 0 ) {
                // Not continuous random walk and not birth node
                P->uniformUv(&node.inPoint, &uin, &vin);
            }
        }

        for ( int i = 0; i < McradP::getTopLevelPatchBasis(P)->size; i++ ) {
            double dual = McradP::getTopLevelPatchBasis(P)->dualFunction[i](uOut, vOut); // = dual basis f * area
            McradP::getTopLevelPatchReceivedRad(P)[i] = McradP::getTopLevelPatchReceivedRad(P)[i].addScaled(static_cast<double>(dual), accumRad);

            if ( !StochasticRelaxation::activeState().continuousRandomWalk ) {
                double basf = McradP::getTopLevelPatchBasis(P)->function[i](uin, vin);
                r += basf * dual;
            }
        }
        McradP::topLevelStochasticRadiosityElement(P)->ng++;

        accumRad = accumRad.multiply(static_cast<double>(r / node.probability));
        accumRad = accumRad.add(McradP::topLevelStochasticRadiosityElement(P)->sourceRad);
    }
}

 void
RandomWalkRadianceMethod::randomWalkRadiosityGatheringUpdate(const Patch *P, double /*w*/) {
    // Use un-shot rad for accumulating sum of contributions
    Coefficientsmcrad::stochasticRadiosityAddCoefficients(McradP::getTopLevelPatchUnShotRad(P), McradP::getTopLevelPatchReceivedRad(P),
                                       McradP::getTopLevelPatchBasis(P));
    Coefficientsmcrad::stochasticRadiosityCopyCoefficients(McradP::getTopLevelPatchRad(P), McradP::getTopLevelPatchUnShotRad(P), McradP::getTopLevelPatchBasis(P));

    // Divide by nr of samples
    if ( McradP::topLevelStochasticRadiosityElement(P)->ng > 0 )
        Coefficientsmcrad::stochasticRadiosityScaleCoefficients((1.0 / McradP::topLevelStochasticRadiosityElement(P)->ng), McradP::getTopLevelPatchRad(P), McradP::getTopLevelPatchBasis(P));

    // Add source radiance (source term estimation suppression!)
    McradP::getTopLevelPatchRad(P)[0] = McradP::getTopLevelPatchRad(P)[0].add(McradP::topLevelStochasticRadiosityElement(P)->sourceRad);

    if ( StochasticRelaxation::activeState().constantControlVariate ) {
        // Add constant control radiosity value
        ColorRgb cr = StochasticRelaxation::activeState().controlRadiance;
        if ( StochasticRelaxation::activeState().indirectOnly ) {
            ColorRgb Rd = McradP::topLevelStochasticRadiosityElement(P)->getRd();
            cr = Rd.multiply(StochasticRelaxation::activeState().controlRadiance);
        }
        McradP::getTopLevelPatchRad(P)[0] = McradP::getTopLevelPatchRad(P)[0].add(cr);
    }

    Coefficientsmcrad::stochasticRadiosityClearCoefficients(McradP::getTopLevelPatchReceivedRad(P), McradP::getTopLevelPatchBasis(P));
}

/**
Returns true when converged and false if not
*/
 void
RandomWalkRadianceMethod::randomWalkRadiosityDoGatheringIteration(
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneWorldSceneQueryWorkspace,
    const java::ArrayList<Patch *> *scenePatches,
    double epsilon)
{
    long numberOfWalks = StochasticRelaxation::activeState().initialNumberOfRays;
    if ( StochasticRelaxation::activeState().continuousRandomWalk ) {
        numberOfWalks *= StochasticRadiosityBasisState::activeState().approxDesc[StochasticRelaxation::activeState().approximationOrderType].basis_size;
    } else {
        numberOfWalks *= static_cast<long>(java::Math::pow(
            StochasticRadiosityBasisState::activeState().approxDesc[StochasticRelaxation::activeState().approximationOrderType].
            basis_size,
            1.0 / (1.0 - StochasticRelaxation::activeState().getSceneRadiometry().getAverageReflectivity().maximumComponent())));
    }

    if ( StochasticRelaxation::activeState().constantControlVariate && StochasticRelaxation::activeState().currentIteration == 1 ) {
        // Constant control variate for gathering random walk radiosity
        StochasticRelaxation::activeState().controlRadiance = randomWalkRadiosityDetermineGatheringControlRadiosity(scenePatches);
        randomWalkRadiosityReduceSource(scenePatches); // Do this only once!
    }

    java::System::err.printf("Collision gathering iteration %d (%ld paths, approximately %ld rays)\n",
        StochasticRelaxation::activeState().currentIteration,
        numberOfWalks, static_cast<long>(java::Math::floor(static_cast<double>(numberOfWalks) / (1.0 - StochasticRelaxation::activeState().getSceneRadiometry().getAverageReflectivity().maximumComponent()))));

    Tracepath::tracePaths(
        sceneQuery,
        sceneWorldSceneQueryWorkspace,
        numberOfWalks,
        randomWalkRadiosityPatchArea,
        randomWalkRadiosityScalarReflectance,
        randomWalkRadiosityCollisionGatheringScore,
        randomWalkRadiosityGatheringUpdate,
        scenePatches,
        epsilon);
}

 void
RandomWalkRadianceMethod::randomWalkRadiosityUpdateSourceIllumination(StochasticRadiosityElement *elem, double /*w*/) {
    Coefficientsmcrad::stochasticRadiosityCopyCoefficients(elem->getRadiance(), elem->getReceivedRadiance(), elem->basis);
    elem->sourceRad = elem->getReceivedRadiance()[0];
    Coefficientsmcrad::stochasticRadiosityClearCoefficients(elem->getUnShotRadiance(), elem->basis);
    Coefficientsmcrad::stochasticRadiosityClearCoefficients(elem->getReceivedRadiance(), elem->basis);
}

 void
RandomWalkRadianceMethod::randomWalkRadiosityDoFirstShot(
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneWorldSceneQueryWorkspace,
    const java::ArrayList<Patch *> *scenePatches,
    RendererConfiguration *renderOptions,
    double epsilon)
{
    long numberOfRays = StochasticRelaxation::activeState().initialNumberOfRays *
        StochasticRadiosityBasisState::activeState().approxDesc[StochasticRelaxation::activeState().approximationOrderType].basis_size;
    java::System::err.printf("First shot (%ld rays):\n", numberOfRays);
    StochasticJacobi::doStochasticJacobiIteration(sceneQuery, sceneWorldSceneQueryWorkspace, numberOfRays, randomWalkRadiosityGetSelfEmittedRadiance, nullptr,
                                randomWalkRadiosityUpdateSourceIllumination, scenePatches, renderOptions, epsilon);
    randomWalkRadiosityPrintStats();
}

void
RandomWalkRadianceMethod::terminate(java::ArrayList<Patch *> *scenePatches) {
    StochasticRelaxation::setActiveState(stochasticRelaxationState);
    ElementHierarchyState::setActiveState(elementHierarchyState);
    StochasticRadiosityBasisState::setActiveState(stochasticRadiosityBasisState);
    Mcrad::monteCarloRadiosityTerminate(scenePatches);
}

bool
RandomWalkRadianceMethod::doStep(Scene *scene, RendererConfiguration *renderOptions, double epsilon) {
    StochasticRelaxation::setActiveState(stochasticRelaxationState);
    ElementHierarchyState::setActiveState(elementHierarchyState);
    StochasticRadiosityBasisState::setActiveState(stochasticRadiosityBasisState);
    Mcrad::monteCarloRadiosityPreStep(scene, renderOptions, epsilon);

    if ( StochasticRelaxation::activeState().currentIteration == 1
        && StochasticRelaxation::activeState().indirectOnly ) {
        randomWalkRadiosityDoFirstShot(scene->getSceneQuery(), scene->getSceneQueryWorkspace(), scene->patchList, renderOptions, epsilon);
    }

    switch ( StochasticRelaxation::activeState().randomWalkEstimatorType ) {
        case RandomWalkEstimatorType::RW_SHOOTING:
            randomWalkRadiosityDoShootingIteration(scene->getSceneQuery(), scene->getSceneQueryWorkspace(), scene->patchList, epsilon);
            break;
        case RandomWalkEstimatorType::RW_GATHERING:
            randomWalkRadiosityDoGatheringIteration(scene->getSceneQuery(), scene->getSceneQueryWorkspace(), scene->patchList, epsilon);
            break;
        default:
            Logger::reportMessage("RandomWalkRadianceMethod", Logger::FATAL_ERROR, "randomWalkRadiosityDoStep", java::String::format("Unknown random walk estimator type %d", StochasticRelaxation::activeState().randomWalkEstimatorType));
    }

    for ( int i = 0; scene->patchList != nullptr && i < scene->patchList->size(); i++ ) {
        Mcrad::monteCarloRadiosityPatchComputeNewColor(scene->patchList->get(i), scene->getFaceColors());
    }

    return false; // Never converged
}

char *
RandomWalkRadianceMethod::getStats() const {
    StochasticRelaxation::setActiveState(const_cast<StochasticRelaxation &>(stochasticRelaxationState));
    ElementHierarchyState::setActiveState(const_cast<ElementHierarchyState &>(elementHierarchyState));
    StochasticRadiosityBasisState::setActiveState(const_cast<StochasticRadiosityBasisState &>(stochasticRadiosityBasisState));
    static char stats[STRING_LENGTH];
    int statsOffset = 0;

    appendRandomWalkStatsText(stats, &statsOffset, "Random Walk Radiosity\nStatistics\n\n");
    appendRandomWalkStatsText(stats, &statsOffset, "Iteration nr: %d\n",
                              StochasticRelaxation::activeState().currentIteration);
    appendRandomWalkStatsText(stats, &statsOffset, "CPU time: %g secs\n",
                              StochasticRelaxation::activeState().cpuSeconds);
    appendRandomWalkStatsText(stats, &statsOffset, "Radiance rays: %ld\n",
                              StochasticRelaxation::activeState().tracedRays);
    appendRandomWalkStatsText(stats, &statsOffset, "Importance rays: %ld\n",
                              StochasticRelaxation::activeState().importanceTracedRays);

    return stats;
}

#endif
