package vsdk.toolkit.galerkin.processing;

import java.util.ArrayList;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.galerkin.GalerkinElement;
import vsdk.toolkit.galerkin.GalerkinIterationMethod;
import vsdk.toolkit.galerkin.GalerkinRole;
import vsdk.toolkit.galerkin.GalerkinShaftCullMode;
import vsdk.toolkit.galerkin.GalerkinState;
import vsdk.toolkit.galerkin.Interaction;
import vsdk.toolkit.galerkin.Shaft;
import vsdk.toolkit.scene.ConvexPolygon;
import vsdk.toolkit.scene.Scene;
import vsdk.toolkit.skin.RpkAxisAlignedBoundingBox;
import vsdk.toolkit.environment.geometry.elements.ElementFlags;
import vsdk.toolkit.skin.RpkGeometry;
import vsdk.toolkit.environment.geometry.elements.Patch;

public class LinkingSimpleStrategy {
    private static void createInitialLink(
        Scene scene,
        GalerkinState galerkinState,
        GalerkinRole role,
        ArrayList<RpkGeometry>[] candidateList,
        GalerkinElement topElement,
        RpkAxisAlignedBoundingBox topLevelBoundingBox,
        Patch patch)
    {

        if ( !patch.facing(topElement.getPatch()) ) {
            return;
        }

        GalerkinElement receiverElement = null;
        GalerkinElement sourceElement = null;
        GalerkinElement topLevelElement = GalerkinElement.fromPatch(galerkinState, patch);

        switch ( role ) {
            case SOURCE:
                receiverElement = topLevelElement;
                sourceElement = topElement;
                break;
            case RECEIVER:
                receiverElement = topElement;
                sourceElement = topLevelElement;
                break;
            default:
                Logger.reportMessage(null, Logger.FATAL_ERROR, "createInitialLink", "Impossible element role");
        }

        ArrayList<RpkGeometry> oldCandidateList = candidateList[0];
        if ( (galerkinState.exactVisibility != 0
              || galerkinState.shaftCullMode == GalerkinShaftCullMode.ALWAYS_DO_SHAFT_CULLING)
             && oldCandidateList != null ) {
            Shaft shaft = new Shaft(scene.getFaceBounds());

            if ( galerkinState.exactVisibility != 0 ) {
                if ( receiverElement != null && sourceElement != null ) {
                    ConvexPolygon receiverPolygon = new ConvexPolygon();
                    ConvexPolygon sourcePolygon = new ConvexPolygon();
                    receiverElement.initPolygon(receiverPolygon);
                    sourceElement.initPolygon(sourcePolygon);
                    shaft.constructFromPolygonToPolygon(receiverPolygon, sourcePolygon);
                }
            }
            else {
                RpkAxisAlignedBoundingBox boundingBox = new RpkAxisAlignedBoundingBox();
                boundingBox.copyFrom(scene.getFaceBounds().get(patch.getFaceIndex()));
                shaft.constructFromBoundingBoxes(topLevelBoundingBox, boundingBox);
            }

            shaft.setShaftOmit(topElement.getPatch());
            shaft.setShaftOmit(patch);
            ArrayList<RpkGeometry> arr = new ArrayList<>();
            shaft.doCulling(oldCandidateList, arr, galerkinState.shaftCullStrategy);
            candidateList[0] = arr;

            if ( shaft.isCut() ) {
                Shaft.freeCandidateList(candidateList[0]);
                candidateList[0] = oldCandidateList;
                return;
            }
        }

        Interaction link = Interaction.createWork(galerkinState);
        link.setReceiverElement(receiverElement);
        link.setSourceElement(sourceElement);

        if ( receiverElement != null ) {
            link.setNumberOfBasisFunctionsOnReceiver(receiverElement.getBasisSize());
        }

        if ( sourceElement != null ) {
            link.setNumberOfBasisFunctionsOnSource(sourceElement.getBasisSize());
        }

        boolean isSceneGeometry = candidateList[0] == scene.geometryList;
        boolean isClusteredGeometry = candidateList[0] == scene.clusteredGeometryList;
        ArrayList<RpkGeometry> geometryListReferences = candidateList[0];
        FormFactorStrategy.computeAreaToAreaFormFactorVisibility(
            scene.getSceneQuery(),
            scene.getSceneQueryWorkspace(),
            galerkinState.formFactorWorkspace,
            geometryListReferences,
            isSceneGeometry,
            isClusteredGeometry,
            link,
            galerkinState);

        if ( galerkinState.exactVisibility != 0
             || galerkinState.shaftCullMode == GalerkinShaftCullMode.ALWAYS_DO_SHAFT_CULLING ) {
            if ( oldCandidateList != candidateList[0] ) {
                Shaft.freeCandidateList(candidateList[0]);
            }
            candidateList[0] = oldCandidateList;
        }

        if ( (link.getVisibility() & 0xFF) > 0 ) {
            Interaction newLink = Interaction.interactionDuplicate(link);

            // Store interactions with the source patch for the progressive radiosity
            // method and with the receiving patch for gathering methods.
            if ( galerkinState.galerkinIterationMethod == GalerkinIterationMethod.SOUTH_WELL ) {
                if ( sourceElement != null ) {
                    sourceElement.addInteraction(newLink);
                }
            }
            else if ( receiverElement != null ) {
                receiverElement.addInteraction(newLink);
            }
        }

        Interaction.releaseWork(link);
    }

    private static void geometryLink(
        Scene scene,
        GalerkinState galerkinState,
        GalerkinRole role,
        ArrayList<RpkGeometry>[] candidateList,
        GalerkinElement topElement,
        RpkAxisAlignedBoundingBox topLevelBoundingBox,
        RpkGeometry geometry)
    {

        // Immediately return if the geometry is bounded and behind the plane
        // of the patch for which interactions are created.
        if ( geometry.bounded
             && geometry.getBoundingBox().behindPlane(topElement.getPatch().getNormal(), topElement.getPatch().getPlaneConstant()) ) {
            return;
        }

        // If the geometry is bounded, do shaft culling, reducing the candidate
        // list which contains possible occluders between patch pairs.
        ArrayList<RpkGeometry> oldCandidateList = candidateList[0];
        if ( geometry.bounded && oldCandidateList != null ) {
            Shaft shaft = new Shaft(scene.getFaceBounds());
            RpkAxisAlignedBoundingBox boundingBox = geometry.getBoundingBox();
            shaft.constructFromBoundingBoxes(topLevelBoundingBox, boundingBox);
            shaft.setShaftOmit(topElement.getPatch());
            ArrayList<RpkGeometry> arr = new ArrayList<>();
            shaft.doCulling(oldCandidateList, arr, galerkinState.shaftCullStrategy);
            candidateList[0] = arr;
        }

        // If the geometry is an aggregate, test each child. If it is primitive,
        // create an initial link with each patch it consists of.
        if ( geometry.isCompound() ) {
            ArrayList<RpkGeometry> geometryList = RpkGeometry.primitiveListCopy(geometry);
            for ( int i = 0; geometryList != null && i < geometryList.size(); i++ ) {
                geometryLink(
                    scene,
                    galerkinState,
                    role,
                    candidateList,
                    topElement,
                    topLevelBoundingBox,
                    geometryList.get(i));
            }
        }
        else {
            ArrayList<Patch> patchList = RpkGeometry.patchListReference(geometry);
            for ( int i = 0; patchList != null && i < patchList.size(); i++ ) {
                createInitialLink(
                    scene,
                    galerkinState,
                    role,
                    candidateList,
                    topElement,
                    topLevelBoundingBox,
                    patchList.get(i));
            }
        }

        if ( geometry.bounded && oldCandidateList != null ) {
            Shaft.freeCandidateList(candidateList[0]);
        }
        candidateList[0] = oldCandidateList;
    }

    public static void createInitialLinks(
        Scene scene,
        GalerkinState galerkinState,
        GalerkinRole role,
        GalerkinElement topElement)
    {

        if ( (topElement.getFlags() & ElementFlags.IS_CLUSTER_MASK) != 0 ) {
            Logger.reportMessage(null, Logger.FATAL_ERROR, "createInitialLinks", "cannot use this routine for cluster elements");
        }

        RpkAxisAlignedBoundingBox topLevelBoundingBox = new RpkAxisAlignedBoundingBox();
        topLevelBoundingBox.copyFrom(scene.getFaceBounds().get(topElement.getPatch().getFaceIndex()));

        @SuppressWarnings("unchecked")
        ArrayList<RpkGeometry>[] candidateList = (ArrayList<RpkGeometry>[])new ArrayList<?>[1];
        candidateList[0] = scene.clusteredGeometryList;

        for ( int i = 0; scene.geometryList != null && i < scene.geometryList.size(); i++ ) {
            geometryLink(
                scene,
                galerkinState,
                role,
                candidateList,
                topElement,
                topLevelBoundingBox,
                scene.geometryList.get(i));
        }
    }
}
