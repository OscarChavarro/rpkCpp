/**
Stuff common to all radiance methods
*/

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/galerkin/GalerkinRadianceMethod.h"
#include "options/OptionsGroupRadiance.h"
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

/**
Parses (and consumes) command line options for radiance
computation
*/
void
Radiance::radianceParseOptions(
        int *argc,
        char **argv,
        RadianceMethod **newRadianceMethod
#ifdef RAYTRACING_ENABLED
        ,
        StochasticRelaxation &stochasticRelaxationState,
        ElementHierarchyState &elementHierarchyState,
        StochasticRadiosityBasisState &stochasticRadiosityBasisState,
        PhotonMapState &photonMapState,
        PhotonMapConfig &photonMapConfig,
        RayMatterState &rayMatterState,
        BidirectionalPathTracingState &bidirectionalPathState,
        StochasticRayTracingState &stochasticRayTracingState
#endif
        )
{
    OptionsGroupRadiance::parse(
        argc,
        argv,
        newRadianceMethod
#ifdef RAYTRACING_ENABLED
        ,
        stochasticRelaxationState,
        elementHierarchyState,
        stochasticRadiosityBasisState,
        photonMapState,
        photonMapConfig,
        rayMatterState,
        bidirectionalPathState,
        stochasticRayTracingState
#endif
        );

    if ( *newRadianceMethod != nullptr ) {
        if ( (*newRadianceMethod)->className == RadianceMethodAlgorithm::GALERKIN ) {
            GalerkinRadianceMethod *galerkinRadianceMethod = static_cast<GalerkinRadianceMethod *>(*newRadianceMethod);
            galerkinRadianceMethod->setStrategy();
        }
        (*newRadianceMethod)->parseOptions(argc, argv);
    }
}
