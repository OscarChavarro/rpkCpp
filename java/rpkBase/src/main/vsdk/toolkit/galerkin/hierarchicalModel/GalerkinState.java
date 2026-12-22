package vsdk.toolkit.galerkin.hierarchicalModel;

import vsdk.toolkit.environment.geometry.elements.RpkElement;
import vsdk.toolkit.environment.geometry.elements.Patch;
import vsdk.toolkit.scene.DirectPotentialTable;
import vsdk.toolkit.scene.RadianceElementTable;
import vsdk.toolkit.scene.SceneRadiometry;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.common.memoryManagement.HeapArrayAllocator;
import vsdk.toolkit.common.statistics.RenderRayStatistics;
import vsdk.toolkit.numericalAnalysis.cubatureRules.BoxCubatureRule;
import vsdk.toolkit.numericalAnalysis.cubatureRules.CubatureDegree;
import vsdk.toolkit.numericalAnalysis.cubatureRules.CubatureFamily;
import vsdk.toolkit.numericalAnalysis.cubatureRules.CubatureRule;
import vsdk.toolkit.numericalAnalysis.cubatureRules.QuadrilateralCubatureRule;
import vsdk.toolkit.numericalAnalysis.cubatureRules.TriangleCubatureRule;
import vsdk.toolkit.common.color.toneMapping.ToneMappingContext;
import vsdk.toolkit.galerkin.configuration.GalerkinBasisType;
import vsdk.toolkit.galerkin.configuration.GalerkinClusteringStrategy;
import vsdk.toolkit.galerkin.configuration.GalerkinErrorNorm;
import vsdk.toolkit.galerkin.configuration.GalerkinIterationMethod;
import vsdk.toolkit.galerkin.shaftCulling.GalerkinShaftCullMode;
import vsdk.toolkit.galerkin.shaftCulling.ShaftCullStrategy;

public class GalerkinState {
    public int iterationNumber;
    public boolean hierarchical; // Set true for hierarchical refinement
    public int importanceDriven; // Set true for potential-driven comp
    public int clustered; // Set true for clustering
    public GalerkinIterationMethod galerkinIterationMethod; // How to solve the resulting linear set
    public int numberOfThreads; // Threads of PARALLEL_JACOBI; 0 for one per online processor
    public int lazyLinking; // Set true for lazy linking
    public int exactVisibility; // For more exact treatment of visibility
    public int multiResolutionVisibility; // For multi-resolution visibility determination
    public int useConstantRadiance; // Set true for constant radiance initialization
    public int useAmbientRadiance; // Ambient radiance (for visualisation only)
    public ColorRgb constantRadiance;
    public ColorRgb ambientRadiance;
    public GalerkinShaftCullMode shaftCullMode; // When to do shaft culling

    // Global variables concerning clustering
    public GalerkinElement topCluster; // Top level cluster containing the whole scene

    // Parameters that control accuracy
    public GalerkinErrorNorm errorNorm; // Control radiance or power error?
    public double relMinElemArea; // Subdivision of elements that are smaller than the total
                                 // surface area of the scene times this number, will not be allowed
    public double relLinkErrorThreshold;  // Relative to maximum self-emitted radiance
                                         // when controlling the radiance error and to the maximum
                                         // self-emitted power when controlling the power error

    // Cached once per refineInteractions() call so hierarchic refinement does not
    // repeat the same Statistics lookups and error-threshold arithmetic for every interaction
    public double refinementMinimumArea;
    public double refinementRadianceErrorThreshold;
    public double refinementPowerErrorThresholdNumerator;
    public double refinementMaxDirectPotential;

    public GalerkinBasisType basisType; // Determines max. approximation order

    // Clustering strategy
    public GalerkinClusteringStrategy clusteringStrategy;

    // Scratch offscreen renderer of the serial solver for the Z-visibility
    // clustering strategy (parallel Jacobi workers have their own)
    public ScratchVisibilityWorkspace scratchVisibilityWorkspace;
    public int scratchFrameBufferSize;

    public long lastClock; // For CPU timing (nanoseconds)
    public double cpuSeconds;

    public ShaftCullStrategy shaftCullStrategy;
    public ToneMappingContext toneMapOptions;

    // Shadow rays of the solve; declared before the workspace that counts into it
    private final RenderRayStatistics shadowStatistics = new RenderRayStatistics();
    private SceneRadiometry sceneRadiometry = null; // Not owned
    private DirectPotentialTable directPotentials = null; // Not owned

    // Form factor scratch owned by the solver
    public final FormFactorWorkspace formFactorWorkspace = new FormFactorWorkspace(shadowStatistics);

    private static final boolean DEFAULT_GAL_HIERARCHICAL = true;
    private static final GalerkinIterationMethod DEFAULT_GAL_ITERATION_METHOD = GalerkinIterationMethod.JACOBI;
    private static final double DEFAULT_GAL_REL_MIN_ELEM_AREA = 1e-6;
    private static final double DEFAULT_GAL_REL_LINK_ERROR_THRESHOLD = 1e-5;
    private static final boolean DEFAULT_GAL_IMPORTANCE_DRIVEN = false;
    private static final boolean DEFAULT_GAL_CLUSTERED = true;
    private static final boolean DEFAULT_GAL_LAZY_LINKING = true;
    private static final boolean DEFAULT_GAL_AMBIENT_RADIANCE = false;
    private static final CubatureDegree DEFAULT_GAL_RCV_CUBATURE_DEGREE = CubatureDegree.DEGREE_5;
    private static final CubatureFamily DEFAULT_GAL_RCV_CUBATURE_FAMILY = CubatureFamily.NON_PRODUCT;
    private static final CubatureDegree DEFAULT_GAL_SRC_CUBATURE_DEGREE = CubatureDegree.DEGREE_4;
    private static final CubatureFamily DEFAULT_GAL_SRC_CUBATURE_FAMILY = CubatureFamily.NON_PRODUCT;
    private static final GalerkinClusteringStrategy DEFAULT_GAL_CLUSTERING_STRATEGY = GalerkinClusteringStrategy.ISOTROPIC;
    private static final GalerkinShaftCullMode DEFAULT_GAL_SHAFT_CULL_MODE = GalerkinShaftCullMode.NEVER_DO_SHAFT_CULLING;
    private static final GalerkinErrorNorm DEFAULT_GAL_ERROR_NORM = GalerkinErrorNorm.POWER_ERROR;
    private static final GalerkinBasisType DEFAULT_GAL_BASIS_TYPE = GalerkinBasisType.GALERKIN_LINEAR;
    private static final boolean DEFAULT_GAL_CONSTANT_RADIANCE = false;
    private static final boolean DEFAULT_GAL_EXACT_VISIBILITY = true;
    private static final boolean DEFAULT_GAL_MULTI_RESOLUTION_VISIBILITY = false;
    private static final int DEFAULT_GAL_SCRATCH_FRAME_BUFFER_SIDE_SIZE_IN_PIXELS = 200;
    private static final ShaftCullStrategy DEFAULT_GAL_SHAFT_CULL_STRATEGY = ShaftCullStrategy.OVERLAP_OPEN;
    private static final int DEFAULT_GAL_ITERATION_NOT_INITIALIZED = -1;

    // Cubature rules for computing form factors: receiver and source rules
    // per patch shape, and the rule over the bounding box of a cluster
    private final TriangleCubatureRule receiverTriangleCubatureRule =
        new TriangleCubatureRule(DEFAULT_GAL_RCV_CUBATURE_DEGREE, DEFAULT_GAL_RCV_CUBATURE_FAMILY);
    private final QuadrilateralCubatureRule receiverQuadCubatureRule =
        new QuadrilateralCubatureRule(DEFAULT_GAL_RCV_CUBATURE_DEGREE, DEFAULT_GAL_RCV_CUBATURE_FAMILY);
    private final TriangleCubatureRule sourceTriangleCubatureRule =
        new TriangleCubatureRule(DEFAULT_GAL_SRC_CUBATURE_DEGREE, DEFAULT_GAL_SRC_CUBATURE_FAMILY);
    private final QuadrilateralCubatureRule sourceQuadCubatureRule =
        new QuadrilateralCubatureRule(DEFAULT_GAL_SRC_CUBATURE_DEGREE, DEFAULT_GAL_SRC_CUBATURE_FAMILY);
    private final BoxCubatureRule clusterRule = new BoxCubatureRule(CubatureDegree.DEGREE_1, CubatureFamily.NON_PRODUCT);

    public GalerkinState() {
        constantRadiance = new ColorRgb();
        ambientRadiance = new ColorRgb();
        topCluster = null;
        lastClock = 0;
        cpuSeconds = 0.0;
        toneMapOptions = null;

        hierarchical = DEFAULT_GAL_HIERARCHICAL;
        galerkinIterationMethod = DEFAULT_GAL_ITERATION_METHOD;
        numberOfThreads = 0;
        relMinElemArea = DEFAULT_GAL_REL_MIN_ELEM_AREA;
        relLinkErrorThreshold = DEFAULT_GAL_REL_LINK_ERROR_THRESHOLD;
        refinementMinimumArea = 0.0;
        refinementRadianceErrorThreshold = 0.0;
        refinementPowerErrorThresholdNumerator = 0.0;
        refinementMaxDirectPotential = 0.0;
        importanceDriven = DEFAULT_GAL_IMPORTANCE_DRIVEN ? 1 : 0;
        clustered = DEFAULT_GAL_CLUSTERED ? 1 : 0;
        lazyLinking = DEFAULT_GAL_LAZY_LINKING ? 1 : 0;
        useAmbientRadiance = DEFAULT_GAL_AMBIENT_RADIANCE ? 1 : 0;

        clusteringStrategy = DEFAULT_GAL_CLUSTERING_STRATEGY;
        shaftCullMode = DEFAULT_GAL_SHAFT_CULL_MODE;
        errorNorm = DEFAULT_GAL_ERROR_NORM;
        basisType = DEFAULT_GAL_BASIS_TYPE;
        useConstantRadiance = DEFAULT_GAL_CONSTANT_RADIANCE ? 1 : 0;
        exactVisibility = DEFAULT_GAL_EXACT_VISIBILITY ? 1 : 0;
        multiResolutionVisibility = DEFAULT_GAL_MULTI_RESOLUTION_VISIBILITY ? 1 : 0;
        scratchFrameBufferSize = DEFAULT_GAL_SCRATCH_FRAME_BUFFER_SIDE_SIZE_IN_PIXELS;
        scratchVisibilityWorkspace = null;
        iterationNumber = DEFAULT_GAL_ITERATION_NOT_INITIALIZED;
        shaftCullStrategy = DEFAULT_GAL_SHAFT_CULL_STRATEGY;
        toneMapOptions = null;

        // The form factor workspace sizes its per-node arrays for at most
        // MAXIMUM_CUBATURE_NODES nodes per rule
        final CubatureRule[] rules = {
            receiverTriangleCubatureRule,
            receiverQuadCubatureRule,
            sourceTriangleCubatureRule,
            sourceQuadCubatureRule,
            clusterRule
        };
        for ( CubatureRule rule : rules ) {
            if ( rule.getNumberOfNodes() > FormFactorWorkspace.MAXIMUM_CUBATURE_NODES ) {
                Logger.reportMessage("GalerkinState", Logger.FATAL_ERROR, "GalerkinState",
                    "A cubature rule has more nodes than the form factor workspace holds");
            }
        }
    }

    public CubatureRule getReceiverTriangleCubatureRule() {
        return receiverTriangleCubatureRule;
    }

    public CubatureRule getReceiverQuadCubatureRule() {
        return receiverQuadCubatureRule;
    }

    public CubatureRule getSourceTriangleCubatureRule() {
        return sourceTriangleCubatureRule;
    }

    public CubatureRule getSourceQuadCubatureRule() {
        return sourceQuadCubatureRule;
    }

    public CubatureRule getClusterRule() {
        return clusterRule;
    }

    /** Jacobi iterations, serial or parallel: both gather with the radiance of the previous iteration */
    public boolean isJacobi() {
        return galerkinIterationMethod == GalerkinIterationMethod.JACOBI
            || galerkinIterationMethod == GalerkinIterationMethod.PARALLEL_JACOBI;
    }

    public RadianceElementTable getRadianceElements() {
        return radianceElements;
    }

    public void setRadianceElements(RadianceElementTable inRadianceElements) {
        radianceElements = inRadianceElements;
    }

    /**
    The scene's radiometric summary and direct potentials, bound when the
    method is initialized (null before): the refinement takes its thresholds
    and its potential error references from them
    */
    public SceneRadiometry getSceneRadiometry() {
        return sceneRadiometry;
    }

    public void setSceneRadiometry(SceneRadiometry inSceneRadiometry) {
        sceneRadiometry = inSceneRadiometry;
    }

    public DirectPotentialTable getDirectPotentials() {
        return directPotentials;
    }

    public void setDirectPotentials(DirectPotentialTable inDirectPotentials) {
        directPotentials = inDirectPotentials;
    }

    /** Shadow rays of the solve, with the ones the shadow cache answered */
    public RenderRayStatistics getShadowStatistics() {
        return shadowStatistics;
    }

    /**
    Top-level element of a face, without checks (hot path); see
    GalerkinElement.fromPatch for the checked lookup
    */
    public GalerkinElement topLevelElement(Patch patch) {
        return (GalerkinElement)radianceElements.get(patch.getFaceIndex());
    }

    /**
    Element bound to a face, of any radiance method, or null when no method is
    bound or the face has no element (checked lookup for tools)
    */
    public RpkElement boundElement(Patch patch) {
        if ( radianceElements == null || patch == null ) {
            return null;
        }
        return radianceElements.get(patch.getFaceIndex());
    }

    /**
    Creates the element table of the solve, with the radiance coefficients
    per element of the largest basis of the basis type, if it does not exist
    yet; called before an element is created. A table of another basis is
    replaced when it has no elements (with the link table), and is an error
    otherwise
    */
    public GalerkinElementTable prepareElements() {
        final int coefficients = basisSizeOf(basisType);
        if ( elements != null && elements.getCoefficientsPerElement() == coefficients ) {
            return elements;
        }
        if ( elements != null ) {
            if ( elements.getNumberOfLiveElements() > 0 ) {
                Logger.reportMessage(null, Logger.FATAL_ERROR, "prepareElements", "Basis type changed while Galerkin elements exist");
            }
            links = null;
            linkLists = null;
        }
        elements = new GalerkinElementTable(coefficients, HeapArrayAllocator.getInstance());
        linkLists = new GalerkinLinkListTable(HeapArrayAllocator.getInstance());
        return elements;
    }

    /** The element table of the solve (see prepareElements) */
    public GalerkinElementTable getElements() {
        return elements;
    }

    /**
    Creates the link table of the solve, with the coefficients per link of
    the basis type, over the element table (prepareElements); called when the
    method is initialized, before any link exists (a table of the same basis
    over the same element table is kept)
    */
    public void prepareLinks() {
        final GalerkinElementTable elementTable = prepareElements();
        final int coefficients = coefficientsPerLink(basisType);
        if ( links != null && links.getCoefficientsPerLink() == coefficients && links.getElements() == elementTable ) {
            return;
        }
        links = new GalerkinLinkTable(coefficients, elementTable, HeapArrayAllocator.getInstance());
    }

    /** The link lists of the elements of the solve (created with the element table, see prepareElements) */
    public GalerkinLinkListTable getLinkLists() {
        return linkLists;
    }

    /** The link table of the solve (see prepareLinks) */
    public GalerkinLinkTable getLinks() {
        return links;
    }

    /** Coefficients of the largest basis of the type */
    public static int basisSizeOf(GalerkinBasisType type) {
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

    /** Coefficients of a link between two elements of the largest basis of the type */
    public static int coefficientsPerLink(GalerkinBasisType type) {
        final int basisSize = basisSizeOf(type);
        return basisSize * basisSize;
    }

    // The scene's table of top-level elements, bound when the method is initialized
    private RadianceElementTable radianceElements = null;
    private GalerkinElementTable elements = null;
    private GalerkinLinkTable links = null;
    private GalerkinLinkListTable linkLists = null;
}
