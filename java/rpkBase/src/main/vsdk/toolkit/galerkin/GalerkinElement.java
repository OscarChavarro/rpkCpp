/**
Galerkin finite elements: one structure for both surface and cluster elements
*/

package vsdk.toolkit.galerkin;

import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.color.ColorRgbCell;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.common.linealAlgebra.Matrix2x2;
import vsdk.toolkit.common.linealAlgebra.Vector2Dd;
import vsdk.toolkit.material.RendererConfiguration;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.material.BsdfComponent;
import vsdk.toolkit.material.XxdfComponentFlag;
import vsdk.toolkit.numericalAnalysis.QuadCubatureRule;
import vsdk.toolkit.numericalAnalysis.PatchVisitor;
import vsdk.toolkit.numericalAnalysis.TriangleCubatureRule;
import vsdk.toolkit.scene.ConvexPolygon;
import vsdk.toolkit.environment.geometry.elements.Element;
import vsdk.toolkit.environment.geometry.elements.ElementFlags;
import vsdk.toolkit.environment.geometry.elements.ElementTypes;
import vsdk.toolkit.skin.RpkGeometry;
import vsdk.toolkit.environment.geometry.elements.Patch;

/**
The Galerkin radiosity specific data to be kept with every surface or
cluster element. A flag indicates whether a given element is a cluster or
surface elements. There are only a few differences between surface and cluster
elements: cluster elements always have a constant basis on them, they contain
a pointer to the Geometry to which they are associated, while a surface element has
a pointer to the Patch to which is belongs, they have only irregular sub-elements,
and no up trans
*/
public class GalerkinElement extends Element {
    private static int numberOfElements = 0;
    private static int numberOfClusters = 0;

    // What stays in the handle: references and variable-length data, which
    // cannot be columns of a flat (shareable) table yet
    private Patch patch; // The patch of a surface element (scene object)
    private RpkGeometry geometry; // The geometry of a cluster element (scene object)
    private final GalerkinState galerkinState;
    private final GalerkinElementTable table; // The element table of galerkinState, where the row lives
    private final int number; // The row of the element in the table
    // The rows, in the link table of the state, of the links with other
    // elements are kept in the link list table of the state (getLinkLists),
    // under the number of the element: when using a shooting algorithm, the
    // links are kept with the source element. When doing gathering, the links
    // are kept with the receiver element.
    private final GalerkinLinkListTable linkLists;
    // Views of the colour cells of the row in the table, made once (the Java
    // counterpart of the ColorRgb objects that C++ places over the columns):
    // getCoefficientsPerElement coefficients each, as the rows of the table
    private final ColorRgbCell[] radianceViews;
    private final ColorRgbCell[] receivedRadianceViews;
    private ColorRgbCell[] unShotRadianceViews; // Made when the row first has un-shot radiance
    private final ColorRgbCell edView;
    private final ColorRgbCell rdView;

    private static final Matrix2x2[] quadToParentTransformMatrix = buildQuadTransforms();
    private static final Matrix2x2[] triangleToParentTransformMatrix = buildTriangleTransforms();

    private static Matrix2x2[] buildQuadTransforms() {
        return new Matrix2x2[] {
            new Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.0, 0.0),
            new Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.5, 0.0),
            new Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.0, 0.5),
            new Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.5, 0.5)
        };
    }

    private static Matrix2x2[] buildTriangleTransforms() {
        return new Matrix2x2[] {
            new Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.0, 0.0),
            new Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.5, 0.0),
            new Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.0, 0.5),
            new Matrix2x2(-0.5, 0.0, 0.0, -0.5, 0.5, 0.5)
        };
    }

    /**
    Private inner constructor; the row (number) is reserved in the element
    table of the state by the caller
    */
    private GalerkinElement(GalerkinState inGalerkinState, int inNumber) {
        super();
        galerkinState = inGalerkinState;
        table = inGalerkinState.getElements();
        number = inNumber;
        linkLists = inGalerkinState.getLinkLists();
        radianceViews = makeViews(table.getRadianceCells(number));
        receivedRadianceViews = makeViews(table.getReceivedRadianceCells(number));
        unShotRadianceViews = null;
        edView = new ColorRgbCell(table.getEdCells(number), table.getColorOffset(number));
        rdView = new ColorRgbCell(table.getRdCells(number), table.getColorOffset(number));
        setClassName(ElementTypes.ELEMENT_GALERKIN);

        linkLists.prepare(number);
        table.attach(number, this);

        setId(numberOfElements + 1); // Let the IDs start from 1, not 0
        setPotential(0.0);
        setReceivedPotential(0.0);
        setUnShotPotential(0.0);
        setDirectPotential(0.0);
        patch = null;
        geometry = null;
        setParent(null);
        setRegularSubElements(null);
        setIrregularSubElements(null);
        setTransformToParent(null);
        setArea(0.0);
        setChildNumber(GalerkinElementRenderMode.NOT_A_REGULAR_SUB_ELEMENT.value);
        setBasisSize((byte)0);
        setBasisUsed((byte)0);
        setNumberOfPatches(1); // Correct for surface elements, it will be computed later for clusters
        setMinimumArea(Double.MAX_VALUE);
        setBlockerSize(0.0); // Correct eq. blocker size will be computer later on

        numberOfElements++;
    }

    /** The views of the coefficients of the row in a colour column */
    private ColorRgbCell[] makeViews(double[] cells) {
        final int coefficients = table.getCoefficientsPerElement();
        final int first = table.getCoefficientOffset(number);
        ColorRgbCell[] views = new ColorRgbCell[coefficients];
        for ( int i = 0; i < coefficients; i++ ) {
            views[i] = new ColorRgbCell(cells, first + 3 * i);
        }
        return views;
    }

    public GalerkinElement(Patch inPatch, GalerkinState inGalerkinState) {
        this(inGalerkinState, inGalerkinState.prepareElements().reserve(1));
        patch = inPatch;
        setArea(patch.getArea());
        setMinimumArea(getArea());
        setBlockerSize(2.0 * (double)Math.sqrt(getArea() / Math.PI));
        setDirectPotential(0.0); // Every face starts without direct potential (DirectPotentialTable)

        setRd(PatchVisitor.averageNormalAlbedo(patch, BsdfComponent.BRDF_DIFFUSE_COMPONENT));
        if ( patch.getMaterial() != null && patch.getMaterial().getEdf() != null ) {
            setFlags(getFlags() | (ElementFlags.IS_LIGHT_SOURCE_MASK));
            setEd(PatchVisitor.averageEmittance(patch, XxdfComponentFlag.DIFFUSE_COMPONENT));
            setEd(getEd().scaleInverse(Math.PI));
        }

        reAllocCoefficients();
    }

    public GalerkinElement(RpkGeometry inGeometry, GalerkinState inGalerkinState) {
        this(inGalerkinState, inGalerkinState.prepareElements().reserve(1));
        geometry = inGeometry;
        setArea(0.0); // Needs to be computed after the whole cluster hierarchy has been constructed
        setFlags(getFlags() | (ElementFlags.IS_CLUSTER_MASK));
        reAllocCoefficients();

        setRd(new ColorRgb(1.0, 1.0, 1.0));

        // Whether the cluster contains light sources or not is also determined after the hierarchy is constructed
        numberOfClusters++;
    }

    /**
    Java counterpart of the C++ destructor: gives back the link table rows of
    the interactions of the element and then its link list, destroys its
    regular sub-elements,
    releases its row of the element table and takes the element out of the
    element counters. Java: a handle whose row was already released (a second
    call, which in C++ would be a double delete) is left alone.
    */
    public void destroy() {
        if ( table.getElement(number) != this ) {
            return;
        }
        for ( int i = 0; i < getNumberOfInteractions(); i++ ) {
            Interaction.release(getInteraction(i));
        }
        linkLists.release(number);

        Element[] children = getRegularSubElements();
        if ( children != null ) {
            for ( int i = 0; i < 4; i++ ) {
                ((GalerkinElement)children[i]).destroy();
            }
        }

        final boolean cluster = isCluster();
        table.release(number);
        numberOfElements--;
        if ( cluster ) {
            numberOfClusters--;
        }
    }

    public static int getNumberOfElements() {
        return numberOfElements;
    }

    public static int getNumberOfClusters() {
        return numberOfClusters;
    }

    public static int getNumberOfSurfaceElements() {
        return numberOfElements - numberOfClusters;
    }

    /**
    Checked lookup of the top-level element of a face; null when the face has
    no Galerkin element
    */
    public static GalerkinElement fromPatch(GalerkinState galerkinState, Patch patch) {
        if ( patch == null ) {
            System.err.printf("Fatal: Trying to access as GalerkinElement on a null Patch\n");
            System.exit(1);
        }
        final Element element = galerkinState.getRadianceElements().get(patch.getFaceIndex());
        if ( element == null ) {
            System.err.printf("Fatal: Trying to access as GalerkinElement on a Patch with null radianceData\n");
            System.exit(1);
        }
        if ( element.getClassName() != ElementTypes.ELEMENT_GALERKIN ) {
            System.err.printf("Fatal: Trying to access as GalerkinElement a different type of element\n");
            System.exit(1);
        }
        return galerkinState.topLevelElement(patch);
    }

    public static void initializeBasis() {
        GalerkinBasis.computeRegularFilterCoefficients(
            GalerkinBasis.mutableBasisForVertexCount(4),
            quadToParentTransformMatrix,
            QuadCubatureRule.degree8QuadrilateralRule());
        GalerkinBasis.computeRegularFilterCoefficients(
            GalerkinBasis.mutableBasisForVertexCount(3),
            triangleToParentTransformMatrix,
            TriangleCubatureRule.degree8Rule());
    }

    public static int renderMode(RendererConfiguration renderOptions) {
        if ( renderOptions == null ) {
            return GalerkinElementRenderMode.FLAT.value;
        }

        int renderCode = 0;
        if ( renderOptions.drawOutlines ) {
            renderCode |= GalerkinElementRenderMode.OUTLINE.value;
        }
        if ( renderOptions.smoothShading ) {
            renderCode |= GalerkinElementRenderMode.GOURAUD.value;
        }
        else {
            renderCode |= GalerkinElementRenderMode.FLAT.value;
        }

        return renderCode;
    }

    public void regularSubDivide(double epsilon) {
        if ( isCluster() ) {
            Logger.reportMessage(null, Logger.FATAL_ERROR, "galerkinElementRegularSubDivide", "Cannot regularly subdivide cluster elements");
        }

        if ( getRegularSubElements() != null ) {
            return;
        }

        Element[] children = new Element[4];
        // The four children have consecutive numbers
        final int firstChildNumber = table.reserve(4);
        for ( int i = 0; i < 4; i++ ) {
            GalerkinElement child = new GalerkinElement(galerkinState, firstChildNumber + i);
            child.patch = patch;
            child.setParent(this);
            child.setTransformToParent((patch.getNumberOfVertices() == 3)
                ? triangleToParentTransformMatrix[i]
                : quadToParentTransformMatrix[i]);
            child.setArea(0.25 * getArea());
            child.setBlockerSize(2.0 * (double)Math.sqrt(child.getArea() / Math.PI));
            child.setChildNumber(i);
            child.reAllocCoefficients();
            GalerkinBasis.push(this, getRadiance(), child, child.getRadiance(), epsilon);
            child.setPotential(getPotential());
            child.setDirectPotential(getDirectPotential());
            if ( galerkinState.galerkinIterationMethod == GalerkinIterationMethod.SOUTH_WELL ) {
                GalerkinBasis.push(this, getUnShotRadiance(), child, child.getUnShotRadiance(), epsilon);
                child.setUnShotPotential(getUnShotPotential());
            }
            child.setFlags(child.getFlags() | ((getFlags() & ElementFlags.IS_LIGHT_SOURCE_MASK)));
            child.setRd(getRd());
            child.setEd(getEd());
            children[i] = child;
        }
        setRegularSubElements(children);
    }

    private GalerkinElement regularSubElementAtPoint(double[] u, double[] v) {
        if ( isCluster() || getRegularSubElements() == null ) {
            return this;
        }

        Element childElement = null;
        double uu = u[0];
        double vv = v[0];
        switch ( patch.getNumberOfVertices() ) {
            case 3:
                if ( uu + vv <= 0.5 ) {
                    childElement = getRegularSubElements()[0];
                    u[0] = uu * 2.0;
                    v[0] = vv * 2.0;
                } else if ( uu > 0.5 ) {
                    childElement = getRegularSubElements()[1];
                    u[0] = (uu - 0.5) * 2.0;
                    v[0] = vv * 2.0;
                } else if ( vv > 0.5 ) {
                    childElement = getRegularSubElements()[2];
                    u[0] = uu * 2.0;
                    v[0] = (vv - 0.5) * 2.0;
                } else {
                    childElement = getRegularSubElements()[3];
                    u[0] = (0.5 - uu) * 2.0;
                    v[0] = (0.5 - vv) * 2.0;
                }
                break;
            case 4:
                if ( vv <= 0.5 ) {
                    if ( uu < 0.5 ) {
                        childElement = getRegularSubElements()[0];
                        u[0] = uu * 2.0;
                    } else {
                        childElement = getRegularSubElements()[1];
                        u[0] = (uu - 0.5) * 2.0;
                    }
                    v[0] = vv * 2.0;
                } else {
                    if ( uu < 0.5 ) {
                        childElement = getRegularSubElements()[2];
                        u[0] = uu * 2.0;
                    } else {
                        childElement = getRegularSubElements()[3];
                        u[0] = (uu - 0.5) * 2.0;
                    }
                    v[0] = (vv - 0.5) * 2.0;
                }
                break;
            default:
                Logger.reportMessage(null, Logger.FATAL_ERROR, "galerkinElementRegularSubElementAtPoint", "Can handle only triangular or quadrilateral elements");
        }
        return (GalerkinElement)childElement;
    }

    public GalerkinElement regularLeafAtPoint(double[] u, double[] v) {
        GalerkinElement leaf = this;
        while ( leaf.getRegularSubElements() != null ) {
            leaf = leaf.regularSubElementAtPoint(u, v);
        }
        return leaf;
    }

    public int vertices(Vector3Dd[] p) {
        if ( isCluster() ) {
            AxisAlignedBoundingBox boundingBox = AxisAlignedBoundingBox.empty();
            boundingBox = bounds(boundingBox);
            boundingBox.corners(p);
            return 8;
        }

        Matrix2x2 topTrans = null;
        Vector2Dd uv;
        if ( getTransformToParent() != null ) {
            topTrans = topTransform();
        }

        uv = new Vector2Dd(0.0, 0.0);
        if ( getTransformToParent() != null ) uv = topTrans.transformPoint(uv);
        p[0] = patch.uniformPoint(uv.x(), uv.y());

        uv = new Vector2Dd(1.0, 0.0);
        if ( getTransformToParent() != null ) uv = topTrans.transformPoint(uv);
        p[1] = patch.uniformPoint(uv.x(), uv.y());

        if ( patch.getNumberOfVertices() == 4 ) {
            uv = new Vector2Dd(1.0, 1.0);
            if ( getTransformToParent() != null ) uv = topTrans.transformPoint(uv);
            p[2] = patch.uniformPoint(uv.x(), uv.y());

            uv = new Vector2Dd(0.0, 1.0);
            if ( getTransformToParent() != null ) uv = topTrans.transformPoint(uv);
            p[3] = patch.uniformPoint(uv.x(), uv.y());
        }
        else {
            uv = new Vector2Dd(0.0, 1.0);
            if ( getTransformToParent() != null ) uv = topTrans.transformPoint(uv);
            p[2] = patch.uniformPoint(uv.x(), uv.y());
            p[3] = new Vector3Dd(0.0, 0.0, 0.0);
        }

        return patch.getNumberOfVertices();
    }

    /**
    Computes a bounding box for the element: the cluster's box, or the given
    box enlarged to the vertices of a surface element. AxisAlignedBoundingBox
    is an immutable value, so the box is returned
    */
    public AxisAlignedBoundingBox bounds(AxisAlignedBoundingBox boundingBox) {
        if ( isCluster() ) {
            return geometry.boundingBox;
        }

        Vector3Dd[] p = new Vector3Dd[] {new Vector3Dd(), new Vector3Dd(), new Vector3Dd(), new Vector3Dd()};
        int numberOfVertices = vertices(p);
        for ( int i = 0; i < numberOfVertices; i++ ) {
            boundingBox = boundingBox.expandedBy(p[i]);
        }
        return boundingBox;
    }

    /**
    Evaluates the radiance of a surface element at its vertices, in the order of
    vertices(), adding the ambient term when the state uses ambient radiance.
    Returns the number of vertices: 3 or 4
    */
    public int vertexRadiances(ColorRgb[] radiances) {
        final int numberOfVertices = getPatch().getNumberOfVertices();

        if ( numberOfVertices == 3 ) {
            radiances[0] = GalerkinBasis.radianceAtPoint(this, getRadiance(), 0.0, 0.0);
            radiances[1] = GalerkinBasis.radianceAtPoint(this, getRadiance(), 1.0, 0.0);
            radiances[2] = GalerkinBasis.radianceAtPoint(this, getRadiance(), 0.0, 1.0);
        } else {
            radiances[0] = GalerkinBasis.radianceAtPoint(this, getRadiance(), 0.0, 0.0);
            radiances[1] = GalerkinBasis.radianceAtPoint(this, getRadiance(), 1.0, 0.0);
            radiances[2] = GalerkinBasis.radianceAtPoint(this, getRadiance(), 1.0, 1.0);
            radiances[3] = GalerkinBasis.radianceAtPoint(this, getRadiance(), 0.0, 1.0);
        }

        if ( galerkinState.useAmbientRadiance != 0 ) {
            final ColorRgb reflectivity = galerkinState.topLevelElement(getPatch()).getRd().toColorRgb();
            final ColorRgb ambientRadiance = galerkinState.ambientRadiance;
            final ColorRgb ambient = new ColorRgb(reflectivity.getR() * ambientRadiance.getR(),
                                                  reflectivity.getG() * ambientRadiance.getG(),
                                                  reflectivity.getB() * ambientRadiance.getB());
            for ( int i = 0; i < numberOfVertices; i++ ) {
                radiances[i] = radiances[i].add(ambient);
            }
        }

        return numberOfVertices;
    }

    public Vector3Dd midPoint() {
        if ( isCluster() ) {
            return geometry.getBoundingBox().centroid();
        }

        Vector3Dd[] p = new Vector3Dd[] {new Vector3Dd(), new Vector3Dd(), new Vector3Dd(), new Vector3Dd(), new Vector3Dd(), new Vector3Dd(), new Vector3Dd(), new Vector3Dd()};
        int numberOfVertices = vertices(p);
        Vector3Dd c = new Vector3Dd();
        for ( int i = 0; i < numberOfVertices; i++ ) {
            c = c.add(p[i]);
        }
        c = c.multiply(1.0 / (double)numberOfVertices);
        return c;
    }

    public void initPolygon(ConvexPolygon polygon) {
        if ( isCluster() ) {
            Logger.reportMessage(null, Logger.FATAL_ERROR, "galerkinElementPolygon", "Cannot use this function for cluster elements");
        }
        polygon.normal = new Vector3Dd(patch.getNormal().x(), patch.getNormal().y(), patch.getNormal().z());
        polygon.planeConstant = patch.getPlaneConstant();
        polygon.index = (byte)patch.getDominantAxisIndex();
        polygon.numberOfVertices = vertices(polygon.vertex);
        polygon.bounds = AxisAlignedBoundingBox.empty();
        for ( int i = 0; i < polygon.numberOfVertices; i++ ) {
            polygon.bounds = polygon.bounds.expandedBy(polygon.vertex[i]);
        }
    }

    public void reAllocCoefficients() {
        byte localBasisSize = 0;

        if ( isCluster() ) {
            // We always use a constant basis on cluster elements
            localBasisSize = 1;
        }
        else {
            switch ( galerkinState.basisType ) {
                case GALERKIN_CONSTANT:
                    localBasisSize = 1;
                    break;
                case GALERKIN_LINEAR:
                    localBasisSize = 3;
                    break;
                case GALERKIN_QUADRATIC:
                    localBasisSize = 6;
                    break;
                case GALERKIN_CUBIC:
                    localBasisSize = 10;
                    break;
                default:
                    Logger.reportMessage(null, Logger.FATAL_ERROR, "galerkinElementReAllocCoefficients", String.format("Invalid basis type %s", galerkinState.basisType));
                    break;
            }
        }

        if ( localBasisSize > table.getCoefficientsPerElement() ) {
            Logger.reportMessage(this, Logger.FATAL_ERROR, "reAllocCoefficients", "More radiance coefficients than the element table holds");
        }

        // In place, as C++: the coefficients of the previous size are kept,
        // the new ones are cleared
        final int keptBasisSize = Math.min(getBasisSize(), localBasisSize);

        ColorRgbMath.arrayClear(getRadiance(), keptBasisSize, localBasisSize - keptBasisSize);
        ColorRgbMath.arrayClear(getReceivedRadiance(), keptBasisSize, localBasisSize - keptBasisSize);

        if ( galerkinState.galerkinIterationMethod == GalerkinIterationMethod.SOUTH_WELL ) {
            if ( isCluster() ) {
                // A new cleared array, as the previous one was replaced by a cleared one
                table.setHasUnShotRadiance(number, false);
                table.setHasUnShotRadiance(number, true);
            }
            else if ( getUnShotRadiance() != null ) {
                ColorRgbMath.arrayClear(getUnShotRadiance(), keptBasisSize, localBasisSize - keptBasisSize);
            }
            else {
                table.setHasUnShotRadiance(number, true);
                if ( patch.getMaterial() != null ) {
                    // While a top-level element is being constructed it is not in the
                    // scene's element table yet, and it is its face's top-level element
                    final GalerkinElement topLevelElement = getParent() == null ? this : galerkinState.topLevelElement(patch);
                    getUnShotRadiance()[0].set(topLevelElement.getEd());
                }
            }
        }
        else {
            table.setHasUnShotRadiance(number, false);
        }

        setBasisSize(localBasisSize);
        if ( getBasisUsed() > getBasisSize() ) {
            setBasisUsed(getBasisSize());
        }
    }

    /** Number (row) of the element in the GalerkinElementTable of its state */
    public int getNumber() {
        return number;
    }

    // Element data kept in the table. Java: Element does not declare the
    // colour accessors (see Element), so these do not override
    /** The view of the Ed cells of the row (C++ returns a reference to them) */
    public ColorRgbCell getEd() {
        return edView;
    }

    /** Copies the colour into the Ed cells of the row */
    public void setEd(ColorRgb value) {
        edView.set(value);
    }

    public void setEd(ColorRgbCell value) {
        edView.set(value);
    }

    /** The view of the Rd cells of the row (C++ returns a reference to them) */
    public ColorRgbCell getRd() {
        return rdView;
    }

    /** Copies the colour into the Rd cells of the row */
    public void setRd(ColorRgb value) {
        rdView.set(value);
    }

    public void setRd(ColorRgbCell value) {
        rdView.set(value);
    }

    /**
    Radiance coefficients, in the table: views of the getCoefficientsPerElement
    coefficients of the row (the basis size of the element are used)
    */
    public ColorRgbCell[] getRadiance() {
        return radianceViews;
    }

    public ColorRgbCell[] getReceivedRadiance() {
        return receivedRadianceViews;
    }

    /** Un-shot radiance coefficients, or null when the iteration method has none */
    public ColorRgbCell[] getUnShotRadiance() {
        final double[] cells = table.getUnShotRadianceCells(number);
        if ( cells == null ) {
            return null;
        }
        if ( unShotRadianceViews == null ) {
            unShotRadianceViews = makeViews(cells);
        }
        return unShotRadianceViews;
    }

    @Override
    public double getArea() {
        return table.getArea(number);
    }

    @Override
    public void setArea(double value) {
        table.setArea(number, value);
    }

    @Override
    public int getFlags() {
        return table.getFlags(number);
    }

    @Override
    public void setFlags(int value) {
        table.setFlags(number, value);
    }

    @Override
    public boolean isCluster() {
        return (table.getFlags(number) & ElementFlags.IS_CLUSTER_MASK) != 0;
    }

    /** Sets the parent reference and the parent number column */
    @Override
    public void setParent(Element value) {
        super.setParent(value);
        table.setParent(number, value == null ? -1 : ((GalerkinElement)value).getNumber());
    }

    /** Sets the children references and the first regular child number column */
    @Override
    public void setRegularSubElements(Element[] value) {
        super.setRegularSubElements(value);
        table.setFirstRegularChild(number, value == null ? -1 : ((GalerkinElement)value[0]).getNumber());
    }

    /** Number of the parent, or -1 */
    public int getParentNumber() {
        return table.getParent(number);
    }

    /** Number of the first of the four (consecutive) regular children, or -1 */
    public int getFirstRegularChildNumber() {
        return table.getFirstRegularChild(number);
    }

    // Galerkin data kept in the table
    public double getPotential() {
        return table.getPotential(number);
    }

    public void setPotential(double value) {
        table.setPotential(number, value);
    }

    public double getReceivedPotential() {
        return table.getReceivedPotential(number);
    }

    public void setReceivedPotential(double value) {
        table.setReceivedPotential(number, value);
    }

    public double getUnShotPotential() {
        return table.getUnShotPotential(number);
    }

    public void setUnShotPotential(double value) {
        table.setUnShotPotential(number, value);
    }

    public double getDirectPotential() {
        return table.getDirectPotential(number);
    }

    public void setDirectPotential(double value) {
        table.setDirectPotential(number, value);
    }

    /** Equal to area for a surface element or the area of the smallest surface element in a cluster */
    public double getMinimumArea() {
        return table.getMinimumArea(number);
    }

    public void setMinimumArea(double value) {
        table.setMinimumArea(number, value);
    }

    /** Equivalent blocker size for multi-resolution visibility */
    public double getBlockerSize() {
        return table.getBlockerSize(number);
    }

    public void setBlockerSize(double value) {
        table.setBlockerSize(number, value);
    }

    /** Number of patches in a cluster */
    public int getNumberOfPatches() {
        return table.getNumberOfPatches(number);
    }

    public void setNumberOfPatches(int value) {
        table.setNumberOfPatches(number, value);
    }

    /** Rang nr of regular sub-element in parent */
    public int getChildNumber() {
        return table.getChildNumber(number);
    }

    public void setChildNumber(int value) {
        table.setChildNumber(number, value);
    }

    /** Number of coefficients to represent radiance */
    public byte getBasisSize() {
        return table.getBasisSize(number);
    }

    public void setBasisSize(byte value) {
        table.setBasisSize(number, value);
    }

    /** Number of coefficients effectively used (<=basis_size) */
    public byte getBasisUsed() {
        return table.getBasisUsed(number);
    }

    public void setBasisUsed(byte value) {
        table.setBasisUsed(number, value);
    }

    // The links of the element, kept as rows of the link table of the state
    public int getNumberOfInteractions() {
        return linkLists.getSize(number);
    }

    public Interaction getInteraction(int index) {
        return galerkinState.getLinks().getLink(linkLists.get(number, index));
    }

    /** Appends the link to the list */
    public void addInteraction(Interaction link) {
        linkLists.add(number, link.getRow());
    }

    /** Replaces the link at the index */
    public void setInteraction(int index, Interaction link) {
        linkLists.set(number, index, link.getRow());
    }

    /** Removes the links from the index on */
    public void truncateInteractions(int size) {
        linkLists.truncate(number, size);
    }

    public RpkGeometry getGeometry() {
        return geometry;
    }

    public void setGeometry(RpkGeometry value) {
        geometry = value;
    }

    public GalerkinState getGalerkinState() {
        return galerkinState;
    }

    public Patch getPatch() {
        return patch;
    }

    public void setPatch(Patch inPatch) {
        patch = inPatch;
    }
}
