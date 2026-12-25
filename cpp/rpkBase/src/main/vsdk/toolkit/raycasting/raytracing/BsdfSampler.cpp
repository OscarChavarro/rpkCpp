#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"

#ifdef RAYTRACING_ENABLED
#include "vsdk/toolkit/raycasting/common/Raytools.h"
#include "vsdk/toolkit/raycasting/raytracing/BsdfSampler.h"

bool
BsdfSampler::sample(
    const CameraRaySampler */*camera*/,
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneSceneQueryWorkspace,
    RpkBackground *sceneBackground,
    SimpleRaytracingPathNode *prevNode,
    SimpleRaytracingPathNode *thisNode,
    SimpleRaytracingPathNode *newNode,
    double x1,
    double x2,
    double epsilon,
    bool doRR,
    int flags)
{
    double pdfDir;

    // Sample direction
    Vector3Dd dir = {0.0, 0.0, 0.0};
    pdfDir = 0.0;

    if ( thisNode->useBsdf != nullptr ) {
        bool shadingPointOk = false;
        SurfaceShadingPoint thisShadingPoint = thisNode->hit.shadingPoint(&shadingPointOk, epsilon);
        if ( !shadingPointOk ) {
            return false;
        }
        dir = thisNode->useBsdf->scatteringSample(
            thisShadingPoint,
            thisNode->inBsdf,
            thisNode->outBsdf,
            thisNode->getInDirF(),
            doRR != 0,
            flags,
            x1,
            x2,
            &pdfDir);
    }

    if ( pdfDir <= epsilon ) {
        // No good sample
        return false;
    }

    newNode->setAccumulatedRussianRouletteFactors(thisNode->getAccumulatedRussianRouletteFactors());
    if ( doRR ) {
        ColorRgb albedo(0.0, 0.0, 0.0);
        if ( thisNode->useBsdf != nullptr ) {
            bool shadingPointOk = false;
            thisNode->hit.shadingPoint(&shadingPointOk, epsilon); // Only whether the shading normal is known matters
            if ( shadingPointOk ) {
                albedo = thisNode->useBsdf->scatteredPower(flags, nullptr);
            }
        }
        newNode->setAccumulatedRussianRouletteFactors(newNode->getAccumulatedRussianRouletteFactors() * albedo.average());
    }

    // Reflection Type, changes thisNode->rayType and newNode->inBsdf
    DetermineRayType(thisNode, newNode, &dir);

    // Transfer
    if ( !sampleTransfer(sceneQuery, sceneSceneQueryWorkspace, sceneBackground, thisNode, newNode, &dir, pdfDir, epsilon) ) {
        thisNode->setRayType(PathRayType::STOPS);
        return false;
    }

    // Fill in bsdf of current node
    thisNode->setBsdfEval(DoBsdfEval(
        thisNode->useBsdf,
        &thisNode->hit,
        thisNode->inBsdf,
        thisNode->outBsdf,
        &thisNode->getInDirF(),
        &newNode->getInDirT(),
        flags,
        &thisNode->bsdfComp,
        epsilon));

    // Accumulate scattering components
    thisNode->setUsedComponents(flags);
    newNode->setAccUsedComponents(thisNode->getAccUsedComponents() | thisNode->getUsedComponents());

    // Fill in probability for previous node
    if ( computeFromNextPdf && prevNode ) {
        double cosI = thisNode->getNormal().dotProduct(thisNode->getInDirF());
        double pdfDirI = 0.0;
        double pdfRR = 0.0;

        if ( thisNode->useBsdf != nullptr ) {
            bool shadingPointOk = false;
            SurfaceShadingPoint thisShadingPoint = thisNode->hit.shadingPoint(&shadingPointOk, epsilon);
            if ( !shadingPointOk ) {
                return false;
            }
            // prevpdf : new->this->prev pdf evaluation
            // normal direction is handled by the evalpdf routine
            // Are the flags usable in both directions?
            thisNode->useBsdf->scatteringDensity(thisShadingPoint, thisNode->outBsdf, thisNode->inBsdf, newNode->getInDirT(), thisNode->getInDirF(), flags, &pdfDirI, &pdfRR);
        }

        prevNode->setRrPdfFromNext(pdfRR);
        prevNode->setPdfFromNext(thisNode->previousAreaDensity(pdfDirI, cosI));
    }

    return true; // Node filled in
}

double
BsdfSampler::evalPDF(
    const CameraRaySampler */*camera*/,
    SimpleRaytracingPathNode *thisNode,
    SimpleRaytracingPathNode *newNode,
    double epsilon,
    int flags,
    double *pdf,
    double *pdfRR)
{
    double pdfH;
    double pdfRRH;

    if ( pdf == nullptr ) {
        pdf = &pdfH;
    }
    if ( pdfRR == nullptr ) {
        pdfRR = &pdfRRH;
    }

    // More efficient with extra params?
    double dist2;
    double dist;
    Vector3Dd outDir;

    outDir = newNode->hit.getPoint().subtract(thisNode->hit.getPoint());
    dist2 = outDir.lengthSquared();
    dist = java::Math::sqrt(dist2);
    outDir = outDir.multiplyByInverse(static_cast<double>(dist), epsilon);

    // Beware : NOT RECIPROKE!
    double pdfDir;
    pdfDir = 0;
    *pdfRR = 0;
    if ( thisNode->useBsdf != nullptr ) {
        bool shadingPointOk = false;
        SurfaceShadingPoint thisShadingPoint = thisNode->hit.shadingPoint(&shadingPointOk, epsilon);
        if ( !shadingPointOk ) {
            *pdf = 0.0;
            *pdfRR = 0.0;
            return 0.0;
        }
        thisNode->useBsdf->scatteringDensity(thisShadingPoint, thisNode->inBsdf, thisNode->outBsdf, thisNode->getInDirF(), outDir, flags, &pdfDir, pdfRR);
    }

    // To area measure
    double cosA;

    cosA = -outDir.dotProduct(newNode->getNormal());

    *pdf = PathVertex::areaDensity(pdfDir, cosA, dist2);

    return *pdf * *pdfRR;
}

double
BsdfSampler::EvalPDFPrev(
    SimpleRaytracingPathNode *prevNode,
    SimpleRaytracingPathNode *thisNode,
    SimpleRaytracingPathNode */*newNode*/,
    int flags,
    double *pdf,
    double *pdfRR,
    double epsilon)
{
    double pdfDir;
    double cosB;
    double pdfH;
    double pdfRRH;
    Vector3Dd outDir;

    if ( pdf == nullptr ) {
        pdf = &pdfH;
    }
    if ( pdfRR == nullptr ) {
        pdfRR = &pdfRRH;
    }

    // More efficient with extra params?
    outDir = prevNode->hit.getPoint().subtract(thisNode->hit.getPoint());
    outDir = outDir.normalized(epsilon);

    // Beware : NOT RECIPROCAL!
    pdfDir = 0.0;
    *pdfRR = 0.0;
    if ( thisNode->useBsdf != nullptr ) {
        bool shadingPointOk = false;
        SurfaceShadingPoint thisShadingPoint = thisNode->hit.shadingPoint(&shadingPointOk, epsilon);
        if ( !shadingPointOk ) {
            *pdf = 0.0;
            *pdfRR = 0.0;
            return 0.0;
        }
        thisNode->useBsdf->scatteringDensity(thisShadingPoint, thisNode->outBsdf, thisNode->inBsdf, outDir, thisNode->getInDirF(), flags, &pdfDir, pdfRR);
    }

    // To area measure
    cosB = thisNode->getInDirF().dotProduct(thisNode->getNormal());

    *pdf = thisNode->previousAreaDensity(pdfDir, cosB);

    return *pdf * *pdfRR;
}

#endif


