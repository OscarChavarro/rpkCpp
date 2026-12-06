#include <string.h>

#include "java/io/FileInputStream.h"
#include "java/lang/System.h"
#include "java/util/ArrayList.txx"
#include <stdio.h>
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/common/logging/LoggerFormat.h"
#include "vsdk/toolkit/common/statistics/Statistics.h"
#include "vsdk/toolkit/scene/PatchClusterOctreeNode.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMap.h"
#include "vsdk/toolkit/numericalAnalysis/MeshSurfaceVisitor.h"
#include "vsdk/toolkit/numericalAnalysis/PatchVisitor.h"
#include "vsdk/toolkit/io/mgf/MgfParserLoader.h"
#include "vsdk/toolkit/render/RenderHookList.h"
#include "vsdk/toolkit/render/ScreenBuffer.h"
#include "app/Adaptation.h"
#include "app/Batch.h"
#include "app/options/OptionsGroupCore.h"
#include "app/Radiance.h"
#include "app/SceneBuilder.h"

void
SceneBuilder::sceneBldPtchAccumStats(Patch *patch) {
    ColorRgb emittance = PatchVisitor::averageEmittance(patch, XxdfComponentFlagInfo::ALL_COMPONENTS);
    ColorRgb reflectance = PatchVisitor::averageNormalAlbedo(patch, BsdfComponentInfo::BSDF_ALL_COMPONENTS);
    ColorRgb power(
        patch->area * emittance.getR(),
        patch->area * emittance.getG(),
        patch->area * emittance.getB());

    Statistics::instance().radiance.totalArea += patch->area;
    Statistics::instance().radiance.totalEmittedPower = ColorRgb(
        Statistics::instance().radiance.totalEmittedPower.getR() + power.getR(),
        Statistics::instance().radiance.totalEmittedPower.getG() + power.getG(),
        Statistics::instance().radiance.totalEmittedPower.getB() + power.getB());
    Statistics::instance().radiance.averageReflectivity = ColorRgb(
        Statistics::instance().radiance.averageReflectivity.getR() + patch->area * reflectance.getR(),
        Statistics::instance().radiance.averageReflectivity.getG() + patch->area * reflectance.getG(),
        Statistics::instance().radiance.averageReflectivity.getB() + patch->area * reflectance.getB());
    emittance = ColorRgb(
        emittance.getR() * (1.0 / ((double)(M_PI))),
        emittance.getG() * (1.0 / ((double)(M_PI))),
        emittance.getB() * (1.0 / ((double)(M_PI))));
    Statistics::instance().radiance.maxSelfEmittedRadiance = ColorRgb(
        Math::max(emittance.getR(), Statistics::instance().radiance.maxSelfEmittedRadiance.getR()),
        Math::max(emittance.getG(), Statistics::instance().radiance.maxSelfEmittedRadiance.getG()),
        Math::max(emittance.getB(), Statistics::instance().radiance.maxSelfEmittedRadiance.getB()));
    Statistics::instance().radiance.maxSelfEmittedPower = ColorRgb(
        Math::max(power.getR(), Statistics::instance().radiance.maxSelfEmittedPower.getR()),
        Math::max(power.getG(), Statistics::instance().radiance.maxSelfEmittedPower.getG()),
        Math::max(power.getB(), Statistics::instance().radiance.maxSelfEmittedPower.getB()));
}

void
SceneBuilder::sceneBuilderComputeStats(Scene *scene) {
    Vector3Dd zero;
    ColorRgb one(1.0, 1.0, 1.0);
    ColorRgb averageAbsorption(0.0, 0.0, 0.0);
    ColorRgb BP(0.0, 0.0, 0.0);

    zero = Vector3Dd(0, 0, 0);

    // Initialize
    Statistics::instance().radiance.totalEmittedPower = ColorRgb(0.0, 0.0, 0.0);
    Statistics::instance().radiance.averageReflectivity = ColorRgb(0.0, 0.0, 0.0);
    Statistics::instance().radiance.maxSelfEmittedRadiance = ColorRgb(0.0, 0.0, 0.0);
    Statistics::instance().radiance.maxSelfEmittedPower = ColorRgb(0.0, 0.0, 0.0);
    Statistics::instance().radiance.totalArea = 0.0;

    // Accumulate
    for ( int i = 0; i < scene->patchList->size(); i++ ) {
        SceneBuilder::sceneBldPtchAccumStats(scene->patchList->get(i));
    }

    // Averages
    Statistics::instance().radiance.averageReflectivity = ColorRgb(
        Statistics::instance().radiance.averageReflectivity.getR() / Statistics::instance().radiance.totalArea,
        Statistics::instance().radiance.averageReflectivity.getG() / Statistics::instance().radiance.totalArea,
        Statistics::instance().radiance.averageReflectivity.getB() / Statistics::instance().radiance.totalArea);
    averageAbsorption = ColorRgb(
        one.getR() - Statistics::instance().radiance.averageReflectivity.getR(),
        one.getG() - Statistics::instance().radiance.averageReflectivity.getG(),
        one.getB() - Statistics::instance().radiance.averageReflectivity.getB());
    Statistics::instance().radiance.estimatedAverageRadiance = ColorRgb(
        Statistics::instance().radiance.totalEmittedPower.getR() / (((double)(M_PI)) * Statistics::instance().radiance.totalArea),
        Statistics::instance().radiance.totalEmittedPower.getG() / (((double)(M_PI)) * Statistics::instance().radiance.totalArea),
        Statistics::instance().radiance.totalEmittedPower.getB() / (((double)(M_PI)) * Statistics::instance().radiance.totalArea));

    // Include background radiation
    BP = ColorRgb(Background::backgroundPower(scene->background, &zero));
    BP = ColorRgb(
        BP.getR() * (1.0 / (4.0 * ((double)(M_PI)))),
        BP.getG() * (1.0 / (4.0 * ((double)(M_PI)))),
        BP.getB() * (1.0 / (4.0 * ((double)(M_PI)))));
    Statistics::instance().radiance.totalEmittedPower = ColorRgb(
        Statistics::instance().radiance.totalEmittedPower.getR() + BP.getR(),
        Statistics::instance().radiance.totalEmittedPower.getG() + BP.getG(),
        Statistics::instance().radiance.totalEmittedPower.getB() + BP.getB());
    Statistics::instance().radiance.estimatedAverageRadiance = ColorRgb(
        Statistics::instance().radiance.estimatedAverageRadiance.getR() + BP.getR(),
        Statistics::instance().radiance.estimatedAverageRadiance.getG() + BP.getG(),
        Statistics::instance().radiance.estimatedAverageRadiance.getB() + BP.getB());
    Statistics::instance().radiance.estimatedAverageRadiance = ColorRgb(
        Statistics::instance().radiance.estimatedAverageRadiance.getR() / averageAbsorption.getR(),
        Statistics::instance().radiance.estimatedAverageRadiance.getG() / averageAbsorption.getG(),
        Statistics::instance().radiance.estimatedAverageRadiance.getB() / averageAbsorption.getB());

    Statistics::instance().potential.totalDirectPotential = 0.0;
    Statistics::instance().potential.maxDirectPotential = 0.0;
    Statistics::instance().potential.averageDirectPotential = 0.0;
    Statistics::instance().potential.maxDirectImportance = 0.0;
}

/**
Adds the background to the global light source patch list
*/
void
SceneBuilder::sceneBldAddBgTLightSrcList(Scene *scene) {
    if ( scene->background != NULL && scene->background->bkgPatch != NULL ) {
        scene->lightSourcePatchList->add(scene->background->bkgPatch);
        Statistics::instance().reader.numberOfLightSources++;
    }
}

/**
Adds the patch to the global light source patch list if the patch is on
a light source (i.e. when the surfaces material has a non-null edf)
*/
void
SceneBuilder::sceBldAddPtcTLigSrcLisIfLigSrc(ArrayList<Patch *> *lights, Patch *patch) {
    if ( patch != NULL
         && patch->material != NULL
         && patch->material->getEdf() != NULL ) {
        lights->add(patch);
        Statistics::instance().reader.numberOfLightSources++;
    }
}

/**
Build the global light source patch list
*/
void
SceneBuilder::sceneBldFillLightSrcPtchList(Scene *scene) {
    ArrayList<Patch *> *lights = new ArrayList<Patch *>();
    Statistics::instance().reader.numberOfLightSources = 0;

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
            MeshSurfaceVisitor::fillFacesBackPointers(((MeshSurface *)(geometry)));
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
    ParseRuntimeContext *mgfContext,
    MgfRpkSceneBuilder *mgfSceneBuilder,
    RadianceMethod *radianceMethod,
    Scene *scene,
    ToneMappingContext &toneMapOptions,
    double epsilon)
{
    // Check whether the file can be opened/read
    if ( fileName[0] != '#' && !SceneBuilder::sceneBldValReadFile(fileName, "scene") ) {
        return false;
    }

    // Prepare if errors occur when reading the new scene will abort
    scene->geometryList = NULL;

    Patch::setNextId(1);
    if ( scene->background != NULL ) {
        delete scene->background;
    }
    scene->background = OptionsGroupCore::createBackground();

    // Read the MGF scene through the RenderPark scene builder
    System::err.printf("Reading the scene from file '%s' ... \n", fileName);
    long long last = System::nanoTime();
    MgfParserLoader::readMgf(fileName, mgfContext, mgfSceneBuilder);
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

    Statistics::instance().reader.numberOfPatches = Statistics::instance().reader.numberOfElements;
    SceneBuilder::sceneBuilderComputeStats(scene);
    const Cie &colorSpace = toneMapOptions.getColorSpace();
    toneMapOptions.referenceLuminance = 5.42 * ((1.0 - colorSpace.spectrumGray(
            Statistics::instance().radiance.averageReflectivity.getR(),
            Statistics::instance().radiance.averageReflectivity.getG(),
            Statistics::instance().radiance.averageReflectivity.getB())) *
            colorSpace.spectrumLuminance(
            Statistics::instance().radiance.estimatedAverageRadiance.getR(),
            Statistics::instance().radiance.estimatedAverageRadiance.getG(),
            Statistics::instance().radiance.estimatedAverageRadiance.getB()));

    t = System::nanoTime();
    System::err.printf(
        "%g secs.\n",
        ((double)(((double)(t - last)) / 1000000000.0)));
    last = t;

    // Initialize tone mapping
    System::err.printf("Initializing tone mapping ... ");
    System::err.flush();

    Adaptation::initSceneAdaptation(scene->patchList, toneMapOptions, epsilon);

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
           colorSpace.spectrumGray(Statistics::instance().radiance.totalEmittedPower.getR(), Statistics::instance().radiance.totalEmittedPower.getG(), Statistics::instance().radiance.totalEmittedPower.getB()),
           colorSpace.spectrumGray(Statistics::instance().radiance.estimatedAverageRadiance.getR(), Statistics::instance().radiance.estimatedAverageRadiance.getG(), Statistics::instance().radiance.estimatedAverageRadiance.getB()),
           colorSpace.spectrumGray(Statistics::instance().radiance.averageReflectivity.getR(), Statistics::instance().radiance.averageReflectivity.getG(), Statistics::instance().radiance.averageReflectivity.getB()),
           colorSpace.spectrumGray(Statistics::instance().radiance.maxSelfEmittedRadiance.getR(), Statistics::instance().radiance.maxSelfEmittedRadiance.getG(), Statistics::instance().radiance.maxSelfEmittedRadiance.getB()),
           colorSpace.spectrumGray(Statistics::instance().radiance.maxSelfEmittedPower.getR(), Statistics::instance().radiance.maxSelfEmittedPower.getG(), Statistics::instance().radiance.maxSelfEmittedPower.getB()),
           toneMapOptions.realWorldAdaptionLuminance,
           Statistics::instance().radiance.totalArea);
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
    const int *argc,
    char *const *argv,
    ParseRuntimeContext *mgfContext,
    MgfRpkSceneBuilder *mgfSceneBuilder,
    RadianceMethod *radianceMethod,
    Scene *scene,
    ToneMappingContext &toneMapOptions,
    double epsilon)
{
    // All options should have disappeared from argv now
    if ( *argc > 1 ) {
        if ( *argv[1] == '-' ) {
            Logger::reportMessage("SceneBuilder", Logger::ERROR, "", LoggerFormat::format("Unrecognized option '%s'", argv[1]));
        } else if ( !SceneBuilder::sceneBuilderReadFile(argv[1], mgfContext, mgfSceneBuilder, radianceMethod, scene, toneMapOptions, epsilon) ) {
            System::exit(1);
        }
    }
}
