#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/memoryManagement/HeapArrayAllocator.h"
#include "vsdk/toolkit/common/logging/Logger.h"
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
    faces(),
    geometries(),
    clusterWorld(),
    sceneWorld(),
    visibility(),
    visibilityWorkspace(),
    topLevelElements(),
    numberOfTopLevelElements(0),
    clusterElements(),
    elements(),
    linkLists(),
    links(),
    radiometry(),
    directPotentials(),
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
    const CubatureRule *rules[] = {
        &receiverTriangleCubatureRule,
        &receiverQuadCubatureRule,
        &sourceTriangleCubatureRule,
        &sourceQuadCubatureRule,
        &clusterRule
    };
    for ( int i = 0; i < (int)(sizeof(rules) / sizeof(rules[0])); i++ ) {
        if ( rules[i]->getNumberOfNodes() > FormFactorWorkspace::MAXIMUM_CUBATURE_NODES ) {
            Logger::reportMessage("GalerkinState", Logger::FATAL_ERROR, "GalerkinState",
                "A cubature rule has more nodes than the form factor workspace holds");
        }
    }
}

GalerkinState::~GalerkinState() {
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
    const GalerkinElementTable *elementTable = prepareElements();
    const int coefficients = coefficientsPerLink(basisType);
    if ( links != NULL && links->getCoefficientsPerLink() == coefficients && links->getElements() == elementTable ) {
        return;
    }
    delete links;
    links = new GalerkinLinkTable(coefficients, elementTable, HeapArrayAllocator::getInstance());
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
GalerkinState::setClusterElement(const int node, GalerkinElement *element) {
    while ( clusterElements.size() <= node ) {
        clusterElements.add(NULL);
    }
    clusterElements.set(node, element);
}

void
GalerkinState::clearClusterElements() {
    clusterElements.clear();
}
