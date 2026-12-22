#ifndef __GALERKIN_STATE__
#define __GALERKIN_STATE__

#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/BoxCubatureRule.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/CubatureFamily.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/CubatureRule.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/QuadrilateralCubatureRule.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/TriangleCubatureRule.h"
#include "vsdk/toolkit/skin/RpkGeometry.h"
#include "vsdk/toolkit/galerkin/configuration/GalerkinBasisType.h"
#include "vsdk/toolkit/galerkin/configuration/GalerkinClusteringStrategy.h"
#include "vsdk/toolkit/galerkin/hierarchicalModel/GalerkinElement.h"
#include "vsdk/toolkit/galerkin/hierarchicalModel/GalerkinElementTable.h"
#include "vsdk/toolkit/galerkin/hierarchicalModel/GalerkinLinkListTable.h"
#include "vsdk/toolkit/galerkin/hierarchicalModel/GalerkinLinkTable.h"
#include "vsdk/toolkit/galerkin/configuration/GalerkinErrorNorm.h"
#include "vsdk/toolkit/galerkin/configuration/GalerkinIterationMethod.h"
#include "vsdk/toolkit/galerkin/shaftCulling/GalerkinShaftCullMode.h"
#include "vsdk/toolkit/galerkin/shaftCulling/ShaftCullStrategy.h"
#include "vsdk/toolkit/galerkin/hierarchicalModel/FormFactorWorkspace.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMappingContext.h"
#include "vsdk/toolkit/common/statistics/RenderRayStatistics.h"
#include "vsdk/toolkit/scene/DirectPotentialTable.h"
#include "vsdk/toolkit/scene/RadianceElementTable.h"
#include "vsdk/toolkit/scene/SceneRadiometry.h"

class ScratchVisibilityWorkspace;

class GalerkinState {
  private:
    // The scene's table of top-level elements, bound when the method is initialized
    const RadianceElementTable *radianceElements;
    GalerkinElementTable *elements;
    GalerkinLinkListTable *linkLists;
    GalerkinLinkTable *links;
    const SceneRadiometry *sceneRadiometry; // Not owned
    const DirectPotentialTable *directPotentials; // Not owned
    RenderRayStatistics shadowStatistics;
    static constexpr bool DEFAULT_GAL_HIERARCHICAL = true;
    static constexpr GalerkinIterationMethod DEFAULT_GAL_ITERATION_METHOD = GalerkinIterationMethod::JACOBI;
    static constexpr double DEFAULT_GAL_REL_MIN_ELEM_AREA = 1e-6;
    static constexpr double DEFAULT_GAL_REL_LINK_ERROR_THRESHOLD = 1e-5;
    static constexpr bool DEFAULT_GAL_IMPORTANCE_DRIVEN = false;
    static constexpr bool DEFAULT_GAL_CLUSTERED = true;
    static constexpr bool DEFAULT_GAL_LAZY_LINKING = true;
    static constexpr bool DEFAULT_GAL_AMBIENT_RADIANCE = false;
    static constexpr CubatureDegree DEFAULT_GAL_RCV_CUBATURE_DEGREE = CubatureDegree::DEGREE_5;
    static constexpr CubatureFamily DEFAULT_GAL_RCV_CUBATURE_FAMILY = CubatureFamily::NON_PRODUCT;
    static constexpr CubatureDegree DEFAULT_GAL_SRC_CUBATURE_DEGREE = CubatureDegree::DEGREE_4;
    static constexpr CubatureFamily DEFAULT_GAL_SRC_CUBATURE_FAMILY = CubatureFamily::NON_PRODUCT;
    static constexpr GalerkinClusteringStrategy DEFAULT_GAL_CLUSTERING_STRATEGY = GalerkinClusteringStrategy::ISOTROPIC;
    static constexpr GalerkinShaftCullMode DEFAULT_GAL_SHAFT_CULL_MODE = GalerkinShaftCullMode::NEVER_DO_SHAFT_CULLING;
    static constexpr GalerkinErrorNorm DEFAULT_GAL_ERROR_NORM = GalerkinErrorNorm::POWER_ERROR;
    static constexpr GalerkinBasisType DEFAULT_GAL_BASIS_TYPE = GalerkinBasisType::GALERKIN_LINEAR;
    static constexpr bool DEFAULT_GAL_CONSTANT_RADIANCE = false;
    static constexpr bool DEFAULT_GAL_EXACT_VISIBILITY = true;
    static constexpr bool DEFAULT_GAL_MULTI_RESOLUTION_VISIBILITY = false;
    static constexpr int DEFAULT_GAL_SCRATCH_FRAME_BUFFER_SIDE_SIZE_IN_PIXELS = 200;
    static constexpr ShaftCullStrategy DEFAULT_GAL_SHAFT_CULL_STRATEGY = ShaftCullStrategy::OVERLAP_OPEN;
    static constexpr int DEFAULT_GAL_ITERATION_NOT_INITIALIZED = -1;

    // Cubature rules for computing form factors: receiver and source rules
    // per patch shape, and the rule over the bounding box of a cluster
    const TriangleCubatureRule receiverTriangleCubatureRule;
    const QuadrilateralCubatureRule receiverQuadCubatureRule;
    const TriangleCubatureRule sourceTriangleCubatureRule;
    const QuadrilateralCubatureRule sourceQuadCubatureRule;
    const BoxCubatureRule clusterRule;

    // Not copyable: declared, not defined
    GalerkinState(const GalerkinState &);
    GalerkinState &operator=(const GalerkinState &);

  public:
    int iterationNumber;
    bool hierarchical; // Set true for hierarchical refinement
    int importanceDriven; // Set true for potential-driven comp
    int clustered; // Set true for clustering
    GalerkinIterationMethod galerkinIterationMethod; // How to solve the resulting linear set
    int numberOfThreads; // Threads of PARALLEL_JACOBI; 0 for one per online processor
    int lazyLinking; // Set true for lazy linking
    int exactVisibility; // For more exact treatment of visibility
    int multiResolutionVisibility; // For multi-resolution visibility determination
    int useConstantRadiance; // Set true for constant radiance initialization
    int useAmbientRadiance; // Ambient radiance (for visualisation only)
    ColorRgb constantRadiance;
    ColorRgb ambientRadiance;
    GalerkinShaftCullMode shaftCullMode; // When to do shaft culling

    // Global variables concerning clustering
    GalerkinElement *topCluster; // Top level cluster containing the whole scene

    // Parameters that control accuracy
    GalerkinErrorNorm errorNorm; // Control radiance or power error?
    double relMinElemArea; // Subdivision of elements that are smaller than the total
        // surface area of the scene times this number, will not be allowed
    double relLinkErrorThreshold;  // Relative to maximum self-emitted radiance
        // when controlling the radiance error and to the maximum
        // self-emitted power when controlling the power error
    double refinementMinimumArea;
    double refinementRadianceErrorThreshold;
    double refinementPowerErrorThresholdNumerator;
    double refinementMaxDirectPotential;

    GalerkinBasisType basisType; // Determines max. approximation order

    // Clustering strategy
    GalerkinClusteringStrategy clusteringStrategy;

    // Scratch offscreen renderer of the serial solver for the Z-visibility
    // clustering strategy (parallel Jacobi workers have their own)
    ScratchVisibilityWorkspace *scratchVisibilityWorkspace;
    int scratchFrameBufferSize;

    long long lastClock; // For CPU timing (nanoseconds)
    double cpuSeconds;

    ShaftCullStrategy shaftCullStrategy;
    ToneMappingContext *toneMapOptions;

    // Form factor scratch owned by the solver
    FormFactorWorkspace *formFactorWorkspace;

    GalerkinState();
    ~GalerkinState();

    const CubatureRule *getReceiverTriangleCubatureRule() const;
    const CubatureRule *getReceiverQuadCubatureRule() const;
    const CubatureRule *getSourceTriangleCubatureRule() const;
    const CubatureRule *getSourceQuadCubatureRule() const;
    const CubatureRule *getClusterRule() const;

    /** Jacobi iterations, serial or parallel: both gather with the radiance of the previous iteration */
    bool isJacobi() const;

    const RadianceElementTable *getRadianceElements() const;
    GalerkinElement *topLevelElement(const Patch *patch) const;
    const RpkElement *boundElement(const Patch *patch) const;
    void setRadianceElements(const RadianceElementTable *inRadianceElements);

    /**
    The scene's radiometric summary and direct potentials, bound when the
    method is initialized (null before): the refinement takes its thresholds
    and its potential error references from them
    */
    const SceneRadiometry *getSceneRadiometry() const;
    void setSceneRadiometry(const SceneRadiometry *inSceneRadiometry);
    const DirectPotentialTable *getDirectPotentials() const;
    void setDirectPotentials(const DirectPotentialTable *inDirectPotentials);

    /** Shadow rays of the solve, with the ones the shadow cache answered */
    RenderRayStatistics *getShadowStatistics();
    const RenderRayStatistics *getShadowStatistics() const;

    /**
    Creates the element table of the solve, with the radiance coefficients
    per element of the largest basis of the basis type, and the link list
    table, if they do not exist yet; called before an element is created. A
    table of another basis is replaced when it has no elements (with the link
    list table and the link table), and is an error otherwise
    */
    GalerkinElementTable *prepareElements();

    /** The element table of the solve (see prepareElements) */
    GalerkinElementTable *getElements() const;

    /** The link lists of the elements of the solve, created with the element table (see prepareElements) */
    GalerkinLinkListTable *getLinkLists() const;

    /**
    Creates the link table of the solve, with the coefficients per link of
    the basis type, over the element table (prepareElements); called when the
    method is initialized, before any link exists (a table of the same basis
    over the same element table is kept)
    */
    void prepareLinks();

    /** The link table of the solve (see prepareLinks) */
    GalerkinLinkTable *getLinks() const;

    /** Coefficients of the largest basis of the type */
    static int basisSizeOf(GalerkinBasisType type);

    /** Coefficients of a link between two elements of the largest basis of the type */
    static int coefficientsPerLink(GalerkinBasisType type);
};

inline const SceneRadiometry *
GalerkinState::getSceneRadiometry() const {
    return sceneRadiometry;
}

inline void
GalerkinState::setSceneRadiometry(const SceneRadiometry *inSceneRadiometry) {
    sceneRadiometry = inSceneRadiometry;
}

inline const DirectPotentialTable *
GalerkinState::getDirectPotentials() const {
    return directPotentials;
}

inline void
GalerkinState::setDirectPotentials(const DirectPotentialTable *inDirectPotentials) {
    directPotentials = inDirectPotentials;
}

inline RenderRayStatistics *
GalerkinState::getShadowStatistics() {
    return &shadowStatistics;
}

inline const RenderRayStatistics *
GalerkinState::getShadowStatistics() const {
    return &shadowStatistics;
}

inline GalerkinElementTable *
GalerkinState::getElements() const {
    return elements;
}

inline GalerkinLinkListTable *
GalerkinState::getLinkLists() const {
    return linkLists;
}

inline GalerkinLinkTable *
GalerkinState::getLinks() const {
    return links;
}

inline const RadianceElementTable *
GalerkinState::getRadianceElements() const {
    return radianceElements;
}

inline void
GalerkinState::setRadianceElements(const RadianceElementTable *inRadianceElements) {
    radianceElements = inRadianceElements;
}

/**
Top-level element of a face, without checks (hot path); see
GalerkinElement::fromPatch for the checked lookup
*/
inline GalerkinElement *
GalerkinState::topLevelElement(const Patch *patch) const {
    return static_cast<GalerkinElement *>(radianceElements->get(patch->getFaceIndex()));
}

/**
Element bound to a face, of any radiance method, or nullptr when no method is
bound or the face has no element (checked lookup for tools)
*/
inline const RpkElement *
GalerkinState::boundElement(const Patch *patch) const {
    if ( radianceElements == nullptr || patch == nullptr ) {
        return nullptr;
    }
    return radianceElements->get(patch->getFaceIndex());
}

/**
Link at the index of the list of the element (defined here, where both
classes are complete)
*/
inline Interaction *
GalerkinElement::getInteraction(int index) const {
    return galerkinState->getLinks()->getLink(linkLists->get(number, index));
}

inline bool
GalerkinState::isJacobi() const {
    return galerkinIterationMethod == GalerkinIterationMethod::JACOBI
        || galerkinIterationMethod == GalerkinIterationMethod::PARALLEL_JACOBI;
}

inline const CubatureRule *
GalerkinState::getReceiverTriangleCubatureRule() const {
    return &receiverTriangleCubatureRule;
}

inline const CubatureRule *
GalerkinState::getReceiverQuadCubatureRule() const {
    return &receiverQuadCubatureRule;
}

inline const CubatureRule *
GalerkinState::getSourceTriangleCubatureRule() const {
    return &sourceTriangleCubatureRule;
}

inline const CubatureRule *
GalerkinState::getSourceQuadCubatureRule() const {
    return &sourceQuadCubatureRule;
}

inline const CubatureRule *
GalerkinState::getClusterRule() const {
    return &clusterRule;
}

#endif
