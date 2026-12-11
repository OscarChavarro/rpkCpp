package vsdk.toolkit.galerkin.hierarchicalModel;

import java.util.ArrayList;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.common.statistics.RenderRayStatistics;
import vsdk.toolkit.environment.geometry.elements.PatchIntersectionWorkspace;
import vsdk.toolkit.environment.geometry.elements.RpkRayHit;
import vsdk.toolkit.numericalAnalysis.cubatureRules.CubatureRule;

/**
Scratch of the area to area form factor computation. Very often the source or
receiver element is the same as in the previous computation, so the cubature
rules, nodes and kernel values of the last element pair are kept here and
reused.

Workspace: mutable, owned by the solver (the serial one) or by a parallel
Jacobi worker, and passed explicitly to FormFactorStrategy.
It also tells where the shadow rays are counted (the global statistics, or the
counters of a worker, added to them afterwards) and whether the "nodes too
close" warnings are reported at once or kept, as element pairs, for a later
report in the serial order.

Java adaptation: the ray, hit record and distance cells that the C++ port keeps
on the stack live here too, so the computation allocates nothing, and so does
the scratch of the patch intersections of the shadow cache tests.
*/
public class FormFactorWorkspace {
    // Capacity of the per-node arrays: the largest number of nodes of a
    // cubature rule the solver may use (GalerkinState checks its rules)
    public static final int MAXIMUM_CUBATURE_NODES = 20;

    private GalerkinElement lastReceiver;
    private GalerkinElement lastSource;
    private CubatureRule receiverCubatureRule;
    private CubatureRule sourceCubatureRule;
    private final Vector3Dd[] receiverNodes = new Vector3Dd[FormFactorWorkspace.MAXIMUM_CUBATURE_NODES];
    private final Vector3Dd[] sourceNodes = new Vector3Dd[FormFactorWorkspace.MAXIMUM_CUBATURE_NODES];
    private final double[][] kernel = new double[FormFactorWorkspace.MAXIMUM_CUBATURE_NODES][FormFactorWorkspace.MAXIMUM_CUBATURE_NODES];
    private double maximumKernelValue;
    private int visibilityCount; // Number of rays that "pass" occluders
    private final RenderRayStatistics shadowStatistics; // Not owned
    private ArrayList<GalerkinElement> deferredNodesTooClose; // Not owned; null to report at once

    private final RpkRayHit kernelHitStore = new RpkRayHit();
    private final double[] kernelDistance = new double[1];
    private final double[] shadowTestDistance = new double[1];
    private final PatchIntersectionWorkspace patchWorkspace = new PatchIntersectionWorkspace();

    public FormFactorWorkspace(RenderRayStatistics inShadowStatistics) {
        shadowStatistics = inShadowStatistics;
        deferredNodesTooClose = null;
        for ( int i = 0; i < FormFactorWorkspace.MAXIMUM_CUBATURE_NODES; i++ ) {
            receiverNodes[i] = new Vector3Dd();
            sourceNodes[i] = new Vector3Dd();
        }
    }

    public GalerkinElement getLastReceiver() {
        return lastReceiver;
    }

    public GalerkinElement getLastSource() {
        return lastSource;
    }

    public void setLastPair(GalerkinElement receiver, GalerkinElement source) {
        lastReceiver = receiver;
        lastSource = source;
    }

    public CubatureRule getReceiverCubatureRule() {
        return receiverCubatureRule;
    }

    public CubatureRule getSourceCubatureRule() {
        return sourceCubatureRule;
    }

    public void setReceiverCubatureRule(CubatureRule rule) {
        receiverCubatureRule = rule;
    }

    public void setSourceCubatureRule(CubatureRule rule) {
        sourceCubatureRule = rule;
    }

    public Vector3Dd[] getReceiverNodes() {
        return receiverNodes;
    }

    public Vector3Dd[] getSourceNodes() {
        return sourceNodes;
    }

    public double[][] getKernel() {
        return kernel;
    }

    public double getMaximumKernelValue() {
        return maximumKernelValue;
    }

    public void setMaximumKernelValue(double value) {
        maximumKernelValue = value;
    }

    public int getVisibilityCount() {
        return visibilityCount;
    }

    public void setVisibilityCount(int value) {
        visibilityCount = value;
    }

    public RpkRayHit getKernelHitStore() {
        return kernelHitStore;
    }

    public double[] getKernelDistance() {
        return kernelDistance;
    }

    public double[] getShadowTestDistance() {
        return shadowTestDistance;
    }

    public PatchIntersectionWorkspace getPatchWorkspace() {
        return patchWorkspace;
    }

    public RenderRayStatistics getShadowStatistics() {
        return shadowStatistics;
    }

    /**
    @param pairs list receiving (receiver, source) pairs, or null to report the warning at once
    */
    public void setDeferredNodesTooClose(ArrayList<GalerkinElement> pairs) {
        deferredNodesTooClose = pairs;
    }

    /**
    @return true when the warning was kept for a later report, false when it is to be reported now
    */
    public boolean deferNodesTooClose(GalerkinElement receiver, GalerkinElement source) {
        if ( deferredNodesTooClose == null ) {
            return false;
        }
        deferredNodesTooClose.add(receiver);
        deferredNodesTooClose.add(source);
        return true;
    }
}
