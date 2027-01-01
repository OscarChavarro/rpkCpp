package vsdk.toolkit.galerkin;

import java.io.FileOutputStream;
import java.io.IOException;
import java.io.OutputStreamWriter;
import java.io.PrintWriter;
import java.math.BigDecimal;
import java.math.MathContext;
import java.math.RoundingMode;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.concurrent.atomic.AtomicLong;
import java.util.concurrent.locks.ReentrantLock;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.color.toneMapping.ToneMappingContext;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.CameraRaySampler;
import vsdk.toolkit.environment.geometry.elements.Patch;
import vsdk.toolkit.environment.geometry.elements.RpkElement;
import vsdk.toolkit.environment.material.PhongMaterial;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.DiscontinuityMeshingConfiguration;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.discontinuities.DiscontinuitySegment;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.discontinuities.DiscontinuityTable;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy.PatchMesh;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy.TriangleElement;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.solver.ParallelJacobiSolver;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinFaceTable;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinGeometryTable;
import vsdk.toolkit.scene.RadianceMethod;
import vsdk.toolkit.scene.RadianceMethodAlgorithm;
import vsdk.toolkit.scene.Scene;

/**
Hierarchical radiosity with discontinuity meshing over triangle elements
[LISC1993], solved with parallel Jacobi iterations
(doc/discontinuityMeshing.md). Independent of the Galerkin engine next to
it: it keeps its own element trees (PatchMesh, one per patch) and gives no
element to the scene's RadianceElementTable. The adapter between the
RenderPark scene and the solver of Vitral: it gives the solver the face
table, the geometry table, the radiometry and the visibility query of the
scene (GalerkinSceneTables, GalerkinSceneVisibility), and a material
identifier per face.

Java port note: the numbers of the segments and elements files are written
as C's "%.9g" (formatGeneral), so that the files are the C++ port's ones.
*/
public final class DiscontinuityMeshingRadianceMethod extends RadianceMethod {
    // Significant digits of the numbers of the segments and elements files ("%.9g")
    private static final int FILE_SIGNIFICANT_DIGITS = 9;
    // Significant digits of the times of the statistics ("%g")
    private static final int STATS_SIGNIFICANT_DIGITS = 6;

    private DiscontinuityMeshingConfiguration configuration;
    private final ArrayList<PatchMesh> meshes; // In patch order
    private final ArrayList<PatchMesh> meshByFaceIndex; // Null where no patch has the face index
    private final GalerkinFaceTable faces; // The faces of the scene as the solver sees them
    private final GalerkinGeometryTable geometries; // The cluster hierarchy of the scene
    private GalerkinSceneVisibility visibility; // The solver's visibility query over the scene
    private ParallelJacobiSolver solver;
    private int numberOfElements;
    private double seconds;
    private boolean segmentsWritten;
    // The local pass is built on the first smooth radiance query after an iteration
    private final ReentrantLock localPassLock;
    private final AtomicLong localPassIteration; // Iteration of the local meshes; -1 for none
    private String stats;

    public DiscontinuityMeshingRadianceMethod() {
        configuration = new DiscontinuityMeshingConfiguration();
        meshes = new ArrayList<>();
        meshByFaceIndex = new ArrayList<>();
        faces = new GalerkinFaceTable();
        geometries = new GalerkinGeometryTable();
        visibility = null;
        solver = null;
        numberOfElements = 0;
        seconds = 0.0;
        segmentsWritten = false;
        localPassLock = new ReentrantLock();
        localPassIteration = new AtomicLong(-1);
        stats = "";
        className = RadianceMethodAlgorithm.DISCONTINUITY_MESHING;
    }

    private void freeMeshes() {
        if ( solver != null ) {
            solver.destroy();
        }
        solver = null;
        // The solver's workers used the query: released after the solver
        visibility = null;
        meshes.clear();
        meshByFaceIndex.clear();
        faces.clear();
        geometries.clear();
        numberOfElements = 0;
    }

    /**
    The identifier of the material: its position in the list of the materials
    seen so far (added when new), -1 for no material. Two faces have the same
    identifier exactly when they have the same material
    */
    private static int materialIdOf(ArrayList<PhongMaterial> materials, PhongMaterial material) {
        if ( material == null ) {
            return -1;
        }
        for ( int i = 0; i < materials.size(); i++ ) {
            if ( materials.get(i) == material ) {
                return i;
            }
        }
        materials.add(material);
        return materials.size() - 1;
    }

    /** The option values of the next solve; to be called before initialize */
    public void setConfiguration(DiscontinuityMeshingConfiguration newConfiguration) {
        configuration = newConfiguration;
    }

    public DiscontinuityMeshingConfiguration getConfiguration() {
        return configuration;
    }

    @Override
    public String getRadianceMethodName() {
        return "Discontinuity meshing";
    }

    @Override
    public void initialize(Scene scene, ToneMappingContext toneMapOptions) {
        freeMeshes();
        seconds = 0.0;
        segmentsWritten = false;
        final int[] nextElementId = {0};
        int maximumFaceIndex = -1;
        for ( int i = 0; scene.patchList != null && i < scene.patchList.size(); i++ ) {
            GalerkinSceneTables.addFace(faces, scene.patchList.get(i));
        }
        final int clusterRoot = scene.clusteredRootGeometry != null
            ? GalerkinSceneTables.addGeometryNode(geometries, scene.clusteredRootGeometry) : -1;
        visibility = new GalerkinSceneVisibility(scene);
        final ArrayList<PhongMaterial> materials = new ArrayList<>();
        for ( int i = 0; scene.patchList != null && i < scene.patchList.size(); i++ ) {
            final Patch patch = scene.patchList.get(i);
            meshes.add(new PatchMesh(faces, patch.getFaceIndex(), materialIdOf(materials, patch.getMaterial()), i,
                nextElementId));
            if ( patch.getFaceIndex() > maximumFaceIndex ) {
                maximumFaceIndex = patch.getFaceIndex();
            }
        }
        numberOfElements = nextElementId[0];
        for ( int i = 0; i <= maximumFaceIndex; i++ ) {
            meshByFaceIndex.add(null);
        }
        for ( int i = 0; i < meshes.size(); i++ ) {
            meshByFaceIndex.set(meshes.get(i).getFaceIndex(), meshes.get(i));
        }
        solver = new ParallelJacobiSolver(
            configuration, meshes, geometries, clusterRoot, meshByFaceIndex,
            visibility, GalerkinSceneTables.radiometry(scene), nextElementId[0]);
        localPassIteration.set(-1);
        updateStats();
    }

    @Override
    public boolean doStep(Scene scene, boolean backfaceCulling, double epsilon) {
        if ( solver == null ) {
            return true;
        }
        final long start = System.nanoTime();
        solver.iterate(epsilon);
        seconds += (double)(System.nanoTime() - start) * 1.0e-9;
        if ( !segmentsWritten && !configuration.getSegmentsOutput().isEmpty() ) {
            writeSegments();
            segmentsWritten = true;
        }
        if ( !configuration.getElementsOutput().isEmpty() ) {
            writeElements();
        }
        updateStats();
        return false;
    }

    @Override
    public void terminate(ArrayList<Patch> scenePatches) {
        freeMeshes();
    }

    @Override
    public ColorRgb getRadiance(
        CameraRaySampler camera,
        Patch patch,
        double u,
        double v,
        Vector3Dd dir,
        boolean smoothShading,
        double epsilon)
    {
        final int faceIndex = patch.getFaceIndex();
        if ( faceIndex < 0 || faceIndex >= meshByFaceIndex.size() || meshByFaceIndex.get(faceIndex) == null ) {
            return new ColorRgb(0.0, 0.0, 0.0);
        }
        final PatchMesh mesh = meshByFaceIndex.get(faceIndex);
        final Vector3Dd point = patch.pointBarycentricMapping(u, v);
        final Vector2Dd planePoint = mesh.getFrame().toPlane(point);
        if ( smoothShading ) {
            ensureLocalPass();
        }
        if ( smoothShading && mesh.getLocalMesh() != null ) {
            return mesh.getLocalMesh().radianceAt(planePoint);
        }
        return mesh.leafAt(planePoint).getRadiance();
    }

    /**
    Builds the local meshes of the last iteration, once: the first query that
    finds them stale builds them (on the solver's workers) while the others wait
    */
    private void ensureLocalPass() {
        if ( solver == null
          || configuration.getLocalPass() == DiscontinuityMeshingConfiguration.LocalPass.NO_LOCAL_PASS ) {
            return;
        }
        final long iteration = solver.getIterationNumber();
        if ( localPassIteration.get() == iteration ) {
            return;
        }
        localPassLock.lock();
        try {
            if ( localPassIteration.get() != iteration ) {
                solver.buildLocalPass();
                localPassIteration.set(iteration);
                updateStats();
            }
        }
        finally {
            localPassLock.unlock();
        }
    }

    @Override
    public RpkElement createPatchData(Patch patch) {
        // The element trees are the method's own (PatchMesh), built in initialize
        return null;
    }

    @Override
    public void destroyPatchData(Patch patch) {
    }

    /** A text file for writing, or null (with the message) when it can not be created */
    private static PrintWriter openOutput(String fileName, String what) {
        try {
            return new PrintWriter(new OutputStreamWriter(new FileOutputStream(fileName), StandardCharsets.US_ASCII));
        }
        catch ( IOException e ) {
            System.err.print("Can not write the " + what + " to '" + fileName + "'\n");
            return null;
        }
    }

    /**
    The segments of every patch, one per line, in patch order and canonical
    order: face index, type (0 D0, 1 VE, 2 EV), source level, source polygon,
    generator, and the two ends in space
    */
    private void writeSegments() {
        final PrintWriter file = openOutput(configuration.getSegmentsOutput(), "discontinuity segments");
        if ( file == null ) {
            return;
        }
        final StringBuilder line = new StringBuilder();
        file.print("# face type level source generator x0 y0 z0 x1 y1 z1\n");
        for ( int m = 0; m < meshes.size(); m++ ) {
            final PatchMesh mesh = meshes.get(m);
            final DiscontinuityTable table = mesh.getDiscontinuities();
            for ( int i = 0; i < table.getNumberOfSegments(); i++ ) {
                final DiscontinuitySegment segment = table.getSegment(i);
                final Vector3Dd a = mesh.getFrame().toSpace(segment.getStart());
                final Vector3Dd b = mesh.getFrame().toSpace(segment.getEnd());
                line.setLength(0);
                line.append(mesh.getFaceIndex()).append(' ').append(segment.getType().ordinal()).append(' ')
                    .append(segment.getLevel()).append(' ').append(segment.getSource()).append(' ')
                    .append(segment.getGenerator());
                appendNumber(line, a.x());
                appendNumber(line, a.y());
                appendNumber(line, a.z());
                appendNumber(line, b.x());
                appendNumber(line, b.y());
                appendNumber(line, b.z());
                line.append('\n');
                file.print(line);
            }
        }
        file.close();
    }

    /**
    The leaf elements of every patch after the last iteration, one per line, in
    patch order and tree order: face index, radiance (r g b), and the three
    vertices in space
    */
    private void writeElements() {
        final PrintWriter file = openOutput(configuration.getElementsOutput(), "elements");
        if ( file == null ) {
            return;
        }
        file.print("# face r g b x0 y0 z0 x1 y1 z1 x2 y2 z2\n");
        final StringBuilder line = new StringBuilder();
        for ( int m = 0; m < meshes.size(); m++ ) {
            for ( int i = 0; i < meshes.get(m).getNumberOfRoots(); i++ ) {
                writeLeaves(file, line, meshes.get(m), meshes.get(m).getRoot(i));
            }
        }
        file.close();
    }

    private static void writeLeaves(PrintWriter file, StringBuilder line, PatchMesh mesh, TriangleElement element) {
        if ( !element.isLeaf() ) {
            for ( int i = 0; i < element.getNumberOfChildren(); i++ ) {
                writeLeaves(file, line, mesh, element.getChild(i));
            }
            return;
        }
        final ColorRgb radiance = element.getRadiance();
        line.setLength(0);
        line.append(mesh.getFaceIndex());
        appendNumber(line, radiance.getR());
        appendNumber(line, radiance.getG());
        appendNumber(line, radiance.getB());
        for ( int k = 0; k < 3; k++ ) {
            final Vector3Dd p = element.getSpaceVertex(k);
            appendNumber(line, p.x());
            appendNumber(line, p.y());
            appendNumber(line, p.z());
        }
        line.append('\n');
        file.print(line);
    }

    /** A space and the value as C's "%.9g" */
    private static void appendNumber(StringBuilder line, double value) {
        line.append(' ').append(formatGeneral(value, FILE_SIGNIFICANT_DIGITS));
    }

    /**
    The value rounded to `precision` significant digits, as C's "%.*g":
    the exact binary value is rounded half to even, as glibc does, and the
    trailing zeros are removed.
    Java port note: printf in the C++ port; Java's "%g" differs
    */
    private static String formatGeneral(double value, int precision) {
        if ( Double.isNaN(value) ) {
            return "nan";
        }
        if ( Double.isInfinite(value) ) {
            return value > 0.0 ? "inf" : "-inf";
        }
        final boolean negative = value < 0.0 || (value == 0.0 && 1.0 / value < 0.0);
        final String sign = negative ? "-" : "";
        if ( value == 0.0 ) {
            return sign + "0";
        }
        final BigDecimal rounded = new BigDecimal(Math.abs(value)).round(
            new MathContext(precision, RoundingMode.HALF_EVEN));
        final int exponent = rounded.precision() - rounded.scale() - 1;
        final String text;
        if ( exponent < precision && exponent >= -4 ) {
            text = withoutTrailingZeros(
                rounded.setScale(precision - 1 - exponent, RoundingMode.HALF_EVEN).toPlainString());
        }
        else {
            final StringBuilder digits = new StringBuilder(rounded.unscaledValue().toString());
            while ( digits.length() < precision ) {
                digits.append('0');
            }
            final String mantissa = withoutTrailingZeros(digits.substring(0, 1) + "." + digits.substring(1, precision));
            final int magnitude = Math.abs(exponent);
            text = mantissa + (exponent < 0 ? "e-" : "e+") + (magnitude < 10 ? "0" : "") + magnitude;
        }
        return sign + text;
    }

    private static String withoutTrailingZeros(String text) {
        if ( text.indexOf('.') < 0 ) {
            return text;
        }
        int end = text.length();
        while ( text.charAt(end - 1) == '0' ) {
            end--;
        }
        if ( text.charAt(end - 1) == '.' ) {
            end--;
        }
        return text.substring(0, end);
    }

    private void updateStats() {
        stats = "Discontinuity meshing statistics:\n\n"
            + "Iteration: " + (solver != null ? solver.getIterationNumber() : 0) + "\n"
            + "Threads: " + configuration.resolveNumberOfThreads() + "\n"
            + "Patches: " + meshes.size() + "\n"
            + "Clusters: " + (solver != null ? solver.getNumberOfClusters() : 0) + "\n"
            + "Elements: " + (solver != null ? solver.getNumberOfElements() : numberOfElements) + "\n"
            + "Links: " + (solver != null ? solver.getNumberOfLinks() : 0L) + "\n"
            + "Cluster links: " + (solver != null ? solver.getNumberOfClusterLinks() : 0L) + "\n"
            + "Refinement rounds: " + (solver != null ? solver.getRefinementRounds() : 0) + "\n"
            + "Source polygons: " + (solver != null ? solver.getSources().size() : 0) + "\n"
            + "Discontinuity segments: " + countSegments() + "\n"
            + "Unclassified pairs: " + countUnclassifiedPairs() + "\n"
            + "Unclassified pairs by cause: clip abandoned "
            + countUnclassifiedPairs(DiscontinuityTable.UnclassifiedCause.CLIP_ABANDONED)
            + ", too many occluders " + countUnclassifiedPairs(DiscontinuityTable.UnclassifiedCause.TOO_MANY_OCCLUDERS)
            + ", too many segments " + countUnclassifiedPairs(DiscontinuityTable.UnclassifiedCause.TOO_MANY_SEGMENTS)
            + "\n"
            + "Shadow rays: " + (solver != null ? solver.getShadowRays() : 0L) + "\n"
            + "Local triangles: " + (solver != null ? solver.getLocalTriangles() : 0L) + "\n"
            + "Location time: " + formatGeneral(solver != null ? solver.getLocationSeconds() : 0.0,
                STATS_SIGNIFICANT_DIGITS) + " s\n"
            + "Global pass time: " + formatGeneral(solver != null ? solver.getGlobalSeconds() : 0.0,
                STATS_SIGNIFICANT_DIGITS) + " s\n"
            + "Local pass time: " + formatGeneral(solver != null ? solver.getLocalSeconds() : 0.0,
                STATS_SIGNIFICANT_DIGITS) + " s\n"
            + "Time: " + formatGeneral(seconds, STATS_SIGNIFICANT_DIGITS) + " s\n\n";
    }

    private long countSegments() {
        long count = 0;
        for ( int m = 0; m < meshes.size(); m++ ) {
            count += meshes.get(m).getDiscontinuities().getNumberOfSegments();
        }
        return count;
    }

    private long countUnclassifiedPairs() {
        long count = 0;
        for ( int m = 0; m < meshes.size(); m++ ) {
            count += meshes.get(m).getDiscontinuities().getUnclassifiedPairs();
        }
        return count;
    }

    private long countUnclassifiedPairs(DiscontinuityTable.UnclassifiedCause cause) {
        long count = 0;
        for ( int m = 0; m < meshes.size(); m++ ) {
            count += meshes.get(m).getDiscontinuities().getUnclassifiedPairs(cause);
        }
        return count;
    }

    @Override
    public String getStats() {
        return stats;
    }
}
