#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "java/lang/Double.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMap.h"
#include "vsdk/toolkit/galerkin/GalerkinRadianceMethod.h"
#include "vsdk/toolkit/galerkin/GalerkinSceneTables.h"
#include "vsdk/toolkit/render/Potential.h"

#ifndef va_copy
#if defined(__va_copy)
#define va_copy(dst, src) __va_copy((dst), (src))
#else
#define va_copy(dst, src) ((dst) = (src))
#endif
#endif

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

GalerkinRadianceMethod::GalerkinRadianceMethod():
    faces(),
    geometries(),
    directPotentials(),
    visibility(NULL),
    toneMapOptions(NULL),
    solver()
{
    className = GALERKIN;
    solver.setFaces(&faces);
}

GalerkinRadianceMethod::~GalerkinRadianceMethod() {
    deleteVisibility();
}

GalerkinSolver &
GalerkinRadianceMethod::getSolver() {
    return solver;
}

const GalerkinSolver &
GalerkinRadianceMethod::getSolver() const {
    return solver;
}

/**
Copies the inputs of the solve that the scene keeps up to date: its radiometry
and the direct potentials of its faces
*/
void
GalerkinRadianceMethod::copyInputs(const Scene *scene) {
    solver.setRadiometry(GalerkinSceneTables::radiometry(scene));
    const DirectPotentialTable *sceneDirectPotentials = scene->getDirectPotentials();
    const int numberOfFaces = sceneDirectPotentials != NULL ? sceneDirectPotentials->getNumberOfFaces() : 0;
    directPotentials.setNumberOfFaces(numberOfFaces);
    for ( int i = 0; i < numberOfFaces; i++ ) {
        directPotentials.set(i, sceneDirectPotentials->get(i));
    }
    if ( sceneDirectPotentials != NULL ) {
        directPotentials.setMaximums(sceneDirectPotentials->getMaximumPotential(), sceneDirectPotentials->getMaximumImportance());
    } else {
        directPotentials.setMaximums(0.0, 0.0);
    }
    solver.setDirectPotentials(&directPotentials);
}

void
GalerkinRadianceMethod::deleteVisibility() {
    solver.setVisibility(NULL, NULL);
    delete visibility;
    visibility = NULL;
}

/**
Recomputes the color of a patch from its radiance (with the ambient radiance
when the option is on)
*/
void
GalerkinRadianceMethod::recomputePatchColor(const Scene *scene, const int patch) const {
    FaceColorTable *faceColors = scene->getFaceColors();
    faceColors->set(patch, ToneMap::radianceToRgb(solver.getDisplayRadiance(patch), *toneMapOptions));
    scene->getFace(patch)->computeVertexColors(faceColors);
}

const char *
GalerkinRadianceMethod::getRadianceMethodName() const  {
    return "Galerkin";
}

/**
Fills the geometry table of the solve from the cluster hierarchy and the
geometries of the scene
*/
void
GalerkinRadianceMethod::buildGeometryTable(const Scene *scene) {
    geometries.clear();
    geometries.setClusterRoot(
        scene->clusteredRootGeometry != NULL ? GalerkinSceneTables::addGeometryNode(&geometries, scene->clusteredRootGeometry) : -1);
    for ( int i = 0; scene->geometryList != NULL && i < scene->geometryList->size(); i++ ) {
        geometries.addToSceneWorld(GalerkinSceneTables::addGeometryNode(&geometries, scene->geometryList->get(i)));
    }
    solver.setGeometries(&geometries);
}

void
GalerkinRadianceMethod::initialize(Scene *scene, ToneMappingContext *inToneMapOptions) {
    toneMapOptions = inToneMapOptions;
    deleteVisibility();
    visibility = new GalerkinSceneVisibility(scene);
    solver.setVisibility(visibility, GalerkinSceneVisibility::newSceneWorkspace());
    copyInputs(scene);
    if ( toneMapOptions == NULL ) {
        Logger::reportMessage("GalerkinRadianceMethod", Logger::FATAL_ERROR, "GalerkinRadianceMethod::initialize", "Tone mapping context not provided");
    }

    buildGeometryTable(scene);
    solver.initialize();

    for ( int i = 0; i < faces.getNumberOfOrderedFaces(); i++ ) {
        recomputePatchColor(scene, faces.getFaceInOrder(i));
    }
}

bool
GalerkinRadianceMethod::doStep(Scene *scene, bool backfaceCulling, double epsilon) {
    if ( solver.getIterationNumber() < 0 ) {
        return solver.doStep(FALSE, epsilon) ? true : false; // Reports the solver is not initialized
    }

    // Input: the direct potentials of the faces, recomputed for the first
    // iteration and after each change of the camera of an importance-driven
    // solve, and the radiometry of the scene
    const bool directPotentialsUpdated = solver.getState()->getImportanceDriven()
        && ( solver.getIterationNumber() < 1 || scene->isCameraChanged() );
    if ( directPotentialsUpdated ) {
        Potential::updateDirectPotential(scene, backfaceCulling, epsilon);
        scene->acceptCameraChange();
    }
    copyInputs(scene);

    const bool done = solver.doStep(directPotentialsUpdated ? TRUE : FALSE, epsilon) ? true : false;

    // Output: the colors of the faces, from the radiance of the solution
    if ( solver.isRadianceChanged() ) {
        for ( int i = 0; i < faces.getNumberOfOrderedFaces(); i++ ) {
            recomputePatchColor(scene, faces.getFaceInOrder(i));
        }
        solver.acknowledgeRadianceChange();
    }
    return done;
}

void
GalerkinRadianceMethod::terminate(ArrayList<Patch *> */*scenePatches*/) {
    solver.terminate();
    faces.clear();
    geometries.clear();
    deleteVisibility();
}

ColorRgb
GalerkinRadianceMethod::getRadiance(
    const CameraRaySampler * /*camera*/,
    const Patch *patch,
    double u,
    double v,
    Vector3Dd /*dir*/,
    bool /*smoothShading*/,
    double /*epsilon*/) const
{
    return solver.radianceAt(patch->getFaceIndex(), u, v);
}

/**
Adds the face of the patch to the face table of the solve (its geometry, its
diffuse reflectance and emittance, whether it is a light source and its
twin) and creates its top-level element. The elements are the solver's own:
nothing is bound in the scene's RadianceElementTable
*/
RpkElement *
GalerkinRadianceMethod::createPatchData(Patch *patch) {
    GalerkinSceneTables::addFace(&faces, patch);
    solver.setFaces(&faces);
    solver.createTopLevelElement(patch->getFaceIndex());
    return NULL;
}

void
GalerkinRadianceMethod::destroyPatchData(Patch *patch) {
    if ( patch != NULL ) {
        solver.destroyTopLevelElement(patch->getFaceIndex());
    }
}

char *
GalerkinRadianceMethod::getStats() const {
    static char stats[STRING_LENGTH] = {0};
    int i;

    for ( i = 0 ; i < STRING_LENGTH; i++ ) {
        stats[i] = '\0';
    }

    int statsOffset = 0;

    const GalerkinState &galerkinState = *solver.getState();
    const GalerkinRadiometry &radiometry = galerkinState.getRadiometry();
    appendStatsText(stats, &statsOffset, "Galerkin Radiosity Statistics:\n\n");
    appendStatsText(stats, &statsOffset, "Iteration: %d\n\n", galerkinState.getIterationNumber());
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
    appendStatsText(stats, &statsOffset, "CPU time: %g secs.\n", galerkinState.getCpuSeconds());
    appendStatsText(stats, &statsOffset, "Minimum element area: %g m^2\n", radiometry.getTotalArea() * ((double)(galerkinState.getRelMinElemArea())));
    appendStatsText(stats, &statsOffset, "Link error threshold: %g %s\n\n",
         (galerkinState.getErrorNorm() == RADIANCE_ERROR ?
                   M_PI * (galerkinState.getRelLinkErrorThreshold() *
                           toneMapOptions->getColorSpace().spectrumLuminance(radiometry.getMaxSelfEmittedRadiance().getR(), radiometry.getMaxSelfEmittedRadiance().getG(), radiometry.getMaxSelfEmittedRadiance().getB())) :
                   galerkinState.getRelLinkErrorThreshold() *
                   toneMapOptions->getColorSpace().spectrumLuminance(radiometry.getMaxSelfEmittedPower().getR(), radiometry.getMaxSelfEmittedPower().getG(), radiometry.getMaxSelfEmittedPower().getB())),
         (galerkinState.getErrorNorm() == RADIANCE_ERROR ? "lux" : "lumen"));

    return stats;
}
