#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "vsdk/toolkit/environment/geometry/elements/RayHitFlag.h"
#include "vsdk/toolkit/environment/material/ScatteringComponent.h"

#ifdef RAYTRACING_ENABLED
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/LightSampler.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"

UniformLightSampler::UniformLightSampler(LightList *inLightList):
    lightList(inLightList)
{
    // if(gLightList)
    // iterator = new CLightList_Iter(*gLightList);
    iterator = nullptr;
    currentPatch = nullptr;
    unitsActive = false;
}

UniformLightSampler::~UniformLightSampler() {
    if ( iterator != nullptr ) {
        delete iterator;
        iterator = nullptr;
    }
}

bool
UniformLightSampler::ActivateFirstUnit() {
    if ( lightList == nullptr ) {
        return false;
    }

    if ( !iterator ) {
        iterator = new LightListIterator(*lightList);
    }

    currentPatch = iterator->First(*lightList);

    if ( currentPatch != nullptr ) {
        unitsActive = true;
        return true;
    } else {
        return false;
    }
}

bool UniformLightSampler::ActivateNextUnit() {
    currentPatch = iterator->Next();
    return (currentPatch != nullptr);
}

bool
UniformLightSampler::sample(
    const CameraRaySampler */*camera*/,
    const SceneQuery */*sceneQuery*/,
    SceneQueryWorkspace */*sceneSceneQueryWorkspace*/,
    RpkBackground */*sceneBackground*/,
    SimpleRaytracingPathNode */*prevNode*/,
    SimpleRaytracingPathNode *thisNode,
    SimpleRaytracingPathNode *newNode,
    double x1,
    double x2,
    double epsilon,
    bool /*doRR*/,
    int flags)
{
    double pdfLight;
    double pdfPoint;
    Patch *light;
    Vector3Dd point;

    // thisNode is NOT used or altered. If you want the nodes connected,
    // use the Connect method of a surface sampler and a light direction
    // sampler. Otherwise, pdf's cannot be calculated
    // Visibility is NOT determined here!

    newNode->setDepth(0);
    newNode->setRayType(PathRayType::STOPS);

    newNode->useBsdf = nullptr;
    newNode->inBsdf = nullptr;
    newNode->outBsdf = nullptr;
    newNode->setGeometricFactor(1.0);

    // Choose light
    if ( unitsActive ) {
        if ( currentPatch ) {
            light = currentPatch;
            pdfLight = 1.0;
        } else {
            Logger::reportMessage("LightSampler", Logger::WARNING, "sample Unit Light Node", "No valid light selected");
            return false;
        }
    } else {
        if ( lightList == nullptr ) {
            Logger::reportMessage("LightSampler", Logger::WARNING, "FillLightNode", "No light list available");
            return false;
        }
        light = lightList->sample(&x1, &pdfLight);

        if ( light == nullptr ) {
            Logger::reportMessage("LightSampler", Logger::WARNING, "FillLightNode", "No light found");
            return false;
        }
    }

    // Choose point (uniform for real, sampled for background)
    if ( light->hasZeroVertices() ) {
        double pdf = 0.0;
        Vector3Dd dir(0.0, 0.0, 0.0);

        if ( light->getMaterial() != nullptr && light->getMaterial()->hasEmission() ) {
            bool shadingPointOk = false;
            SurfaceShadingPoint thisShadingPoint = thisNode->hit.shadingPoint(&shadingPointOk, epsilon);
            if ( !shadingPointOk ) {
                return false;
            }
            dir = light->getMaterial()->emissionSample(&thisShadingPoint, flags, x1, x2, nullptr, &pdf);
        }

        point = (thisNode->hit.getPoint()).subtract(dir); // Fake hit at distance 1!

        newNode->hit.init(light, &point, nullptr, light->getMaterial());

        // Fill in directions
        newNode->setInDirT(dir.multiply(-1));
        newNode->setInDirF(dir);
        newNode->setNormal(dir);

        pdfPoint = pdf;   // every direction corresponds to 1 point
    } else {
        light->uniformPoint(x1, x2, &point);
        pdfPoint = 1.0 / light->getArea();

        // Fake a hit record
        const Vector3Dd lightNormal = light->getNormal();
        newNode->hit.init(light, &point, &lightNormal, light->getMaterial());
        Vector3Dd normal = newNode->hit.getNormal();
        newNode->hit.shadingNormal(&normal, epsilon);
        newNode->hit.setNormal(&normal);
        newNode->setNormal(newNode->hit.getNormal());
    }

    // inDir's not filled in
    newNode->setPdfFromPrev(pdfLight * pdfPoint);

    // Component propagation
    newNode->setAccUsedComponents(ScatteringComponent::NONE); // Light has no accumulated comps.

    newNode->setAccumulatedRussianRouletteFactors(1.0);

    return true;
}

double
UniformLightSampler::evalPDF(
    const CameraRaySampler */*camera*/,
    SimpleRaytracingPathNode */*thisNode*/,
    SimpleRaytracingPathNode *newNode,
    double epsilon,
    int /*flags*/,
    double * /*pdf*/,
    double * /*pdfRR*/)
{
    double pdf;
    double pdfDir;

    // The light point is in NEW NODE!
    if ( unitsActive ) {
        pdf = 1.0;
    } else {
        if ( lightList == nullptr ) {
            return 0.0;
        }
        Vector3Dd position = newNode->hit.getPoint();
        pdf = lightList->evalPdf(newNode->hit.getPatch(), &position, epsilon);
    }

    // Prob for choosing this point(/direction)
    if ( newNode->hit.getPatch()->hasZeroVertices() ) {
        // virtual patch has no area!
        // choosing a point == choosing a dir --> use pdf from evalEdf
        if ( newNode->hit.getPatch()->getMaterial() == nullptr || !newNode->hit.getPatch()->getMaterial()->hasEmission() ) {
            pdfDir = 0.0;
        } else {
            newNode->hit.getPatch()->getMaterial()->emissionEvaluate(nullptr, newNode->getInDirF(), ScatteringComponent::ALL, &pdfDir);
        }

        pdf *= pdfDir;
    } else {
        // Normal patch, choosing point uniformly
        if ( pdf >= epsilon && newNode->hit.getPatch()->getArea() > epsilon ) {
            pdf = pdf / newNode->hit.getPatch()->getArea();
        } else {
            pdf = 0.0;
        }
    }

    return pdf;
}

/**
Important light sampler : attach weights to each lamp
*/
ImportantLightSampler::ImportantLightSampler(LightList *inLightList):
    lightList(inLightList)
{
}

bool
ImportantLightSampler::sample(
    const CameraRaySampler */*camera*/,
    const SceneQuery */*sceneQuery*/,
    SceneQueryWorkspace */*sceneSceneQueryWorkspace*/,
    RpkBackground */*sceneBackground*/,
    SimpleRaytracingPathNode */*prevNode*/,
    SimpleRaytracingPathNode *thisNode,
    SimpleRaytracingPathNode *newNode,
    double x1,
    double x2,
    double epsilon,
    bool /*doRR*/,
    int flags)
{
    double pdfLight;
    double pdfPoint;
    Patch *light;
    Vector3Dd point;

    // thisNode is NOT used or altered. If you want the nodes connected,
    // use the Connect method of a surface sampler and a light direction
    // sampler. Otherwise, pdf's cannot be calculated
    // Visibility is NOT determined here!
    newNode->setDepth(0);
    newNode->setRayType(PathRayType::STOPS);
    newNode->useBsdf = nullptr;
    newNode->inBsdf = nullptr;
    newNode->outBsdf = nullptr;
    newNode->setGeometricFactor(1.0);

    // Choose light
    if ( lightList == nullptr ) {
        return false;
    }

    if ( thisNode->hit.getFlags() & RayHitFlag::BACK ) {
        if ( thisNode->outBsdf == nullptr ) {
            Vector3Dd invNormal;

            invNormal = thisNode->getNormal().multiply(-1);

            Vector3Dd position = thisNode->hit.getPoint();
            light = lightList->sampleImportant(&position, &invNormal, &x1, &pdfLight, epsilon);
        } else {
            // No (important) light sampling inside a material
            light = nullptr;
        }
    } else {
        if ( thisNode->inBsdf == nullptr ) {
            Vector3Dd position = thisNode->hit.getPoint();
            light = lightList->sampleImportant(&position, &thisNode->getNormal(), &x1, &pdfLight, epsilon);
        } else {
            light = nullptr;
        }
    }

    if ( light == nullptr ) {
        // No light found
        return false;
    }

    // Choose point (uniform for real, sampled for background)
    if ( light->hasZeroVertices() ) {
        double pdf = 0.0;
        Vector3Dd dir(0.0, 0.0, 0.0);

        if ( light->getMaterial() != nullptr && light->getMaterial()->hasEmission() ) {
            dir = light->getMaterial()->emissionSample(nullptr, flags, x1, x2, nullptr, &pdf);
        }

        point = (thisNode->hit.getPoint()).add(dir);   // fake hit at distance 1!

        newNode->hit.init(light, &point, nullptr, light->getMaterial());

        // fill in directions
        newNode->setInDirT(dir.multiply(-1));
        newNode->setInDirF(dir);
        newNode->setNormal(dir);

        pdfPoint = pdf; // Every direction corresponds to 1 point
    } else {
        light->uniformPoint(x1, x2, &point);

        pdfPoint = 1.0 / light->getArea();

        // Light position and value are known now

        // Fake a hit record
        const Vector3Dd lightNormal = light->getNormal();
        newNode->hit.init(light, &point, &lightNormal, light->getMaterial());
        Vector3Dd normal = newNode->hit.getNormal();
        newNode->hit.shadingNormal(&normal, epsilon);
        newNode->hit.setNormal(&normal);
        newNode->setNormal(newNode->hit.getNormal());
    }

    // outDir's, geometricFactor not filled in yet (light direction sampler does this)

    newNode->setPdfFromPrev(pdfLight * pdfPoint);

    return true;
}

double
ImportantLightSampler::evalPDF(
    const CameraRaySampler */*camera*/,
    SimpleRaytracingPathNode *thisNode,
    SimpleRaytracingPathNode *newNode,
    double epsilon,
    int /*flags*/,
    double * /*pdf*/,
    double * /*pdfRR*/)
{
    double pdf;
    double pdfDir;

    // The light point is in NEW NODE !!
    if ( lightList == nullptr ) {
        return 0.0;
    }
    Vector3Dd newPosition = newNode->hit.getPoint();
    Vector3Dd thisPosition = thisNode->hit.getPoint();
    pdf = lightList->evalPdfImportant(
        newNode->hit.getPatch(),
        &newPosition,
        &thisPosition,
        &thisNode->getNormal(),
        epsilon);

    // Prob for choosing this point(/direction)
    if ( newNode->hit.getPatch()->hasZeroVertices() ) {
        // virtual patch has no area!
        // choosing newPosition point == choosing newPosition dir --> use pdf from evalEdf
        if ( newNode->hit.getPatch()->getMaterial() == nullptr || !newNode->hit.getPatch()->getMaterial()->hasEmission() ) {
            pdfDir = 0.0;
        } else {
            newNode->hit.getPatch()->getMaterial()->emissionEvaluate(nullptr, newNode->getInDirF(), ScatteringComponent::ALL, &pdfDir);
        }

        pdf *= pdfDir;
    } else {
        // Normal patch, choosing point uniformly
        if ( pdf >= epsilon && newNode->hit.getPatch()->getArea() > epsilon ) {
            pdf = pdf / newNode->hit.getPatch()->getArea();
        } else {
            pdf = 0.0;
        }
    }

    return pdf;
}

#endif
