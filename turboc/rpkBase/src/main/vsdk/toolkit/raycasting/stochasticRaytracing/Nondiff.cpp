/**
Non diffuse first shot
*/

#include <stdlib.h>

#include "java/lang/Math.h"
#include "java/lang/System.h"

#ifdef RAYTRACING_ENABLED

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/elements/PatchRadiometry.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/LightSourceTable.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/Localline.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/McradP.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/Nondiff.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRelaxation.h"
#include "vsdk/toolkit/environment/material/ScatteringComponent.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/pseudoRandomNumberGeneration/Rand48.h"

LightSourceTable *Nondiff::lights = NULL;
int Nondiff::numberOfLights = 0;
int Nondiff::numberOfSamples = 0;
double Nondiff::totalFlux = 0.0;

void
Nondiff::makeLightSourceTable(const ArrayList<Patch *> *scenePatches, const ArrayList<Patch *> *lightPatches) {
    totalFlux = 0.0;
    numberOfLights = lightPatches != NULL ? ((int)(lightPatches->size())) : 0;
    lights = new LightSourceTable[numberOfLights];

    for ( int i = 0; lightPatches != NULL && i < lightPatches->size(); i++ ) {
        Patch *light = lightPatches->get(i);
        ColorRgb emittedRadiance = PatchRadiometry::averageEmittance(light, ScatteringComponent::ALL);
        double flux = M_PI * light->getArea() * (Math::abs(emittedRadiance.getR()) + Math::abs(emittedRadiance.getG()) + Math::abs(emittedRadiance.getB()));
        totalFlux += flux;
        lights[i] = LightSourceTable(light, flux);
    }

    for ( int i = 0; scenePatches != NULL && i < scenePatches->size(); i++ ) {
        const Patch *patch = scenePatches->get(i);
        Coefficientsmcrad::stchsRadClearCoeff(McradP::getTopLevelPatchRad(patch), McradP::getTopLevelPatchBasis(patch));
        Coefficientsmcrad::stchsRadClearCoeff(McradP::getTopLevelPatchUnShotRad(patch), McradP::getTopLevelPatchBasis(patch));
        Coefficientsmcrad::stchsRadClearCoeff(McradP::getTopLevelPatchReceivedRad(patch), McradP::getTopLevelPatchBasis(patch));
        McradP::topLvlStochRadElem(patch)->sourceRad = ColorRgb(0.0, 0.0, 0.0);
    }
}

void
Nondiff::nextLightSample(const Patch *patch, double *zeta) {
    double xi[4];
    const Sample4d &sampler4D = StochasticRelaxation::activeState().getSampler4D();
    sampler4D.sample4D(((unsigned long)(McradP::topLvlStochRadElem(patch)->rayIndex)), xi);
    McradP::topLvlStochRadElem(patch)->rayIndex++;
    if ( patch->getNumberOfVertices() == 3 ) {
        double u = xi[0];
        double v = xi[1];
        sampler4D.foldSample(&u, &v);
        zeta[0] = u;
        zeta[1] = v;
    } else {
        zeta[0] = xi[0];
        zeta[1] = xi[1];
    }
    zeta[2] = xi[2];
    zeta[3] = xi[3];
}

Ray
Nondiff::sampleLightRay(Patch *patch, ColorRgb *emitted_rad, double *point_selection_pdf, double *dirSelectionPdf, double epsilon) {
    Ray ray;
    do {
        double zeta[4];
        RpkRayHit hit;
        nextLightSample(patch, zeta);

        Vector3Dd origin;
        patch->uniformPoint(zeta[0], zeta[1], &origin);
        ray.setOrigin(origin);

        const Vector3Dd patchNormal = patch->getNormal();

        hit.init(patch, &ray.getOrigin(), &patchNormal, patch->getMaterial());
        *dirSelectionPdf = 0.0;
        ray.setDirection(Vector3Dd(0.0, 0.0, 0.0));
        if ( patch->getMaterial() != NULL && patch->getMaterial()->hasEmission() ) {
            bool shadingPointOk = false;
            SurfaceShadingPoint shadingPoint = hit.shadingPoint(&shadingPointOk, epsilon);
            if ( !shadingPointOk ) {
                continue;
            }
            ColorRgb emittedRadiance(0.0, 0.0, 0.0);
            ray.setDirection(patch->getMaterial()->emissionSample(&shadingPoint, ScatteringComponent::ALL, zeta[2], zeta[3], &emittedRadiance, dirSelectionPdf));
            *emitted_rad = emittedRadiance;

        }
    } while ( *dirSelectionPdf == 0.0 );

    // The following is only correct if no rejections would result in the
    // loop above, i.o.w. there are no areas that are non-self emitting
    *point_selection_pdf = 1.0 / patch->getArea();  // Uniform area sampling
    return ray;
}

void
Nondiff::sampleLight(const SceneQuery *sceneQuery, SceneQueryWorkspace *sceneWorldSceneQueryWorkspace, LightSourceTable *light, double light_selection_pdf, double epsilon) {
    ColorRgb rad;
    double pointSelectionPdf;
    double dirSelectionPdf;
    Ray ray = sampleLightRay(light->patch, &rad, &pointSelectionPdf, &dirSelectionPdf, epsilon);
    RpkRayHit hitStore;
    const RpkRayHit *hit;

    StochasticRelaxation::activeState().tracedRays++;
    hit = Localline::mcrShootRay(sceneQuery, sceneWorldSceneQueryWorkspace, light->patch, &ray, &hitStore, epsilon);
    if ( hit ) {
        double pdf = light_selection_pdf * pointSelectionPdf * dirSelectionPdf;
        double outCos = ray.getDirection().dotProduct(light->patch->getNormal());
        ColorRgb receivedRadiosity;
        ColorRgbMutable Rd = McradP::topLvlStochRadElem(hit->getPatch())->getRd();
        double k = ((double)(outCos / (M_PI * hit->getPatch()->getArea() * pdf * numberOfSamples)));
        receivedRadiosity = ColorRgb(
            k * rad.getR() * Rd.getRed(),
            k * rad.getG() * Rd.getGreen(),
            k * rad.getB() * Rd.getBlue());
        McradP::getTopLevelPatchRad(hit->getPatch())[0] = ColorRgb(
            McradP::getTopLevelPatchRad(hit->getPatch())[0].getRed() + receivedRadiosity.getR(),
            McradP::getTopLevelPatchRad(hit->getPatch())[0].getGreen() + receivedRadiosity.getG(),
            McradP::getTopLevelPatchRad(hit->getPatch())[0].getBlue() + receivedRadiosity.getB());
        McradP::getTopLevelPatchUnShotRad(hit->getPatch())[0] = ColorRgb(
            McradP::getTopLevelPatchUnShotRad(hit->getPatch())[0].getRed() + receivedRadiosity.getR(),
            McradP::getTopLevelPatchUnShotRad(hit->getPatch())[0].getGreen() + receivedRadiosity.getG(),
            McradP::getTopLevelPatchUnShotRad(hit->getPatch())[0].getBlue() + receivedRadiosity.getB());
        McradP::topLvlStochRadElem(hit->getPatch())->sourceRad = ColorRgb(
            McradP::topLvlStochRadElem(hit->getPatch())->sourceRad.getR() + receivedRadiosity.getR(),
            McradP::topLvlStochRadElem(hit->getPatch())->sourceRad.getG() + receivedRadiosity.getG(),
            McradP::topLvlStochRadElem(hit->getPatch())->sourceRad.getB() + receivedRadiosity.getB());
    }
}

void
Nondiff::sampleLightSources(const SceneQuery *sceneQuery, SceneQueryWorkspace *sceneWorldSceneQueryWorkspace, int samplesCount, double epsilon) {
    double rnd = Rand48::drand48();
    int count = 0;
    double pCumulative = 0.0;
    Nondiff::numberOfSamples = samplesCount;
    System::err.printf("Shooting %d light rays ", Nondiff::numberOfSamples);
    System::err.flush();
    for ( int i = 0; i < Nondiff::numberOfLights; i++ ) {
        double p = lights[i].flux / totalFlux;
        int samples_this_light =
                ((int)(floor((pCumulative + p) * ((double)(Nondiff::numberOfSamples)) + rnd))) - count;

        for ( int j = 0; j < samples_this_light; j++ ) {
            sampleLight(sceneQuery, sceneWorldSceneQueryWorkspace, &lights[i], p, epsilon);
        }

        pCumulative += p;
        count += samples_this_light;
    }

    System::err.println();
}

void
Nondiff::summarize(const ArrayList<Patch *> *scenePatches, FaceColorTable *faceColors) {
    StochasticRelaxation::activeState().unShotFlux = ColorRgb(0.0, 0.0, 0.0);
    StochasticRelaxation::activeState().unShotYmp = 0.0;
    StochasticRelaxation::activeState().totalFlux = ColorRgb(0.0, 0.0, 0.0);
    StochasticRelaxation::activeState().totalYmp = 0.0;
    StochasticRelaxation::activeState().indrcImpWghtdUnShotFlux = ColorRgb(0.0, 0.0, 0.0);
    for ( int i = 0; scenePatches != NULL && i < scenePatches->size(); i++ ) {
        Patch *patch = scenePatches->get(i);
        double k1 = ((double)(M_PI)) * patch->getArea();
        ColorRgb us = ColorRgb(McradP::getTopLevelPatchUnShotRad(patch)[0]);
        ColorRgb tr = ColorRgb(McradP::getTopLevelPatchRad(patch)[0]);
        StochasticRelaxation::activeState().unShotFlux = ColorRgb(
            StochasticRelaxation::activeState().unShotFlux.getR() + k1 * us.getR(),
            StochasticRelaxation::activeState().unShotFlux.getG() + k1 * us.getG(),
            StochasticRelaxation::activeState().unShotFlux.getB() + k1 * us.getB());
        StochasticRelaxation::activeState().totalFlux = ColorRgb(
            StochasticRelaxation::activeState().totalFlux.getR() + k1 * tr.getR(),
            StochasticRelaxation::activeState().totalFlux.getG() + k1 * tr.getG(),
            StochasticRelaxation::activeState().totalFlux.getB() + k1 * tr.getB());
        double k2 = ((double)(M_PI)) * patch->getArea() * (McradP::topLvlStochRadElem(patch)->importance - McradP::topLvlStochRadElem(patch)->sourceImportance);
        StochasticRelaxation::activeState().indrcImpWghtdUnShotFlux = ColorRgb(
            StochasticRelaxation::activeState().indrcImpWghtdUnShotFlux.getR() + k2 * us.getR(),
            StochasticRelaxation::activeState().indrcImpWghtdUnShotFlux.getG() + k2 * us.getG(),
            StochasticRelaxation::activeState().indrcImpWghtdUnShotFlux.getB() + k2 * us.getB());
        StochasticRelaxation::activeState().unShotYmp += patch->getArea() * Math::abs(
                McradP::topLvlStochRadElem(patch)->unShotImportance);
        StochasticRelaxation::activeState().totalYmp += patch->getArea() * McradP::topLvlStochRadElem(patch)->importance;
        StochasticRelaxation::activeState().sourceYmp += patch->getArea() * McradP::topLvlStochRadElem(patch)->sourceImportance;
        Mcrad::mntCarloRadPtchCompNewClr(patch, faceColors);
    }
}

/**
Initial shooting pass handling non-diffuse light sources
*/
void
Nondiff::doNonDiffuseFirstShot(const Scene *scene, const RadianceMethod */*radianceMethod*/, double epsilon) {
    makeLightSourceTable(scene->patchList, scene->lightSourcePatchList);
    sampleLightSources(
        scene->getSceneQuery(),
        scene->getSceneQueryWorkspace(),
        StochasticRelaxation::activeState().initialLightSourceSamples * numberOfLights,
        epsilon);
    summarize(scene->patchList, scene->getFaceColors());
    delete[] lights;
    lights = NULL;
}

#endif
