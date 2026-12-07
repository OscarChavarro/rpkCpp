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
    Background */*sceneBackground*/,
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

    newNode->m_depth = 0;
    newNode->m_rayType = PathRayType::STOPS;

    newNode->m_useBsdf = nullptr;
    newNode->m_inBsdf = nullptr;
    newNode->m_outBsdf = nullptr;
    newNode->m_G = 1.0;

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

        if ( light->getMaterial()->getEdf() != nullptr ) {
            bool shadingPointOk = false;
            SurfaceShadingPoint thisShadingPoint = thisNode->m_hit.shadingPoint(&shadingPointOk, epsilon);
            if ( !shadingPointOk ) {
                return false;
            }
            dir = light->getMaterial()->getEdf()->phongEdfSample(&thisShadingPoint, flags, x1, x2, nullptr, &pdf);
        }

        point = (thisNode->m_hit.getPoint()).subtract(dir); // Fake hit at distance 1!

        newNode->m_hit.init(light, &point, nullptr, light->getMaterial());

        // Fill in directions
        newNode->m_inDirT = dir.multiply(-1);
        newNode->m_inDirF = dir;
        newNode->m_normal = dir;

        pdfPoint = pdf;   // every direction corresponds to 1 point
    } else {
        light->uniformPoint(x1, x2, &point);
        pdfPoint = 1.0 / light->getArea();

        // Fake a hit record
        const Vector3Dd lightNormal = light->getNormal();
        newNode->m_hit.init(light, &point, &lightNormal, light->getMaterial());
        Vector3Dd normal = newNode->m_hit.getNormal();
        newNode->m_hit.shadingNormal(&normal, epsilon);
        newNode->m_hit.setNormal(&normal);
        newNode->m_normal = newNode->m_hit.getNormal();
    }

    // inDir's not filled in
    newNode->m_pdfFromPrev = pdfLight * pdfPoint;

    // Component propagation
    newNode->m_accUsedComponents = ScatteringComponent::NONE; // Light has no accumulated comps.

    newNode->accumulatedRussianRouletteFactors = 1.0;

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
        Vector3Dd position = newNode->m_hit.getPoint();
        pdf = lightList->evalPdf(newNode->m_hit.getPatch(), &position, epsilon);
    }

    // Prob for choosing this point(/direction)
    if ( newNode->m_hit.getPatch()->hasZeroVertices() ) {
        // virtual patch has no area!
        // choosing a point == choosing a dir --> use pdf from evalEdf
        if ( newNode->m_hit.getPatch()->getMaterial()->getEdf() == nullptr ) {
            pdfDir = 0.0;
        } else {
            newNode->m_hit.getPatch()->getMaterial()->getEdf()->phongEdfEval(
                nullptr,
                &newNode->m_inDirF,
                ScatteringComponent::ALL,
                &pdfDir);
        }

        pdf *= pdfDir;
    } else {
        // Normal patch, choosing point uniformly
        if ( pdf >= epsilon && newNode->m_hit.getPatch()->getArea() > epsilon ) {
            pdf = pdf / newNode->m_hit.getPatch()->getArea();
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
    Background */*sceneBackground*/,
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
    newNode->m_depth = 0;
    newNode->m_rayType = PathRayType::STOPS;
    newNode->m_useBsdf = nullptr;
    newNode->m_inBsdf = nullptr;
    newNode->m_outBsdf = nullptr;
    newNode->m_G = 1.0;

    // Choose light
    if ( lightList == nullptr ) {
        return false;
    }

    if ( thisNode->m_hit.getFlags() & RayHitFlag::BACK ) {
        if ( thisNode->m_outBsdf == nullptr ) {
            Vector3Dd invNormal;

            invNormal = thisNode->m_normal.multiply(-1);

            Vector3Dd position = thisNode->m_hit.getPoint();
            light = lightList->sampleImportant(&position, &invNormal, &x1, &pdfLight, epsilon);
        } else {
            // No (important) light sampling inside a material
            light = nullptr;
        }
    } else {
        if ( thisNode->m_inBsdf == nullptr ) {
            Vector3Dd position = thisNode->m_hit.getPoint();
            light = lightList->sampleImportant(&position, &thisNode->m_normal, &x1, &pdfLight, epsilon);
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

        if ( light->getMaterial()->getEdf() != nullptr ) {
            dir = light->getMaterial()->getEdf()->phongEdfSample(nullptr, flags, x1, x2, nullptr, &pdf);
        }

        point = (thisNode->m_hit.getPoint()).add(dir);   // fake hit at distance 1!

        newNode->m_hit.init(light, &point, nullptr, light->getMaterial());

        // fill in directions
        newNode->m_inDirT = dir.multiply(-1);
        newNode->m_inDirF = dir;
        newNode->m_normal = dir;

        pdfPoint = pdf; // Every direction corresponds to 1 point
    } else {
        light->uniformPoint(x1, x2, &point);

        pdfPoint = 1.0 / light->getArea();

        // Light position and value are known now

        // Fake a hit record
        const Vector3Dd lightNormal = light->getNormal();
        newNode->m_hit.init(light, &point, &lightNormal, light->getMaterial());
        Vector3Dd normal = newNode->m_hit.getNormal();
        newNode->m_hit.shadingNormal(&normal, epsilon);
        newNode->m_hit.setNormal(&normal);
        newNode->m_normal = newNode->m_hit.getNormal();
    }

    // outDir's, m_G not filled in yet (light direction sampler does this)

    newNode->m_pdfFromPrev = pdfLight * pdfPoint;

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
    Vector3Dd newPosition = newNode->m_hit.getPoint();
    Vector3Dd thisPosition = thisNode->m_hit.getPoint();
    pdf = lightList->evalPdfImportant(
        newNode->m_hit.getPatch(),
        &newPosition,
        &thisPosition,
        &thisNode->m_normal,
        epsilon);

    // Prob for choosing this point(/direction)
    if ( newNode->m_hit.getPatch()->hasZeroVertices() ) {
        // virtual patch has no area!
        // choosing newPosition point == choosing newPosition dir --> use pdf from evalEdf
        if ( newNode->m_hit.getPatch()->getMaterial()->getEdf() == nullptr ) {
            pdfDir = 0.0;
        } else {
            newNode->m_hit.getPatch()->getMaterial()->getEdf()->phongEdfEval(
                nullptr,
                &newNode->m_inDirF,
                ScatteringComponent::ALL,
                &pdfDir);
        }

        pdf *= pdfDir;
    } else {
        // Normal patch, choosing point uniformly
        if ( pdf >= epsilon && newNode->m_hit.getPatch()->getArea() > epsilon ) {
            pdf = pdf / newNode->m_hit.getPatch()->getArea();
        } else {
            pdf = 0.0;
        }
    }

    return pdf;
}

#endif
