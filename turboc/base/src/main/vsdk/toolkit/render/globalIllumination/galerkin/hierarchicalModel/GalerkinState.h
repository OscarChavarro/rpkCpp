#ifndef __GALERKIN_STATE__
#define __GALERKIN_STATE__

#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/BoxCubatureRule.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/CubatureFamily.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/CubatureRule.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/QuadrilateralCubatureRule.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/TriangleCubatureRule.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/configuration/GalerkinBasisType.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/configuration/GalerkinClusteringStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElementTable.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinFaceTable.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinGeometryTable.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinLinkListTable.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinLinkTable.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/configuration/GalerkinErrorNorm.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/configuration/GalerkinIterationMethod.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinShaftCullMode.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/ShaftCullStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinCandidateList.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinVisibilityQuery.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/FormFactorWorkspace.h"
#include "vsdk/toolkit/common/statistics/RenderRayStatistics.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinDirectPotentials.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinRadiometry.h"

class ScratchVisibilityWorkspace;

class GalerkinState {
  private:
    // The faces of the scene, the input of the solve (not owned)
    const GalerkinFaceTable *faces;
    // The geometry hierarchies over the faces, the input of the solve (not owned)
    const GalerkinGeometryTable *geometries;
    // The occluder candidates of a visibility test against the whole scene:
    // the top-level nodes of the cluster hierarchy and of the scene hierarchy
    // (not owned)
    const GalerkinCandidateList *clusterWorld;
    const GalerkinCandidateList *sceneWorld;
    // The host's visibility query, and the workspace of the serial solver
    // with it (not owned)
    const GalerkinVisibilityQuery *visibility;
    GalerkinVisibilityWorkspace *visibilityWorkspace;
    // The top-level (surface) element of each face, by face index: an owned
    // array of numberOfTopLevelElements entries (null for a face without
    // element), grown by setTopLevelElement
    GalerkinElement **topLevelElements;
    int numberOfTopLevelElements;
    // The cluster element of each node of the cluster hierarchy, by node index
    // (null for the nodes of the scene hierarchy)
    ArrayList<GalerkinElement *> clusterElements;
    GalerkinElementTable *elements;
    GalerkinLinkListTable *linkLists;
    GalerkinLinkTable *links;
    // The radiometric summary of the faces, an input of the solve
    GalerkinRadiometry radiometry;
    // The direct potentials of the faces, an input of the solve (not owned)
    const GalerkinDirectPotentials *directPotentials;
    // The output of the solve: set by an iteration that changed the radiance
    // of the faces, cleared by the host once it has read the new radiance
    BOOLEAN radianceChanged;
    RenderRayStatistics shadowStatistics;
    static const int MINIMUM_TOP_LEVEL_CAPACITY = 64;
    // Turbo C++ port: the double and BOOLEAN defaults are defined in
    // GalerkinState.cpp (C++98 has no in-class initializers for doubles, nor
    // for the checked BOOLEAN class of VSDK_CHECK_BOOLEAN)
    static const BOOLEAN DEFAULT_GAL_HIERARCHICAL;
    static const GalerkinIterationMethod DEFAULT_GAL_ITERATION_METHOD = JACOBI;
    static const double DEFAULT_GAL_REL_MIN_ELEM_AREA;
    static const double DEFAULT_GAL_REL_LINK_ERR_THRESH;
    static const BOOLEAN DEFAULT_GAL_IMPORTANCE_DRIVEN;
    static const BOOLEAN DEFAULT_GAL_CLUSTERED;
    static const BOOLEAN DEFAULT_GAL_LAZY_LINKING;
    static const BOOLEAN DEFAULT_GAL_AMBIENT_RADIANCE;
    static const CubatureDegree::Value DEFAULT_GAL_RCV_CUBATURE_DEGREE = CubatureDegree::DEGREE_5;
    static const CubatureFamily::Value DEFAULT_GAL_RCV_CUBATURE_FAMILY = CubatureFamily::NON_PRODUCT;
    static const CubatureDegree::Value DEFAULT_GAL_SRC_CUBATURE_DEGREE = CubatureDegree::DEGREE_4;
    static const CubatureFamily::Value DEFAULT_GAL_SRC_CUBATURE_FAMILY = CubatureFamily::NON_PRODUCT;
    static const GalerkinClusteringStrategy DEFAULT_GAL_CLUSTERING_STRATEGY = ISOTROPIC;
    static const GalerkinShaftCullMode DEFAULT_GAL_SHAFT_CULL_MODE = NEVER_DO_SHAFT_CULLING;
    static const GalerkinErrorNorm DEFAULT_GAL_ERROR_NORM = POWER_ERROR;
    static const GalerkinBasisType DEFAULT_GAL_BASIS_TYPE = GALERKIN_LINEAR;
    static const BOOLEAN DEFAULT_GAL_CONSTANT_RADIANCE;
    static const BOOLEAN DEFAULT_GAL_EXACT_VISIBILITY;
    static const BOOLEAN DEFAULT_GAL_MULTI_RES_VIS;
    static const int DEFAULT_GAL_SCRATCH_FB_SIDE = 200;
    static const ShaftCullStrategy DEFAULT_GAL_SHAFT_CULL_STRATEGY = OVERLAP_OPEN;
    static const int DEFAULT_GAL_ITERATION_NOT_INIT = -1;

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
    BOOLEAN hierarchical; // Set true for hierarchical refinement
    int importanceDriven; // Set true for potential-driven comp
    int clustered; // Set true for clustering
    GalerkinIterationMethod galerkinIterationMethod; // How to solve the resulting linear set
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
    double refRadianceErrorThreshold;
    double refPowerErrorThresholdNumerator;
    double refinementMaxDirectPotential;

    GalerkinBasisType basisType; // Determines max. approximation order

    // Clustering strategy
    GalerkinClusteringStrategy clusteringStrategy;

    // Scratch offscreen renderer of the solver for the Z-visibility
    // clustering strategy
    ScratchVisibilityWorkspace *scratchVisibilityWorkspace;
    int scratchFrameBufferSize;

    long long lastClock; // For CPU timing (nanoseconds)
    double cpuSeconds;

    ShaftCullStrategy shaftCullStrategy;

    // Form factor scratch owned by the solver
    FormFactorWorkspace *formFactorWorkspace;

    GalerkinState();
    ~GalerkinState();

    const CubatureRule *getReceiverTriangleCubatureRule() const;
    const CubatureRule *getReceiverQuadCubatureRule() const;
    const CubatureRule *getSourceTriangleCubatureRule() const;
    const CubatureRule *getSourceQuadCubatureRule() const;
    const CubatureRule *getClusterRule() const;

    /** Jacobi iterations: gathering with the radiance of the previous iteration (the cpp port also has PARALLEL_JACOBI) */
    BOOLEAN isJacobi() const;

    /** The faces of the solve, bound before any surface element is created */
    const GalerkinFaceTable *getFaces() const;
    void setFaces(const GalerkinFaceTable *inFaces);
    /** The geometry hierarchies of the solve, bound before the clusters are created */
    const GalerkinGeometryTable *getGeometries() const;
    void setGeometries(const GalerkinGeometryTable *inGeometries);
    /** The top-level nodes of the cluster hierarchy, as occluder candidates */
    const GalerkinCandidateList *getClusterWorld() const;
    /** The top-level nodes of the scene hierarchy, as occluder candidates */
    const GalerkinCandidateList *getSceneWorld() const;
    void setWorlds(const GalerkinCandidateList *inClusterWorld, const GalerkinCandidateList *inSceneWorld);
    /** The host's visibility query, bound before the first iteration */
    const GalerkinVisibilityQuery *getVisibility() const;
    /** The workspace of the visibility query for the serial solver */
    GalerkinVisibilityWorkspace *getVisibilityWorkspace() const;
    void setVisibility(const GalerkinVisibilityQuery *inVisibility, GalerkinVisibilityWorkspace *inVisibilityWorkspace);

    /** Top-level element of a face, without checks (hot path) */
    GalerkinElement *topLevelElement(int faceIndex) const;
    /** Top-level element of a face, or nullptr when the face has none */
    GalerkinElement *topLevelElementOrNull(int faceIndex) const;
    void setTopLevelElement(int faceIndex, GalerkinElement *element);
    /** Size of the top-level element array: faces from 0 to this number minus one may have one */
    int getNumberOfTopLevelElements() const;
    /** Cluster element of a node of the cluster hierarchy, or nullptr */
    GalerkinElement *clusterElement(int node) const;
    void setClusterElement(int node, GalerkinElement *element);
    /** Forgets the cluster elements (it does not delete them) */
    void clearClusterElements();

    /**
    The scene's radiometric summary and direct potentials, bound when the
    method is initialized (null before): the refinement takes its thresholds
    and its potential error references from them
    */
    const GalerkinRadiometry &getRadiometry() const;
    void setRadiometry(const GalerkinRadiometry &inRadiometry);
    const GalerkinDirectPotentials *getDirectPotentials() const;
    void setDirectPotentials(const GalerkinDirectPotentials *inDirectPotentials);
    /** Whether an iteration changed the radiance of the faces since the host last read it */
    BOOLEAN isRadianceChanged() const;
    void setRadianceChanged(BOOLEAN inRadianceChanged);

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

inline const GalerkinRadiometry &
GalerkinState::getRadiometry() const {
    return radiometry;
}

inline void
GalerkinState::setRadiometry(const GalerkinRadiometry &inRadiometry) {
    radiometry = inRadiometry;
}

inline const GalerkinDirectPotentials *
GalerkinState::getDirectPotentials() const {
    return directPotentials;
}

inline void
GalerkinState::setDirectPotentials(const GalerkinDirectPotentials *inDirectPotentials) {
    directPotentials = inDirectPotentials;
}

inline BOOLEAN
GalerkinState::isRadianceChanged() const {
    return radianceChanged;
}

inline void
GalerkinState::setRadianceChanged(const BOOLEAN inRadianceChanged) {
    radianceChanged = inRadianceChanged;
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

inline const GalerkinFaceTable *
GalerkinState::getFaces() const {
    return faces;
}

inline void
GalerkinState::setFaces(const GalerkinFaceTable *inFaces) {
    faces = inFaces;
}

inline const GalerkinVisibilityQuery *
GalerkinState::getVisibility() const {
    return visibility;
}

inline GalerkinVisibilityWorkspace *
GalerkinState::getVisibilityWorkspace() const {
    return visibilityWorkspace;
}

inline void
GalerkinState::setVisibility(const GalerkinVisibilityQuery *inVisibility, GalerkinVisibilityWorkspace *inVisibilityWorkspace) {
    visibility = inVisibility;
    visibilityWorkspace = inVisibilityWorkspace;
}

inline const GalerkinGeometryTable *
GalerkinState::getGeometries() const {
    return geometries;
}

inline void
GalerkinState::setGeometries(const GalerkinGeometryTable *inGeometries) {
    geometries = inGeometries;
}

inline const GalerkinCandidateList *
GalerkinState::getClusterWorld() const {
    return clusterWorld;
}

inline const GalerkinCandidateList *
GalerkinState::getSceneWorld() const {
    return sceneWorld;
}

inline void
GalerkinState::setWorlds(const GalerkinCandidateList *inClusterWorld, const GalerkinCandidateList *inSceneWorld) {
    clusterWorld = inClusterWorld;
    sceneWorld = inSceneWorld;
}

inline GalerkinElement *
GalerkinState::topLevelElement(const int faceIndex) const {
    return topLevelElements[faceIndex];
}

inline int
GalerkinState::getNumberOfTopLevelElements() const {
    return numberOfTopLevelElements;
}

inline GalerkinElement *
GalerkinState::topLevelElementOrNull(const int faceIndex) const {
    if ( faceIndex < 0 || faceIndex >= numberOfTopLevelElements ) {
        return NULL;
    }
    return topLevelElements[faceIndex];
}

/**
Link at the index of the list of the element (defined here, where both
classes are complete)
*/
inline const PlanarFace &
GalerkinElement::getFace() const {
    return galerkinState->getFaces()->getFace(faceIndex);
}

inline const AxisAlignedBoundingBox &
GalerkinElement::getClusterBounds() const {
    return galerkinState->getGeometries()->getBounds(node);
}

inline Interaction *
GalerkinElement::getInteraction(int index) const {
    return galerkinState->getLinks()->getLink(linkLists->get(number, index));
}

inline BOOLEAN
GalerkinState::isJacobi() const {
    return galerkinIterationMethod == JACOBI;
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
