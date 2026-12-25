#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/memoryManagement/HeapArrayAllocator.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/clustering/ClusterCreationStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/ScratchVisibilityWorkspace.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinState.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/FormFactorWorkspace.h"

const BOOLEAN GalerkinState::DEFAULT_GAL_HIERARCHICAL = TRUE;
const double GalerkinState::DEFAULT_GAL_REL_MIN_ELEM_AREA = 1e-6;
const double GalerkinState::DEFAULT_GAL_REL_LINK_ERR_THRESH = 1e-5;
const BOOLEAN GalerkinState::DEFAULT_GAL_IMPORTANCE_DRIVEN = FALSE;
const BOOLEAN GalerkinState::DEFAULT_GAL_CLUSTERED = TRUE;
const BOOLEAN GalerkinState::DEFAULT_GAL_LAZY_LINKING = TRUE;
const BOOLEAN GalerkinState::DEFAULT_GAL_AMBIENT_RADIANCE = FALSE;
const BOOLEAN GalerkinState::DEFAULT_GAL_CONSTANT_RADIANCE = FALSE;
const BOOLEAN GalerkinState::DEFAULT_GAL_EXACT_VISIBILITY = TRUE;
const BOOLEAN GalerkinState::DEFAULT_GAL_MULTI_RES_VIS = FALSE;

GalerkinState::GalerkinState():
    facesRef(),
    geometriesRef(),
    clusterWorldRef(),
    sceneWorldRef(),
    visibilityRef(),
    visibilityWorkspaceRef(),
    topLevelElements(),
    numberOfTopLevelElements(0),
    clusterElements(),
    elements(),
    linkLists(),
    links(),
    radiometry(),
    directPotentialsRef(),
    radianceChanged(FALSE),
    shadowStatistics(),
    receiverTriangleCubatureRule(DEFAULT_GAL_RCV_CUBATURE_DEGREE, DEFAULT_GAL_RCV_CUBATURE_FAMILY),
    receiverQuadCubatureRule(DEFAULT_GAL_RCV_CUBATURE_DEGREE, DEFAULT_GAL_RCV_CUBATURE_FAMILY),
    sourceTriangleCubatureRule(DEFAULT_GAL_SRC_CUBATURE_DEGREE, DEFAULT_GAL_SRC_CUBATURE_FAMILY),
    sourceQuadCubatureRule(DEFAULT_GAL_SRC_CUBATURE_DEGREE, DEFAULT_GAL_SRC_CUBATURE_FAMILY),
    clusterRule(CubatureDegree::DEGREE_1, CubatureFamily::NON_PRODUCT),
    constantRadiance(),
    ambientRadiance(),
    topCluster(),
    lastClock(),
    cpuSeconds(),
    formFactorWorkspace()
{
    formFactorWorkspace = new FormFactorWorkspace(&shadowStatistics);
    hierarchical = DEFAULT_GAL_HIERARCHICAL;
    galerkinIterationMethod = DEFAULT_GAL_ITERATION_METHOD;
    relMinElemArea = DEFAULT_GAL_REL_MIN_ELEM_AREA;
    relLinkErrorThreshold = DEFAULT_GAL_REL_LINK_ERR_THRESH;
    refinementMinimumArea = 0.0;
    refRadianceErrorThreshold = 0.0;
    refPowerErrorThresholdNumerator = 0.0;
    refinementMaxDirectPotential = 0.0;
    importanceDriven = DEFAULT_GAL_IMPORTANCE_DRIVEN;
    clustered = DEFAULT_GAL_CLUSTERED;
    lazyLinking = DEFAULT_GAL_LAZY_LINKING;
    useAmbientRadiance = DEFAULT_GAL_AMBIENT_RADIANCE;

    clusteringStrategy = DEFAULT_GAL_CLUSTERING_STRATEGY;
    shaftCullMode = DEFAULT_GAL_SHAFT_CULL_MODE;
    errorNorm = DEFAULT_GAL_ERROR_NORM;
    basisType = DEFAULT_GAL_BASIS_TYPE;
    useConstantRadiance = DEFAULT_GAL_CONSTANT_RADIANCE;
    exactVisibility = DEFAULT_GAL_EXACT_VISIBILITY;
    multiResolutionVisibility = DEFAULT_GAL_MULTI_RES_VIS;
    scratchFrameBufferSize = DEFAULT_GAL_SCRATCH_FB_SIDE;
    scratchVisibilityWorkspace = NULL;
    iterationNumber = DEFAULT_GAL_ITERATION_NOT_INIT;
    shaftCullStrategy = DEFAULT_GAL_SHAFT_CULL_STRATEGY;

    // The form factor workspace sizes its per-node arrays for at most
    // MAXIMUM_CUBATURE_NODES nodes per rule
    /// BORROW: address of a cubature rule of this state; valid in this function.
    const CubatureRule *rulesRef[] = {
        &receiverTriangleCubatureRule,
        &receiverQuadCubatureRule,
        &sourceTriangleCubatureRule,
        &sourceQuadCubatureRule,
        &clusterRule
    };
    for ( int i = 0; i < (int)(sizeof(rulesRef) / sizeof(rulesRef[0])); i++ ) {
        if ( rulesRef[i]->getNumberOfNodes() > FormFactorWorkspace::MAXIMUM_CUBATURE_NODES ) {
            Logger::reportMessage("GalerkinState", Logger::FATAL_ERROR, "GalerkinState",
                "A cubature rule has more nodes than the form factor workspace holds");
        }
    }
}

GalerkinState::~GalerkinState() {
    // The elements give their numbers and links back to the tables, which are
    // deleted after them
    deleteScratchVisibilityWorkspace();
    deleteClusters();
    for ( int i = 0; i < numberOfTopLevelElements; i++ ) {
        deleteTopLevelElement(i);
    }
    delete[] topLevelElements;
    topLevelElements = NULL;
    numberOfTopLevelElements = 0;
    delete links;
    links = NULL;
    delete elements;
    elements = NULL;
    delete linkLists;
    linkLists = NULL;
    delete formFactorWorkspace;
    formFactorWorkspace = NULL;
}

int
GalerkinState::basisSizeOf(GalerkinBasisType type) {
    switch ( type ) {
        case GALERKIN_LINEAR:
            return 3;
        case GALERKIN_QUADRATIC:
            return 6;
        case GALERKIN_CUBIC:
            return 10;
        default:
            return 1;
    }
}

int
GalerkinState::coefficientsPerLink(GalerkinBasisType type) {
    const int basisSize = basisSizeOf(type);
    return basisSize * basisSize;
}

GalerkinElementTable *
GalerkinState::prepareElements() {
    const int coefficients = basisSizeOf(basisType);
    if ( elements != NULL && elements->getCoefficientsPerElement() == coefficients ) {
        return elements;
    }
    if ( elements != NULL ) {
        if ( elements->getNumberOfLiveElements() > 0 ) {
            Logger::reportMessage("GalerkinState", Logger::FATAL_ERROR, "prepareElements", "Basis type changed while Galerkin elements exist");
        }
        delete links;
        links = NULL;
        delete linkLists;
        linkLists = NULL;
        delete elements;
    }
    elements = new GalerkinElementTable(coefficients, HeapArrayAllocator::getInstance());
    linkLists = new GalerkinLinkListTable(HeapArrayAllocator::getInstance());
    return elements;
}

void
GalerkinState::prepareLinks() {
    /// BORROW: result of `GalerkinState::prepareElements`; valid in this function; never deleted
    /// here.
    const GalerkinElementTable *elementTableRef = prepareElements();
    const int coefficients = coefficientsPerLink(basisType);
    if ( links != NULL && links->getCoefficientsPerLink() == coefficients && links->getElements() == elementTableRef ) {
        return;
    }
    delete links;
    links = new GalerkinLinkTable(coefficients, elementTableRef, HeapArrayAllocator::getInstance());
}

/**
Binds the top-level element of a face; the table grows to the face index,
with null for the faces without element
*/
void
GalerkinState::setTopLevelElement(const int faceIndex, GalerkinElement *element) {
    if ( faceIndex >= numberOfTopLevelElements ) {
        int capacity = numberOfTopLevelElements > 0 ? numberOfTopLevelElements : MINIMUM_TOP_LEVEL_CAPACITY;
        while ( capacity <= faceIndex ) {
            capacity *= 2;
        }
        /// OWN: handed to `topLevelElements`.
        GalerkinElement **grown = new GalerkinElement *[capacity];
        for ( int i = 0; i < capacity; i++ ) {
            grown[i] = i < numberOfTopLevelElements ? topLevelElements[i] : NULL;
        }
        delete[] topLevelElements;
        topLevelElements = grown;
        numberOfTopLevelElements = capacity;
    }
    topLevelElements[faceIndex] = element;
}

GalerkinElement *
GalerkinState::clusterElement(const int node) const {
    if ( node < 0 || node >= clusterElements.size() ) {
        return NULL;
    }
    return clusterElements.get(node);
}

/**
Binds the cluster element of a node; the table grows to the node index, with
null for the nodes without cluster
*/
void
GalerkinState::setClusterElement(const int node, GalerkinElement *elementRef) {
    while ( clusterElements.size() <= node ) {
        clusterElements.add(NULL);
    }
    clusterElements.set(node, elementRef);
}

void
GalerkinState::deleteTopLevelElement(const int faceIndex) {
    /// OWN: deleted in this function; may be null.
    GalerkinElement *element = topLevelElementOrNull(faceIndex);
    if ( element == NULL ) {
        return;
    }
    if ( element->getParent() != NULL ) {
        deleteClusters();
    }
    topLevelElements[faceIndex] = NULL;
    delete element;
}

void
GalerkinState::deleteClusters() {
    if ( topCluster != NULL ) {
        ClusterCreationStrategy::destroyClusterHierarchy(topCluster);
        topCluster = NULL;
    }
    clearClusterElements();
}

void
GalerkinState::deleteScratchVisibilityWorkspace() {
    delete scratchVisibilityWorkspace;
    scratchVisibilityWorkspace = NULL;
}

void
GalerkinState::clearClusterElements() {
    clusterElements.clear();
}
