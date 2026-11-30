#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/memoryManagement/MemoryPool.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/galerkin/processing/FormFactorStrategy.h"
#include "vsdk/toolkit/galerkin/processing/LinkingSimpleStrategy.h"
#include "vsdk/toolkit/galerkin/Shaft.h"

void
LinkingSimpleStrategy::createInitialLink(
    const Scene *scene,
    const GalerkinState *galerkinState,
    const GalerkinRole role,
    java::ArrayList<RpkGeometry *> **candidateList,
    GalerkinElement *topElement,
    RpkAxisAlignedBoundingBox *topLevelBoundingBox,
    Patch *patch,
    double epsilon)
{
    if ( !patch->facing(topElement->getPatch()) ) {
        return;
    }

    GalerkinElement *rcv = nullptr;
    GalerkinElement *src = nullptr;
    GalerkinElement *topLevelElement = GalerkinElement::fromPatch(galerkinState, patch);
    switch ( role ) {
        case GalerkinRole::SOURCE:
            rcv = topLevelElement;
            src = topElement;
            break;
        case GalerkinRole::RECEIVER:
            rcv = topElement;
            src = topLevelElement;
            break;
        default:
            Logger::reportMessage("LinkingSimpleStrategy", Logger::FATAL_ERROR, "createInitialLink", "Impossible element role");
    }

    java::ArrayList<RpkGeometry *> *oldCandidateList = *candidateList;

    if ( (galerkinState->exactVisibility
       || galerkinState->shaftCullMode == GalerkinShaftCullMode::ALWAYS_DO_SHAFT_CULLING)
       && oldCandidateList ) {
        Shaft shaft(scene->getFaceBounds());

        if ( galerkinState->exactVisibility ) {
            if ( rcv != nullptr && src != nullptr ) {
                ConvexPolygon rcvPolygon;
                ConvexPolygon srcPolygon;
                rcv->initPolygon(&rcvPolygon);
                src->initPolygon(&srcPolygon);
                shaft.constructFromPolygonToPolygon(&rcvPolygon, &srcPolygon, epsilon);
            }
        } else {
            RpkAxisAlignedBoundingBox boundingBox = scene->getFaceBounds()->get(patch->getFaceIndex());
            shaft.constructFromBoundingBoxes(topLevelBoundingBox, &boundingBox, epsilon);
        }

        shaft.setShaftOmit(topElement->getPatch());
        shaft.setShaftOmit(patch);
        java::ArrayList<RpkGeometry*> *arr = new java::ArrayList<RpkGeometry*>();
        shaft.doCulling(oldCandidateList, arr, galerkinState->shaftCullStrategy, epsilon);
        *candidateList = arr;

        if ( shaft.isCut() ) {
            // One patch causes full occlusion
            Shaft::freeCandidateList(*candidateList);
            *candidateList = oldCandidateList;
            return;
        }
    }

    Interaction *link = Interaction::createWork(galerkinState);
    link->setReceiverElement(rcv);
    link->setSourceElement(src);

    if ( rcv != nullptr ) {
        link->setNumberOfBasisFunctionsOnReceiver(rcv->getBasisSize());
    }

    if ( src != nullptr ) {
        link->setNumberOfBasisFunctionsOnSource(src->getBasisSize());
    }

    bool isSceneGeometry = (*candidateList == scene->geometryList);
    bool isClusteredGeometry = (*candidateList == scene->clusteredGeometryList);
    const java::ArrayList<RpkGeometry *> *geometryListReferences = *candidateList;
    FormFactorStrategy::computeAreaToAreaFormFactorVisibility(
        scene->getSceneQuery(),
        scene->getSceneQueryWorkspace(),
        galerkinState->formFactorWorkspace,
        geometryListReferences,
        isSceneGeometry,
        isClusteredGeometry,
        link,
        galerkinState,
        epsilon);

    if ( galerkinState->exactVisibility || galerkinState->shaftCullMode == ALWAYS_DO_SHAFT_CULLING ) {
        if ( oldCandidateList != *candidateList ) {
            Shaft::freeCandidateList(*candidateList);
        }
        *candidateList = oldCandidateList;
    }

    if ( link->getVisibility() > 0 ) {
        Interaction *newLink = Interaction::interactionDuplicate(link);
        // Store interactions with the source patch for the progressive radiosity method
        // and with the receiving patch for gathering methods
        if ( galerkinState->galerkinIterationMethod == SOUTH_WELL ) {
            if ( src != nullptr ) {
                src->addInteraction(newLink);
            }
        } else if ( rcv != nullptr ) {
            rcv->addInteraction(newLink);
        }
    }

    Interaction::releaseWork(link);
}

/**
Yes... we exploit the hierarchical structure of the scene during initial linking
*/
void
LinkingSimpleStrategy::geometryLink(
    const Scene *scene,
    const GalerkinState *galerkinState,
    const GalerkinRole role,
    java::ArrayList<RpkGeometry *> **candidateList,
    GalerkinElement *topElement,
    RpkAxisAlignedBoundingBox *topLevelBoundingBox,
    RpkGeometry *geometry,
    double epsilon)
{
    // Immediately return if the Geometry is bounded and behind the plane of the patch for which interactions are created
    if ( geometry->bounded
        && geometry->getBoundingBox().behindPlane(topElement->getPatch()->getNormal(), topElement->getPatch()->getPlaneConstant()) ) {
        return;
    }

    // If the geometry is bounded, do shaft culling, reducing the candidate list
    // which contains the possible occluder between a pair of patches for which
    // an initial link will need to be created
    java::ArrayList<RpkGeometry *> *oldCandidateList = *candidateList;

    if ( geometry->bounded && oldCandidateList ) {
        Shaft shaft(scene->getFaceBounds());
        RpkAxisAlignedBoundingBox boundingBox = geometry->getBoundingBox();
        shaft.constructFromBoundingBoxes(topLevelBoundingBox, &boundingBox, epsilon);
        shaft.setShaftOmit(topElement->getPatch());
        java::ArrayList<RpkGeometry*> *arr = new java::ArrayList<RpkGeometry*>();
        shaft.doCulling(oldCandidateList, arr, galerkinState->shaftCullStrategy, epsilon);
        *candidateList = arr;
    }

    // If the Geometry is an aggregate, test each of its children GEOMs, if it
    // is a primitive, create an initial link with each patch it consists of
    if ( geometry->isCompound() ) {
        java::ArrayList<RpkGeometry *> *geometryList = RpkGeometry::primitiveListCopy(geometry);
        for ( int i = 0; geometryList != nullptr && i < geometryList->size(); i++ ) {
            LinkingSimpleStrategy::geometryLink(
                scene,
                galerkinState,
                role,
                candidateList,
                topElement,
                topLevelBoundingBox,
                geometryList->get(i),
                epsilon);
        }
        delete geometryList;
    } else {
        const java::ArrayList<Patch *> *patchList = RpkGeometry::patchListReference(geometry);
        for ( int i = 0; patchList != nullptr && i < patchList->size(); i++ ) {
            LinkingSimpleStrategy::createInitialLink(
                scene,
                galerkinState,
                role,
                candidateList,
                topElement,
                topLevelBoundingBox,
                patchList->get(i),
                epsilon);
        }
    }

    if ( geometry->bounded && oldCandidateList ) {
        Shaft::freeCandidateList(*candidateList);
    }
    *candidateList = oldCandidateList;
}

/**
Creates the initial interactions for a top level element which is
considered to be a SOURCE or RECEIVER according to 'role'. Interactions
are stored at element for both source and receiver when doing gathering and at the
source element only when doing shooting
*/
void
LinkingSimpleStrategy::createInitialLinks(
    const Scene *scene,
    const GalerkinState *galerkinState,
    const GalerkinRole role,
    GalerkinElement *topElement,
    double epsilon)
{
    if ( topElement->getFlags() & ElementFlags::IS_CLUSTER_MASK ) {
        Logger::reportMessage("LinkingSimpleStrategy", Logger::FATAL_ERROR, "createInitialLinks", "cannot use this routine for cluster elements");
    }

    RpkAxisAlignedBoundingBox topLevelBoundingBox = scene->getFaceBounds()->get(topElement->getPatch()->getFaceIndex());

    java::ArrayList<RpkGeometry *> *candidateList = scene->clusteredGeometryList;

    for ( int i = 0; scene->geometryList != nullptr && i < scene->geometryList->size(); i++ ) {
        LinkingSimpleStrategy::geometryLink(
            scene,
            galerkinState,
            role,
            &candidateList,
            topElement,
            &topLevelBoundingBox,
            scene->geometryList->get(i),
            epsilon);
    }
}
