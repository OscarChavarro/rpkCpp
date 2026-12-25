#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/formFactors/FormFactorStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/linking/LinkingSimpleStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/Shaft.h"

void
LinkingSimpleStrategy::createInitialLink(
    const GalerkinState *galerkinStateRef,
    const GalerkinRole role,
    const GalerkinCandidateList **candidateListRef,
    GalerkinElement *topElementRef,
    AxisAlignedBoundingBox *topLevelBoundingBoxRef,
    const int face,
    double epsilon)
{
    /// BORROW: result of `GalerkinState::getFaces`; valid in this function; never deleted here.
    const GalerkinFaceTable *facesRef = galerkinStateRef->getFaces();
    if ( !facesRef->getFace(face).facing(topElementRef->getFace()) ) {
        return;
    }

    /// BORROW: `topLevelElementRef`, parameter `topElementRef`; valid in this function; never
    /// deleted here.
    GalerkinElement *rcvRef = NULL;
    /// BORROW: `topLevelElementRef`, parameter `topElementRef`; valid in this function; never
    /// deleted here.
    GalerkinElement *srcRef = NULL;
    /// BORROW: result of `GalerkinElement::fromFaceIndex`; valid in this function; never deleted
    /// here.
    GalerkinElement *topLevelElementRef = GalerkinElement::fromFaceIndex(galerkinStateRef, face);
    switch ( role ) {
        case SOURCE:
            rcvRef = topLevelElementRef;
            srcRef = topElementRef;
            break;
        case RECEIVER:
            rcvRef = topElementRef;
            srcRef = topLevelElementRef;
            break;
        default:
            Logger::reportMessage("LinkingSimpleStrategy", Logger::FATAL_ERROR, "createInitialLink", "Impossible element role");
    }

    /// BORROW: element of `candidateListRef`; valid in this function; never deleted here.
    const GalerkinCandidateList *oldCandidateListRef = *candidateListRef;

    if ( (galerkinStateRef->getExactVisibility()
       || galerkinStateRef->getShaftCullMode() == ALWAYS_DO_SHAFT_CULLING)
       && oldCandidateListRef ) {
        Shaft shaft(facesRef, galerkinStateRef->getGeometries());

        // The shaft keeps the address of this box until the culling ends
        AxisAlignedBoundingBox boundingBox = facesRef->getBounds(face);
        if ( galerkinStateRef->getExactVisibility() ) {
            if ( rcvRef != NULL && srcRef != NULL ) {
                ShaftPolygon rcvPolygon;
                ShaftPolygon srcPolygon;
                rcvRef->initPolygon(&rcvPolygon);
                srcRef->initPolygon(&srcPolygon);
                shaft.constructFromPolygonToPolygon(&rcvPolygon, &srcPolygon, epsilon);
            }
        } else {
            shaft.constructFromBoundingBoxes(topLevelBoundingBoxRef, &boundingBox, epsilon);
        }

        shaft.setShaftOmit(topElementRef->getFaceIndex());
        shaft.setShaftOmit(face);
        /// OWN: new list used as the candidate list during this call; deleted before it returns.
        GalerkinCandidateList *culled = new GalerkinCandidateList();
        shaft.doCulling(oldCandidateListRef, culled, galerkinStateRef->getShaftCullStrategy(), epsilon);
        *candidateListRef = culled;

        if ( shaft.isCut() ) {
            // One face causes full occlusion
            delete culled;
            *candidateListRef = oldCandidateListRef;
            return;
        }
    }

    /// BORROW: result of `Interaction::createWork`; valid in this function; never deleted here.
    Interaction *linkRef = Interaction::createWork(galerkinStateRef);
    linkRef->setReceiverElement(rcvRef);
    linkRef->setSourceElement(srcRef);

    if ( rcvRef != NULL ) {
        linkRef->setNumOBasisFnctnORecv(rcvRef->getBasisSize());
    }

    if ( srcRef != NULL ) {
        linkRef->setNumOBasisFnctnOSrc(srcRef->getBasisSize());
    }

    BOOLEAN isSceneGeometry = (*candidateListRef == galerkinStateRef->getSceneWorld());
    BOOLEAN isClusteredGeometry = (*candidateListRef == galerkinStateRef->getClusterWorld());
    /// BORROW: element of `candidateListRef`; valid in this function; never deleted here.
    const GalerkinCandidateList *geometryListReferencesRef = *candidateListRef;
    FormFactorStrategy::cmptAreaTAreaFormFactorVis(
        galerkinStateRef->getVisibilityWorkspace(),
        galerkinStateRef->getFormFactorWorkspace(),
        geometryListReferencesRef,
        isSceneGeometry,
        isClusteredGeometry,
        linkRef,
        galerkinStateRef,
        epsilon);

    if ( galerkinStateRef->getExactVisibility() || galerkinStateRef->getShaftCullMode() == ALWAYS_DO_SHAFT_CULLING ) {
        if ( oldCandidateListRef != *candidateListRef ) {
            delete *candidateListRef;
        }
        *candidateListRef = oldCandidateListRef;
    }

    if ( linkRef->getVisibility() > 0 ) {
        /// BORROW: result of `Interaction::interactionDuplicate`; valid in this function; never
        /// deleted here.
        Interaction *newLinkRef = Interaction::interactionDuplicate(linkRef);
        // Store interactions with the source patch for the progressive radiosity method
        // and with the receiving patch for gathering methods
        if ( galerkinStateRef->getGalerkinIterationMethod() == SOUTH_WELL ) {
            if ( srcRef != NULL ) {
                srcRef->addInteraction(newLinkRef);
            }
        } else if ( rcvRef != NULL ) {
            rcvRef->addInteraction(newLinkRef);
        }
    }

    Interaction::releaseWork(linkRef);
}

/**
Yes... we exploit the hierarchical structure of the scene during initial linking
*/
void
LinkingSimpleStrategy::geometryLink(
    const GalerkinState *galerkinStateRef,
    const GalerkinRole role,
    const GalerkinCandidateList **candidateListRef,
    GalerkinElement *topElementRef,
    AxisAlignedBoundingBox *topLevelBoundingBoxRef,
    const int node,
    double epsilon)
{
    /// BORROW: result of `GalerkinState::getGeometries`; valid in this function; never deleted
    /// here.
    const GalerkinGeometryTable *geometriesRef = galerkinStateRef->getGeometries();
    const BOOLEAN bounded = geometriesRef->isBounded(node);

    // Immediately return if the node is bounded and behind the plane of the patch for which interactions are created
    if ( bounded
        && geometriesRef->getBounds(node).isBehindPlane(topElementRef->getFace().getNormal(), topElementRef->getFace().getPlaneConstant()) ) {
        return;
    }

    // If the node is bounded, do shaft culling, reducing the candidate list
    // which contains the possible occluder between a pair of patches for which
    // an initial link will need to be created
    /// BORROW: element of `candidateListRef`; valid in this function; never deleted here.
    const GalerkinCandidateList *oldCandidateListRef = *candidateListRef;

    if ( bounded && oldCandidateListRef ) {
        Shaft shaft(galerkinStateRef->getFaces(), geometriesRef);
        AxisAlignedBoundingBox boundingBox = geometriesRef->getBounds(node);
        shaft.constructFromBoundingBoxes(topLevelBoundingBoxRef, &boundingBox, epsilon);
        shaft.setShaftOmit(topElementRef->getFaceIndex());
        /// OWN: new list used as the candidate list during this call; deleted before it returns.
        GalerkinCandidateList *culled = new GalerkinCandidateList();
        shaft.doCulling(oldCandidateListRef, culled, galerkinStateRef->getShaftCullStrategy(), epsilon);
        *candidateListRef = culled;
    }

    // If the node is an aggregate, test each of its children nodes, if it
    // is a primitive, create an initial link with each face it consists of
    if ( geometriesRef->isAggregate(node) ) {
        for ( int i = 0; i < geometriesRef->getNumberOfItems(node); i++ ) {
            LinkingSimpleStrategy::geometryLink(
                galerkinStateRef,
                role,
                candidateListRef,
                topElementRef,
                topLevelBoundingBoxRef,
                geometriesRef->getItem(node, i),
                epsilon);
        }
    } else {
        for ( int i = 0; i < geometriesRef->getNumberOfItems(node); i++ ) {
            LinkingSimpleStrategy::createInitialLink(
                galerkinStateRef,
                role,
                candidateListRef,
                topElementRef,
                topLevelBoundingBoxRef,
                geometriesRef->getItem(node, i),
                epsilon);
        }
    }

    if ( bounded && oldCandidateListRef ) {
        delete *candidateListRef;
    }
    *candidateListRef = oldCandidateListRef;
}

/**
Creates the initial interactions for a top level element which is
considered to be a SOURCE or RECEIVER according to 'role'. Interactions
are stored at element for both source and receiver when doing gathering and at the
source element only when doing shooting
*/
void
LinkingSimpleStrategy::createInitialLinks(
    const GalerkinState *galerkinStateRef,
    const GalerkinRole role,
    GalerkinElement *topElementRef,
    double epsilon)
{
    if ( topElementRef->getFlags() & GalerkinElementFlags::IS_CLUSTER_MASK ) {
        Logger::reportMessage("LinkingSimpleStrategy", Logger::FATAL_ERROR, "createInitialLinks", "cannot use this routine for cluster elements");
    }

    AxisAlignedBoundingBox topLevelBoundingBox = galerkinStateRef->getFaces()->getBounds(topElementRef->getFaceIndex());

    /// BORROW: result of `GalerkinState::getClusterWorld`; valid in this function; never deleted
    /// here.
    const GalerkinCandidateList *candidateListRef = galerkinStateRef->getClusterWorld();
    const ArrayList<int> &sceneWorld = galerkinStateRef->getGeometries()->getSceneWorld();

    for ( int i = 0; i < sceneWorld.size(); i++ ) {
        LinkingSimpleStrategy::geometryLink(
            galerkinStateRef,
            role,
            &candidateListRef,
            topElementRef,
            &topLevelBoundingBox,
            sceneWorld.get(i),
            epsilon);
    }
}
