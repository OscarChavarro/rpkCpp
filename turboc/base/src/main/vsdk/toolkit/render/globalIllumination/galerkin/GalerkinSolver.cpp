#include "java/lang/System.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GalerkinSolver.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GatheringClusteredStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GatheringSimpleStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/ShootingStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/clustering/ClusterCreationStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/clustering/ScratchVisibilityStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinBasis.h"

GalerkinSolver::GalerkinSolver():
    isolationBefore(),
    state(),
    isolationAfter(),
    gatheringStrategy(NULL),
    clusterWorld(),
    sceneWorld(),
    visibilityWorkspace(NULL),
    noDirectPotentials()
{
}

GalerkinSolver::~GalerkinSolver() {
    if ( state.clusteringStrategy == Z_VISIBILITY ) {
        ScratchVisibilityStrategy::scratchTerminate(&state);
    }
    destroyClusters();
    deleteTopLevelElements();
    deleteGatheringStrategy();
    state.setFaces(NULL);
    state.setGeometries(NULL);
    state.setWorlds(NULL, NULL);
    state.setDirectPotentials(NULL);
    deleteVisibilityWorkspace();
}

GalerkinState *
GalerkinSolver::getState() {
    return &state;
}

const GalerkinState *
GalerkinSolver::getState() const {
    return &state;
}

void
GalerkinSolver::setFaces(const GalerkinFaceTable *faces) {
    state.setFaces(faces);
}

const GalerkinFaceTable *
GalerkinSolver::getFaces() const {
    return state.getFaces();
}

void
GalerkinSolver::createTopLevelElement(const int faceIndex) {
    destroyTopLevelElement(faceIndex);
    state.setTopLevelElement(faceIndex, GalerkinElement::createTopLevel(&state, faceIndex));
}

void
GalerkinSolver::destroyTopLevelElement(const int faceIndex) {
    if ( faceIndex < 0 || faceIndex >= state.getNumberOfTopLevelElements() ) {
        return;
    }
    GalerkinElement *element = state.topLevelElementOrNull(faceIndex);
    if ( element != NULL ) {
        state.setTopLevelElement(faceIndex, NULL);
        delete element;
    }
}

/**
Deletes the top-level elements still kept in the state, with their regular
sub-elements
*/
void
GalerkinSolver::deleteTopLevelElements() {
    for ( int i = 0; i < state.getNumberOfTopLevelElements(); i++ ) {
        destroyTopLevelElement(i);
    }
}

void
GalerkinSolver::setGeometries(const GalerkinGeometryTable *geometries) {
    state.setGeometries(geometries);
}

void
GalerkinSolver::setRadiometry(const GalerkinRadiometry &radiometry) {
    state.setRadiometry(radiometry);
}

void
GalerkinSolver::setDirectPotentials(const GalerkinDirectPotentials *directPotentials) {
    if ( directPotentials == NULL ) {
        bindNoDirectPotentials();
    } else {
        state.setDirectPotentials(directPotentials);
    }
}

/**
Binds the solver's own zero potentials, sized to the bound faces: the
refinement reads the potentials of every solve, importance-driven or not
*/
void
GalerkinSolver::bindNoDirectPotentials() {
    const GalerkinFaceTable *faces = state.getFaces();
    noDirectPotentials.setNumberOfFaces(faces != NULL ? faces->getNumberOfFaces() : 0);
    noDirectPotentials.setMaximums(0.0, 0.0);
    state.setDirectPotentials(&noDirectPotentials);
}

void
GalerkinSolver::setVisibility(const GalerkinVisibilityQuery *visibility, GalerkinVisibilityWorkspace *serialWorkspace) {
    state.setVisibility(NULL, NULL);
    deleteVisibilityWorkspace();
    if ( visibility == NULL ) {
        delete serialWorkspace;
        return;
    }
    visibilityWorkspace = serialWorkspace != NULL ? serialWorkspace : visibility->newWorkspace();
    state.setVisibility(visibility, visibilityWorkspace);
}

void
GalerkinSolver::deleteVisibilityWorkspace() {
    if ( state.getVisibilityWorkspace() == visibilityWorkspace ) {
        state.setVisibility(NULL, NULL);
    }
    delete visibilityWorkspace;
    visibilityWorkspace = NULL;
}

void
GalerkinSolver::deleteGatheringStrategy() {
    delete gatheringStrategy;
    gatheringStrategy = NULL;
}

/**
The initial radiance of a face: its self-emitted radiance, or nothing on top
of the constant radiance of the constant radiance initialisation (Neumann et
al., "The Constant Radiosity Step", Eurographics Rendering Workshop 1995,
p. 336-344); the un-shot radiance of a shooting solve; the direct potential
of an importance-driven one
*/
void
GalerkinSolver::initializeFace(const int faceIndex) {
    GalerkinElement *element = state.topLevelElement(faceIndex);
    const BOOLEAN shooting = state.galerkinIterationMethod == SOUTH_WELL;
    if ( state.useConstantRadiance ) {
        if ( shooting ) {
            element->getUnShotRadiance()[0] = element->getRadiance()[0].subtract(state.constantRadiance);
        }
    } else {
        element->getRadiance()[0] = element->getEd();
        if ( shooting ) {
            element->getUnShotRadiance()[0] = element->getRadiance()[0];
        }
    }

    if ( state.importanceDriven ) {
        const double potential = state.getDirectPotentials()->get(faceIndex);
        switch ( state.galerkinIterationMethod ) {
            case GAUSS_SEIDEL:
            case JACOBI:
                element->setPotential(potential);
                break;
            case SOUTH_WELL:
                element->setPotential(potential);
                element->setUnShotPotential(potential);
                break;
            default:
                Logger::reportMessage("GalerkinSolver", Logger::FATAL_ERROR, "initializeFace", "Invalid iteration method");
        }
    }
}

/**
The occluder candidates: the top-level nodes of the cluster hierarchy and of
the scene hierarchy of the geometry table
*/
void
GalerkinSolver::buildWorlds() {
    clusterWorld.clear();
    sceneWorld.clear();
    const GalerkinGeometryTable *geometries = state.getGeometries();
    if ( geometries != NULL ) {
        int i;
        for ( i = 0; i < geometries->getClusterWorld().size(); i++ ) {
            clusterWorld.addNode(geometries->getClusterWorld().get(i));
        }
        for ( i = 0; i < geometries->getSceneWorld().size(); i++ ) {
            sceneWorld.addNode(geometries->getSceneWorld().get(i));
        }
    }
    state.setWorlds(&clusterWorld, &sceneWorld);
}

void
GalerkinSolver::destroyClusters() {
    if ( state.topCluster != NULL ) {
        // The whole cluster hierarchy, the top cluster included (not its surface elements)
        ClusterCreationStrategy::destroyClusterHierarchy(state.topCluster);
        state.topCluster = NULL;
    }
    state.clearClusterElements();
}

void
GalerkinSolver::initialize() {
    const GalerkinFaceTable *faces = state.getFaces();
    if ( faces == NULL || state.getVisibility() == NULL ) {
        Logger::reportMessage("GalerkinSolver", Logger::FATAL_ERROR, "initialize", "faces and visibility must be bound first");
        return;
    }

    if ( state.getDirectPotentials() == NULL || state.getDirectPotentials() == &noDirectPotentials ) {
        bindNoDirectPotentials();
    }

    deleteGatheringStrategy();
    if ( state.clustered ) {
        gatheringStrategy = new GatheringClusteredStrategy();
    } else {
        gatheringStrategy = new GatheringSimpleStrategy();
    }

    state.iterationNumber = 0;
    state.cpuSeconds = 0.0;

    GalerkinElement::initializeBasis();
    state.prepareLinks();

    const ColorRgb &averageRadiance = state.getRadiometry().getEstimatedAverageRadiance();
    state.constantRadiance = averageRadiance;
    if ( state.useConstantRadiance ) {
        state.ambientRadiance = ColorRgb(0.0, 0.0, 0.0);
    } else {
        state.ambientRadiance = averageRadiance;
    }

    for ( int k = 0; k < faces->getNumberOfOrderedFaces(); k++ ) {
        const int face = faces->getFaceInOrder(k);
        if ( face >= state.getNumberOfTopLevelElements() || state.topLevelElementOrNull(face) == NULL ) {
            createTopLevelElement(face);
        }
        initializeFace(face);
    }

    destroyClusters();
    buildWorlds();
    const GalerkinGeometryTable *geometries = state.getGeometries();
    state.topCluster = ClusterCreationStrategy::createClusterHierarchy(
        geometries != NULL ? geometries->getClusterRoot() : -1, &state);

    // A scratch software renderer for the operations on clusters
    if ( state.clusteringStrategy == Z_VISIBILITY ) {
        ScratchVisibilityStrategy::scratchInit(&state);
    }
}

void
GalerkinSolver::updateCpuSeconds() {
    const long long t = System::nanoTime();
    state.cpuSeconds += ((double)(t - state.lastClock)) / 1000000000.0;
    state.lastClock = t;
}

BOOLEAN
GalerkinSolver::doStep(const BOOLEAN directPotentialsUpdated, const double epsilon) {
    if ( state.iterationNumber < 0 || gatheringStrategy == NULL ) {
        Logger::reportMessage("GalerkinSolver", Logger::ERROR, "doStep", "solver not initialized");
        return TRUE; // Done, don't continue!
    }

    state.iterationNumber++;
    state.lastClock = System::nanoTime();

    BOOLEAN done = TRUE;
    switch ( state.galerkinIterationMethod ) {
        case JACOBI:
        case GAUSS_SEIDEL:
            done = gatheringStrategy->doGatheringIteration(&state, directPotentialsUpdated, epsilon);
            break;
        case SOUTH_WELL:
            done = ShootingStrategy::doShootingStep(&state, directPotentialsUpdated, epsilon);
            break;
        default:
            Logger::reportMessage("GalerkinSolver", Logger::FATAL_ERROR, "doStep", "Invalid iteration method");
    }

    updateCpuSeconds();
    return done;
}

void
GalerkinSolver::terminate() {
    if ( state.clusteringStrategy == Z_VISIBILITY ) {
        ScratchVisibilityStrategy::scratchTerminate(&state);
    }
    destroyClusters();
    clusterWorld.clear();
    sceneWorld.clear();
    state.setGeometries(NULL);
    state.setWorlds(NULL, NULL);
    deleteVisibilityWorkspace();
}

int
GalerkinSolver::getIterationNumber() const {
    return state.iterationNumber;
}

double
GalerkinSolver::getCpuSeconds() const {
    return state.cpuSeconds;
}

BOOLEAN
GalerkinSolver::isRadianceChanged() const {
    return state.isRadianceChanged();
}

void
GalerkinSolver::acknowledgeRadianceChange() {
    state.setRadianceChanged(FALSE);
}

const GalerkinElement *
GalerkinSolver::getTopLevelElement(const int faceIndex) const {
    if ( faceIndex < 0 || faceIndex >= state.getNumberOfTopLevelElements() ) {
        return NULL;
    }
    return state.topLevelElementOrNull(faceIndex);
}

const GalerkinElement *
GalerkinSolver::getTopCluster() const {
    return state.topCluster;
}

ColorRgb
GalerkinSolver::getFaceRadiance(const int faceIndex) const {
    return state.topLevelElement(faceIndex)->getRadiance()[0];
}

ColorRgb
GalerkinSolver::getDisplayRadiance(const int faceIndex) const {
    const GalerkinElement *element = state.topLevelElement(faceIndex);
    if ( state.useAmbientRadiance ) {
        return element->getRd().multiply(state.ambientRadiance).add(element->getRadiance()[0]);
    }
    return element->getRadiance()[0];
}

ColorRgb
GalerkinSolver::radianceAt(const int faceIndex, double u, double v) const {
    if ( state.getFaces()->getFace(faceIndex).hasJacobian() ) {
        state.getFaces()->getFace(faceIndex).biLinearToUniform(&u, &v);
    }

    GalerkinElement *topLevelElement = GalerkinElement::fromFaceIndex(&state, faceIndex);
    const GalerkinElement *leaf = topLevelElement->regularLeafAtPoint(&u, &v);
    const ColorRgb radiance = GalerkinBasis::radianceAtPoint(leaf, leaf->getRadiance(), u, v);

    if ( state.useAmbientRadiance ) {
        const ColorRgb &reflectivity = topLevelElement->getRd();
        const ColorRgb &ambient = state.ambientRadiance;
        return ColorRgb(radiance.getR() + reflectivity.getR() * ambient.getR(),
                        radiance.getG() + reflectivity.getG() * ambient.getG(),
                        radiance.getB() + reflectivity.getB() * ambient.getB());
    }
    return radiance;
}
