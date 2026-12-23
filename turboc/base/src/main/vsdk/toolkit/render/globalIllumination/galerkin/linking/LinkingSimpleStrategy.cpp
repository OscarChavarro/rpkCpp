#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/formFactors/FormFactorStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/linking/LinkingSimpleStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/Shaft.h"

void
LinkingSimpleStrategy::createInitialLink(
    const GalerkinState *galerkinState,
    const GalerkinRole role,
    const GalerkinCandidateList **candidateList,
    GalerkinElement *topElement,
    AxisAlignedBoundingBox *topLevelBoundingBox,
    const int face,
    double epsilon)
{
    const GalerkinFaceTable *faces = galerkinState->getFaces();
    if ( !faces->getFace(face).facing(topElement->getFace()) ) {
        return;
    }

    GalerkinElement *rcv = NULL;
    GalerkinElement *src = NULL;
    GalerkinElement *topLevelElement = GalerkinElement::fromFaceIndex(galerkinState, face);
    switch ( role ) {
        case SOURCE:
            rcv = topLevelElement;
            src = topElement;
            break;
        case RECEIVER:
            rcv = topElement;
            src = topLevelElement;
            break;
        default:
            Logger::reportMessage("LinkingSimpleStrategy", Logger::FATAL_ERROR, "createInitialLink", "Impossible element role");
    }

    const GalerkinCandidateList *oldCandidateList = *candidateList;

    if ( (galerkinState->exactVisibility
       || galerkinState->shaftCullMode == ALWAYS_DO_SHAFT_CULLING)
       && oldCandidateList ) {
        Shaft shaft(faces, galerkinState->getGeometries());

        if ( galerkinState->exactVisibility ) {
            if ( rcv != NULL && src != NULL ) {
                ShaftPolygon rcvPolygon;
                ShaftPolygon srcPolygon;
                rcv->initPolygon(&rcvPolygon);
                src->initPolygon(&srcPolygon);
                shaft.constructFromPolygonToPolygon(&rcvPolygon, &srcPolygon, epsilon);
            }
        } else {
            AxisAlignedBoundingBox boundingBox = faces->getBounds(face);
            shaft.constructFromBoundingBoxes(topLevelBoundingBox, &boundingBox, epsilon);
        }

        shaft.setShaftOmit(topElement->getFaceIndex());
        shaft.setShaftOmit(face);
        GalerkinCandidateList *culled = new GalerkinCandidateList();
        shaft.doCulling(oldCandidateList, culled, galerkinState->shaftCullStrategy, epsilon);
        *candidateList = culled;

        if ( shaft.isCut() ) {
            // One face causes full occlusion
            delete culled;
            *candidateList = oldCandidateList;
            return;
        }
    }

    Interaction *link = Interaction::createWork(galerkinState);
    link->setReceiverElement(rcv);
    link->setSourceElement(src);

    if ( rcv != NULL ) {
        link->setNumOBasisFnctnORecv(rcv->getBasisSize());
    }

    if ( src != NULL ) {
        link->setNumOBasisFnctnOSrc(src->getBasisSize());
    }

    BOOLEAN isSceneGeometry = (*candidateList == galerkinState->getSceneWorld());
    BOOLEAN isClusteredGeometry = (*candidateList == galerkinState->getClusterWorld());
    const GalerkinCandidateList *geometryListReferences = *candidateList;
    FormFactorStrategy::cmptAreaTAreaFormFactorVis(
        galerkinState->getVisibilityWorkspace(),
        galerkinState->formFactorWorkspace,
        geometryListReferences,
        isSceneGeometry,
        isClusteredGeometry,
        link,
        galerkinState,
        epsilon);

    if ( galerkinState->exactVisibility || galerkinState->shaftCullMode == ALWAYS_DO_SHAFT_CULLING ) {
        if ( oldCandidateList != *candidateList ) {
            delete *candidateList;
        }
        *candidateList = oldCandidateList;
    }

    if ( link->getVisibility() > 0 ) {
        Interaction *newLink = Interaction::interactionDuplicate(link);
        // Store interactions with the source patch for the progressive radiosity method
        // and with the receiving patch for gathering methods
        if ( galerkinState->galerkinIterationMethod == SOUTH_WELL ) {
            if ( src != NULL ) {
                src->addInteraction(newLink);
            }
        } else if ( rcv != NULL ) {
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
    const GalerkinState *galerkinState,
    const GalerkinRole role,
    const GalerkinCandidateList **candidateList,
    GalerkinElement *topElement,
    AxisAlignedBoundingBox *topLevelBoundingBox,
    const int node,
    double epsilon)
{
    const GalerkinGeometryTable *geometries = galerkinState->getGeometries();
    const BOOLEAN bounded = geometries->isBounded(node);

    // Immediately return if the node is bounded and behind the plane of the patch for which interactions are created
    if ( bounded
        && geometries->getBounds(node).isBehindPlane(topElement->getFace().getNormal(), topElement->getFace().getPlaneConstant()) ) {
        return;
    }

    // If the node is bounded, do shaft culling, reducing the candidate list
    // which contains the possible occluder between a pair of patches for which
    // an initial link will need to be created
    const GalerkinCandidateList *oldCandidateList = *candidateList;

    if ( bounded && oldCandidateList ) {
        Shaft shaft(galerkinState->getFaces(), geometries);
        AxisAlignedBoundingBox boundingBox = geometries->getBounds(node);
        shaft.constructFromBoundingBoxes(topLevelBoundingBox, &boundingBox, epsilon);
        shaft.setShaftOmit(topElement->getFaceIndex());
        GalerkinCandidateList *culled = new GalerkinCandidateList();
        shaft.doCulling(oldCandidateList, culled, galerkinState->shaftCullStrategy, epsilon);
        *candidateList = culled;
    }

    // If the node is an aggregate, test each of its children nodes, if it
    // is a primitive, create an initial link with each face it consists of
    if ( geometries->isAggregate(node) ) {
        for ( int i = 0; i < geometries->getNumberOfItems(node); i++ ) {
            LinkingSimpleStrategy::geometryLink(
                galerkinState,
                role,
                candidateList,
                topElement,
                topLevelBoundingBox,
                geometries->getItem(node, i),
                epsilon);
        }
    } else {
        for ( int i = 0; i < geometries->getNumberOfItems(node); i++ ) {
            LinkingSimpleStrategy::createInitialLink(
                galerkinState,
                role,
                candidateList,
                topElement,
                topLevelBoundingBox,
                geometries->getItem(node, i),
                epsilon);
        }
    }

    if ( bounded && oldCandidateList ) {
        delete *candidateList;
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
    const GalerkinState *galerkinState,
    const GalerkinRole role,
    GalerkinElement *topElement,
    double epsilon)
{
    if ( topElement->getFlags() & GalerkinElementFlags::IS_CLUSTER_MASK ) {
        Logger::reportMessage("LinkingSimpleStrategy", Logger::FATAL_ERROR, "createInitialLinks", "cannot use this routine for cluster elements");
    }

    AxisAlignedBoundingBox topLevelBoundingBox = galerkinState->getFaces()->getBounds(topElement->getFaceIndex());

    const GalerkinCandidateList *candidateList = galerkinState->getClusterWorld();
    const ArrayList<int> &sceneWorld = galerkinState->getGeometries()->getSceneWorld();

    for ( int i = 0; i < sceneWorld.size(); i++ ) {
        LinkingSimpleStrategy::geometryLink(
            galerkinState,
            role,
            &candidateList,
            topElement,
            &topLevelBoundingBox,
            sceneWorld.get(i),
            epsilon);
    }
}
