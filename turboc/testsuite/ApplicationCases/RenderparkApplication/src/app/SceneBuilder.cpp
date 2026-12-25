#include <string.h>

#include "java/io/FileInputStream.h"
#include "java/lang/System.h"
#include "java/util/ArrayList.txx"
#include <stdio.h>
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/common/logging/LoggerFormat.h"
#include "vsdk/toolkit/scene/builder/PatchClusterOctreeNode.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMap.h"
#include "vsdk/toolkit/scene/builder/MeshSurfaceInitializer.h"
#include "vsdk/toolkit/environment/geometry/elements/PatchRadiometry.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfFileIncludeResolver.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfReader.h"
#include "vsdk/toolkit/render/RenderHookList.h"
#include "vsdk/toolkit/scene/builder/ScreenBuffer.h"
#include "app/Adaptation.h"
#include "app/Batch.h"
#include "app/Radiance.h"
#include "app/SceneBuilder.h"
#include "vsdk/toolkit/environment/material/ScatteringComponent.h"

void
SceneBuilder::sceneBldPtchAccumStats(
    Patch *patch,
    double *powerSum,
    double *reflectivitySum,
    double *totalArea,
    ColorRgb *maxSelfEmittedRadiance,
    ColorRgb *maxSelfEmittedPower)
{
    ColorRgb emittance = PatchRadiometry::averageEmittance(patch, ScatteringComponent::ALL);
    ColorRgb reflectance = PatchRadiometry::averageNormalAlbedo(patch, ScatteringComponent::SCATTERING_ALL);
    ColorRgb power(
        patch->getArea() * emittance.getR(),
        patch->getArea() * emittance.getG(),
        patch->getArea() * emittance.getB());

    *totalArea += patch->getArea();
    powerSum[0] += power.getR();
    powerSum[1] += power.getG();
    powerSum[2] += power.getB();
    reflectivitySum[0] += patch->getArea() * reflectance.getR();
    reflectivitySum[1] += patch->getArea() * reflectance.getG();
    reflectivitySum[2] += patch->getArea() * reflectance.getB();
    emittance = ColorRgb(
        emittance.getR() * (1.0 / ((double)(M_PI))),
        emittance.getG() * (1.0 / ((double)(M_PI))),
        emittance.getB() * (1.0 / ((double)(M_PI))));
    *maxSelfEmittedRadiance = ColorRgb(
        Math::max(emittance.getR(), maxSelfEmittedRadiance->getR()),
        Math::max(emittance.getG(), maxSelfEmittedRadiance->getG()),
        Math::max(emittance.getB(), maxSelfEmittedRadiance->getB()));
    *maxSelfEmittedPower = ColorRgb(
        Math::max(power.getR(), maxSelfEmittedPower->getR()),
        Math::max(power.getG(), maxSelfEmittedPower->getG()),
        Math::max(power.getB(), maxSelfEmittedPower->getB()));
}

void
SceneBuilder::sceneBuilderComputeStats(Scene *scene) {
    Vector3Dd zero;
    double powerSum[3] = {0.0, 0.0, 0.0};
    double reflectivitySum[3] = {0.0, 0.0, 0.0};
    ColorRgb BP(0.0, 0.0, 0.0);

    zero = Vector3Dd(0, 0, 0);

    double totalArea = 0.0;
    ColorRgb maxSelfEmittedRadiance(0.0, 0.0, 0.0);
    ColorRgb maxSelfEmittedPower(0.0, 0.0, 0.0);

    // Accumulate
    for ( int i = 0; i < scene->patchList->size(); i++ ) {
        SceneBuilder::sceneBldPtchAccumStats(
            scene->patchList->get(i),
            powerSum,
            reflectivitySum,
            &totalArea,
            &maxSelfEmittedRadiance,
            &maxSelfEmittedPower);
    }

    // Averages
    ColorRgb totalEmittedPower(powerSum[0], powerSum[1], powerSum[2]);
    const ColorRgb reflectivity(
        reflectivitySum[0] / totalArea,
        reflectivitySum[1] / totalArea,
        reflectivitySum[2] / totalArea);
    const ColorRgb averageAbsorption(
        1.0 - reflectivity.getR(),
        1.0 - reflectivity.getG(),
        1.0 - reflectivity.getB());
    ColorRgb estimatedAverageRadiance(
        totalEmittedPower.getR() / (((double)(M_PI)) * totalArea),
        totalEmittedPower.getG() / (((double)(M_PI)) * totalArea),
        totalEmittedPower.getB() / (((double)(M_PI)) * totalArea));

    // Include background radiation
    BP = ColorRgb(RpkBackground::backgroundPower(scene->background, &zero));
    BP = ColorRgb(
        BP.getR() * (1.0 / (4.0 * ((double)(M_PI)))),
        BP.getG() * (1.0 / (4.0 * ((double)(M_PI)))),
        BP.getB() * (1.0 / (4.0 * ((double)(M_PI)))));
    totalEmittedPower = ColorRgb(
        totalEmittedPower.getR() + BP.getR(),
        totalEmittedPower.getG() + BP.getG(),
        totalEmittedPower.getB() + BP.getB());
    estimatedAverageRadiance = ColorRgb(
        (estimatedAverageRadiance.getR() + BP.getR()) / averageAbsorption.getR(),
        (estimatedAverageRadiance.getG() + BP.getG()) / averageAbsorption.getG(),
        (estimatedAverageRadiance.getB() + BP.getB()) / averageAbsorption.getB());

    scene->setRadiometry(SceneRadiometry(
        totalArea,
        maxSelfEmittedRadiance,
        maxSelfEmittedPower,
        totalEmittedPower,
        estimatedAverageRadiance,
        reflectivity));
}

/**
Adds the background to the global light source patch list
*/
void
SceneBuilder::sceneBldAddBgTLightSrcList(Scene *scene) {
    if ( scene->background != NULL && scene->background->bkgPatch != NULL ) {
        scene->lightSourcePatchList->add(scene->background->bkgPatch);
    }
}

/**
Adds the patch to the global light source patch list if the patch is on
a light source (i.e. when the patch has a material and it emits)
*/
void
SceneBuilder::sceBldAddPtcTLigSrcLisIfLigSrc(ArrayList<Patch *> *lights, Patch *patch) {
    if ( patch != NULL
         && patch->getMaterial() != NULL
         && patch->getMaterial()->hasEmission() ) {
        lights->add(patch);
    }
}

/**
Build the global light source patch list
*/
void
SceneBuilder::sceneBldFillLightSrcPtchList(Scene *scene) {
    ArrayList<Patch *> *lights = new ArrayList<Patch *>();

    for ( int i = 0; i < scene->patchList->size(); i++ ) {
        SceneBuilder::sceBldAddPtcTLigSrcLisIfLigSrc(lights, scene->patchList->get(i));
    }

    SceneBuilder::sceneBldAddBgTLightSrcList(scene);
    scene->lightSourcePatchList = lights;
}

/**
Creates a hierarchical model of the discrete scene (the patches in the scene) using the simple
algorithm described in
- Per Christensen, "Hierarchical Techniques for Glossy Global Illumination",
  PhD Thesis, University of Washington, 1995, p 116
This hierarchy is often much more efficient for tracing rays and clustering radiosity algorithms
than the given hierarchy of bounding boxes. A pointer to the toplevel "cluster" is returned
*/
RpkGeometry *
SceneBuilder::sceneBldCreateClustHier(const ArrayList<Patch *> *patches, double epsilon) {
    PatchClusterOctreeNode *rootCluster;
    RpkGeometry *rootGeometry;

    // Create a toplevel cluster containing (references to) all the patches in the scene
    rootCluster = new PatchClusterOctreeNode(patches);

    // Split the toplevel cluster recursively into sub-clusters
    rootCluster->splitCluster(epsilon);
    //rootCluster->print(0);

    // Convert to a geometry hierarchy, disposing of clusters
    rootGeometry = rootCluster->convertClusterToGeometry(epsilon);

    delete rootCluster;
    return rootGeometry;
}

/**
Builds a linear list of patches making up all the geometries in the list, whether
they are primitive or not
*/
void
SceneBuilder::sceneBuilderPatchList(const ArrayList<RpkGeometry *> *geometryList, ArrayList<Patch *> *patchList) {
    for ( int i = 0; i < geometryList->size(); i++ ) {
        RpkGeometry *geometry = geometryList->get(i);
        if ( geometry->isCompound() ) {
            // Recursive case
            const Compound *compound = ((const Compound *)(geometry));
            SceneBuilder::sceneBuilderPatchList(compound->children, patchList);
        } else {
            // Trivial case
            const ArrayList<Patch *> *patchesFromNonCompounds = RpkGeometry::patchListReference(geometry);

            for ( int j = 0; patchesFromNonCompounds != NULL && j < patchesFromNonCompounds->size(); j++ ) {
                Patch *patch = patchesFromNonCompounds->get(j);
                if ( patch != NULL ) {
                    patchList->add(patch);
                }
            }
        }
    }
}

void
SceneBuilder::sceneBldFillFcsBackPntrs(const ArrayList<RpkGeometry *> *geometryList) {
    if ( geometryList == NULL ) {
        return;
    }
    for ( int i = 0; i < geometryList->size(); i++ ) {
        RpkGeometry *geometry = geometryList->get(i);
        if ( geometry == NULL ) {
            continue;
        }
        if ( geometry->isCompound() ) {
            const Compound *compound = ((const Compound *)(geometry));
            SceneBuilder::sceneBldFillFcsBackPntrs(compound->children);
            continue;
        }
        if ( geometry->className == SURFACE_MESH ) {
            MeshSurfaceInitializer::fillFacesBackPointers(((MeshSurface *)(geometry)));
        }
    }
}

bool
SceneBuilder::sceneBldValReadFile(
    const char *fileName,
    const char *fileRole)
{
    File file(fileName);
    if ( !file.exists() ) {
        Logger::reportMessage("SceneBuilder", Logger::ERROR, "SceneBuilder::sceneBuilderReadFile", LoggerFormat::format("Requested %s file '%s' does not exist", fileRole, fileName));
        return false;
    }
    if ( !file.isFile() ) {
        Logger::reportMessage("SceneBuilder", Logger::ERROR, "SceneBuilder::sceneBuilderReadFile", LoggerFormat::format("Requested %s file '%s' is not a regular file", fileRole, fileName));
        return false;
    }
    if ( !file.canRead() ) {
        Logger::reportMessage("SceneBuilder", Logger::ERROR, "SceneBuilder::sceneBuilderReadFile", LoggerFormat::format("Requested %s file '%s' is not readable", fileRole, fileName));
        return false;
    }

    FileInputStream input(fileName);
    const int firstByte = input.read();
    input.close();

    if ( firstByte < 0 ) {
        Logger::reportMessage("SceneBuilder", Logger::ERROR, "SceneBuilder::sceneBuilderReadFile", LoggerFormat::format("Requested %s file '%s' is empty", fileRole, fileName));
        return false;
    }

    return true;
}

/**
Tries to read the scene in the given file. Returns false if not successful.
Returns true if successful
*/
bool
SceneBuilder::sceneBuilderReadFile(
    const char *fileName,
    RpkBackground *background,
    const MgfReaderConfiguration &mgfConfiguration,
    MgfRpkSceneBuilder *mgfSceneBuilder,
    RadianceMethod *radianceMethod,
    Scene *scene,
    ToneMappingContext &toneMapOptions,
    double epsilon)
{
    // Check whether the file can be opened/read
    if ( !SceneBuilder::sceneBldValReadFile(fileName, "scene") ) {
        delete background;
        return false;
    }

    // Prepare if errors occur when reading the new scene will abort
    scene->geometryList = NULL;

    Patch::setNextId(1);
    if ( scene->background != NULL ) {
        delete scene->background;
    }
    scene->background = background;

    // Read the MGF scene through the RenderPark scene builder
    System::err.printf("Reading the scene from file '%s' ... \n", fileName);
    long long last = System::nanoTime();
    MgfFileIncludeResolver files;
    PersistenceElement *sceneFile = files.open(String(fileName));
    MgfReader::read(sceneFile, String(fileName), &files, mgfConfiguration, mgfSceneBuilder);
    delete sceneFile;
    scene->geometryList = mgfSceneBuilder->getGeometries();
    SceneBuilder::sceneBldFillFcsBackPntrs(scene->geometryList);

    long long t = System::nanoTime();
    System::err.printf(
        "Reading took %g secs.\n",
        ((double)(((double)(t - last)) / 1000000000.0)));
    last = t;

    // Check for errors
    if ( scene->geometryList == NULL || scene->geometryList->size() == 0 ) {
        return false; // Not successful
    }

    // Build the new patch list, this is duplicating already available
    // information and as such potentially dangerous, but we need it
    // so many times
    System::err.printf("Building patch list ... ");
    System::err.flush();

    scene->patchList = new ArrayList<Patch *>();
    SceneBuilder::sceneBuilderPatchList(scene->geometryList, scene->patchList);

    t = System::nanoTime();
    System::err.printf(
        "%g secs.\n",
        ((double)(((double)(t - last)) / 1000000000.0)));
    last = t;

    // Build the list of patches on light sources from the patch list
    System::err.printf("Building light source patch list ... ");
    System::err.flush();

    SceneBuilder::sceneBldFillLightSrcPtchList(scene);

    t = System::nanoTime();
    System::err.printf(
        "%g secs.\n",
        ((double)(((double)(t - last)) / 1000000000.0)));
    last = t;

    // Build a cluster hierarchy for the new scene
    System::err.printf("Building cluster hierarchy ... ");
    System::err.flush();

    scene->clusteredRootGeometry = SceneBuilder::sceneBldCreateClustHier(scene->patchList, epsilon);

    // The top-level clusters, as RenderPark's ClusteredWorld: the children of
    // the root cluster, or the root itself when it is not a compound
    if ( scene->clusteredRootGeometry->className == COMPOUND ) {
        const ArrayList<RpkGeometry *> *children = ((const Compound *)(scene->clusteredRootGeometry))->children;
        for ( int i = 0; children != NULL && i < children->size(); i++ ) {
            scene->clusteredGeometryList->add(children->get(i));
        }
    } else {
        scene->clusteredGeometryList->add(scene->clusteredRootGeometry);
        Logger::reportMessage("SceneBuilder", Logger::WARNING, "", "Strange clusters for this world ...");
    }

    // Dense face indices in depth-first order of the cluster hierarchy
    scene->buildFaceTable();

    t = System::nanoTime();
    System::err.printf(
        "%g secs.\n",
        ((double)(((double)(t - last)) / 1000000000.0)));
    last = t;

    // Create the scene query, over the index the -scene-acceleration option chose
    scene->buildSceneQuery();

    t = System::nanoTime();
    System::err.printf(
        "Scene index (%s) creation took %g secs.\n",
        SceneQuery::methodName(scene->getAccelerationMethod()),
        ((double)(((double)(t - last)) / 1000000000.0)));
    last = t;

    // Estimate average radiance, for radiance to display RGB conversion
    System::err.printf("Computing some scene statistics ... ");
    System::err.flush();

    SceneBuilder::sceneBuilderComputeStats(scene);
    const SceneRadiometry &radiometry = scene->getRadiometry();
    const Cie &colorSpace = toneMapOptions.getColorSpace();
    toneMapOptions.setReferenceLuminance(5.42 * ((1.0 - colorSpace.spectrumGray(
            radiometry.getAverageReflectivity().getR(),
            radiometry.getAverageReflectivity().getG(),
            radiometry.getAverageReflectivity().getB())) *
            colorSpace.spectrumLuminance(
            radiometry.getEstimatedAverageRadiance().getR(),
            radiometry.getEstimatedAverageRadiance().getG(),
            radiometry.getEstimatedAverageRadiance().getB())));

    t = System::nanoTime();
    System::err.printf(
        "%g secs.\n",
        ((double)(((double)(t - last)) / 1000000000.0)));
    last = t;

    // Initialize tone mapping
    System::err.printf("Initializing tone mapping ... ");
    System::err.flush();

    Adaptation::initSceneAdaptation(scene->patchList, radiometry, toneMapOptions, epsilon);

    t = System::nanoTime();
    System::err.printf(
        "%g secs.\n",
        ((double)(((double)(t - last)) / 1000000000.0)));
    last = t;

    // Print statistics report
    System::out.printf("\nStats: radiance.totalEmittedPower ................: %f W\n"
           "         radiance.estimatedAverageRadiance .........: %f W / sr\n"
           "         averageReflectivity ..............: %f\n"
           "         radiance.maxSelfEmittedRadiance ...........: %f W / sr\n"
           "         radiance.maxSelfEmittedPower ..............: %f W\n"
           "         toneMapOptions.realWorldAdaptionLuminance .........: %f cd / m2\n"
           "         totalArea ........................: %f m2\n",
           colorSpace.spectrumGray(radiometry.getTotalEmittedPower().getR(), radiometry.getTotalEmittedPower().getG(), radiometry.getTotalEmittedPower().getB()),
           colorSpace.spectrumGray(radiometry.getEstimatedAverageRadiance().getR(), radiometry.getEstimatedAverageRadiance().getG(), radiometry.getEstimatedAverageRadiance().getB()),
           colorSpace.spectrumGray(radiometry.getAverageReflectivity().getR(), radiometry.getAverageReflectivity().getG(), radiometry.getAverageReflectivity().getB()),
           colorSpace.spectrumGray(radiometry.getMaxSelfEmittedRadiance().getR(), radiometry.getMaxSelfEmittedRadiance().getG(), radiometry.getMaxSelfEmittedRadiance().getB()),
           colorSpace.spectrumGray(radiometry.getMaxSelfEmittedPower().getR(), radiometry.getMaxSelfEmittedPower().getG(), radiometry.getMaxSelfEmittedPower().getB()),
           toneMapOptions.getRealWorldAdaptionLuminance(),
           radiometry.getTotalArea());
    //scene->print();

    // Initialize radiance for the freshly loaded scene
    System::err.printf("Initializing radiance method ... ");
    System::err.flush();

    Radiance::setRadianceMethod(radianceMethod, scene, &toneMapOptions);

    t = System::nanoTime();
    System::err.printf(
        "%g secs.\n",
        ((double)(((double)(t - last)) / 1000000000.0)));

    // Remove possible render hooks
    RenderHookList::removeAllRenderHooks();

    mgfSceneBuilder->removeEmptyMeshSurfaces(scene->geometryList);

    System::err.printf("Initialisations done.\n");

    return true;
}

void
SceneBuilder::sceneBuilderCreateModel(
    const char *sceneFile,
    RpkBackground *background,
    const MgfReaderConfiguration &mgfConfiguration,
    MgfRpkSceneBuilder *mgfSceneBuilder,
    RadianceMethod *radianceMethod,
    Scene *scene,
    ToneMappingContext &toneMapOptions,
    double epsilon)
{
    if ( !SceneBuilder::sceneBuilderReadFile(sceneFile, background, mgfConfiguration, mgfSceneBuilder, radianceMethod, scene, toneMapOptions, epsilon) ) {
        System::exit(1);
    }
}
