#include "vsdk/toolkit/common/memoryManagement/HeapArrayAllocator.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/galerkin/hierarchicalModel/GalerkinState.h"
#include "vsdk/toolkit/galerkin/hierarchicalModel/FormFactorWorkspace.h"

GalerkinState::GalerkinState():
    radianceElements(),
    elements(),
    linkLists(),
    links(),
    sceneRadiometry(),
    directPotentials(),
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
    toneMapOptions(),
    formFactorWorkspace()
{
    formFactorWorkspace = new FormFactorWorkspace(&shadowStatistics);
    hierarchical = DEFAULT_GAL_HIERARCHICAL;
    galerkinIterationMethod = DEFAULT_GAL_ITERATION_METHOD;
    relMinElemArea = DEFAULT_GAL_REL_MIN_ELEM_AREA;
    relLinkErrorThreshold = DF_GAL_REL_LINK_ERRR_THRSH;
    refinementMinimumArea = 0.0;
    refinementRadianceErrorThreshold = 0.0;
    refinementPowerErrorThresholdNumerator = 0.0;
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
    multiResolutionVisibility = DF_GAL_MLT_RSLTN_VSBLT;
    scratchFrameBufferSize = DF_GAL_SCR_FRM_BUF_SID_SIZ_I_PX;
    scratchVisibilityWorkspace = NULL;
    iterationNumber = DF_GAL_ITRTN_NOT_INTLZ;
    shaftCullStrategy = DEFAULT_GAL_SHAFT_CULL_STRATEGY;
    toneMapOptions = NULL;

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
