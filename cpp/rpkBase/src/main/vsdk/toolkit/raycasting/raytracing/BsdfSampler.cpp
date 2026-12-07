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
    Background *sceneBackground,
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

    if ( thisNode->m_useBsdf != nullptr ) {
        bool shadingPointOk = false;
        SurfaceShadingPoint thisShadingPoint = thisNode->m_hit.shadingPoint(&shadingPointOk, epsilon);
        if ( !shadingPointOk ) {
            return false;
        }
        dir = thisNode->m_useBsdf->sample(
            thisShadingPoint,
            thisNode->m_inBsdf,
            thisNode->m_outBsdf,
            &thisNode->m_inDirF,
            doRR,
            flags,
            x1,
            x2,
            &pdfDir);
    }

    if ( pdfDir <= epsilon ) {
        // No good sample
        return false;
    }

    newNode->accumulatedRussianRouletteFactors = thisNode->accumulatedRussianRouletteFactors;
    if ( doRR ) {
        ColorRgb albedo(0.0, 0.0, 0.0);
        if ( thisNode->m_useBsdf != nullptr ) {
            bool shadingPointOk = false;
            SurfaceShadingPoint thisShadingPoint = thisNode->m_hit.shadingPoint(&shadingPointOk, epsilon);
            if ( shadingPointOk ) {
                albedo = thisNode->m_useBsdf->splitBsdfScatteredPower(thisShadingPoint, flags);
            }
        }
        newNode->accumulatedRussianRouletteFactors *= albedo.average();
    }

    // Reflection Type, changes thisNode->m_rayType and newNode->m_inBsdf
    DetermineRayType(thisNode, newNode, &dir);

    // Transfer
    if ( !sampleTransfer(sceneQuery, sceneSceneQueryWorkspace, sceneBackground, thisNode, newNode, &dir, pdfDir, epsilon) ) {
        thisNode->m_rayType = PathRayType::STOPS;
        return false;
    }

    // Fill in bsdf of current node
    thisNode->m_bsdfEval = DoBsdfEval(
        thisNode->m_useBsdf,
        &thisNode->m_hit,
        thisNode->m_inBsdf,
        thisNode->m_outBsdf,
        &thisNode->m_inDirF,
        &newNode->m_inDirT,
        flags,
        &thisNode->m_bsdfComp,
        epsilon);

    // Accumulate scattering components
    thisNode->m_usedComponents = flags;
    newNode->m_accUsedComponents = thisNode->m_accUsedComponents | thisNode->m_usedComponents;

    // Fill in probability for previous node
    if ( m_computeFromNextPdf && prevNode ) {
        double cosI = thisNode->m_normal.dotProduct(thisNode->m_inDirF);
        double pdfDirI = 0.0;
        double pdfRR = 0.0;

        if ( thisNode->m_useBsdf != nullptr ) {
            bool shadingPointOk = false;
            SurfaceShadingPoint thisShadingPoint = thisNode->m_hit.shadingPoint(&shadingPointOk, epsilon);
            if ( !shadingPointOk ) {
                return false;
            }
            // prevpdf : new->this->prev pdf evaluation
            // normal direction is handled by the evalpdf routine
            // Are the flags usable in both directions?
            thisNode->m_useBsdf->evaluateProbabilityDensityFunction(
                thisShadingPoint,
                thisNode->m_outBsdf,
                thisNode->m_inBsdf,
                &newNode->m_inDirT,
                &thisNode->m_inDirF,
                flags,
                &pdfDirI,
                &pdfRR);
        }

        prevNode->m_rrPdfFromNext = pdfRR;
        prevNode->m_pdfFromNext = pdfDirI * thisNode->m_G / cosI;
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

    outDir = newNode->m_hit.getPoint().subtract(thisNode->m_hit.getPoint());
    dist2 = outDir.lengthSquared();
    dist = java::Math::sqrt(dist2);
    outDir = outDir.multiplyByInverse(static_cast<double>(dist), epsilon);

    // Beware : NOT RECIPROKE!
    double pdfDir;
    pdfDir = 0;
    *pdfRR = 0;
    if ( thisNode->m_useBsdf != nullptr ) {
        bool shadingPointOk = false;
        SurfaceShadingPoint thisShadingPoint = thisNode->m_hit.shadingPoint(&shadingPointOk, epsilon);
        if ( !shadingPointOk ) {
            *pdf = 0.0;
            *pdfRR = 0.0;
            return 0.0;
        }
        thisNode->m_useBsdf->evaluateProbabilityDensityFunction(
            thisShadingPoint,
            thisNode->m_inBsdf,
            thisNode->m_outBsdf,
            &thisNode->m_inDirF,
            &outDir,
            flags,
            &pdfDir,
            pdfRR);
    }

    // To area measure
    double cosA;

    cosA = -outDir.dotProduct(newNode->m_normal);

    *pdf = pdfDir * cosA / dist2;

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
    outDir = prevNode->m_hit.getPoint().subtract(thisNode->m_hit.getPoint());
    outDir = outDir.normalized(epsilon);

    // Beware : NOT RECIPROCAL!
    pdfDir = 0.0;
    *pdfRR = 0.0;
    if ( thisNode->m_useBsdf != nullptr ) {
        bool shadingPointOk = false;
        SurfaceShadingPoint thisShadingPoint = thisNode->m_hit.shadingPoint(&shadingPointOk, epsilon);
        if ( !shadingPointOk ) {
            *pdf = 0.0;
            *pdfRR = 0.0;
            return 0.0;
        }
        thisNode->m_useBsdf->evaluateProbabilityDensityFunction(
            thisShadingPoint,
            thisNode->m_outBsdf,
            thisNode->m_inBsdf,
            &outDir,
            &thisNode->m_inDirF,
            flags,
            &pdfDir,
            pdfRR);
    }

    // To area measure
    cosB = thisNode->m_inDirF.dotProduct(thisNode->m_normal);

    *pdf = pdfDir * thisNode->m_G / cosB;

    return *pdf * *pdfRR;
}

#endif


