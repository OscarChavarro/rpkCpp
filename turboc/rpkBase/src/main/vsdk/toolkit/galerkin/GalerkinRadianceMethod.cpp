#include <cstdio>
/**
Galerkin radiosity, with the following variants:
- With or without hierarchical refinement
- With or without clusters
- With Jacobi, Gauss-Seidel or South well iterations
- With potential-driven or not
*/

#include <stdarg.h>
#include <string.h>

#include "java/lang/Double.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "java/util/ArrayList.txx"
#include <stdio.h>
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/common/logging/LoggerFormat.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMap.h"
#include "vsdk/toolkit/galerkin/GalerkinBasis.h"
#include "vsdk/toolkit/galerkin/GalerkinRadianceMethod.h"
#include "vsdk/toolkit/galerkin/processing/ClusterCreationStrategy.h"
#include "vsdk/toolkit/galerkin/processing/GatheringClusteredStrategy.h"
#include "vsdk/toolkit/galerkin/processing/GatheringSimpleStrategy.h"
#include "vsdk/toolkit/galerkin/processing/ScratchVisibilityStrategy.h"
#include "vsdk/toolkit/galerkin/processing/ShootingStrategy.h"

#ifndef va_copy
#if defined(__va_copy)
#define va_copy(dst, src) __va_copy((dst), (src))
#else
#define va_copy(dst, src) ((dst) = (src))
#endif
#endif

GalerkinState GalerkinRadianceMethod::galerkinState;

String
GalerkinRadianceMethod::formatToString(const char *format, va_list arguments) {
    if ( format == NULL ) {
        return String();
    }

    char localBuffer[256];
    va_list argumentsCopy;
    va_copy(argumentsCopy, arguments);
    const int required = vsnprintf(localBuffer, ((int)(sizeof(localBuffer))), format, argumentsCopy);
    va_end(argumentsCopy);

    if ( required < 0 ) {
        return String();
    }
    if ( required < ((int)(sizeof(localBuffer))) ) {
        return String(localBuffer);
    }

    char *dynamicBuffer = new char[required + 1];
    va_copy(argumentsCopy, arguments);
    vsnprintf(dynamicBuffer, required + 1, format, argumentsCopy);
    va_end(argumentsCopy);

    String result(dynamicBuffer);
    delete[] dynamicBuffer;
    return result;
}

void
GalerkinRadianceMethod::appendStatsText(char *buffer, int *offset, const char *format, ...) {
    if ( *offset >= STRING_LENGTH - 1 ) {
        return;
    }

    va_list arguments;
    va_start(arguments, format);
    String text = GalerkinRadianceMethod::formatToString(format, arguments);
    va_end(arguments);

    const int written = text.length();
    if ( written <= 0 ) {
        return;
    }

    const int available = STRING_LENGTH - *offset - 1;
    const int copied = (written > available) ? available : written;
    if ( copied > 0 ) {
        memcpy(&buffer[*offset], text.c_str(), ((size_t)(copied)));
        *offset += copied;
        buffer[*offset] = '\0';
    }
}

void
GalerkinRadianceMethod::freeMemory() {
    ScratchVisibilityStrategy::scratchTerminate(&GalerkinRadianceMethod::galerkinState);
}

GalerkinRadianceMethod::GalerkinRadianceMethod() {
    className = GALERKIN;
    gatheringStrategy = NULL;
}

GalerkinRadianceMethod::~GalerkinRadianceMethod() {
    if ( galerkinState.topCluster != NULL ) {
        galerkinState.topCluster = NULL;
    }
    if ( gatheringStrategy != NULL ) {
        delete gatheringStrategy;
        gatheringStrategy = NULL;
    }
}

/**
For counting how much CPU time was used for the computations
*/
void
GalerkinRadianceMethod::updateCpuSecs() {
    const long long t = System::nanoTime();
    galerkinState.cpuSeconds += ((double)(((double)(t - galerkinState.lastClock)) / 1000000000.0));
    galerkinState.lastClock = t;
}

void
GalerkinRadianceMethod::patchInit(Patch *patch, const DirectPotentialTable *directPotentials, FaceColorTable *faceColors) {
    if ( galerkinState.useConstantRadiance ) {
        // See Neumann et-al, "The Constant Radiosity Step", Euro-graphics Rendering Workshop
        // '95, Dublin, Ireland, June 1995, p 336-344
        if ( galerkinState.galerkinIterationMethod == SOUTH_WELL ) {
            galerkinState.topLevelElement(patch)->getUnShotRadiance()[0].subtract(galerkinGetRadiance(patch), galerkinState.constantRadiance);
        }
    } else {
        galerkinSetRadiance(patch, galerkinState.topLevelElement(patch)->getEd());
        if ( galerkinState.galerkinIterationMethod == SOUTH_WELL ) {
            galerkinState.topLevelElement(patch)->getUnShotRadiance()[0] = galerkinGetRadiance(patch);
        }
    }

    if ( galerkinState.importanceDriven ) {
        switch ( galerkinState.galerkinIterationMethod ) {
            case GAUSS_SEIDEL:
            case JACOBI:
                galerkinSetPotential(patch, directPotentials->get(patch->getFaceIndex()));
                break;
            case SOUTH_WELL:
                galerkinSetPotential(patch, directPotentials->get(patch->getFaceIndex()));
                galerkinSetUnShotPotential(patch, directPotentials->get(patch->getFaceIndex()));
                break;
            default:
                Logger::reportMessage("GalerkinRadianceMethod", Logger::FATAL_ERROR, "patchInit", "Invalid iteration method");
        }
    }

    recomputePatchColor(patch, faceColors);
}

/**
Recomputes the color of a patch using ambient radiance term, ... if requested for
*/
void
GalerkinRadianceMethod::recomputePatchColor(Patch *patch, FaceColorTable *faceColors) {
    ColorRgbMutable reflectivity = galerkinState.topLevelElement(patch)->getRd();
    ColorRgbMutable radVis;

    // Compute the patches color based on its radiance + ambient radiance if desired
    if ( galerkinState.useAmbientRadiance ) {
        radVis.scalarProduct(reflectivity, galerkinState.ambientRadiance);
        radVis.add(radVis, galerkinGetRadiance(patch));
        const ColorRgb patchColor = ToneMap::radianceToRgb(ColorRgb(radVis), *galerkinState.toneMapOptions);
        faceColors->set(patch->getFaceIndex(), patchColor);
    } else {
        const ColorRgb patchColor = ToneMap::radianceToRgb(ColorRgb(galerkinGetRadiance(patch)), *galerkinState.toneMapOptions);
        faceColors->set(patch->getFaceIndex(), patchColor);
    }
    patch->computeVertexColors(faceColors);
}

const char *
GalerkinRadianceMethod::getRadianceMethodName() const  {
    return "Galerkin";
}

void
GalerkinRadianceMethod::setStrategy() {
    if ( galerkinState.clustered ) {
        gatheringStrategy = new GatheringClusteredStrategy();
    } else {
        gatheringStrategy = new GatheringSimpleStrategy();
    }
}

void
GalerkinRadianceMethod::parseOptions(int * /*argc*/, char ** /*argv*/) {
}

void
GalerkinRadianceMethod::initialize(Scene *scene, ToneMappingContext *toneMapOptions) {
    galerkinState.setRadianceElements(scene->getRadianceElements());
    galerkinState.setSceneRadiometry(&scene->getRadiometry());
    galerkinState.setDirectPotentials(scene->getDirectPotentials());
    galerkinState.toneMapOptions = toneMapOptions;
    if ( galerkinState.toneMapOptions == NULL ) {
        Logger::reportMessage("GalerkinRadianceMethod", Logger::FATAL_ERROR, "GalerkinRadianceMethod::initialize", "Tone mapping context not provided");
    }

    galerkinState.iterationNumber = 0;
    galerkinState.cpuSeconds = 0.0;

    GalerkinElement::initializeBasis();
    galerkinState.prepareLinks();

    galerkinState.constantRadiance = ColorRgbMutable(scene->getRadiometry().getEstimatedAverageRadiance().getR(), scene->getRadiometry().getEstimatedAverageRadiance().getG(), scene->getRadiometry().getEstimatedAverageRadiance().getB());
    if ( galerkinState.useConstantRadiance ) {
        galerkinState.ambientRadiance = ColorRgbMutable(0.0, 0.0, 0.0);
    } else {
        galerkinState.ambientRadiance = ColorRgbMutable(scene->getRadiometry().getEstimatedAverageRadiance().getR(), scene->getRadiometry().getEstimatedAverageRadiance().getG(), scene->getRadiometry().getEstimatedAverageRadiance().getB());
    }

    for ( int i = 0; scene->patchList != NULL && i < scene->patchList->size(); i++ ) {
        patchInit(scene->patchList->get(i), scene->getDirectPotentials(), scene->getFaceColors());
    }

    galerkinState.topCluster = ClusterCreationStrategy::createClusterHierarchy(
        scene->clusteredRootGeometry, &galerkinState);

    // Create a scratch software renderer for various operations on clusters
    if ( galerkinState.clusteringStrategy == Z_VISIBILITY ) {
        ScratchVisibilityStrategy::scratchInit(&galerkinState);
    }
}

bool
GalerkinRadianceMethod::doStep(Scene *scene, RenderOptions *renderOptions, double epsilon) {
    if ( galerkinState.iterationNumber < 0 ) {
        Logger::reportMessage("GalerkinRadianceMethod", Logger::ERROR, "doGalerkinOneStep", "method not initialized");
        return true; // Done, don't continue!
    }

    galerkinState.iterationNumber++;
    galerkinState.lastClock = System::nanoTime();

    // And now the real work
    int done = 1;

    switch ( galerkinState.galerkinIterationMethod ) {
        case JACOBI:
        case GAUSS_SEIDEL:
            done = gatheringStrategy->doGatheringIteration(scene, &galerkinState, renderOptions, epsilon);
            break;
        case SOUTH_WELL:
            done = ShootingStrategy::doShootingStep(scene, &galerkinState, renderOptions, epsilon);
            break;
        default:
            Logger::reportMessage("GalerkinRadianceMethod", Logger::FATAL_ERROR, "doGalerkinOneStep", LoggerFormat::format("Invalid iteration method %d\n", galerkinState.galerkinIterationMethod));
    }

    updateCpuSecs();

    return done;
}

/**
Disposes of the cluster hierarchy
*/
void
GalerkinRadianceMethod::galerkinDestroyClusterHierarchy(GalerkinElement *clusterElement) {
    if ( !clusterElement || !clusterElement->isCluster() ) {
        return;
    }

    for ( int i = 0; clusterElement->getIrregularSubElements() != NULL && i < clusterElement->getIrregularSubElements()->size(); i++ ) {
        GalerkinRadianceMethod::galerkinDestroyClusterHierarchy(((GalerkinElement *)(clusterElement->getIrregularSubElements()->get(i))));
    }
    delete clusterElement;
}

void
GalerkinRadianceMethod::terminate(ArrayList<Patch *> */*scenePatches*/) {
    if ( galerkinState.clusteringStrategy == Z_VISIBILITY ) {
        ScratchVisibilityStrategy::scratchTerminate(&galerkinState);
    }
    if ( galerkinState.topCluster != NULL ) {
        // Deletes the whole hierarchy, the top cluster included
        GalerkinRadianceMethod::galerkinDestroyClusterHierarchy(galerkinState.topCluster);
        galerkinState.topCluster = NULL;
    }
}

ColorRgbMutable
GalerkinRadianceMethod::computePatchRadiance(const Patch *patch, double u, double v) const
{
    const GalerkinElement *leaf;
    ColorRgbMutable rad;

    if ( patch->jacobian ) {
        patch->biLinearToUniform(&u, &v);
    }

    GalerkinElement *topLevelElement = GalerkinElement::fromPatch(&galerkinState, patch);
    leaf = topLevelElement->regularLeafAtPoint(&u, &v);

    rad = GalerkinBasis::radianceAtPoint(leaf, leaf->getRadiance(), u, v);

    if ( galerkinState.useAmbientRadiance ) {
        // Add ambient radiance
        ColorRgbMutable reflectivity = galerkinState.topLevelElement(patch)->getRd();
        ColorRgbMutable ambientRadiance;
        ambientRadiance.scalarProduct(reflectivity, galerkinState.ambientRadiance);
        rad.add(rad, ambientRadiance);
    }

    return rad;
}

ColorRgbMutable
GalerkinRadianceMethod::getRadiance(
    Camera * /*camera*/,
    const Patch *patch,
    double u,
    double v,
    Vector3Dd /*dir*/,
    const RenderOptions * /*renderOptions*/,
    double /*epsilon*/) const
{
    return computePatchRadiance(patch, u, v);
}

/**
Radiance data for a Patch is a surface element
*/
Element *
GalerkinRadianceMethod::createPatchData(Patch *patch) {
    return new GalerkinElement(patch, &galerkinState);
}

void
GalerkinRadianceMethod::destroyPatchData(Patch *patch) {
    if ( patch == NULL ) {
        return;
    }
    // Elements are bound once the method has been initialized
    if ( galerkinState.getRadianceElements() != NULL ) {
        delete galerkinState.getRadianceElements()->get(patch->getFaceIndex());
    }
}

char *
GalerkinRadianceMethod::getStats() const {
    static char stats[STRING_LENGTH] = {0};

    for ( int i = 0 ; i < STRING_LENGTH; i++ ) {
        stats[i] = '\0';
    }

    int statsOffset = 0;

    const SceneRadiometry radiometry =
        galerkinState.getSceneRadiometry() != NULL ? *galerkinState.getSceneRadiometry() : SceneRadiometry();
    appendStatsText(stats, &statsOffset, "Galerkin Radiosity Statistics:\n\n");
    appendStatsText(stats, &statsOffset, "Iteration: %d\n\n", galerkinState.iterationNumber);
    appendStatsText(stats, &statsOffset, "Nr. elements: %d\n", GalerkinElement::getNumberOfElements());
    appendStatsText(stats, &statsOffset, "clusters: %d\n", GalerkinElement::getNumberOfClusters());
    appendStatsText(stats, &statsOffset, "surface elements: %d\n\n", GalerkinElement::getNumberOfSurfaceElements());
    appendStatsText(stats, &statsOffset, "Nr. interactions: %d\n", Interaction::getNumberOfInteractions());
    appendStatsText(stats, &statsOffset, "cluster to cluster: %d\n", Interaction::getNumOClustTClustInters());
    appendStatsText(stats, &statsOffset, "cluster to surface: %d\n", Interaction::getNumOClustTSurfInters());
    appendStatsText(stats, &statsOffset, "surface to cluster: %d\n", Interaction::getNumOSurfTClustInters());
    appendStatsText(stats, &statsOffset, "surface to surface: %d\n", Interaction::getNumOSurfTSurfInters());
    appendStatsText(stats, &statsOffset, "shadow hits: %lld\n", galerkinState.getShadowStatistics()->getShadowRays());
    appendStatsText(stats, &statsOffset, "shadow hits cached: %lld\n", galerkinState.getShadowStatistics()->getShadowCacheHits());
    appendStatsText(stats, &statsOffset, "CPU time: %g secs.\n", galerkinState.cpuSeconds);
    appendStatsText(stats, &statsOffset, "Minimum element area: %g m^2\n", radiometry.getTotalArea() * ((double)(galerkinState.relMinElemArea)));
    appendStatsText(stats, &statsOffset, "Link error threshold: %g %s\n\n",
         (galerkinState.errorNorm == RADIANCE_ERROR ?
                   M_PI * (galerkinState.relLinkErrorThreshold *
                           galerkinState.toneMapOptions->getColorSpace().spectrumLuminance(radiometry.getMaxSelfEmittedRadiance().getR(), radiometry.getMaxSelfEmittedRadiance().getG(), radiometry.getMaxSelfEmittedRadiance().getB())) :
                   galerkinState.relLinkErrorThreshold *
                   galerkinState.toneMapOptions->getColorSpace().spectrumLuminance(radiometry.getMaxSelfEmittedPower().getR(), radiometry.getMaxSelfEmittedPower().getG(), radiometry.getMaxSelfEmittedPower().getB())),
         (galerkinState.errorNorm == RADIANCE_ERROR ? "lux" : "lumen"));

    return stats;
}
