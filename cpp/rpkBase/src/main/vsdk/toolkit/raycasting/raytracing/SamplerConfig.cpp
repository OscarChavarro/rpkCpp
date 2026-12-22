#include <cstdlib>

#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "vsdk/toolkit/environment/material/ScatteringComponent.h"

#ifdef RAYTRACING_ENABLED
#include "vsdk/toolkit/common/logging/Logger.h"
#include "java/lang/System.h"
#include "vsdk/toolkit/numericalAnalysis/lowDiscrepancySequences/Niederreiter31.h"
#include "vsdk/toolkit/raycasting/raytracing/SamplerConfig.h"
#include "vsdk/toolkit/numericalAnalysis/pseudoRandomNumberGeneration/Rand48.h"

void
SamplerConfig::init(bool useQMC, int qmcDepth) {
    m_useQMC = useQMC;
    m_qmcDepth = qmcDepth;

    if ( m_useQMC ) {
        m_qmcSeed = new unsigned[m_qmcDepth];

        for ( int i = 0; i < m_qmcDepth; i++ ) {
            m_qmcSeed[i] = static_cast<unsigned int>(Rand48::lrand48());
            java::System::out.printf("Seed %i\n", m_qmcSeed[i]);

            // Every possible path depth gets its own qmc seed to prevent correlation
        }
    } else {
        m_qmcSeed = nullptr;
    }
}

void
SamplerConfig::getRand(int depth, double *x1, double *x2) const {
    if ( !m_useQMC || depth >= m_qmcDepth ) {
        *x1 = Rand48::drand48();
        *x2 = Rand48::drand48();
    } else {
        // Niederreiter
        if ( depth == 0 || depth == 2 ) {
            *x1 = Rand48::drand48();
            *x2 = Rand48::drand48();
        } else if ( depth == 1 ) {
            const Niederreiter31 niederreiter;
            Niederreiter31::Point nrs;
            niederreiter.getPoint(m_qmcSeed[1]++, nrs);
            *x1 = niederreiter.toUnitInterval(nrs[0]);
            *x2 = niederreiter.toUnitInterval(nrs[1]);
        } else {
            java::System::out.printf("Hmmmm MD %i D%i\n", m_qmcDepth, depth);
            *x1 = Rand48::drand48();
            *x2 = Rand48::drand48();
        }
    }
}

/**
Trace a new node, given two random numbers
The correct sampler is chosen depending on the current
path depth.
RETURNS:
  if sampling ok: nextNode or a newly allocated node if nextNode == nullptr
  if sampling fails: nullptr
*/
SimpleRaytracingPathNode *
SamplerConfig::traceNode(
    const CameraRaySampler *camera,
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneSceneQueryWorkspace,
    RpkBackground *sceneBackground,
    SimpleRaytracingPathNode *nextNode,
    double x1,
    double x2,
    int flags,
    double epsilon) const
{
    SimpleRaytracingPathNode *lastNode;

    if ( nextNode == nullptr ) {
        nextNode = new SimpleRaytracingPathNode;
    }

    lastNode = nextNode->previous();

    if ( lastNode == nullptr ) {
        // Fill in first node
        if ( !pointSampler->sample(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, nullptr, nullptr, nextNode, x1, x2, epsilon) ) {
            Logger::reportMessage("SamplerConfig", Logger::WARNING, "SamplerConfig::traceNode", "Point sampler failed");
            return nullptr;
        }
    } else if ( lastNode->m_depth == 0 ) {
        // Fill in second node : dir sampler
        if ( (lastNode->m_depth + 1) < maxDepth ) {
            if ( !dirSampler->sample(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, nullptr, lastNode, nextNode, x1, x2, epsilon) ) {
                // No point !
                lastNode->m_rayType = PathRayType::STOPS;
                return nullptr;
            }
        } else {
            lastNode->m_rayType = PathRayType::STOPS;
            return nullptr;
        }
    } else {
        // In the middle of a path
        if ( (lastNode->m_depth + 1) < maxDepth ) {
            if ( !surfaceSampler->sample(
                camera,
                sceneQuery,
                sceneSceneQueryWorkspace,
                sceneBackground,
                lastNode->previous(),
                lastNode,
                nextNode,
                x1,
                x2,
                epsilon,
                lastNode->m_depth >= minDepth,
                flags) ) {
                lastNode->m_rayType = PathRayType::STOPS;
                return nullptr;
            }
        } else {
            lastNode->m_rayType = PathRayType::STOPS;
            return nullptr;
        }
    }

    // We're sure that nextNode contains a new sampled point
    if ( nextNode->m_depth > 0 ) {
        // Lights and cam reside in vacuum
        nextNode->assignBsdfAndNormal();
    }

    return nextNode;
}

SimpleRaytracingPathNode *
SamplerConfig::tracePath(
    const CameraRaySampler *camera,
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneSceneQueryWorkspace,
    RpkBackground *sceneBackground,
    SimpleRaytracingPathNode *nextNode,
    double epsilon,
    int flags)
{
    double x1;
    double x2;

    if ( nextNode == nullptr || nextNode->previous() == nullptr ) {
        getRand(0, &x1, &x2);
    } else {
        getRand(nextNode->previous()->m_depth + 1, &x1, &x2);
    }

    nextNode = traceNode(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, nextNode, x1, x2, flags, epsilon);

    bool continueTrace = nextNode != nullptr;
    if ( continueTrace && sceneBackground != nullptr && nextNode->ends() ) {
        continueTrace = false;
    }

    if ( continueTrace ) {
        nextNode->ensureNext();

        // Recursive call
        tracePath(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, nextNode->next(), epsilon, flags);
    }

    return nextNode;
}

double
SamplerConfig::pathNodeConnect(
    const CameraRaySampler *camera,
    SimpleRaytracingPathNode *nodeX,
    SimpleRaytracingPathNode *nodeY,
    SamplerConfig *eyeConfig,
    SamplerConfig *lightConfig,
    CONNECT_FLAGS flags,
    double epsilon,
    int bsdfFlagsE,
    int bsdfFlagsL,
    Vector3Dd *pDirEl)
{
    SimpleRaytracingPathNode *nodeEP; // previous nodes
    SimpleRaytracingPathNode *nodeLP;
    double pdf;
    double pdfRR;
    double dist2;
    double dist;
    double geom;
    Vector3Dd dirLE;
    Vector3Dd dirEL;

    dirEL = (nodeY->m_hit.getPoint()).subtract(nodeX->m_hit.getPoint());
    dist2 = dirEL.lengthSquared();
    dist = java::Math::sqrt(dist2);
    dirEL = dirEL.multiplyByInverse(static_cast<double>(dist), epsilon);
    dirLE = dirEL.multiply(-1);

    if ( pDirEl ) {
        *pDirEl = dirEL;
    }

    // Always test the FOLLOW NEXT flags!
    nodeEP = nodeX->previous();
    nodeLP = nodeY->previous();

    if ( flags & CONNECT_EL ) {
        // pdf (E->L)

        // Determine the sampler
        if ( nodeX->m_depth < (eyeConfig->maxDepth - 1) ) {
            if ( nodeEP == nullptr ) {
                // nodeE is the eye -> use the pixel sampler !
                // -- Which pixel?
                pdf = eyeConfig->dirSampler->evalPDF(camera, nodeX, nodeY, epsilon);
                pdfRR = 1.0;
            } else {
                eyeConfig->surfaceSampler->evalPDF(camera, nodeX, nodeY, epsilon, bsdfFlagsE, &pdf, &pdfRR);
            }
        } else {
            pdf = 0.0;
            pdfRR = 0.0; // Light point cannot be generated from eye sub-path
        }

        nodeY->m_pdfFromNext = pdf;
        nodeY->m_rrPdfFromNext = pdfRR;

        if ( (flags & FILL_OTHER_PDF) && (nodeLP != nullptr) ) {
            if ( nodeX->m_depth < (eyeConfig->maxDepth - 2) ) {
                lightConfig->surfaceSampler->EvalPDFPrev(nodeX, nodeY, nodeLP,
                                                         bsdfFlagsE,
                                                         &pdf, &pdfRR, epsilon);
            } else {
                // nodeLP is too many bounces from the light
                pdf = 0.0;
                pdfRR = 0.0;
            }

            nodeLP->m_pdfFromNext = pdf;
            nodeLP->m_rrPdfFromNext = pdfRR;
        }

    }


    if ( flags & CONNECT_LE ) {
        // pdf (L->E)

        if ( nodeY->m_depth < (lightConfig->maxDepth - 1) ) {
            // Determine the sampler

            if ( nodeLP == nullptr ) {
                // nodeE is the light point -> use the dir sampler!
                pdf = lightConfig->dirSampler->evalPDF(camera, nodeY, nodeX, epsilon);
                pdfRR = 1.0;
            } else {
                lightConfig->surfaceSampler->evalPDF(camera, nodeY, nodeX, epsilon, bsdfFlagsL, &pdf, &pdfRR);
            }
        } else {
            pdf = 0.0;
            pdfRR = 0.0; // Eye point cannot be generated from light sub-path
        }

        nodeX->m_pdfFromNext = pdf;
        nodeX->m_rrPdfFromNext = pdfRR;

        if ( (flags & FILL_OTHER_PDF) && (nodeEP != nullptr) ) {
            if ( nodeY->m_depth < (lightConfig->maxDepth - 2) ) {
                lightConfig->surfaceSampler->EvalPDFPrev(nodeY, nodeX, nodeEP,
                                                         bsdfFlagsL,
                                                         &pdf, &pdfRR, epsilon);
            } else {
                // nodeEP is too many bounces from the light
                pdf = 0.0;
                pdfRR = 0.0;
            }

            nodeEP->m_pdfFromNext = pdf;
            nodeEP->m_rrPdfFromNext = pdfRR;
        }
    }

    // The bsdf in E and L are ALWAYS filled in

    // bsdf(EP->E->L)
    if ( nodeEP == nullptr ) {
        // Eye
        nodeX->m_bsdfEval = ColorRgb(1.0, 1.0, 1.0);
        nodeX->m_bsdfComp.Clear();
        nodeX->m_bsdfComp.Fill(nodeX->m_bsdfEval, ScatteringComponent::REFLECTION_DIFFUSE);
    } else {
        nodeX->m_bsdfEval = eyeConfig->surfaceSampler->DoBsdfEval(
            nodeX->m_useBsdf,
            &nodeX->m_hit,
            nodeX->m_inBsdf,
            nodeX->m_outBsdf,
            &nodeX->m_inDirF,
            &dirEL,
            bsdfFlagsE,
            &nodeX->m_bsdfComp,
            epsilon);
    }

    // bsdf LP->L->E reciprocity assumed!
    if ( nodeLP == nullptr ) {
        // nodeL is  light source
        if ( nodeY->m_hit.getMaterial() == nullptr || !nodeY->m_hit.getMaterial()->hasEmission() ) {
            nodeY->m_bsdfEval = ColorRgb(0.0, 0.0, 0.0);
        } else {
            bool shadingPointOk = false;
            SurfaceShadingPoint lightShadingPoint = nodeY->m_hit.shadingPoint(&shadingPointOk, epsilon);
            if ( !shadingPointOk ) {
                nodeY->m_bsdfEval = ColorRgb(0.0, 0.0, 0.0);
            } else {
            nodeY->m_bsdfEval = nodeY->m_hit.getMaterial()->emissionEvaluate(&lightShadingPoint, dirLE, bsdfFlagsL, nullptr);
            }
        }
        nodeY->m_bsdfComp.Clear();
        nodeY->m_bsdfComp.Fill(nodeY->m_bsdfEval, ScatteringComponent::REFLECTION_DIFFUSE);
    } else {
        nodeY->m_bsdfEval = lightConfig->surfaceSampler->DoBsdfEval(
            nodeY->m_useBsdf,
            &nodeY->m_hit,
            nodeY->m_inBsdf, nodeY->m_outBsdf,
            &nodeY->m_inDirF, &dirLE,
            bsdfFlagsL,
            &nodeY->m_bsdfComp,
            epsilon);
    }

    double cosA = -dirEL.dotProduct(nodeY->m_normal);
    geom = java::Math::abs(cosA * nodeX->m_normal.dotProduct(dirEL) / dist2);

    // Geom is always positive !  Visibility checking cannot be done
    // by checking cos signs because materials can be refractive.

    return geom;
}

#endif
