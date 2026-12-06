#include <stdlib.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include <stdio.h>
#include "vsdk/toolkit/render/RendererConfiguration.h"

/**
Stochastic Relaxation Radiosity (currently only stochastic Jacobi)
*/

#include "java/util/ArrayList.txx"
#include "java/lang/System.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/Basismcrad.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/McradP.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/Hierarchy.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/Stochjacobi.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticJacobiRadianceMethod.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRelaxation.h"

void
StochasticJacobiRadianceMethod::appendStochasticStatsText(char *buffer, int *offset, const char *format, ...) {
    if ( *offset >= STOCHASTIC_JACOBI_STRING_LENGTH - 1 ) {
        return;
    }

    va_list arguments;
    va_start(arguments, format);
    const int available = STOCHASTIC_JACOBI_STRING_LENGTH - *offset;
    const int written = vsnprintf(&buffer[*offset], available, format, arguments);
    va_end(arguments);

    if ( written <= 0 ) {
        return;
    }
    if ( written >= available ) {
        *offset = STOCHASTIC_JACOBI_STRING_LENGTH - 1;
    } else {
        *offset += written;
    }
}

#ifdef RAYTRACING_ENABLED
StochasticJacobiRadianceMethod::StochasticJacobiRadianceMethod(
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
    className = STOCHASTIC_JACOBI;
}

StochasticJacobiRadianceMethod::~StochasticJacobiRadianceMethod() {
}

const char *
StochasticJacobiRadianceMethod::getRadianceMethodName() const {
    return "Stochastic Jacobi";
}

void
StochasticJacobiRadianceMethod::parseOptions(int */*argc*/, char **/*argv*/) {
}

void
StochasticJacobiRadianceMethod::terminate(ArrayList<Patch *> *scenePatches) {
    StochasticRelaxation::setActiveState(stochasticRelaxationState);
    ElementHierarchyState::setActiveState(elementHierarchyState);
    StochasticRadiosityBasisState::setActiveState(stochasticRadiosityBasisState);
    Mcrad::monteCarloRadiosityTerminate(scenePatches);
}

ColorRgbMutable
StochasticJacobiRadianceMethod::getRadiance(Camera */*camera*/, const Patch *patch, double u, double v, Vector3Dd dir, const RenderOptions *renderOptions, double epsilon) const {
    StochasticRelaxation::setActiveState(((StochasticRelaxation &)(stochasticRelaxationState)));
    ElementHierarchyState::setActiveState(((ElementHierarchyState &)(elementHierarchyState)));
    StochasticRadiosityBasisState::setActiveState(((StochasticRadiosityBasisState &)(stochasticRadiosityBasisState)));
    return Mcrad::monteCarloRadiosityGetRadiance(patch, u, v, dir, renderOptions, epsilon);
}

Element *
StochasticJacobiRadianceMethod::createPatchData(Patch *patch) {
    return Mcrad::mntCarloRadCreatePtchData(patch);
}

void
StochasticJacobiRadianceMethod::destroyPatchData(Patch *patch) {
    Mcrad::mntCarloRadDestroyPtchData(patch);
}

void
StochasticJacobiRadianceMethod::initialize(Scene *scene, ToneMappingContext *toneMapOptions) {
    StochasticRelaxation::setActiveState(stochasticRelaxationState);
    stochasticRelaxationState.setSceneRadiometry(&scene->getRadiometry());
    ElementHierarchyState::setActiveState(elementHierarchyState);
    StochasticRadiosityBasisState::setActiveState(stochasticRadiosityBasisState);
    ElementHierarchyState::activeState().setRadianceElements(scene->getRadianceElements());
    StochasticRelaxation::activeState().toneMapOptions = toneMapOptions;
    if ( StochasticRelaxation::activeState().toneMapOptions == NULL ) {
        Logger::reportMessage("StochasticJacobiRadianceMethod", Logger::FATAL_ERROR, "StochasticJacobiRadianceMethod::initialize", "Tone mapping context not provided");
    }
    StochasticRelaxation::activeState().method = STCHS_RLXTN_RDSTY_MTHD;
    Mcrad::monteCarloRadiosityInit();
}

char *
StochasticJacobiRadianceMethod::getStats() const {
    StochasticRelaxation::setActiveState(((StochasticRelaxation &)(stochasticRelaxationState)));
    ElementHierarchyState::setActiveState(((ElementHierarchyState &)(elementHierarchyState)));
    StochasticRadiosityBasisState::setActiveState(((StochasticRadiosityBasisState &)(stochasticRadiosityBasisState)));
    static char stats[STOCHASTIC_JACOBI_STRING_LENGTH];
    int statsOffset = 0;

    appendStochasticStatsText(stats, &statsOffset, "Stochastic Relaxation Radiosity\nStatistics\n\n");
    appendStochasticStatsText(stats, &statsOffset, "Iteration nr: %d\n", StochasticRelaxation::activeState().currentIteration);
    appendStochasticStatsText(stats, &statsOffset, "CPU time: %g secs\n", StochasticRelaxation::activeState().cpuSeconds);
    appendStochasticStatsText(stats, &statsOffset, "%ld elements (%ld clusters, %ld surfaces)\n",
                              ElementHierarchyState::activeState().nr_elements, ElementHierarchyState::activeState().nr_clusters,
                              ElementHierarchyState::activeState().nr_elements - ElementHierarchyState::activeState().nr_clusters);
    appendStochasticStatsText(stats, &statsOffset, "Radiance rays: %ld\n", StochasticRelaxation::activeState().tracedRays);
    appendStochasticStatsText(stats, &statsOffset, "Importance rays: %ld\n", StochasticRelaxation::activeState().importanceTracedRays);

    return stats;
}

/**
Randomly returns floor(x) or ceil(x) so that the expected value is equal to x
*/
long
StochasticJacobiRadianceMethod::stchsRelaxRadRndRnd(double x) {
    long l = ((long)(Math::floor(x)));
    if ( drand48() < (x - ((double)(l))) ) {
        l++;
    }
    return l;
}

void
StochasticJacobiRadianceMethod::stchsRelaxRadRecompDispClrs(const ArrayList<Patch *> *scenePatches, FaceColorTable *faceColors) {
    StochasticRadiosityElement *topElement = ElementHierarchyState::activeState().topCluster;
    if ( topElement != NULL ) {
        topElement->traverseClusterLeafElements(StochasticRadiosityElement::stchsRadElemCompNewVtxClrs);
        topElement->traverseClusterLeafElements(StochasticRadiosityElement::stchsRadElemAdjTVtxClrs);
    } else {
        for ( int i = 0; scenePatches != NULL && i < scenePatches->size(); i++ ) {
            Mcrad::mntCarloRadPtchCompNewClr(scenePatches->get(i), faceColors);
        }
    }
}

/**
Computes quality factor on given leaf element (see PhD Phillipe Bekaert p.152).
In the basic algorithms by Neumann et al. the quality factor would
correspond to the inverse of the elementary ray power. The quality factor
indicates the quality of the radiosity solution on a given leaf element.
The quality factor after different iterations is additive. It is used in order
to properly merge the result of new iterations with the result of previous
iterations properly taking into account the number of rays and importance
distribution
*/
double
StochasticJacobiRadianceMethod::stchsRelaxRadQualFactor(const StochasticRadiosityElement *elem, double w, double epsilon) {
    if ( StochasticRelaxation::activeState().importanceDriven ) {
        return w * elem->importance;
    }
    return w / StochasticRadiosityElement::stchsRadElemSclrRefl(elem, epsilon);
}

ColorRgbMutable *
StochasticJacobiRadianceMethod::stchsRelaxRadElemUnShotRadn(const StochasticRadiosityElement *elem) {
    return elem->getUnShotRadiance();
}

void
StochasticJacobiRadianceMethod::stchsRelaxRadElemIncrRadn(StochasticRadiosityElement *elem, double w) {
    // Each incremental iteration computes a different contribution to the
    // solution. The quality factor of the result remains constant
    if ( StochasticRelaxation::activeState().discardIncremental ) {
        elem->quality = 0.0;
        static bool repeated = false;
        if ( !repeated ) {
            Logger::reportMessage("StochasticJacobiRadianceMethod", Logger::WARNING, "stchsRelaxRadElemIncrRadn", "Solution of incremental Jacobi steps receives zero quality");
        }
        repeated = true;
    } else {
        elem->quality = ((double)(stchsRelaxRadQualFactor(elem, w, Numeric::EPSILON)));
    }

    Coefficientsmcrad::stchsRadAddCoeff(elem->getRadiance(), elem->getReceivedRadiance(), elem->basis);
    Coefficientsmcrad::stchsRadCopyCoeff(elem->getUnShotRadiance(), elem->getReceivedRadiance(), elem->basis);
    if ( StochasticRelaxation::activeState().setSource ) {
        // Copy direct illumination and forget self emitted illumination
        elem->getRadiance()[0] = elem->getReceivedRadiance()[0];
        elem->sourceRad = ColorRgb(elem->getReceivedRadiance()[0]);
    }
    Coefficientsmcrad::stchsRadClearCoeff(elem->getReceivedRadiance(), elem->basis);
}

void
StochasticJacobiRadianceMethod::stchRelaRadPrinIncrRadnStat() {
    System::err.printf("%g secs., radiance rays = %ld (%ld not to background), un-shot flux = ",
            StochasticRelaxation::activeState().cpuSeconds, StochasticRelaxation::activeState().tracedRays, StochasticRelaxation::activeState().tracedRays - StochasticRelaxation::activeState().numberOfMisses);
    System::err.printf("(%g, %g, %g)",
        StochasticRelaxation::activeState().unShotFlux.getR(),
        StochasticRelaxation::activeState().unShotFlux.getG(),
        StochasticRelaxation::activeState().unShotFlux.getB());
    System::err.printf(", total flux = ");
    System::err.printf("(%g, %g, %g)",
        StochasticRelaxation::activeState().totalFlux.getR(),
        StochasticRelaxation::activeState().totalFlux.getG(),
        StochasticRelaxation::activeState().totalFlux.getB());
    System::err.printf(", indirect importance weighted un-shot flux = ");
    System::err.printf("(%g, %g, %g)",
        StochasticRelaxation::activeState().indrcImpWghtdUnShotFlux.getR(),
        StochasticRelaxation::activeState().indrcImpWghtdUnShotFlux.getG(),
        StochasticRelaxation::activeState().indrcImpWghtdUnShotFlux.getB());
    System::err.printf("\n");
}

void
StochasticJacobiRadianceMethod::stchsRelaxRadDIncrmRadnItrtn(
    Scene* scene,
    const RadianceMethod */*radianceMethod*/,
    RenderOptions *renderOptions,
    double epsilon)
{
    double refUnShot;
    long stepNumber = 0;

    int weightedSampling = StochasticRelaxation::activeState().weightedSampling;
    int importanceDriven = StochasticRelaxation::activeState().importanceDriven;
    if ( !StochasticRelaxation::activeState().incrementalUsesImportance ) {
        // Temporarily switch it off
        StochasticRelaxation::activeState().importanceDriven = false;
    }
    StochasticRelaxation::activeState().weightedSampling = false;

    stchRelaRadPrinIncrRadnStat();
    refUnShot = Math::abs(StochasticRelaxation::activeState().unShotFlux.getR()) +
                Math::abs(StochasticRelaxation::activeState().unShotFlux.getG()) +
                Math::abs(StochasticRelaxation::activeState().unShotFlux.getB());
    if ( StochasticRelaxation::activeState().incrementalUsesImportance ) {
        refUnShot = Math::abs(StochasticRelaxation::activeState().indrcImpWghtdUnShotFlux.getR()) +
                    Math::abs(StochasticRelaxation::activeState().indrcImpWghtdUnShotFlux.getG()) +
                    Math::abs(StochasticRelaxation::activeState().indrcImpWghtdUnShotFlux.getB());
    }
    while ( true ) {
        // Choose nr of rays so that power carried by each ray remains equal, and
        // proportional to the number of basis functions in the rad. approx
        double unShotFraction;
        long numberOfRays;
        unShotFraction = (Math::abs(StochasticRelaxation::activeState().unShotFlux.getR()) +
                         Math::abs(StochasticRelaxation::activeState().unShotFlux.getG()) +
                         Math::abs(StochasticRelaxation::activeState().unShotFlux.getB())) / refUnShot;
        if ( StochasticRelaxation::activeState().incrementalUsesImportance ) {
            unShotFraction = (Math::abs(StochasticRelaxation::activeState().indrcImpWghtdUnShotFlux.getR()) +
                             Math::abs(StochasticRelaxation::activeState().indrcImpWghtdUnShotFlux.getG()) +
                             Math::abs(StochasticRelaxation::activeState().indrcImpWghtdUnShotFlux.getB())) / refUnShot;
        }
        if ( unShotFraction < 0.01 ) {
            // Only 1/100th of self-emitted power remains un-shot
            break;
        }
        numberOfRays = stchsRelaxRadRndRnd(
                ((double)(unShotFraction * ((double)(StochasticRelaxation::activeState().initialNumberOfRays)) *
                                   StochasticRadiosityBasisState::activeState().approxDesc[StochasticRelaxation::activeState().
                                       approximationOrderType].basis_size)));

        stepNumber++;
        System::err.printf("Incremental radiance propagation step %ld: %.3f%% un-shot power left.\n",
                stepNumber, 100. * unShotFraction);

        StochasticJacobi::doStochasticJacobiIteration(
            scene->getSceneQuery(),
            scene->getSceneQueryWorkspace(),
            numberOfRays,
            stchsRelaxRadElemUnShotRadn,
            NULL,
            stchsRelaxRadElemIncrRadn,
            scene->patchList,
            renderOptions,
            epsilon);

        StochasticRelaxation::activeState().setSource = false; // Direct illumination is copied to SOURCE_FLUX(P) only the first time

        Mcrad::mntCarloRadUpdCpuSecs();
        stchRelaRadPrinIncrRadnStat();
        if ( unShotFraction > 0.3 ) {
            stchsRelaxRadRecompDispClrs(scene->patchList, scene->getFaceColors());
        }
    }

    StochasticRelaxation::activeState().importanceDriven = importanceDriven; // Switch it back on if it was on
    StochasticRelaxation::activeState().weightedSampling = weightedSampling;
}

double
StochasticJacobiRadianceMethod::stchsRelaxRadElemUnShotImp(const StochasticRadiosityElement *elem) {
    return elem->unShotImportance;
}

void
StochasticJacobiRadianceMethod::stchsRelaxRadElemIncrImp(StochasticRadiosityElement *elem, double /*w*/) {
    elem->importance += elem->receivedImportance;
    elem->unShotImportance = elem->receivedImportance;
    elem->receivedImportance = 0.0;
}

void
StochasticJacobiRadianceMethod::stchsRelaxRadPrintIncrmImpStats() {
    System::err.printf("%g secs., importance rays = %ld, un-shot importance = %g, total importance = %g, total area = %g\n",
            StochasticRelaxation::activeState().cpuSeconds, StochasticRelaxation::activeState().importanceTracedRays, StochasticRelaxation::activeState().unShotYmp, StochasticRelaxation::activeState().totalYmp, StochasticRelaxation::activeState().getSceneRadiometry().getTotalArea());
}

void
StochasticJacobiRadianceMethod::stchsRelaxRadDIncrmImpItrtn(
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneWorldSceneQueryWorkspace,
    const ArrayList<Patch *> *scenePatches,
    RenderOptions *renderOptions,
    double epsilon)
{
    long stepNumber = 0;
    int radiance_driven = StochasticRelaxation::activeState().radianceDriven;
    int do_h_meshing = ElementHierarchyState::activeState().do_h_meshing;
    HierarchyClusteringMode clustering = ElementHierarchyState::activeState().clustering;
    int weighted_sampling = StochasticRelaxation::activeState().weightedSampling;

    if ( StochasticRelaxation::activeState().sourceYmp < epsilon ) {
        System::err.printf("No source importance!!\n");
        return;
    }

    StochasticRelaxation::activeState().radianceDriven = false; // Temporary switch it off
    ElementHierarchyState::activeState().do_h_meshing = false;
    ElementHierarchyState::activeState().clustering = NO_CLUSTERING;
    StochasticRelaxation::activeState().weightedSampling = false;

    stchRelaRadPrinIncrRadnStat();
    while ( true ) {
        // Choose nr of rays so that power carried by each ray is the same, and
        // proportional to the number of basis functions in the rad. approx. */
        double unShotFraction = StochasticRelaxation::activeState().unShotYmp / StochasticRelaxation::activeState().sourceYmp;
        long numberOfRays = stchsRelaxRadRndRnd(
                ((double)(unShotFraction)) * ((double)(StochasticRelaxation::activeState().initialNumberOfRays)));
        if ( unShotFraction < 0.01 ) {
            break;
        }

        stepNumber++;
        System::err.printf("Incremental importance propagation step %ld: %.3f%% un-shot importance left.\n",
                stepNumber, 100.0 * unShotFraction);

        StochasticJacobi::doStochasticJacobiIteration(
            sceneQuery,
            sceneWorldSceneQueryWorkspace,
            numberOfRays,
            NULL,
            stchsRelaxRadElemUnShotImp,
            stchsRelaxRadElemIncrImp,
            scenePatches,
            renderOptions,
            epsilon);

        Mcrad::mntCarloRadUpdCpuSecs();
        stchsRelaxRadPrintIncrmImpStats();
    }

    StochasticRelaxation::activeState().radianceDriven = radiance_driven; // Switch on again
    ElementHierarchyState::activeState().do_h_meshing = do_h_meshing;
    ElementHierarchyState::activeState().clustering = clustering;
    StochasticRelaxation::activeState().weightedSampling = weighted_sampling;
}

ColorRgbMutable *
StochasticJacobiRadianceMethod::stchsRelaxRadElemRadn(const StochasticRadiosityElement *elem) {
    return elem->getRadiance();
}

void
StochasticJacobiRadianceMethod::stchsRelaxRadElemUpdRadn(StochasticRadiosityElement *elem, double w) {
    double k = ((double)(StochasticRelaxation::activeState().prevTracedRays)) / ((double)(StochasticRelaxation::activeState().tracedRays > 0
                   ? StochasticRelaxation::activeState().tracedRays
                   : 1));

    if ( !StochasticRelaxation::activeState().naiveMerging ) {
        double quality = stchsRelaxRadQualFactor(elem, w, Numeric::EPSILON);
        if ( elem->quality < VSDK::EPSILON ) {
            // Solution of this iteration takes over
            k = 0.0;
        } else if ( quality < VSDK::EPSILON ) {
            // Keep result of previous iterations
            k = 1.0;
        } else if ( elem->quality + quality > VSDK::EPSILON ) {
            k = elem->quality / (elem->quality + quality);
        } else {
            // Quality of new solution is so high that it must take over
            k = 0.0;
        }
        elem->quality += ((double)(quality)); // Add quality
    }

    // Subtract source radiosity
    elem->getRadiance()[0].subtract(elem->getRadiance()[0], elem->sourceRad);

    // Combine with previous results
    Coefficientsmcrad::stchsRadScaleCoeff(((double)(k)), elem->getRadiance(), elem->basis);
    Coefficientsmcrad::stchsRadScaleCoeff((1.0 - ((double)(k))), elem->getReceivedRadiance(), elem->basis);
    Coefficientsmcrad::stchsRadAddCoeff(elem->getRadiance(), elem->getReceivedRadiance(), elem->basis);

    // Re-add source radiosity
    elem->getRadiance()[0].add(elem->getRadiance()[0], elem->sourceRad);

    // Clear un-shot and received radiance
    Coefficientsmcrad::stchsRadClearCoeff(elem->getUnShotRadiance(), elem->basis);
    Coefficientsmcrad::stchsRadClearCoeff(elem->getReceivedRadiance(), elem->basis);
}

void
StochasticJacobiRadianceMethod::stchsRelaxRadPrintRegStats() {
    System::err.printf("%g secs., radiance rays = %ld (%ld not to background), un-shot flux = ",
            StochasticRelaxation::activeState().cpuSeconds, StochasticRelaxation::activeState().tracedRays, StochasticRelaxation::activeState().tracedRays - StochasticRelaxation::activeState().numberOfMisses);
    System::err.printf(", total flux = ");
    System::err.printf("(%g, %g, %g)",
        StochasticRelaxation::activeState().totalFlux.getR(),
        StochasticRelaxation::activeState().totalFlux.getG(),
        StochasticRelaxation::activeState().totalFlux.getB());
    if ( StochasticRelaxation::activeState().importanceDriven ) {
        System::err.printf("\ntotal importance rays = %ld, total importance = %g, total area = %g",
                StochasticRelaxation::activeState().importanceTracedRays, StochasticRelaxation::activeState().totalYmp, StochasticRelaxation::activeState().getSceneRadiometry().getTotalArea());
    }
    System::err.printf("\n");
}

void
StochasticJacobiRadianceMethod::stchsRelaxRadDRegRadnItrtn(
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneWorldSceneQueryWorkspace,
    const ArrayList<Patch *> *scenePatches,
    RenderOptions *renderOptions,
    double epsilon)
{
    System::err.printf("Regular radiance iteration %d:\n", StochasticRelaxation::activeState().currentIteration);
    StochasticJacobi::doStochasticJacobiIteration(
        sceneQuery,
        sceneWorldSceneQueryWorkspace,
        StochasticRelaxation::activeState().raysPerIteration,
        stchsRelaxRadElemRadn,
        NULL,
        stchsRelaxRadElemUpdRadn,
        scenePatches,
        renderOptions,
        epsilon);

    Mcrad::mntCarloRadUpdCpuSecs();
    stchsRelaxRadPrintRegStats();
}

double
StochasticJacobiRadianceMethod::stchsRelaxRadElemImp(const StochasticRadiosityElement *elem) {
    return elem->importance;
}

void
StochasticJacobiRadianceMethod::stchsRelaxRadElemUpdImp(StochasticRadiosityElement *elem, double /*w*/) {
    double k = ((double)(StochasticRelaxation::activeState().prevImportanceTracedRays)) / ((double)(StochasticRelaxation::activeState().importanceTracedRays));

    elem->importance = ((double)(k * (elem->importance - elem->sourceImportance) + (1.0 - k) * elem->receivedImportance + elem->
                                          sourceImportance));
    elem->unShotImportance = elem->receivedImportance = 0.0;
}

void
StochasticJacobiRadianceMethod::stchsRelaxRadDRegImpItrtn(
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneWorldSceneQueryWorkspace,
    const ArrayList<Patch *> *scenePatches,
    RenderOptions *renderOptions,
    double epsilon)
{
    long numberOfRays;
    int doHierarchicMeshing = ElementHierarchyState::activeState().do_h_meshing;
    HierarchyClusteringMode clustering = ElementHierarchyState::activeState().clustering;
    int weighted_sampling = StochasticRelaxation::activeState().weightedSampling;
    ElementHierarchyState::activeState().do_h_meshing = false;
    ElementHierarchyState::activeState().clustering = NO_CLUSTERING;
    StochasticRelaxation::activeState().weightedSampling = false;

    numberOfRays = StochasticRelaxation::activeState().importanceRaysPerIteration;
    System::err.printf("Regular importance iteration %d:\n", StochasticRelaxation::activeState().currentIteration);

    StochasticJacobi::doStochasticJacobiIteration(
        sceneQuery,
        sceneWorldSceneQueryWorkspace,
        numberOfRays,
        NULL,
        stchsRelaxRadElemImp,
        stchsRelaxRadElemUpdImp,
        scenePatches,
        renderOptions,
        epsilon);

    Mcrad::mntCarloRadUpdCpuSecs();
    stchsRelaxRadPrintRegStats();

    ElementHierarchyState::activeState().do_h_meshing = doHierarchicMeshing;
    ElementHierarchyState::activeState().clustering = clustering;
    StochasticRelaxation::activeState().weightedSampling = weighted_sampling;
}

/**
Resets to zero all kind of things that should be reset to zero after a first
iteration of which the result only is to be used as the input of subsequent
iterations. Basically, everything that needs to be divided by the number of
rays except radiosity and importance needs to be reset to zero. This is
required for some of the experimental stuff to work
*/
void
StochasticJacobiRadianceMethod::stchsRelaxRadElemDscrdIncrm(Element *element) {
    StochasticRadiosityElement *stochasticRadiosityElement = ((StochasticRadiosityElement *)(element));

    if ( stochasticRadiosityElement == NULL ) {
        return;
    }

    stochasticRadiosityElement->quality = 0.0;
    stochasticRadiosityElement->traverseAllChildren(stchsRelaxRadElemDscrdIncrm);
}

void
StochasticJacobiRadianceMethod::stchsRelaxRadDscrdIncrm() {
    StochasticRelaxation::activeState().tracedRays = StochasticRelaxation::activeState().prevTracedRays = 0;

    stchsRelaxRadElemDscrdIncrm(ElementHierarchyState::activeState().topCluster);
}

bool
StochasticJacobiRadianceMethod::doStep(Scene *scene, RenderOptions *renderOptions, double epsilon) {
    StochasticRelaxation::setActiveState(stochasticRelaxationState);
    ElementHierarchyState::setActiveState(elementHierarchyState);
    StochasticRadiosityBasisState::setActiveState(stochasticRadiosityBasisState);
    Mcrad::monteCarloRadiosityPreStep(scene, renderOptions, epsilon);

    // Do some real work now
    if ( StochasticRelaxation::activeState().currentIteration == 1 ) {
        if ( StochasticRelaxation::activeState().doNonDiffuseFirstShot ) {
            Nondiff::doNonDiffuseFirstShot(scene, this, renderOptions, epsilon);
        }
        int initial_nr_of_rays = ((int)(StochasticRelaxation::activeState().tracedRays));

        if ( StochasticRelaxation::activeState().importanceDriven ) {
            if ( !StochasticRelaxation::activeState().incrementalUsesImportance ) {
                Logger::reportMessage("StochasticJacobiRadianceMethod", Logger::WARNING, "", "Importance is only used from the second iteration on ...");
            } else if ( StochasticRelaxation::activeState().importanceUpdated ) {
                    StochasticRelaxation::activeState().importanceUpdated = false;

                    // Propagate importance changes
                    stchsRelaxRadDIncrmImpItrtn(scene->getSceneQuery(), scene->getSceneQueryWorkspace(), scene->patchList, renderOptions, epsilon);
                    if ( StochasticRelaxation::activeState().importanceUpdatedFromScratch ) {
                        StochasticRelaxation::activeState().importanceRaysPerIteration = StochasticRelaxation::activeState().importanceTracedRays;
                    }
                }
        }
        stchsRelaxRadDIncrmRadnItrtn(scene, this, renderOptions, epsilon);

        // Subsequent regular iterations will take as many rays as in the whole
        // sequence of incremental iteration steps
        StochasticRelaxation::activeState().raysPerIteration = StochasticRelaxation::activeState().tracedRays - initial_nr_of_rays;

        if ( StochasticRelaxation::activeState().discardIncremental ) {
            stchsRelaxRadDscrdIncrm();
        }
    } else {
        if ( StochasticRelaxation::activeState().importanceDriven ) {
            if ( StochasticRelaxation::activeState().importanceUpdated ) {
                StochasticRelaxation::activeState().importanceUpdated = false;

                // Propagate importance changes
                stchsRelaxRadDIncrmImpItrtn(scene->getSceneQuery(), scene->getSceneQueryWorkspace(), scene->patchList, renderOptions, epsilon);
                if ( StochasticRelaxation::activeState().importanceUpdatedFromScratch ) {
                    StochasticRelaxation::activeState().importanceRaysPerIteration = StochasticRelaxation::activeState().importanceTracedRays;
                }
            } else {
                stchsRelaxRadDRegImpItrtn(scene->getSceneQuery(), scene->getSceneQueryWorkspace(), scene->patchList, renderOptions, epsilon);
            }
        }
        stchsRelaxRadDRegRadnItrtn(scene->getSceneQuery(), scene->getSceneQueryWorkspace(), scene->patchList, renderOptions, epsilon);
    }

    stchsRelaxRadRecompDispClrs(scene->patchList, scene->getFaceColors());

    System::err.printf("%s\n", getStats());

    return false; // Always continue computing (never fully converged)
}
#endif
