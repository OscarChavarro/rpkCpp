package vsdk.toolkit.app;

import vsdk.toolkit.scene.RadianceElementTable;
import vsdk.toolkit.app.options.GeneralOptions;
import vsdk.toolkit.galerkin.DiscontinuityMeshingRadianceMethod;
import vsdk.toolkit.galerkin.GalerkinRadianceMethod;
import vsdk.toolkit.raycasting.photonMap.PhotonMapConfig;
import vsdk.toolkit.raycasting.photonMap.PhotonMapRadianceMethod;
import vsdk.toolkit.raycasting.photonMap.PhotonMapState;
import vsdk.toolkit.raycasting.stochasticRaytracing.ElementHierarchyState;
import vsdk.toolkit.raycasting.stochasticRaytracing.RandomWalkRadianceMethod;
import vsdk.toolkit.raycasting.stochasticRaytracing.StochasticJacobiRadianceMethod;
import vsdk.toolkit.raycasting.stochasticRaytracing.StochasticRadiosityBasisState;
import vsdk.toolkit.raycasting.stochasticRaytracing.StochasticRelaxation;
import vsdk.toolkit.scene.RadianceMethod;
import vsdk.toolkit.scene.Scene;
import vsdk.toolkit.environment.geometry.elements.Patch;
import vsdk.toolkit.common.color.toneMapping.ToneMappingContext;

/**
Stuff common to all radiance methods
*/
public final class Radiance {
    private Radiance() {
    }

    /**
This routine sets the current radiance method to be used + initializes
*/
    public static void setRadianceMethod(
        RadianceMethod radianceMethod,
        Scene scene,
        ToneMappingContext toneMapOptions)
    {
        if ( radianceMethod != null ) {
            radianceMethod.terminate(scene.patchList);
            // Until we have radiance data convertors, we dispose of the old data and
            // allocate new data for the new method
            RadianceElementTable radianceElements = scene.getRadianceElements();
            radianceElements.setHierarchyView(null);
            for ( int i = 0; scene.patchList != null && i < scene.patchList.size(); i++ ) {
                radianceMethod.destroyPatchData(scene.patchList.get(i));
                radianceElements.set(scene.patchList.get(i).getFaceIndex(), null);
            }
            for ( int i = 0; scene.patchList != null && i < scene.patchList.size(); i++ ) {
                Patch patch = scene.patchList.get(i);
                radianceElements.set(patch.getFaceIndex(), radianceMethod.createPatchData(patch));
            }
            radianceElements.setHierarchyView(radianceMethod.getHierarchyView());
            radianceMethod.initialize(scene, toneMapOptions);
        }
    }

    /**
    The radiance method of --radiance-method, with the defaults of its
    module; RpkApplication.applyOptions writes the options given afterwards
    */
    public static RadianceMethod createRadianceMethod(
        GeneralOptions.RadianceMethodChoice method,
        StochasticRelaxation stochasticRelaxationState,
        ElementHierarchyState elementHierarchyState,
        StochasticRadiosityBasisState stochasticRadiosityBasisState,
        PhotonMapState photonMapState,
        PhotonMapConfig photonMapConfig)
    {
        switch ( method ) {
            case DISCONTINUITY_MESHING:
                return new DiscontinuityMeshingRadianceMethod();
            case STOCHASTIC_JACOBI:
                return new StochasticJacobiRadianceMethod(
                    stochasticRelaxationState,
                    elementHierarchyState,
                    stochasticRadiosityBasisState);
            case RANDOM_WALK:
                return new RandomWalkRadianceMethod(
                    stochasticRelaxationState,
                    elementHierarchyState,
                    stochasticRadiosityBasisState);
            case PHOTON_MAP:
                return new PhotonMapRadianceMethod(photonMapState, photonMapConfig);
            default:
                return new GalerkinRadianceMethod();
        }
    }
}
