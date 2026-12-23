#include <stdio.h>

#include "java/lang/System.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/galerkin/GalerkinSceneTables.h"
#include "vsdk/toolkit/galerkin/DiscontinuityMeshingRadianceMethod.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/reconstruction/LocalMesh.h"

DiscontinuityMeshingRadianceMethod::DiscontinuityMeshingRadianceMethod():
    configuration(),
    meshes(),
    meshByFaceIndex(),
    faces(),
    geometries(),
    visibility(NULL),
    solver(NULL),
    numberOfElements(0),
    seconds(0.0),
    segmentsWritten(false),
    localPassIteration(-1)
{
    className = DISCONTINUITY_MESHING;
    stats[0] = '\0';
}

DiscontinuityMeshingRadianceMethod::~DiscontinuityMeshingRadianceMethod() {
    freeMeshes();
}

void
DiscontinuityMeshingRadianceMethod::freeMeshes() {
    delete solver;
    solver = NULL;
    // The solver's workers used the query: deleted after the solver
    delete visibility;
    visibility = NULL;
    for ( int i = 0; i < meshes.size(); i++ ) {
        delete meshes.get(i);
    }
    meshes.clear();
    meshByFaceIndex.clear();
    faces.clear();
    geometries.clear();
    numberOfElements = 0;
}

/**
The identifier of the material: its position in the list of the materials
seen so far (added when new), -1 for no material. Two faces have the same
identifier exactly when they have the same material
*/
int
DiscontinuityMeshingRadianceMethod::materialIdOf(
    ArrayList<const PhongMaterial *> *materials,
    const PhongMaterial *material)
{
    if ( material == NULL ) {
        return -1;
    }
    for ( int i = 0; i < materials->size(); i++ ) {
        if ( materials->get(i) == material ) {
            return i;
        }
    }
    materials->add(material);
    return (int)materials->size() - 1;
}

void
DiscontinuityMeshingRadianceMethod::setConfiguration(const DiscontinuityMeshingConfiguration &newConfiguration) {
    configuration = newConfiguration;
}

const DiscontinuityMeshingConfiguration &
DiscontinuityMeshingRadianceMethod::getConfiguration() const {
    return configuration;
}

const char *
DiscontinuityMeshingRadianceMethod::getRadianceMethodName() const {
    return "Discontinuity meshing";
}

void
DiscontinuityMeshingRadianceMethod::initialize(Scene *scene, ToneMappingContext * /*toneMapOptions*/) {
    freeMeshes();
    seconds = 0.0;
    segmentsWritten = false;
    int nextElementId = 0;
    int maximumFaceIndex = -1;
    int i;
    for ( i = 0; scene->patchList != NULL && i < scene->patchList->size(); i++ ) {
        GalerkinSceneTables::addFace(&faces, scene->patchList->get(i));
    }
    int clusterRoot = -1;
    if ( scene->clusteredRootGeometry != NULL ) {
        clusterRoot = GalerkinSceneTables::addGeometryNode(&geometries, scene->clusteredRootGeometry);
    }
    visibility = new GalerkinSceneVisibility(scene);
    ArrayList<const PhongMaterial *> materials;
    for ( i = 0; scene->patchList != NULL && i < scene->patchList->size(); i++ ) {
        const Patch *patch = scene->patchList->get(i);
        meshes.add(new PatchMesh(faces, patch->getFaceIndex(), materialIdOf(&materials, patch->getMaterial()), i, &nextElementId));
        if ( patch->getFaceIndex() > maximumFaceIndex ) {
            maximumFaceIndex = patch->getFaceIndex();
        }
    }
    numberOfElements = nextElementId;
    for ( i = 0; i <= maximumFaceIndex; i++ ) {
        meshByFaceIndex.add(NULL);
    }
    for ( i = 0; i < meshes.size(); i++ ) {
        meshByFaceIndex.set(meshes.get(i)->getFaceIndex(), meshes.get(i));
    }
    solver = new ParallelJacobiSolver(
        configuration, &meshes, &geometries, clusterRoot, meshByFaceIndex,
        visibility, GalerkinSceneTables::radiometry(scene), nextElementId);
    localPassIteration = -1;
    updateStats();
}

bool
DiscontinuityMeshingRadianceMethod::doStep(Scene * /*scene*/, bool /*backfaceCulling*/, double epsilon) {
    if ( solver == NULL ) {
        return true;
    }
    const long long start = System::nanoTime();
    solver->iterate(epsilon);
    seconds += (double)(System::nanoTime() - start) * 1.0e-9;
    if ( !segmentsWritten && !configuration.getSegmentsOutput().isEmpty() ) {
        writeSegments();
        segmentsWritten = true;
    }
    if ( !configuration.getElementsOutput().isEmpty() ) {
        writeElements();
    }
    updateStats();
    return false;
}

void
DiscontinuityMeshingRadianceMethod::terminate(ArrayList<Patch *> * /*scenePatches*/) {
    freeMeshes();
}

ColorRgb
DiscontinuityMeshingRadianceMethod::getRadiance(
    const CameraRaySampler * /*camera*/,
    const Patch *patch,
    double u,
    double v,
    Vector3Dd /*dir*/,
    bool smoothShading,
    double /*epsilon*/) const
{
    const int faceIndex = patch->getFaceIndex();
    if ( faceIndex < 0 || faceIndex >= meshByFaceIndex.size() || meshByFaceIndex.get(faceIndex) == NULL ) {
        return ColorRgb(0.0, 0.0, 0.0);
    }
    const PatchMesh *mesh = meshByFaceIndex.get(faceIndex);
    Vector3Dd point;
    patch->pointBarycentricMapping(u, v, &point);
    const Vector2Dd planePoint = mesh->getFrame().toPlane(point);
    if ( smoothShading ) {
        // No `mutable` in Turbo C++ 3.0: the local pass is built through a non const this
        ((DiscontinuityMeshingRadianceMethod *)this)->ensureLocalPass();
    }
    if ( smoothShading && mesh->getLocalMesh() != NULL ) {
        return mesh->getLocalMesh()->radianceAt(planePoint);
    }
    return mesh->leafAt(planePoint)->getRadiance();
}

/**
Builds the local meshes of the last iteration, once: the first query that
finds them stale builds them (the cpp port builds them on the solver's
workers under a lock; this port is serial)
*/
void
DiscontinuityMeshingRadianceMethod::ensureLocalPass() {
    if ( solver == NULL
      || configuration.getLocalPass() == DiscontinuityMeshingConfiguration::NO_LOCAL_PASS ) {
        return;
    }
    const long iteration = solver->getIterationNumber();
    if ( localPassIteration != iteration ) {
        solver->buildLocalPass();
        localPassIteration = iteration;
        updateStats();
    }
}

RpkElement *
DiscontinuityMeshingRadianceMethod::createPatchData(Patch * /*patch*/) {
    // The element trees are the method's own (PatchMesh), built in initialize
    return NULL;
}

void
DiscontinuityMeshingRadianceMethod::destroyPatchData(Patch * /*patch*/) {
}

/**
The segments of every patch, one per line, in patch order and canonical
order: face index, type (0 D0, 1 VE, 2 EV), source level, source polygon,
generator, and the two ends in space
*/
void
DiscontinuityMeshingRadianceMethod::writeSegments() const {
    FILE *file = fopen(configuration.getSegmentsOutput().c_str(), "w");
    if ( file == NULL ) {
        System::err.printf("Can not write the discontinuity segments to '%s'\n",
            configuration.getSegmentsOutput().c_str());
        return;
    }
    fprintf(file, "# face type level source generator x0 y0 z0 x1 y1 z1\n");
    for ( int m = 0; m < meshes.size(); m++ ) {
        const PatchMesh *mesh = meshes.get(m);
        const DiscontinuityTable &table = mesh->getDiscontinuities();
        for ( int i = 0; i < table.getNumberOfSegments(); i++ ) {
            const DiscontinuitySegment &segment = table.getSegment(i);
            const Vector3Dd a = mesh->getFrame().toSpace(segment.getStart());
            const Vector3Dd b = mesh->getFrame().toSpace(segment.getEnd());
            fprintf(file, "%d %d %d %d %d %.9g %.9g %.9g %.9g %.9g %.9g\n",
                mesh->getFaceIndex(), (int)segment.getType(), segment.getLevel(),
                segment.getSource(), segment.getGenerator(), a.x(), a.y(), a.z(), b.x(), b.y(), b.z());
        }
    }
    fclose(file);
}

/**
The leaf elements of every patch after the last iteration, one per line, in
patch order and tree order: face index, radiance (r g b), and the three
vertices in space
*/
void
DiscontinuityMeshingRadianceMethod::writeElements() const {
    FILE *file = fopen(configuration.getElementsOutput().c_str(), "w");
    if ( file == NULL ) {
        System::err.printf("Can not write the elements to '%s'\n", configuration.getElementsOutput().c_str());
        return;
    }
    fprintf(file, "# face r g b x0 y0 z0 x1 y1 z1 x2 y2 z2\n");
    for ( int m = 0; m < meshes.size(); m++ ) {
        for ( int i = 0; i < meshes.get(m)->getNumberOfRoots(); i++ ) {
            writeLeaves(file, meshes.get(m), meshes.get(m)->getRoot(i));
        }
    }
    fclose(file);
}

void
DiscontinuityMeshingRadianceMethod::writeLeaves(FILE *file, const PatchMesh *mesh, const TriangleElement *element) {
    int i;
    if ( !element->isLeaf() ) {
        for ( i = 0; i < element->getNumberOfChildren(); i++ ) {
            writeLeaves(file, mesh, element->getChild(i));
        }
        return;
    }
    const ColorRgb &radiance = element->getRadiance();
    fprintf(file, "%d %.9g %.9g %.9g", mesh->getFaceIndex(), radiance.getR(), radiance.getG(),
        radiance.getB());
    for ( i = 0; i < 3; i++ ) {
        const Vector3Dd &p = element->getSpaceVertex(i);
        fprintf(file, " %.9g %.9g %.9g", p.x(), p.y(), p.z());
    }
    fprintf(file, "\n");
}

void
DiscontinuityMeshingRadianceMethod::updateStats() {
    snprintf(
        stats,
        STATS_LENGTH,
        "Discontinuity meshing statistics:\n\n"
        "Iteration: %d\n"
        "Threads: %d\n"
        "Patches: %ld\n"
        "Clusters: %d\n"
        "Elements: %d\n"
        "Links: %lld\n"
        "Cluster links: %lld\n"
        "Refinement rounds: %d\n"
        "Source polygons: %ld\n"
        "Discontinuity segments: %ld\n"
        "Unclassified pairs: %ld\n"
        "Unclassified pairs by cause: clip abandoned %ld, too many occluders %ld, too many segments %ld\n"
        "Shadow rays: %lld\n"
        "Local triangles: %lld\n"
        "Location time: %g s\n"
        "Global pass time: %g s\n"
        "Local pass time: %g s\n"
        "Time: %g s\n\n",
        solver != NULL ? solver->getIterationNumber() : 0,
        configuration.resolveNumberOfThreads(),
        meshes.size(),
        solver != NULL ? solver->getNumberOfClusters() : 0,
        solver != NULL ? solver->getNumberOfElements() : numberOfElements,
        solver != NULL ? solver->getNumberOfLinks() : (long long)0,
        solver != NULL ? solver->getNumberOfClusterLinks() : (long long)0,
        solver != NULL ? solver->getRefinementRounds() : 0,
        solver != NULL ? solver->getSources().size() : 0L,
        countSegments(),
        countUnclassifiedPairs(),
        countUnclassifiedPairs(DiscontinuityTable::CLIP_ABANDONED),
        countUnclassifiedPairs(DiscontinuityTable::TOO_MANY_OCCLUDERS),
        countUnclassifiedPairs(DiscontinuityTable::TOO_MANY_SEGMENTS),
        solver != NULL ? solver->getShadowRays() : (long long)0,
        solver != NULL ? solver->getLocalTriangles() : (long long)0,
        solver != NULL ? solver->getLocationSeconds() : 0.0,
        solver != NULL ? solver->getGlobalSeconds() : 0.0,
        solver != NULL ? solver->getLocalSeconds() : 0.0,
        seconds);
}

long
DiscontinuityMeshingRadianceMethod::countSegments() const {
    long count = 0;
    for ( int m = 0; m < meshes.size(); m++ ) {
        count += meshes.get(m)->getDiscontinuities().getNumberOfSegments();
    }
    return count;
}

long
DiscontinuityMeshingRadianceMethod::countUnclassifiedPairs() const {
    long count = 0;
    for ( int m = 0; m < meshes.size(); m++ ) {
        count += meshes.get(m)->getDiscontinuities().getUnclassifiedPairs();
    }
    return count;
}

long
DiscontinuityMeshingRadianceMethod::countUnclassifiedPairs(DiscontinuityTable::UnclassifiedCause cause) const {
    long count = 0;
    for ( int m = 0; m < meshes.size(); m++ ) {
        count += meshes.get(m)->getDiscontinuities().getUnclassifiedPairs(cause);
    }
    return count;
}

char *
DiscontinuityMeshingRadianceMethod::getStats() const {
    // No `mutable` in Turbo C++ 3.0: the buffer is written by updateStats
    return ((DiscontinuityMeshingRadianceMethod *)this)->stats;
}
