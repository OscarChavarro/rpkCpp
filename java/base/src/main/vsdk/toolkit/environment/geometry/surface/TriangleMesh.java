//=       back facing triangles                                             =
//=       interpolation                                                     =
//= References:                                                             =
//= [DACH2006] Dachille, Frank IX. Kaufman, Arie. "Incremental Triangle     =
//=     Voxelization", Center for Visual Computing and Department of        =
//=     Computer Science, State University of New York at Stony Brook, 2000 =

package vsdk.toolkit.environment.geometry.surface;
import java.io.Serial;

// Java basic classes
import java.util.ArrayList;

// VitralSDK classes
import vsdk.toolkit.common.memoryManagement.ArrayAllocator;
import vsdk.toolkit.common.memoryManagement.HeapArrayAllocator;
import vsdk.toolkit.common.dataStructures.ArrayListOfInts;
import vsdk.toolkit.common.dataStructures.ArrayListOfDoubles;
import vsdk.toolkit.environment.geometry.element.Triangle;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleAccelerationStructure;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleMeshAccelerationMethod;
import vsdk.toolkit.environment.geometry.element.Intersection;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.RayQueryWorkspace;
import vsdk.toolkit.environment.geometry.element.GeometryBounds;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayBoundary;
import vsdk.toolkit.environment.geometry.element.RayCrossing;
import vsdk.toolkit.environment.geometry.element.RayCrossingKind;
import vsdk.toolkit.environment.geometry.element.RayCrossingQuery;
import vsdk.toolkit.environment.geometry.element.RayCrossingSink;
import vsdk.toolkit.environment.geometry.element.RayCrossingSupport;
import vsdk.toolkit.environment.geometry.element.RayFirstHitStatus;
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.environment.geometry.element.Vertex;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.media.Image;
import vsdk.toolkit.environment.material.SimpleMaterial;

/**
This class represents a "basic" triangle mesh. Its model is based in a set
of vertexes and triangles (the edges are not store explicitly, and there
can not be an edge not forming part of a triangle).

This basic triangle mesh model can be associated with one and only one
material (this could change in future), but can have multiple textures,
and each texture can be mapped to a different set of triangles.

As every model class or `Entity` in VSDK, this class only can represent
(store in memory) the mesh model. It doesn't provide persistence or rendering
functionality, as this could be found at `io` and `render` packages.
Nevertheles, this class will be highly coupled with both of those, so
making any change here will impact highly that code.

This class does not ensure nor impose data integrity, and this will be the 
sole responsability of the cooperating utilities and applications.

\todo  Document more this class (include samples and data structure diagrams)
\todo  Generalize the material usage model, to conform similarly to current
      texture usage (i.e. allow multiple materials per mesh)
\todo  Make sure this is always using good names with complete words on it
      (rename methods and attributes)
\todo  Extend the model to allow dangling edges
*/
public class TriangleMesh extends Surface implements Cloneable {

//= Class attributes ========================================================

    @SuppressWarnings("FieldNameHidesFieldInSuperclass")

    @Serial private static final long serialVersionUID = 20080512L;

    // Basic mesh data model
    private String name = "default";

    /**
     * Whether raster renderers must draw both windings of this surface.
     * MIT .ray scenes use two-sided triangle intersection, so their imported
     * meshes set this flag to keep the GPU result consistent with raytracing.
     */
    private boolean doubleSided;

    // Consecutive triads of x/y/z point coordinates
    private double[] vertexPositions;

    // Consecutive triads of nx/ny/nz vertex normal coordinates
    private double[] vertexNormals;

    // Consecutive triads of nx/ny/nz vertex binormal coordinates (can be null)
    private double[] vertexBinormals;

    // Consecutive triads of nx/ny/nz vertex tangent coordinates (can be null)
    private double[] vertexTangents;

    // Consecutive triads of r/g/b vertex color components (can be null)
    private double[] vertexColors;

    // Consecutive values of boolean. If true, then vertex is selected.
    private boolean[] vertexSelections;

    // Consecutive pairs of u/v vertex texture coordinates (can be null)
    private double[] vertexUvs;

    private ArrayList<ArrayList<Integer>> incidentTrianglesPerVertexArray;

    /// Consecutive triads of p0/p1/p2 indices into the vertex arrays
    private int[] triangleIndexes;
    /// Consecutive triads of nx/ny/nz for normal vectors, one per triangle
    private double[] triangleNormals;

    // Auxiliary components for data model
    private SimpleMaterial[] materials;
    private Image[] textures;

    /**
    textureRanges is a 2D array which contents mappings between the
    `triangles` and `textures` sets. Each pair 
    <textureRanges[i][0], textureRanges[i][1]> means that the triangles
    from textureRanges[i-1][0] to textureRanges[i][0] (from triangle 0 
    when i = 0), are associated with the texture textureRanges[i][1]-1
    (or no texture for unspecified range or when textureRanges[i][1]
    contains a value out of textures array bounds or a value of 0).
    */
    private int[][] textureRanges;

    /**
    materialRanges is a 2D array which contents mappings between the
    `triangles` and `materials` sets. Each pair 
    <materialRanges[i][0], materialRanges[i][1]> means that the triangles
    from materialRanges[i-1][0] to materialRanges[i][0] (from triangle 0 
    when i = 0), are associated with the material materialRanges[i][1]
    (or no material for unspecified range or when materialRanges[i][1]
    contains a value out of materials array bounds).
    */
    private int[][] materialRanges;

    // Auxiliary data structures for storage of parcial results and 
    // preprocessing
    // Optional ray acceleration structure, see prepareAccelerationStructure
    private TriangleAccelerationStructure accelerationStructure;
    // Allocates the vertex and triangle arrays and, through the structures
    // built by `prepareAccelerationStructure`, their arrays (null: the heap)
    private transient ArrayAllocator arrayAllocator;

//= Basic class management methods ==========================================

    public TriangleMesh() {
        doubleSided = false;
        vertexPositions = null;
        vertexNormals = null;
        vertexBinormals = null;
        vertexTangents = null;
        vertexColors = null;
        vertexUvs = null;
        vertexSelections = null;
        triangleIndexes = null;
        triangleNormals = null;
        incidentTrianglesPerVertexArray = null;
    }

    public boolean isDoubleSided() {
        return doubleSided;
    }

    public void setDoubleSided(boolean doubleSided) {
        this.doubleSided = doubleSided;
    }

    private double[] cloneDoubleArray(double in[])
    {
        double[] out = null;

        if ( in != null ) {
            out = getArrayAllocator().allocateFloat64(in.length);
            int i;
            for ( i = 0; i < in.length; i++ ) {
                out[i] = in[i];
            }
        }

        return out;
    }

    private boolean[] cloneBooleanArray(boolean in[])
    {
        boolean[] out = null;

        if ( in != null ) {
            out = new boolean[in.length];
            int i;
            for ( i = 0; i < in.length; i++ ) {
                out[i] = in[i];
            }
        }

        return out;
    }

    private int[] cloneIntArray(int in[])
    {
        int[] out = null;

        if ( in != null ) {
            out = getArrayAllocator().allocateInt32(in.length);
            int i;
            for ( i = 0; i < in.length; i++ ) {
                out[i] = in[i];
            }
        }

        return out;
    }

    /**
    \todo  copy full structure!
    @return a new TriangleMesh containing an exact copy of the original
    @throws java.lang.CloneNotSupportedException
    */
    @Override
    public TriangleMesh clone() throws CloneNotSupportedException
    {
        super.clone();
        TriangleMesh other = new TriangleMesh();

        other.name = this.name;
        other.doubleSided = this.doubleSided;
        other.vertexPositions = cloneDoubleArray(this.vertexPositions);
        other.vertexPositions = cloneDoubleArray(this.vertexPositions);
        other.vertexNormals = cloneDoubleArray(this.vertexNormals);
        other.vertexBinormals = cloneDoubleArray(this.vertexBinormals);
        other.vertexTangents = cloneDoubleArray(this.vertexTangents);
        other.vertexColors = cloneDoubleArray(this.vertexColors);
        other.vertexUvs = cloneDoubleArray(this.vertexUvs);
        other.triangleNormals = cloneDoubleArray(this.triangleNormals);

        other. vertexSelections = cloneBooleanArray(this.vertexSelections);
        other.triangleIndexes = cloneIntArray(this.triangleIndexes);
        other.accelerationStructure = this.accelerationStructure != null ?
            this.accelerationStructure.copy() : null;

        // Pending!
        other.incidentTrianglesPerVertexArray = null;
        other.materials = null;
        other.textures = null;
        other.textureRanges = null;
        other.materialRanges = null;
         
/*
        ArrayList<ArrayList<Integer>> incidentTrianglesPerVertexArray;
        SimpleMaterial[] materials;
        Image[] textures;
        int[][] textureRanges;
        int[][] materialRanges;
*/
        return other;
    }

    /** Mathematical copy; scene-owned materials and textures are not copied. */
    @Override
    public Geometry copyGeometry()
    {
        // cpp copy-constructs and clears materials, textures and both range
        // tables; Java clone() already leaves those unset.
        try {
            return clone();
        }
        catch ( CloneNotSupportedException e ) {
            return null;
        }
    }

    public double[] getVertexPositionsView() { return vertexPositions; }
    public int[] getTriangleIndexesView() { return triangleIndexes; }
    public double[] getTriangleNormalsView() { return triangleNormals; }

    private static int lengthOf(double[] a) { return a == null ? 0 : a.length; }
    private static int lengthOf(int[] a) { return a == null ? 0 : a.length; }

    @Override
    public void getBounds(GeometryBounds result)
    {
        if (lengthOf(triangleIndexes) % 3 != 0 || lengthOf(vertexPositions) % 3 != 0) {
            result.setIndeterminate(); return;
        }
        if (getNumTriangles() == 0) { result.setEmpty(); return; }
        Vector3Dd minimum = new Vector3Dd(), maximum = new Vector3Dd();
        boolean first = true;
        for (int i = 0; i < triangleIndexes.length; ++i) {
            final int index = triangleIndexes[i];
            if (index < 0 || index >= getNumVertices()) { result.setIndeterminate(); return; }
            final double x = vertexPositions[index*3], y = vertexPositions[index*3+1];
            final double z = vertexPositions[index*3+2];
            if (!Double.isFinite(x) || !Double.isFinite(y) || !Double.isFinite(z)) {
                result.setIndeterminate(); return;
            }
            if (first) { minimum = maximum = new Vector3Dd(x,y,z); first = false; }
            else {
                minimum = new Vector3Dd(Math.min(minimum.x(),x), Math.min(minimum.y(),y), Math.min(minimum.z(),z));
                maximum = new Vector3Dd(Math.max(maximum.x(),x), Math.max(maximum.y(),y), Math.max(maximum.z(),z));
            }
        }
        if (first) result.setEmpty();
        else result.setFinite(minimum, maximum);
    }

    /** `points` receives p0, p1, p2 (cpp output references). */
    private boolean getTrianglePoints(int index, Vector3Dd[] points)
    {
        if (index < 0 || index >= getNumTriangles() || lengthOf(vertexPositions) % 3 != 0 ||
            lengthOf(triangleIndexes) % 3 != 0) return false;
        final int a = triangleIndexes[index*3], b = triangleIndexes[index*3+1], c = triangleIndexes[index*3+2];
        if (a < 0 || b < 0 || c < 0 || a >= getNumVertices() || b >= getNumVertices() || c >= getNumVertices())
            return false;
        points[0] = new Vector3Dd(vertexPositions[a*3], vertexPositions[a*3+1], vertexPositions[a*3+2]);
        points[1] = new Vector3Dd(vertexPositions[b*3], vertexPositions[b*3+1], vertexPositions[b*3+2]);
        points[2] = new Vector3Dd(vertexPositions[c*3], vertexPositions[c*3+1], vertexPositions[c*3+2]);
        return true;
    }

    private void fillTypedDetail(Ray ray, double t, int face, double u, double v,
        Vector3Dd p0, Vector3Dd p1, Vector3Dd p2,
        boolean normalReversed, RayHit hit)
    {
        if (hit == null || !hit.needsAnySurfaceData()) return;
        hit.beginDetailEvaluation();
        if (hit.needsPoint()) {
            hit.point = ray.getOrigin().add(ray.getDirection().multiply(t));
            hit.markDetailAvailable(RayHit.DETAIL_POINT);
        }
        if (hit.needsNormal()) {
            final Vector3Dd normal = p1.subtract(p0).crossProduct(p2.subtract(p0));
            final double squared = normal.dotProduct(normal);
            if (Double.isFinite(squared) && squared > 0) {
                hit.normal = squared < VSDK.EPSILON ? normal.multiply(1.0/Math.sqrt(squared)) : normal.normalized();
                if (normalReversed) hit.normal = hit.normal.multiply(-1);
                hit.markDetailAvailable(RayHit.DETAIL_NORMAL);
            }
        }
        if (hit.needsTextureCoordinates() && lengthOf(vertexUvs) >= (long)getNumVertices()*2) {
            final int a = triangleIndexes[face*3], b = triangleIndexes[face*3+1], c = triangleIndexes[face*3+2];
            final double w = 1.0-u-v;
            final double texU = w*vertexUvs[a*2] + u*vertexUvs[b*2] + v*vertexUvs[c*2];
            final double texV = w*vertexUvs[a*2+1] + u*vertexUvs[b*2+1] + v*vertexUvs[c*2+1];
            if (Double.isFinite(texU) && Double.isFinite(texV)) {
                hit.u = texU; hit.v = texV; hit.markDetailAvailable(RayHit.DETAIL_UV);
            }
        }
    }

    @Override
    public RayFirstHitStatus queryFirstHit(Ray ray, RayCrossingQuery query,
        RayHit hit, RayBoundary boundary)
    {
        if (hit != null) hit.clear();
        if (boundary != null) boundary.assign(new RayBoundary());
        if (lengthOf(triangleIndexes) % 3 != 0 || lengthOf(vertexPositions) % 3 != 0)
            return RayFirstHitStatus.Indeterminate;
        double[] t = {0}, u = {0}, v = {0};
        if (getNumTriangles() == 0) {
            final Vector3Dd zero = new Vector3Dd();
            return Triangle.queryIntersection(ray, zero, zero, zero, query, t, u, v);
        }
        int best = -1;
        double bestT = 0, bestU = 0, bestV = 0;
        Vector3Dd bestP0 = new Vector3Dd(), bestP1 = new Vector3Dd(), bestP2 = new Vector3Dd();
        Vector3Dd[] p = new Vector3Dd[3];
        for (int i = 0; i < getNumTriangles(); ++i) {
            if (!getTrianglePoints(i, p)) return RayFirstHitStatus.Indeterminate;
            final RayFirstHitStatus status = Triangle.queryIntersection(ray, p[0], p[1], p[2], query, t, u, v);
            if (status != RayFirstHitStatus.Hit && status != RayFirstHitStatus.Miss) return status;
            if (status == RayFirstHitStatus.Hit && (best < 0 || t[0] < bestT)) {
                best = i; bestT = t[0]; bestU = u[0]; bestV = v[0]; bestP0 = p[0]; bestP1 = p[1]; bestP2 = p[2];
            }
        }
        if (best < 0) return RayFirstHitStatus.Miss;
        final Vector3Dd point = ray.getOrigin().add(ray.getDirection().multiply(bestT));
        if (!Double.isFinite(point.x()) || !Double.isFinite(point.y()) ||
            !Double.isFinite(point.z())) return RayFirstHitStatus.Indeterminate;
        if (boundary != null) boundary.assign(new RayBoundary(bestT, this, false, best));
        if (hit != null) {
            hit.setHitDistance(bestT);
            if (hit.shouldStoreRay()) hit.setRay(ray.withT(bestT));
            fillTypedDetail(ray, bestT, best, bestU, bestV, bestP0, bestP1, bestP2, false, hit);
        }
        return RayFirstHitStatus.Hit;
    }

    @Override
    public RayFirstHitStatus querySurfaceDetail(Ray ray, RayBoundary boundary,
        RayHit hit)
    {
        if (hit != null) hit.clear();
        if (hit == null || boundary.geometry != this || boundary.surfaceIndex < 0 ||
            boundary.surfaceIndex >= getNumTriangles() || !Double.isFinite(boundary.t))
            return RayFirstHitStatus.InvalidInput;
        if (boundary.getInstanceCount() != 0) return RayFirstHitStatus.Unsupported;
        final int face = (int)boundary.surfaceIndex;
        Vector3Dd[] p = new Vector3Dd[3];
        if (!getTrianglePoints(face, p)) return RayFirstHitStatus.Indeterminate;
        double[] t = {0}, u = {0}, v = {0};
        final RayFirstHitStatus status = Triangle.queryIntersection(ray, p[0], p[1], p[2],
            new RayCrossingQuery(boundary.t, boundary.t), t, u, v);
        if (status != RayFirstHitStatus.Hit) return status;
        final Vector3Dd point = ray.getOrigin().add(ray.getDirection().multiply(t[0]));
        if (!Double.isFinite(point.x()) || !Double.isFinite(point.y()) ||
            !Double.isFinite(point.z())) return RayFirstHitStatus.Indeterminate;
        hit.setHitDistance(t[0]);
        if (hit.shouldStoreRay()) hit.setRay(ray.withT(t[0]));
        fillTypedDetail(ray, t[0], face, u[0], v[0], p[0], p[1], p[2], boundary.normalReversed, hit);
        return RayFirstHitStatus.Hit;
    }

    @Override
    public RayCrossingSupport emitRayCrossings(Ray ray, RayCrossingQuery query,
        RayCrossingSink sink)
    {
        if (lengthOf(triangleIndexes) % 3 != 0 || lengthOf(vertexPositions) % 3 != 0)
            return RayCrossingSupport.Indeterminate;
        ArrayList<Double> depths = new ArrayList<>();
        ArrayList<Integer> faces = new ArrayList<>();
        double[] t = {0}, u = {0}, v = {0};
        if (getNumTriangles() == 0) {
            final Vector3Dd zero = new Vector3Dd();
            final RayFirstHitStatus status = Triangle.queryIntersection(ray, zero, zero, zero, query, t, u, v);
            if (status == RayFirstHitStatus.Unsupported) return RayCrossingSupport.Unsupported;
            if (status == RayFirstHitStatus.InvalidInput) return RayCrossingSupport.InvalidInput;
            if (status == RayFirstHitStatus.Indeterminate) return RayCrossingSupport.Indeterminate;
            return RayCrossingSupport.Supported;
        }
        Vector3Dd[] p = new Vector3Dd[3];
        for (int i = 0; i < getNumTriangles(); ++i) {
            if (!getTrianglePoints(i, p)) return RayCrossingSupport.Indeterminate;
            final RayFirstHitStatus status = Triangle.queryIntersection(ray, p[0], p[1], p[2], query, t, u, v);
            if (status == RayFirstHitStatus.Unsupported) return RayCrossingSupport.Unsupported;
            if (status == RayFirstHitStatus.InvalidInput) return RayCrossingSupport.InvalidInput;
            if (status == RayFirstHitStatus.Indeterminate) return RayCrossingSupport.Indeterminate;
            if (status == RayFirstHitStatus.Hit) {
                final Vector3Dd point = ray.getOrigin().add(ray.getDirection().multiply(t[0]));
                if (!Double.isFinite(point.x()) || !Double.isFinite(point.y()) ||
                    !Double.isFinite(point.z())) return RayCrossingSupport.Indeterminate;
                int at = 0;
                while (at < depths.size() && depths.get(at) <= t[0]) ++at;
                if (at == depths.size()) { depths.add(t[0]); faces.add(i); }
                else { depths.add(at, t[0]); faces.add(at, i); }
            }
        }
        for (int i = 0; i < depths.size(); ++i) {
            RayCrossing event = new RayCrossing(depths.get(i), this, RayCrossingKind.Unclassified);
            event.surfaceIndex = faces.get(i);
            sink.crossing(event);
        }
        return RayCrossingSupport.Supported;
    }

    public String getName() {
        return this.name;
    }

    public void getVertexAt(int i, Vertex vertex) {
        vertex.position = vertex.position.withX(vertexPositions[3*i]);
        vertex.position = vertex.position.withY(vertexPositions[3*i+1]);
        vertex.position = vertex.position.withZ(vertexPositions[3*i+2]);
        if ( vertexNormals != null ) {
            vertex.normal = vertex.normal.withX(vertexNormals[3*i]);
            vertex.normal = vertex.normal.withY(vertexNormals[3*i+1]);
            vertex.normal = vertex.normal.withZ(vertexNormals[3*i+2]);
        }
        if ( vertexBinormals != null ) {
            vertex.binormal = vertex.binormal.withX(vertexBinormals[3*i]);
            vertex.binormal = vertex.binormal.withY(vertexBinormals[3*i+1]);
            vertex.binormal = vertex.binormal.withZ(vertexBinormals[3*i+2]);
        }
        if ( vertexTangents != null ) {
            vertex.tangent = vertex.tangent.withX(vertexTangents[3*i]);
            vertex.tangent = vertex.tangent.withY(vertexTangents[3*i+1]);
            vertex.tangent = vertex.tangent.withZ(vertexTangents[3*i+2]);
        }
        if ( vertexUvs != null ) {
            vertex.u = vertexUvs[2*i];
            vertex.v = vertexUvs[2*i+1];
        }
    }

    public SimpleMaterial[] getMaterials() {
        return this.materials;
    }

    public Image[] getTextures() {
        return this.textures;
    }

    public Image getTextureAt(int index) {
        return this.textures[index];
    }

    public void setName(String name) {
        this.name = name;
    }

    public void initVertexPositionsArray(int n)
    {
        accelerationStructure = null;
        vertexPositions = getArrayAllocator().allocateFloat64(n*3);
    }

    public void initVertexNormalsArray()
    {
        int n = vertexPositions.length / 3;
        if ( vertexNormals == null ||
             vertexNormals.length != vertexPositions.length ) {
            vertexNormals = getArrayAllocator().allocateFloat64(n*3);
        }
    }

    public void initVertexBinormalsArray()
    {
        int n = vertexPositions.length / 3;
        if ( vertexBinormals == null ||
             vertexBinormals.length != vertexPositions.length ) {
            vertexBinormals = getArrayAllocator().allocateFloat64(n*3);
        }
    }

    public void initVertexTangentsArray()
    {
        int n = vertexPositions.length / 3;
        if ( vertexTangents == null ||
             vertexTangents.length != vertexPositions.length ) {
            vertexTangents = getArrayAllocator().allocateFloat64(n*3);
        }
    }

    public void initVertexColorsArray()
    {
        int n = vertexPositions.length / 3;
        if ( vertexColors == null ||
             vertexColors.length != vertexPositions.length ) {
            vertexColors = getArrayAllocator().allocateFloat64(n*3);
        }
    }

    public void initVertexUvsArray()
    {
        int n = vertexPositions.length / 3;
        if ( vertexUvs == null ||
             vertexUvs.length/2 != vertexPositions.length/3 ) {
            vertexUvs = getArrayAllocator().allocateFloat64(n*2);
        }
    }

    public void initIncidentTrianglesPerVertexArray() {
        incidentTrianglesPerVertexArray = new ArrayList<ArrayList<Integer>>();
    }

    public void detachColors()
    {
        vertexColors = null;
    }

    public void detachNormals()
    {
        vertexNormals = null;
    }

    public void detachUvs()
    {
        vertexUvs = null;
    }

    /**
    This method provides a clear structured form of defining the mesh vertexes,
    but it is inefficient. Its use is discouraged for applications manipulating
    big meshes.
    @param vertexes
    @param withNormals
    @param withBinormals
    @param withTangents
    @param withUvs
    */
    public void setVertexes(Vertex[] vertexes,
                            boolean withNormals, boolean withBinormals,
                            boolean withTangents, boolean withUvs) {
        int n, i;

        n = vertexes.length;

        initVertexPositionsArray(n);
        if ( withNormals ) {
            initVertexNormalsArray();
        }
        if ( withBinormals ) {
            initVertexBinormalsArray();
        }
        if ( withTangents ) {
            initVertexTangentsArray();
        }
        if ( withUvs ) {
            initVertexUvsArray();
        }

        for ( i = 0; i < n; i++ ) {
            vertexPositions[3*i] = vertexes[i].position.x();
            vertexPositions[3*i+1] = vertexes[i].position.y();
            vertexPositions[3*i+2] = vertexes[i].position.z();
            if ( vertexNormals != null ) {
                vertexNormals[3*i] = vertexes[i].normal.x();
                vertexNormals[3*i+1] = vertexes[i].normal.y();
                vertexNormals[3*i+2] = vertexes[i].normal.z();
            }
            if ( vertexBinormals != null ) {
                vertexBinormals[3*i] = vertexes[i].binormal.x();
                vertexBinormals[3*i+1] = vertexes[i].binormal.y();
                vertexBinormals[3*i+2] = vertexes[i].binormal.z();
            }
            if ( vertexTangents != null ) {
                vertexTangents[3*i] = vertexes[i].tangent.x();
                vertexTangents[3*i+1] = vertexes[i].tangent.y();
                vertexTangents[3*i+2] = vertexes[i].tangent.z();
            }
            if ( vertexUvs != null ) {
                vertexUvs[2*i] = vertexes[i].u;
                vertexUvs[2*i+1] = vertexes[i].v;
            }
        }
    }

    public void initTriangleArrays(int n)
    {
        accelerationStructure = null;
        triangleIndexes = getArrayAllocator().allocateInt32(n*3);
        triangleNormals = getArrayAllocator().allocateFloat64(n*3);
    }

    /**
    This method provides a clear structured form of defining the mesh triangles,
    but it is inefficient. Its use is discouraged for applications manipulating
    big meshes.
    @param triangles
    */
    public void setTriangles(Triangle[] triangles) {
        int n, i;

        n = triangles.length;

        initTriangleArrays(n);

        for ( i = 0; i < n; i++ ) {
            triangleIndexes[3*i] = triangles[i].getPoint0();
            triangleIndexes[3*i+1] = triangles[i].getPoint1();
            triangleIndexes[3*i+2] = triangles[i].getPoint2();
            if ( triangleNormals != null ) {
                triangleNormals[3*i] = triangles[i].getNormal().x();
                triangleNormals[3*i+1] = triangles[i].getNormal().y();
                triangleNormals[3*i+2] = triangles[i].getNormal().z();
            }
        }
    }

    public void setTextures(Image[] textures) {
        this.textures = textures;
    }

    public void setMaterials(SimpleMaterial[] materials) {
        this.materials = materials;
    }

    /**
    Given a vertex structure and an `i` position, this method copies
    the information from the structure in to the i-th vertex arrays position.
    PRE: 0 <= i < vertexPositions.length/3
    @param i
    @param vertex
    */
    public void setVertexAt(int i, Vertex vertex) {
        accelerationStructure = null;
        vertexPositions[3*i] = vertex.position.x();
        vertexPositions[3*i+1] = vertex.position.y();
        vertexPositions[3*i+2] = vertex.position.z();
        if ( vertexNormals != null ) {
            vertexNormals[3*i] = vertex.normal.x();
            vertexNormals[3*i+1] = vertex.normal.y();
            vertexNormals[3*i+2] = vertex.normal.z();
        }
        if ( vertexBinormals != null ) {
            vertexBinormals[3*i] = vertex.binormal.x();
            vertexBinormals[3*i+1] = vertex.binormal.y();
            vertexBinormals[3*i+2] = vertex.binormal.z();
        }
        if ( vertexTangents != null ) {
            vertexTangents[3*i] = vertex.tangent.x();
            vertexTangents[3*i+1] = vertex.tangent.y();
            vertexTangents[3*i+2] = vertex.tangent.z();
        }
        if ( vertexUvs != null ) {
            vertexUvs[2*i] = vertex.u;
            vertexUvs[2*i+1] = vertex.v;
        }
    }

    /**
    Given a triangle structure and an `i` position, this method copies
    the information from the structure in to the i-th triangle arrays position.
    PRE: 0 <= i < vertexPositions.length/3
    @param i
    @param triangle
    */
    public void setTriangleAt(int i, Triangle triangle) {
        accelerationStructure = null;
        triangleIndexes[3*i] = triangle.getPoint0();
        triangleIndexes[3*i+1] = triangle.getPoint1();
        triangleIndexes[3*i+2] = triangle.getPoint2();
        if ( triangleNormals != null ) {
            triangleNormals[3*i] = triangle.getNormal().x();
            triangleNormals[3*i+1] = triangle.getNormal().y();
            triangleNormals[3*i+2] = triangle.getNormal().z();
        }
    }

    public int getNumVertices()
    {
        if ( vertexPositions == null ) return 0;
        return vertexPositions.length/3;
    }

    public int getNumTriangles()
    {
        if ( triangleIndexes == null ) return 0;
        return triangleIndexes.length/3;
    }

    public boolean[] getVertexSelections()
    {
        if ( vertexSelections == null ||
             vertexSelections.length != (vertexPositions.length/3) ) {
            vertexSelections = new boolean[vertexPositions.length/3];
            int i;
            for ( i = 0; i < vertexSelections.length; i++ ) {
                vertexSelections[i] = false;
            }
        }
        return vertexSelections;
    }

    public double[] getVertexPositions()
    {
        return vertexPositions;
    }

    public double[] getVertexNormals()
    {
        return vertexNormals;
    }

    public double[] getVertexBinormals()
    {
        return vertexBinormals;
    }

    public double[] getVertexTangents()
    {
        return vertexTangents;
    }

    public double[] getVertexColors()
    {
        return vertexColors;
    }

    public double[] getVertexUvs()
    {
        return vertexUvs;
    }

    public int[] getTriangleIndexes()
    {
        return triangleIndexes;
    }

    public double[] getTriangleNormals()
    {
        return triangleNormals;
    }

    public void setTextureAt(int index, Image image) {
        this.textures[index] = image;
    }

//= Methods for managing textureRanges ======================================

    public int[][] getTextureRanges() {
        return textureRanges;
    }

    /**
    Note this always returns an array with two (2) integers: the first one
    is an index to `triangles` array, the second one is an index to the
    `textures` array.
    @param spanRange
    @return an integer array for textures ranges indexes
    */
    public int[] getTextureRangeAt(int spanRange) {
        return textureRanges[spanRange];
    }

    public void setTextureRanges(int ranges[][]) {
        textureRanges = ranges;
    }

//= Methods for managing materialRanges =====================================

    public int[][] getMaterialRanges() {
        return materialRanges;
    }

    /**
    Note this always returns an array with two (2) integers: the first one
    is an index to `triangles` array, the second one is an index to the
    `materials` array.
    @param spanRange
    @return a integer array with material ranges indexes
    */
    public int[] getMaterialRangeAt(int spanRange) {
        return materialRanges[spanRange];
    }

    public void setMaterialRanges(int ranges[][]) {
        materialRanges = ranges;
    }

//= Fundamental geometry operations methods =================================

    public void calculateNormals() {
        Vector3Dd tn;
        int i, j;

        Vector3Dd v1 = new Vector3Dd();
        Vector3Dd v2 = new Vector3Dd();
        Vector3Dd v3 = new Vector3Dd();

        for ( i = 0; i < getNumTriangles(); i++ ) {
            v1 = new Vector3Dd(vertexPositions[3*triangleIndexes[3*i+0]+0], vertexPositions[3*triangleIndexes[3*i+0]+1], vertexPositions[3*triangleIndexes[3*i+0]+2]);
            v2 = new Vector3Dd(vertexPositions[3*triangleIndexes[3*i+1]+0], vertexPositions[3*triangleIndexes[3*i+1]+1], vertexPositions[3*triangleIndexes[3*i+1]+2]);
            v3 = new Vector3Dd(vertexPositions[3*triangleIndexes[3*i+2]+0], vertexPositions[3*triangleIndexes[3*i+2]+1], vertexPositions[3*triangleIndexes[3*i+2]+2]);

            double ax = v2.x() - v1.x();
            double ay = v2.y() - v1.y();
            double az = v2.z() - v1.z();

            double bx = v3.x() - v2.x();
            double by = v3.y() - v2.y();
            double bz = v3.z() - v2.z();

            Vector3Dd a = new Vector3Dd(ax, ay, az);
            Vector3Dd b = new Vector3Dd(bx, by, bz);

            a = a.normalized();
            b = b.normalized();

            tn = a.crossProduct(b);
            tn = tn.normalized();
            triangleNormals[3*i] = tn.x();
            triangleNormals[3*i+1] = tn.y();
            triangleNormals[3*i+2] = tn.z();
        }

        initIncidentTrianglesPerVertexArray();
        for ( i = 0; i < getNumVertices(); i++ ) {
            incidentTrianglesPerVertexArray.add(new ArrayList<Integer>());
        }

        for ( i = 0; i < getNumTriangles(); i++ ) {
            incidentTrianglesPerVertexArray.get(triangleIndexes[3*i+0]).add(i);
            incidentTrianglesPerVertexArray.get(triangleIndexes[3*i+1]).add(i);
            incidentTrianglesPerVertexArray.get(triangleIndexes[3*i+2]).add(i);
        }

        initVertexNormalsArray();

        for ( i = 0; i < getNumVertices(); i++ ) {
            double nx = 0.0;
            double ny = 0.0;
            double nz = 0.0;
            for ( j = 0; j < incidentTrianglesPerVertexArray.get(i).size(); j++ ) {
                int ii;
                ii = incidentTrianglesPerVertexArray.get(i).get(j);
                nx += triangleNormals[3*ii+0];
                ny += triangleNormals[3*ii+1];
                nz += triangleNormals[3*ii+2];
            }
            Vector3Dd n = new Vector3Dd(nx, ny, nz).normalized();
            vertexNormals[3*i] = n.x();
            vertexNormals[3*i+1] = n.y();
            vertexNormals[3*i+2] = n.z();
        }
    }

    /**
    In the triangle meshes the vector normal directions must be consistent with
    the triangle normal, which direction depends on triangle order (clockwise
    or counterclockwise).

    This method checks for inverted normals, and invert them to make it
    consistent with triangle orientation order.

    Note that this methods recalculate triangle surface normals.
    */
    public void reorientateNormals()
    {
        int i;
        Vector3Dd a, b, c;
        Vector3Dd u, v, n, an, bn, cn;

        a = new Vector3Dd();
        b = new Vector3Dd();
        c = new Vector3Dd();
        an = new Vector3Dd();
        bn = new Vector3Dd();
        cn = new Vector3Dd();
        for ( i = 0; i < getNumTriangles(); i++ ) {

            a = new Vector3Dd(vertexPositions[3*triangleIndexes[3*i]+0], vertexPositions[3*triangleIndexes[3*i]+1], vertexPositions[3*triangleIndexes[3*i]+2]);
            b = new Vector3Dd(vertexPositions[3*triangleIndexes[3*i+1]+0], vertexPositions[3*triangleIndexes[3*i+1]+1], vertexPositions[3*triangleIndexes[3*i+1]+2]);
            c = new Vector3Dd(vertexPositions[3*triangleIndexes[3*i+2]+0], vertexPositions[3*triangleIndexes[3*i+2]+1], vertexPositions[3*triangleIndexes[3*i+2]+2]);

            an = new Vector3Dd(vertexNormals[3*triangleIndexes[3*i]+0], vertexNormals[3*triangleIndexes[3*i]+1], vertexNormals[3*triangleIndexes[3*i]+2]);
            bn = new Vector3Dd(vertexNormals[3*triangleIndexes[3*i+1]+0], vertexNormals[3*triangleIndexes[3*i+1]+1], vertexNormals[3*triangleIndexes[3*i+1]+2]);
            cn = new Vector3Dd(vertexNormals[3*triangleIndexes[3*i+2]+0], vertexNormals[3*triangleIndexes[3*i+2]+1], vertexNormals[3*triangleIndexes[3*i+2]+2]);

            u = b.subtract(a);
            v = c.subtract(a);
            n = u.crossProduct(v);
            n = n.normalized();
            if ( triangleNormals != null ) {
                triangleNormals[3*i+0] = n.x();
                triangleNormals[3*i+1] = n.y();
                triangleNormals[3*i+2] = n.z();
            }
            if ( n.dotProduct(an) < 0 ) {
                an = an.multiply(-1);
                vertexNormals[3*triangleIndexes[3*i]+0] = an.x();
                vertexNormals[3*triangleIndexes[3*i]+1] = an.y();
                vertexNormals[3*triangleIndexes[3*i]+2] = an.z();
            }
            if ( n.dotProduct(bn) < 0 ) {
                bn = bn.multiply(-1);
                vertexNormals[3*triangleIndexes[3*i+1]+0] = bn.x();
                vertexNormals[3*triangleIndexes[3*i+1]+1] = bn.y();
                vertexNormals[3*triangleIndexes[3*i+1]+2] = bn.z();
            }
            if ( n.dotProduct(cn) < 0 ) {
                cn = cn.multiply(-1);
                vertexNormals[3*triangleIndexes[3*i+2]+0] = cn.x();
                vertexNormals[3*triangleIndexes[3*i+2]+1] = cn.y();
                vertexNormals[3*triangleIndexes[3*i+2]+2] = cn.z();
            }
        }
    }

    /** Needed for supplying the Geometry.getMinMax operation */
    private double[] calculateMinMaxPositions() {
        double[] minMax = new double[6];

        double minX = Double.MAX_VALUE;
        double minY = Double.MAX_VALUE;
        double minZ = Double.MAX_VALUE;
        double maxX = -Double.MAX_VALUE;
        double maxY = -Double.MAX_VALUE;
        double maxZ = -Double.MAX_VALUE;
        int i;

        for ( i = 0; i < getNumVertices(); i++ ) {
            double x = vertexPositions[3*i+0];
            double y = vertexPositions[3*i+1];
            double z = vertexPositions[3*i+2];

            if ( x < minX ) minX = x;
            if ( y < minY ) minY = y;
            if ( z < minZ ) minZ = z;
            if ( x > maxX ) maxX = x;
            if ( y > maxY ) maxY = y;
            if ( z > maxZ ) maxZ = z;
        }
        minMax[0] = minX;
        minMax[1] = minY;
        minMax[2] = minZ;
        minMax[3] = maxX;
        minMax[4] = maxY;
        minMax[5] = maxZ;
        return minMax;
    }

    /**
    Makes `doIntersectionFirstHit` use the given method: builds its
    acceleration structure (single threaded) unless one of the same method
    is already built for the current sizes; `BRUTE_FORCE` releases it. Call
    it before tracing from several threads: afterwards, calls with the same
    method only read. The result of the intersection does not depend on the
    method.

    The structure is a snapshot: the mutators of this class release it, but
    writes through the array getters (`getVertexPositions`,
    `getTriangleIndexes`) do not, so call `releaseAccelerationStructure` or
    this method again after them.
    @param method acceleration method to use
    */
    public void prepareAccelerationStructure(TriangleMeshAccelerationMethod method)
    {
        if ( method == TriangleMeshAccelerationMethod.BRUTE_FORCE ) {
            if ( accelerationStructure != null ) accelerationStructure = null;
            return;
        }
        final TriangleAccelerationStructure current = accelerationStructure;
        if ( current != null && current.getMethod() == method &&
             current.matches(getNumVertices(), getNumTriangles()) ) return;
        TriangleAccelerationStructure structure = TriangleAccelerationStructure.create(method);
        if ( structure != null ) {
            structure.setArrayAllocator(getArrayAllocator());
            structure.build(vertexPositions, triangleIndexes);
        }
        accelerationStructure = structure;
    }

    /**
    The allocator of the arrays of the mesh: the vertex and triangle arrays it
    holds move to arrays of the given allocator now (as `ZBuffer` and
    `HeightFieldSolid` do), and the ones it creates from now on (vertex and
    triangle arrays, copies, and the arrays of the acceleration structures it
    builds) use it too. An acceleration structure already built keeps its
    arrays: set the allocator before preparing the mesh. Vertex selections are
    not numeric arrays, and stay where they are.
    */
    public void setArrayAllocator(ArrayAllocator inArrayAllocator)
    {
        arrayAllocator = inArrayAllocator;
        vertexPositions = moveDoubles(vertexPositions);
        vertexNormals = moveDoubles(vertexNormals);
        vertexBinormals = moveDoubles(vertexBinormals);
        vertexTangents = moveDoubles(vertexTangents);
        vertexColors = moveDoubles(vertexColors);
        vertexUvs = moveDoubles(vertexUvs);
        triangleNormals = moveDoubles(triangleNormals);
        if ( triangleIndexes != null ) {
            int[] moved = getArrayAllocator().allocateInt32(triangleIndexes.length);
            System.arraycopy(triangleIndexes, 0, moved, 0, triangleIndexes.length);
            triangleIndexes = moved;
        }
    }

    private double[] moveDoubles(double[] values)
    {
        if ( values == null ) {
            return null;
        }
        double[] moved = getArrayAllocator().allocateFloat64(values.length);
        System.arraycopy(values, 0, moved, 0, values.length);
        return moved;
    }

    /** @return the allocator of the mesh, `HeapArrayAllocator` by default */
    public ArrayAllocator getArrayAllocator()
    {
        return arrayAllocator != null ? arrayAllocator : HeapArrayAllocator.getInstance();
    }

    /**
    Bytes of the mesh: its vertex and triangle arrays and its acceleration
    structure; materials, textures and ranges count as references only
    @return size in bytes
    */
    @Override
    public int getSizeInBytes()
    {
        int size = 17 * POINTER_SIZE_IN_BYTES + BYTE_SIZE_IN_BYTES;
        size += sizeOf(vertexPositions) + sizeOf(vertexNormals) +
            sizeOf(vertexBinormals) + sizeOf(vertexTangents) +
            sizeOf(vertexColors) + sizeOf(vertexUvs) + sizeOf(triangleNormals);
        size += triangleIndexes != null ? triangleIndexes.length * INT_SIZE_IN_BYTES : 0;
        size += vertexSelections != null ? vertexSelections.length * BYTE_SIZE_IN_BYTES : 0;
        final TriangleAccelerationStructure structure = accelerationStructure;
        if ( structure != null ) {
            size += structure.getSizeInBytes();
        }
        return size;
    }

    private static int sizeOf(double[] values)
    {
        return values != null ? values.length * DOUBLE_SIZE_IN_BYTES : 0;
    }

    public void releaseAccelerationStructure()
    {
        accelerationStructure = null;
    }

    /**
    True when the triangle normals are computed and the acceleration
    structure, if any, matches the current sizes: the queries then only
    read prepared data. An unprepared mesh still answers (brute force loop,
    normals evaluated per hit), and its queries never complete it.
    @return true when the mesh is prepared
    */
    public boolean isPrepared()
    {
        if ( triangleNormals == null ||
             triangleNormals.length < getNumTriangles()*3 ) return false;
        final TriangleAccelerationStructure structure = accelerationStructure;
        return structure == null ||
            structure.matches(getNumVertices(), getNumTriangles());
    }

    /**
    @return current structure, null when the brute force loop is used
    */
    public TriangleAccelerationStructure getAccelerationStructure()
    {
        return accelerationStructure;
    }

    /**
    When a structure built for the current sizes exists: writes what
    `getMinMax` would return, without walking the vertices, and returns true.
    @param outMinMax six values array to fill
    @return true when `outMinMax` was written
    */
    public boolean getPreparedMinMax(double[] outMinMax)
    {
        final TriangleAccelerationStructure structure = accelerationStructure;
        if ( structure == null || !structure.matches(getNumVertices(), getNumTriangles()) ) return false;
        structure.getVertexBounds(outMinMax);
        return true;
    }

    /**
    Provides an object to text report convertion, optimized for human
    readability and debugging. Do not use for serialization or persistence
    purposes.
    @return human readable representation of current TriangleMesh information
    */
    @Override
    public String toString() {
        String msg;
        int i;
        double mm[];

        mm = getMinMax();
        Vector3Dd p;

        msg = "- TriangleMesh ------------------------------------------------------------\n";
        msg += "  - Number of triangles:" + getNumTriangles() + "\n";
        msg += "  - Number of vertexes:" + getNumVertices() + "\n";
        p = new Vector3Dd(mm[0], mm[1], mm[2]);
        msg += "  - MINMAX: " + p;
        p = new Vector3Dd(mm[3], mm[4], mm[5]);
        msg += " - " + p + "\n";
        if ( materials == null ) {
            msg += "  - No materials available!\n";
          }
          else {
            msg += "  - " + materials.length + " materials\n";
        }

        if ( materialRanges == null ) {
            msg += "  - No material ranges association table available!\n";
        }
        else {
            msg += "  - " + materialRanges.length + " material spans:\n";
            for ( i = 0; i < materialRanges.length; i++ ) {
                msg += "    . " + materialRanges[i][0] + " -> " + materialRanges[i][1] + "\n";
            }
        }

        if ( textures == null ) {
            msg += "  - No textures available!\n";
          }
          else {
            msg += "  - " + textures.length + " textures\n";
        }

        if ( textureRanges == null ) {
            msg += "  - No texture ranges association table available!\n";
        }
        else {
            msg += "  - " + textureRanges.length + " texture spans:\n";
            for ( i = 0; i < textureRanges.length; i++ ) {
                msg += "    . " + textureRanges[i][0] + " -> " + textureRanges[i][1] + "\n";
            }
        }

        msg += "---------------------------------------------------------------------------\n";
        return msg;
    }

    /**
    Check the general interface contract in superclass method
    Geometry.doIntersectionFirstHit.
    @param inOut_Ray
    @return true if given ray intersects current TriangleMesh
    */
    public Ray
    doIntersectionFirstHit(Ray inOut_Ray) {
        RayHit hit = new RayHit(RayHit.DETAIL_NONE, true);
        if ( doIntersectionFirstHit(inOut_Ray, hit) ) {
            return hit.getRay();
        }
        return null;
    }

    @Override
    public boolean doIntersectionFirstHit(Ray inRay, RayHit outHit)
    {
        return doIntersectionInternal(inRay, outHit, null, null);
    }

    @Override
    public boolean doIntersectionFirstHit(Ray inRay, RayHit outHit,
        RayQueryWorkspace workspace)
    {
        return doIntersectionInternal(inRay, outHit, null, workspace);
    }

    boolean doIntersectionFirstHit(Ray inRay, RayHit outHit, int[] outTriangleIndex,
        RayQueryWorkspace workspace)
    {
        return doIntersectionInternal(inRay, outHit, outTriangleIndex, workspace);
    }

    private boolean doIntersectionInternal(
        Ray inRay,
        RayHit outHit,
        int[] outTriangleIndex,
        RayQueryWorkspace workspace)
    {
        Ray ray = new Ray(inRay);
        double[] bestT = {1e308};
        int[] bestTri = {-1};
        double[] bestU = {0};
        double[] bestV = {0};
        boolean found;

        final TriangleAccelerationStructure structure = accelerationStructure;
        if ( structure != null && structure.matches(getNumVertices(), getNumTriangles()) ) {
            found = structure.firstHit(ray, vertexPositions, triangleIndexes,
                bestT, bestU, bestV, bestTri, workspace);
        }
        else {
            found = TriangleAccelerationStructure.firstHitBruteForce(ray,
                vertexPositions, triangleIndexes, bestT, bestU, bestV, bestTri,
                workspace);
        }
        final int bestTriangle = bestTri[0];

        if ( !found ) {
            if ( outHit != null ) {
                outHit.setTriangleIndex(-1);
            }
            if ( outTriangleIndex != null && outTriangleIndex.length > 0 ) {
                outTriangleIndex[0] = -1;
            }
            return false;
        }
        if ( outTriangleIndex != null && outTriangleIndex.length > 0 ) {
            outTriangleIndex[0] = bestTriangle;
        }
        if ( outHit != null ) {
            fillTriangleHit(inRay, ray, bestTriangle, bestT[0], bestU[0], bestV[0], outHit);
        }
        return true;
    }

    /**
    Surface data of a hit on a known triangle, at distance t along inRay.
    @param inRay ray of the query
    @param ray copy of inRay used by the triangle test
    @param u barycentric coordinate of the hit for the second vertex
    @param v barycentric coordinate of the hit for the third vertex
    */
    private void fillTriangleHit(Ray inRay, Ray ray, int triangle, double t, double u, double v,
        RayHit outHit)
    {
        // Same point and geometric normal of
        // Triangle.doIntersectionWithTriangle, used before by this loop.
        Vector3Dd v0 = new Vector3Dd(
            vertexPositions[3*triangleIndexes[3*triangle+0]+0],
            vertexPositions[3*triangleIndexes[3*triangle+0]+1],
            vertexPositions[3*triangleIndexes[3*triangle+0]+2]
        );
        Vector3Dd v1 = new Vector3Dd(
            vertexPositions[3*triangleIndexes[3*triangle+1]+0],
            vertexPositions[3*triangleIndexes[3*triangle+1]+1],
            vertexPositions[3*triangleIndexes[3*triangle+1]+2]
        );
        Vector3Dd v2 = new Vector3Dd(
            vertexPositions[3*triangleIndexes[3*triangle+2]+0],
            vertexPositions[3*triangleIndexes[3*triangle+2]+1],
            vertexPositions[3*triangleIndexes[3*triangle+2]+2]
        );
        Intersection hit = new Intersection(
            t,
            ray.getOrigin().add(ray.getDirection().multiply(t)),
            v1.subtract(v0).crossProduct(v2.subtract(v0)).normalized()
        );

        outHit.setTriangleIndex(triangle);
        outHit.setRay(inRay.withT(hit.getT()));
        outHit.point = new Vector3Dd(hit.getPoint());
        outHit.normal = new Vector3Dd(hit.getNormal()).normalized();
        outHit.tangent = new Vector3Dd();
        outHit.u = 0;
        outHit.v = 0;

        interpolateTriangleData(triangle, u, v, outHit, inRay.getDirection());
        fillMaterialAndTexture(triangle, outHit);
    }

    private void interpolateTriangleData(int triangleIndex, double u, double v,
        RayHit outHit, Vector3Dd rayDirection)
    {
        if ( vertexNormals != null && vertexUvs != null ) {
            int i0 = triangleIndexes[3*triangleIndex+0];
            int i1 = triangleIndexes[3*triangleIndex+1];
            int i2 = triangleIndexes[3*triangleIndex+2];
            double w = 1.0 - u - v;

            outHit.normal = new Vector3Dd(
                w*vertexNormals[3*i0+0] + u*vertexNormals[3*i1+0] + v*vertexNormals[3*i2+0],
                w*vertexNormals[3*i0+1] + u*vertexNormals[3*i1+1] + v*vertexNormals[3*i2+1],
                w*vertexNormals[3*i0+2] + u*vertexNormals[3*i1+2] + v*vertexNormals[3*i2+2])
                .normalized();
            outHit.u = w*vertexUvs[2*i0+0] + u*vertexUvs[2*i1+0] + v*vertexUvs[2*i2+0];
            outHit.v = w*vertexUvs[2*i0+1] + u*vertexUvs[2*i1+1] + v*vertexUvs[2*i2+1];
        }

        if ( outHit.normal.dotProduct(rayDirection) >= 0 ) {
            outHit.normal = outHit.normal.multiply(-1);
        }
    }

    /**
    Index of the material or texture of a triangle in a table of ranges: row
    i is the pair {end, index}, for the triangles from the end of the row
    i-1 (0 for the first row) up to end-1.
    @return the index, or -1 if the triangle is after the last range
    */
    private static int findRangeIndex(int[][] ranges, int triangleIndex)
    {
        for ( int i = 0; i < ranges.length; i++ ) {
            if ( triangleIndex < ranges[i][0] ) {
                return ranges[i][1];
            }
        }
        return -1;
    }

    private void fillMaterialAndTexture(int triangleIndex, RayHit outHit)
    {
        int index;

        if ( materials != null ) {
            outHit.material = materials[0];
            if ( materialRanges != null ) {
                index = findRangeIndex(materialRanges, triangleIndex);
                if ( index >= 0 && index < materials.length ) {
                    outHit.material = materials[index];
                }
            }
        }

        outHit.texture = null;
        if ( textures != null && textureRanges != null ) {
            // Texture indexes start at 1: 0 is for triangles without texture
            index = findRangeIndex(textureRanges, triangleIndex) - 1;
            if ( index >= 0 && index < textures.length ) {
                outHit.texture = textures[index];
            }
        }
    }

    /**
    Check the general interface contract in superclass method
    Geometry.doExtraInformation.
    @param inT
    */
    public void
    doExtraInformation(Ray inRay, double inT,
                                   RayHit outData) {
        if ( outData == null ) {
            return;
        }
        Ray queryRay = inRay.withT(inT);
        // When outData carries the triangle of the first-hit query
        // (RayHit.getTriangleIndex) only that triangle is tested; otherwise,
        // or if the ray misses it, the first-hit query runs again. The
        // triangle test is the one of every acceleration structure
        // (Triangle.intersectRay), so both ways give the same data.
        int triangle = outData.getTriangleIndex();
        if ( triangle >= 0 && triangle < getNumTriangles() ) {
            Ray ray = new Ray(queryRay);
            double[] t = {0};
            double[] u = {0};
            double[] v = {0};
            if ( TriangleAccelerationStructure.testTriangle(ray, vertexPositions,
                     triangleIndexes, triangle, t, u, v) ) {
                fillTriangleHit(queryRay, ray, triangle, t[0], u[0], v[0], outData);
                return;
            }
        }
        doIntersectionFirstHit(queryRay, outData);
    }

    /**
    Check the general interface contract in superclass method
    Geometry.doContainmentTest.
    \todo  Check efficiency for this implementation. Note that for the
    special application of volume rendering generation, it is better
    to provide another method, to add voxels after a path following
    over the line.
    @return INSIDE, OUTSIDE or LIMIT constant value
    */
    @Override
    public int doContainmentTest(Vector3Dd p, double distanceTolerance)
    {
        int i;
        int status;
        Vector3Dd p0, p1, p2;

        p0 = new Vector3Dd();
        p1 = new Vector3Dd();
        p2 = new Vector3Dd();

        for ( i = 0; i < getNumTriangles(); i++ ) {
            p0 = new Vector3Dd(vertexPositions[3*triangleIndexes[3*i+0]+0], vertexPositions[3*triangleIndexes[3*i+0]+1], vertexPositions[3*triangleIndexes[3*i+0]+2]);
            p1 = new Vector3Dd(vertexPositions[3*triangleIndexes[3*i+1]+0], vertexPositions[3*triangleIndexes[3*i+1]+1], vertexPositions[3*triangleIndexes[3*i+1]+2]);
            p2 = new Vector3Dd(vertexPositions[3*triangleIndexes[3*i+2]+0], vertexPositions[3*triangleIndexes[3*i+2]+1], vertexPositions[3*triangleIndexes[3*i+2]+2]);
            status = Triangle.containmentTest(
                p0, p1, p2, p, distanceTolerance);
            if ( status != OUTSIDE ) {
                return LIMIT;
            }
        }

        return OUTSIDE;
    }

    /**
    Check the general interface contract in superclass method
    Geometry.getMinMax.
    @return a new 6 valued double array containing the coordinates of a min-max
    bounding box for current geometry.
    */
    @Override
    public double[] getMinMax() {
        return calculateMinMaxPositions();
    }

    public TriangleMeshGroup exportToTriangleMeshGroup()
    {
        TriangleMeshGroup group = new TriangleMeshGroup();
        group.addMesh(this);
        return group;
    }

    /**
    This method does the following:
    1. Detect all triangles with "incorrect" vertex indices and removes them.
    2. Detect all vertices without incident triangles.
    3. Reacomodate mesh representation arrays to fit the new situation. This
       can imply that some triangle indices gets updated.
    The attributes of the remaining vertices and triangles, and the material
    and texture ranges, are kept.
    */
    public void compact()
    {
        accelerationStructure = null;

        int i;
        int a, b, c;
        int n = getNumVertices();
        int nt = getNumTriangles();

        //- Valid triangles, and vertices they use ------------------------
        boolean used[] = new boolean[n];
        // Number of valid triangles before each triangle
        int triangleMap[] = new int[nt+1];
        int j = 0;

        for ( i = 0; i < nt; i++ ) {
            a = triangleIndexes[3*i+0];
            b = triangleIndexes[3*i+1];
            c = triangleIndexes[3*i+2];
            triangleMap[i] = j;
            if ( a >= 0 && a < n && b >= 0 && b < n && c >= 0 && c < n ) {
                used[a] = true;
                used[b] = true;
                used[c] = true;
                j++;
            }
        }
        triangleMap[nt] = j;

        //- Calculate new index map ---------------------------------------
        int map[] = new int[n];

        j = 0;
        for ( i = 0; i < n; i++ ) {
            map[i] = used[i] ? j++ : -1;
        }

        //- Calculate new vertex arrays -----------------------------------
        vertexPositions = compactVertexArray(vertexPositions, 3, used, j);
        vertexNormals = compactVertexArray(vertexNormals, 3, used, j);
        vertexBinormals = compactVertexArray(vertexBinormals, 3, used, j);
        vertexTangents = compactVertexArray(vertexTangents, 3, used, j);
        vertexColors = compactVertexArray(vertexColors, 3, used, j);
        vertexUvs = compactVertexArray(vertexUvs, 2, used, j);
        if ( vertexSelections != null ) {
            boolean oldVertexSelections[] = vertexSelections;

            vertexSelections = new boolean[j];
            for ( i = 0; i < n && i < oldVertexSelections.length; i++ ) {
                if ( used[i] ) {
                    vertexSelections[map[i]] = oldVertexSelections[i];
                }
            }
        }
        incidentTrianglesPerVertexArray = null;

        //- Calculate new triangle arrays ---------------------------------
        if ( triangleIndexes == null ) {
            return;
        }

        int oldTriangleIndexes[] = triangleIndexes;
        double oldTriangleNormals[] = triangleNormals;

        initTriangleArrays(triangleMap[nt]);
        for ( i = 0; i < nt; i++ ) {
            j = triangleMap[i];
            if ( triangleMap[i+1] == j ) {
                // This triangle is not copied
                continue;
            }
            for ( int k = 3*j, l = 3*i; k < 3*j+3; k++, l++ ) {
                triangleIndexes[k] = map[oldTriangleIndexes[l]];
                if ( oldTriangleNormals != null && l < oldTriangleNormals.length ) {
                    triangleNormals[k] = oldTriangleNormals[l];
                }
            }
        }
        materialRanges = moveRanges(materialRanges, triangleMap);
        textureRanges = moveRanges(textureRanges, triangleMap);
    }

    /**
    @return the attributes of the used vertices (`n` of them), with `size`
    numbers per vertex, or null if there are no attributes for all vertices
    */
    private double[] compactVertexArray(double[] values, int size, boolean[] used, int n)
    {
        if ( values == null || values.length != size*used.length ) {
            return null;
        }

        double newValues[] = getArrayAllocator().allocateFloat64(size*n);
        int j = 0;

        for ( int i = 0; i < used.length; i++ ) {
            for ( int k = 0; used[i] && k < size; k++ ) {
                newValues[j] = values[size*i+k];
                j++;
            }
        }
        return newValues;
    }

    /**
    @param triangleMap new position of each old triangle, and, at the end,
    the new number of triangles
    @return the same ranges after the triangles moved, or null for null
    */
    private static int[][] moveRanges(int[][] ranges, int[] triangleMap)
    {
        if ( ranges == null ) {
            return null;
        }

        int newRanges[][] = new int[ranges.length][];

        for ( int i = 0; i < ranges.length; i++ ) {
            newRanges[i] = ranges[i].clone();
            newRanges[i][0] = triangleMap[
                Math.max(0, Math.min(ranges[i][0], triangleMap.length - 1))];
        }
        return newRanges;
    }

    /**
    This method removes all currently selected vertices, and its
    corresponding incident triangles.

    Note that this method also removes "dangling" vertices, selected or not.
    */
    public void removeSelectedVertices()
    {
        accelerationStructure = null;
        //-----------------------------------------------------------------
        if ( vertexSelections == null ) {
            return;
        }

        vertexNormals = null;
        vertexBinormals = null;
        vertexTangents = null;

        //-----------------------------------------------------------------
        int i, a, b, c, n;
        n = vertexPositions.length/3;
        for ( i = 0; i < triangleIndexes.length/3; i++ ) {
            a = triangleIndexes[3*i+0];
            b = triangleIndexes[3*i+1];
            c = triangleIndexes[3*i+2];
            if ( a < 0 || a >= n || b < 0 || b >= n || c < 0 || c >= n ||
                 vertexSelections[a] || vertexSelections[b] ||
                 vertexSelections[c] ) {
                triangleIndexes[3*i+0] = -1;
                triangleIndexes[3*i+1] = -1;
                triangleIndexes[3*i+2] = -1;
            }
        }

        //-----------------------------------------------------------------
        compact();

/*
        int i;
        for ( i = 0; i < vertexPositions.length/3; i++ ) {
            if ( vertexSelections[i] ) {
                vertexPositions[3*i] += 0.01;
            }
        }
*/
        //-----------------------------------------------------------------
        vertexSelections = null;

        calculateNormals();
    }

    /**
    @param cutEdges pairs of old vertices, one for each new vertex
    @param cutParameters position of each new vertex in its pair, from 0 at
    the first vertex to 1 at the second one
    @return the attributes with the interpolated ones of the new vertices at
    the end, or null if there are no attributes for all the old vertices
    */
    private double[] appendCutVertices(double[] values, int size,
        ArrayListOfInts cutEdges, ArrayListOfDoubles cutParameters)
    {
        int n = getNumVertices();

        if ( values == null || values.length != size*n ) {
            return null;
        }

        double newValues[] = getArrayAllocator().allocateFloat64(
            size*(n + cutParameters.size()));

        System.arraycopy(values, 0, newValues, 0, values.length);
        for ( int i = 0; i < cutParameters.size(); i++ ) {
            double t = cutParameters.get(i);
            for ( int k = 0; k < size; k++ ) {
                double a = values[size*cutEdges.get(2*i) + k];
                double b = values[size*cutEdges.get(2*i+1) + k];
                newValues[size*(n+i) + k] = a + (b - a)*t;
            }
        }
        return newValues;
    }

    /**
    Given current mesh and a plane p, this method modifies the current mesh,
    leaving on it only the triangles which lies on the INSIDE part of the
    plane `p`. For triangles cutting the plane, new triangles are generated,
    with the same orientation, colors, texture coordinates, material and
    texture. Triangles on the plane are kept, except the ones with the
    normal of the plane. The normals are calculated again, and the tangents
    and binormals are removed.
    @param p
    */
    public void
    slice(InfinitePlane p)
    {
        accelerationStructure = null;

        int i;
        int k;
        int nv = getNumVertices();
        int nt = getNumTriangles();
        Vector3Dd corners[] = new Vector3Dd[3];
        int sides[] = new int[3];
        int part[] = new int[4];
        // Number of new triangles before each old triangle
        int triangleMap[] = new int[nt+1];
        ArrayListOfInts newTriangles = new ArrayListOfInts(10);
        ArrayListOfInts cutEdges = new ArrayListOfInts(10);
        ArrayListOfDoubles cutParameters = new ArrayListOfDoubles(10);

        //- Clip each triangle --------------------------------------------
        for ( i = 0; i < nt; i++ ) {
            int numInside = 0;
            int numOutside = 0;
            int numCorners = 0;

            triangleMap[i] = newTriangles.size()/3;
            if ( !getTrianglePoints(i, corners) ) {
                continue;
            }
            for ( k = 0; k < 3; k++ ) {
                sides[k] = p.doContainmentTestHalfSpace(corners[k], VSDK.EPSILON);
                if ( sides[k] == INSIDE ) numInside++;
                if ( sides[k] == OUTSIDE ) numOutside++;
            }
            if ( numInside == 0 && numOutside > 0 ) {
                continue;
            }
            if ( numInside == 0 && corners[1].subtract(corners[0])
                     .crossProduct(corners[2].subtract(corners[0]))
                     .dotProduct(p.getNormal()) > 0 ) {
                continue;
            }

            for ( k = 0; k < 3; k++ ) {
                int next = (k+1) % 3;

                if ( sides[k] != OUTSIDE ) {
                    part[numCorners] = triangleIndexes[3*i+k];
                    numCorners++;
                }
                if ( (sides[k] == INSIDE && sides[next] == OUTSIDE) ||
                     (sides[k] == OUTSIDE && sides[next] == INSIDE) ) {
                    // Always from the inside to the outside, so the two
                    // triangles of an edge are cut at the same point
                    int in = sides[k] == INSIDE ? k : next;
                    int out = sides[k] == INSIDE ? next : k;
                    double din = p.pointDistance(corners[in]);
                    double dout = p.pointDistance(corners[out]);

                    part[numCorners] = nv + cutParameters.size();
                    numCorners++;
                    cutEdges.add(triangleIndexes[3*i+in]);
                    cutEdges.add(triangleIndexes[3*i+out]);
                    cutParameters.add(din / (din - dout));
                }
            }
            for ( k = 2; k < numCorners; k++ ) {
                newTriangles.add(part[0]);
                newTriangles.add(part[k-1]);
                newTriangles.add(part[k]);
            }
        }
        triangleMap[nt] = newTriangles.size()/3;

        //- Build the new arrays ------------------------------------------
        double newPositions[] = appendCutVertices(vertexPositions, 3, cutEdges, cutParameters);

        vertexColors = appendCutVertices(vertexColors, 3, cutEdges, cutParameters);
        vertexUvs = appendCutVertices(vertexUvs, 2, cutEdges, cutParameters);
        vertexPositions = newPositions;
        vertexNormals = null;
        vertexBinormals = null;
        vertexTangents = null;
        vertexSelections = null;
        initTriangleArrays(triangleMap[nt]);
        for ( i = 0; i < newTriangles.size(); i++ ) {
            triangleIndexes[i] = newTriangles.get(i);
        }
        materialRanges = moveRanges(materialRanges, triangleMap);
        textureRanges = moveRanges(textureRanges, triangleMap);

        compact();
        calculateNormals();
    }
}
