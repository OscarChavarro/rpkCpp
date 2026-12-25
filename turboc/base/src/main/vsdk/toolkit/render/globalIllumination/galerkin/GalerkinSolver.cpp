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
    // Without condition: the strategy can change after `initialize`
    ScratchVisibilityStrategy::scratchTerminate(&state);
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
GalerkinSolver::setFaces(const GalerkinFaceTable *facesRef) {
    state.setFaces(facesRef);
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
    state.deleteTopLevelElement(faceIndex);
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
GalerkinSolver::setGeometries(const GalerkinGeometryTable *geometriesRef) {
    state.setGeometries(geometriesRef);
}

void
GalerkinSolver::setRadiometry(const GalerkinRadiometry &radiometry) {
    state.setRadiometry(radiometry);
}

void
GalerkinSolver::setDirectPotentials(const GalerkinDirectPotentials *directPotentialsRef) {
    if ( directPotentialsRef == NULL ) {
        bindNoDirectPotentials();
    } else {
        state.setDirectPotentials(directPotentialsRef);
    }
}

/**
Binds the solver's own zero potentials, sized to the bound faces: the
refinement reads the potentials of every solve, importance-driven or not
*/
void
GalerkinSolver::bindNoDirectPotentials() {
    /// BORROW: result of `GalerkinState::getFaces`; valid in this function; never deleted here.
    const GalerkinFaceTable *facesRef = state.getFaces();
    noDirectPotentials.setNumberOfFaces(facesRef != NULL ? facesRef->getNumberOfFaces() : 0);
    noDirectPotentials.setMaximums(0.0, 0.0);
    state.setDirectPotentials(&noDirectPotentials);
}

void
GalerkinSolver::setVisibility(const GalerkinVisibilityQuery *visibilityRef, GalerkinVisibilityWorkspace *serialWorkspace) {
    state.setVisibility(NULL, NULL);
    if ( serialWorkspace != visibilityWorkspace ) {
        deleteVisibilityWorkspace();
        visibilityWorkspace = serialWorkspace;
    }
    if ( visibilityRef == NULL ) {
        deleteVisibilityWorkspace();
        return;
    }
    if ( visibilityWorkspace == NULL ) {
        visibilityWorkspace = visibilityRef->newWorkspace();
    }
    state.setVisibility(visibilityRef, visibilityWorkspace);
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
    /// BORROW: result of `GalerkinState::topLevelElement`; valid in this function; never deleted
    /// here.
    GalerkinElement *elementRef = state.topLevelElement(faceIndex);
    const BOOLEAN shooting = state.getGalerkinIterationMethod() == SOUTH_WELL;
    if ( state.getUseConstantRadiance() ) {
        if ( shooting ) {
            elementRef->getUnShotRadiance()[0] = elementRef->getRadiance()[0].subtract(state.getConstantRadiance());
        }
    } else {
        elementRef->getRadiance()[0] = elementRef->getEd();
        if ( shooting ) {
            elementRef->getUnShotRadiance()[0] = elementRef->getRadiance()[0];
        }
    }

    if ( state.getImportanceDriven() ) {
        const double potential = state.getDirectPotentials()->get(faceIndex);
        switch ( state.getGalerkinIterationMethod() ) {
            case GAUSS_SEIDEL:
            case JACOBI:
                elementRef->setPotential(potential);
                break;
            case SOUTH_WELL:
                elementRef->setPotential(potential);
                elementRef->setUnShotPotential(potential);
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
    /// BORROW: result of `GalerkinState::getGeometries`; valid in this function; never deleted
    /// here.
    const GalerkinGeometryTable *geometriesRef = state.getGeometries();
    if ( geometriesRef != NULL ) {
        int i;
        for ( i = 0; i < geometriesRef->getClusterWorld().size(); i++ ) {
            clusterWorld.addNode(geometriesRef->getClusterWorld().get(i));
        }
        for ( i = 0; i < geometriesRef->getSceneWorld().size(); i++ ) {
            sceneWorld.addNode(geometriesRef->getSceneWorld().get(i));
        }
    }
    state.setWorlds(&clusterWorld, &sceneWorld);
}

void
GalerkinSolver::destroyClusters() {
    state.deleteClusters();
}

void
GalerkinSolver::initialize() {
    /// BORROW: result of `GalerkinState::getFaces`; valid in this function; never deleted here.
    const GalerkinFaceTable *facesRef = state.getFaces();
    if ( facesRef == NULL || state.getVisibility() == NULL ) {
        Logger::reportMessage("GalerkinSolver", Logger::FATAL_ERROR, "initialize", "faces and visibility must be bound first");
        return;
    }

    if ( state.getDirectPotentials() == NULL || state.getDirectPotentials() == &noDirectPotentials ) {
        bindNoDirectPotentials();
    }

    deleteGatheringStrategy();
    if ( state.getClustered() ) {
        gatheringStrategy = new GatheringClusteredStrategy();
    } else {
        gatheringStrategy = new GatheringSimpleStrategy();
    }

    state.setIterationNumber(0);
    state.setCpuSeconds(0.0);

    GalerkinElement::initializeBasis();
    state.prepareLinks();

    const ColorRgb &averageRadiance = state.getRadiometry().getEstimatedAverageRadiance();
    state.setConstantRadiance(averageRadiance);
    if ( state.getUseConstantRadiance() ) {
        state.setAmbientRadiance(ColorRgb(0.0, 0.0, 0.0));
    } else {
        state.setAmbientRadiance(averageRadiance);
    }

    for ( int k = 0; k < facesRef->getNumberOfOrderedFaces(); k++ ) {
        const int face = facesRef->getFaceInOrder(k);
        if ( face >= state.getNumberOfTopLevelElements() || state.topLevelElementOrNull(face) == NULL ) {
            createTopLevelElement(face);
        }
        initializeFace(face);
    }

    destroyClusters();
    buildWorlds();
    /// BORROW: result of `GalerkinState::getGeometries`; valid in this function; never deleted
    /// here.
    const GalerkinGeometryTable *geometriesRef = state.getGeometries();
    state.setTopCluster(ClusterCreationStrategy::createClusterHierarchy(
        geometriesRef != NULL ? geometriesRef->getClusterRoot() : -1, &state));

    // A scratch software renderer for the operations on clusters
    if ( state.getClusteringStrategy() == Z_VISIBILITY ) {
        ScratchVisibilityStrategy::scratchInit(&state);
    }
}

void
GalerkinSolver::updateCpuSeconds() {
    const long long t = System::nanoTime();
    state.setCpuSeconds(state.getCpuSeconds() + (((double)(t - state.getLastClock())) / 1000000000.0));
    state.setLastClock(t);
}

BOOLEAN
GalerkinSolver::doStep(const BOOLEAN directPotentialsUpdated, const double epsilon) {
    if ( state.getIterationNumber() < 0 || gatheringStrategy == NULL ) {
        Logger::reportMessage("GalerkinSolver", Logger::ERROR, "doStep", "solver not initialized");
        return TRUE; // Done, don't continue!
    }

    state.setIterationNumber(state.getIterationNumber() + 1);
    state.setLastClock(System::nanoTime());

    BOOLEAN done = TRUE;
    switch ( state.getGalerkinIterationMethod() ) {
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
    // Without condition: the strategy can change after `initialize`
    ScratchVisibilityStrategy::scratchTerminate(&state);
    destroyClusters();
    clusterWorld.clear();
    sceneWorld.clear();
    state.setGeometries(NULL);
    state.setWorlds(NULL, NULL);
    deleteVisibilityWorkspace();
}

int
GalerkinSolver::getIterationNumber() const {
    return state.getIterationNumber();
}

double
GalerkinSolver::getCpuSeconds() const {
    return state.getCpuSeconds();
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
    return state.getTopCluster();
}

ColorRgb
GalerkinSolver::getFaceRadiance(const int faceIndex) const {
    return state.topLevelElement(faceIndex)->getRadiance()[0];
}

ColorRgb
GalerkinSolver::getDisplayRadiance(const int faceIndex) const {
    /// BORROW: result of `GalerkinState::topLevelElement`; valid in this function; never deleted
    /// here.
    const GalerkinElement *elementRef = state.topLevelElement(faceIndex);
    if ( state.getUseAmbientRadiance() ) {
        return elementRef->getRd().multiply(state.getAmbientRadiance()).add(elementRef->getRadiance()[0]);
    }
    return elementRef->getRadiance()[0];
}

ColorRgb
GalerkinSolver::radianceAt(const int faceIndex, double u, double v) const {
    if ( state.getFaces()->getFace(faceIndex).hasJacobian() ) {
        state.getFaces()->getFace(faceIndex).biLinearToUniform(&u, &v);
    }

    /// BORROW: result of `GalerkinElement::fromFaceIndex`; valid in this function; never deleted
    /// here.
    GalerkinElement *topLevelElementRef = GalerkinElement::fromFaceIndex(&state, faceIndex);
    /// BORROW: result of `GalerkinElement::regularLeafAtPoint`; valid in this function; never
    /// deleted here.
    const GalerkinElement *leafRef = topLevelElementRef->regularLeafAtPoint(&u, &v);
    const ColorRgb radiance = GalerkinBasis::radianceAtPoint(leafRef, leafRef->getRadiance(), u, v);

    if ( state.getUseAmbientRadiance() ) {
        const ColorRgb &reflectivity = topLevelElementRef->getRd();
        const ColorRgb &ambient = state.getAmbientRadiance();
        return ColorRgb(radiance.getR() + reflectivity.getR() * ambient.getR(),
                        radiance.getG() + reflectivity.getG() * ambient.getG(),
                        radiance.getB() + reflectivity.getB() * ambient.getB());
    }
    return radiance;
}
