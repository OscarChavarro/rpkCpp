/**
Stuff common to all radiance methods
*/

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/galerkin/GalerkinRadianceMethod.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/DiscontinuityMeshingRadianceMethod.h"
#ifdef RAYTRACING_ENABLED
    #include "vsdk/toolkit/raycasting/photonMap/PhotonMapRadianceMethod.h"
    #include "vsdk/toolkit/raycasting/stochasticRaytracing/RandomWalkRadianceMethod.h"
    #include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticJacobiRadianceMethod.h"
#endif
#include "Radiance.h"

/**
This routine sets the current radiance method to be used + initializes
*/
void
Radiance::setRadianceMethod(RadianceMethod *radianceMethod, Scene *scene, ToneMappingContext *toneMapOptions) {
    if ( radianceMethod != nullptr ) {
        radianceMethod->terminate(scene->patchList);
        // Until we have radiance data convertors, we dispose of the old data and
        // allocate new data for the new method
        RadianceElementTable *radianceElements = scene->getRadianceElements();
        radianceElements->setHierarchyView(nullptr);
        for ( int i = 0; scene->patchList != nullptr && i < scene->patchList->size(); i++ ) {
            radianceMethod->destroyPatchData(scene->patchList->get(i));
            radianceElements->set(scene->patchList->get(i)->getFaceIndex(), nullptr);
        }
        for ( int i = 0; scene->patchList != nullptr && i < scene->patchList->size(); i++ ) {
            Patch *patch = scene->patchList->get(i);
            radianceElements->set(patch->getFaceIndex(), radianceMethod->createPatchData(patch));
        }
        radianceElements->setHierarchyView(radianceMethod->getHierarchyView());
        radianceMethod->initialize(scene, toneMapOptions);
    }
}

RadianceMethod *
Radiance::createRadianceMethod(
        GeneralOptions::RadianceMethodChoice method
#ifdef RAYTRACING_ENABLED
        ,
        StochasticRelaxation &stochasticRelaxationState,
        ElementHierarchyState &elementHierarchyState,
        StochasticRadiosityBasisState &stochasticRadiosityBasisState,
        PhotonMapState &photonMapState,
        PhotonMapConfig &photonMapConfig
#endif
        )
{
    switch ( method ) {
        case GeneralOptions::DISCONTINUITY_MESHING:
            return new DiscontinuityMeshingRadianceMethod();
#ifdef RAYTRACING_ENABLED
        case GeneralOptions::STOCHASTIC_JACOBI:
            return new StochasticJacobiRadianceMethod(
                stochasticRelaxationState,
                elementHierarchyState,
                stochasticRadiosityBasisState);
        case GeneralOptions::RANDOM_WALK:
            return new RandomWalkRadianceMethod(
                stochasticRelaxationState,
                elementHierarchyState,
                stochasticRadiosityBasisState);
        case GeneralOptions::PHOTON_MAP:
            return new PhotonMapRadianceMethod(photonMapState, photonMapConfig);
#endif
        default:
            return new GalerkinRadianceMethod();
    }
}
