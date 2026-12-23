#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/material/ScatteringComponent.h"
#include "vsdk/toolkit/raycasting/common/Raytools.h"
#include "vsdk/toolkit/raycasting/raytracing/Sampler.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"

#ifdef RAYTRACING_ENABLED

/**
sample transfer generates a new point on a surface by ray tracing
given a certain direction and the pdf for that direction
The medium the ray is traveling through must be known and
is given by newNode->inBsdf.
The function fills in newNode: hit, normal, directions, pdf (area)
         geometry factor and depth  (rayType is un-touched)
It returns false if no point was found when tracing a ray
or if a shading normal anomaly occurs
*/
bool
Sampler::sampleTransfer(
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneSceneQueryWorkspace,
    RpkBackground *sceneBackground,
    SimpleRaytracingPathNode *thisNode,
    SimpleRaytracingPathNode *newNode,
    Vector3Dd *dir,
    double pdfDir,
    double epsilon)
{
    Ray ray;
    ray.setOrigin(thisNode->hit.getPoint());
    ray.setDirection(*dir);

    // Fill in depth
    newNode->depth = thisNode->depth + 1;
    newNode->rayType = STOPS;
    const RpkRayHit *hit = RayTools::findRayIntersection(
        sceneQuery,
        sceneSceneQueryWorkspace,
        &ray,
        thisNode->hit.getPatch(),
        newNode->inBsdf,
        &newNode->hit,
        epsilon);

    if ( hit == NULL ) {
        if ( sceneBackground != NULL ) {
            // Fill in path node for background
            newNode->hit.init(sceneBackground->bkgPatch, NULL, dir, NULL);
            newNode->inDirT = *dir;
            newNode->inDirF = *dir;
            newNode->pdfFromPrev = pdfDir;
            newNode->geometricFactor = Math::abs(thisNode->hit.getNormal().dotProduct(newNode->inDirT));
            newNode->inBsdf = thisNode->outBsdf;
            newNode->useBsdf = NULL;
            newNode->outBsdf = NULL;
            newNode->rayType = ENVIRONMENT;
            unsigned int newFlags = newNode->hit.getFlags() | FRONT;
            newNode->hit.setFlags(newFlags);

            return true;
        } else {
            // if no background is present
            return false;
        }
    }

    if ( hit->getFlags() & BACK ) {
        // Back hit, invert normal (only happens when newNode->inBsdf != NULL
        Vector3Dd normal;
        normal = (newNode->hit.getNormal()).multiply(-1);
        newNode->hit.setNormal(&normal);
    }

    newNode->inDirT = ray.getDirection();
    newNode->inDirF = newNode->inDirT.multiply(-1);

    // Check for shading normal vs. geometric normal errors
    if ( newNode->hit.getNormal().dotProduct(newNode->inDirF) < 0 ) {
        // Shading normal anomaly
        return false;
    }

    // Compute geometry factor cos(a)*cos(b)/r^2
    double dist2;
    Vector3Dd tmpVec;

    double cosA = Math::abs(thisNode->hit.getNormal().dotProduct(newNode->inDirT));
    double cosB = Math::abs(newNode->hit.getNormal().dotProduct(newNode->inDirT));
    tmpVec = (newNode->hit.getPoint()).subtract(thisNode->hit.getPoint());
    dist2 = tmpVec.lengthSquared();

    if ( dist2 < epsilon ) {
        // Next node is useless, gives rise to numeric errors (Inf)
        return false;
    }

    newNode->geometricFactor = cosA * cosB / dist2; // Integrate over area !

    // Fill in probability
    newNode->pdfFromPrev = pdfDir * cosB / dist2;

    return true; // Transfer succeeded
}

void
SurfaceSampler::DetermineRayType(
    SimpleRaytracingPathNode *thisNode,
    SimpleRaytracingPathNode *newNode,
    const Vector3Dd *dir)
{
    double cosThisPatch = dir->dotProduct(thisNode->normal);

    if ( cosThisPatch < 0 ) {
        // Refraction !
        if ( thisNode->hit.getFlags() & BACK ) {
            thisNode->rayType = LEAVES;
        } else {
            thisNode->rayType = ENTERS;
        }

        newNode->inBsdf = thisNode->outBsdf;
    } else {
        // Reflection
        thisNode->rayType = REFLECTS;
        newNode->inBsdf = thisNode->inBsdf; // staying in same medium
    }
}

ColorRgb
SurfaceSampler::DoBsdfEval(
    const PhongMaterial *bsdf,
    RpkRayHit *hit,
    const PhongMaterial *inBsdf,
    const PhongMaterial *outBsdf,
    const Vector3Dd *in,
    const Vector3Dd *out,
    int flags,
    BsdfComp *bsdfComp,
    double epsilon) const
{
    bool ok = false;
    const SurfaceShadingPoint context = hit->shadingPoint(&ok, epsilon);

    bsdfComp->Clear();
    if ( bsdf == NULL ) {
        return ColorRgb(0.0, 0.0, 0.0);
    }

    if ( computeBsdfComponents ) {
        ArrayList<ColorRgb> componentArray(ScatteringComponent::SCATTERING_COMPONENTS);
        int i;
        for ( i = 0; i < ScatteringComponent::SCATTERING_COMPONENTS; i++ ) {
            componentArray.add(ColorRgb(0.0, 0.0, 0.0));
        }
        const ColorRgb radiance = bsdf->scatteringEvaluateComponents(context, inBsdf, outBsdf, *in, *out, flags, ArrayListStorage<ColorRgb>::data(componentArray));
        for ( i = 0; i < ScatteringComponent::SCATTERING_COMPONENTS; i++ ) {
            (*bsdfComp)[i] = componentArray.get(i);
        }
        return radiance;
    }

    return bsdf->scatteringEvaluate(context, inBsdf, outBsdf, *in, *out, flags);
}

#endif
