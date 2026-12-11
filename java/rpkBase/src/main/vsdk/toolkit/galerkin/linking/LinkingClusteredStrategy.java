package vsdk.toolkit.galerkin.linking;

import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.common.memoryManagement.MemoryPool;
import vsdk.toolkit.galerkin.hierarchicalModel.GalerkinBasis;
import vsdk.toolkit.galerkin.hierarchicalModel.GalerkinElement;
import vsdk.toolkit.galerkin.configuration.GalerkinIterationMethod;
import vsdk.toolkit.galerkin.hierarchicalModel.GalerkinRole;
import vsdk.toolkit.galerkin.hierarchicalModel.GalerkinState;
import vsdk.toolkit.galerkin.hierarchicalModel.Interaction;

/**
Creates an initial link between the given element and the top cluster
*/
public class LinkingClusteredStrategy {
    private static final int K_SIZE = GalerkinBasis.MAX_BASIS_SIZE * GalerkinBasis.MAX_BASIS_SIZE;
    private static final MemoryPool<double[]> scalarPool = new MemoryPool<>(() -> new double[1]);
    private static final MemoryPool<double[]> matrixPool = new MemoryPool<>(() -> new double[K_SIZE]);
    private static boolean poolsInitialized = false;

    private static void ensurePoolsInitialized() {
        if (!poolsInitialized) {
            scalarPool.init(1024);
            matrixPool.init(2L * 1024L * 1024L);
            poolsInitialized = true;
        }
    }

    public static void createInitialLinks(
        GalerkinElement element,
        GalerkinRole role,
        GalerkinState galerkinState)
    {
        GalerkinElement receiverElement = null;
        GalerkinElement sourceElement = null;

        switch ( role ) {
            case RECEIVER:
                receiverElement = element;
                sourceElement = galerkinState.topCluster;
                break;
            case SOURCE:
                sourceElement = element;
                receiverElement = galerkinState.topCluster;
                break;
            default:
                Logger.reportMessage(null, Logger.FATAL_ERROR, "createInitialLinkWithTopCluster", "Invalid role");
        }

        if ( receiverElement == null || sourceElement == null ) {
            return;
        }

        ensurePoolsInitialized();
        // Assume no light transport (overlapping receiver and source)
        int n = receiverElement.getBasisSize() * sourceElement.getBasisSize();
        double[] K;
        boolean kFromPool = false;
        if ( n == 1 ) {
            K = scalarPool.allocate(1);
            if (K == null) {
                if (scalarPool.expand(1024)) {
                    K = scalarPool.allocate(1);
                }
            }
            if (K != null) {
                kFromPool = true;
            }
            else {
                K = new double[1];
            }
            K[0] = 0.0;
        } else {
            K = matrixPool.allocate(K_SIZE);
            if (K == null) {
                if (matrixPool.expand(K_SIZE * 128)) {
                    K = matrixPool.allocate(K_SIZE);
                }
            }
            if (K != null) {
                kFromPool = true;
            }
            else {
                K = new double[K_SIZE];
            }
            for ( int i = 0; i < n; i++ ) {
                K[i] = 0.0;
            }
        }
        Interaction newLink = Interaction.create(
            galerkinState,
            receiverElement,
            sourceElement,
            K,
            Double.MAX_VALUE, // Huge value error on the form factor
            (byte)receiverElement.getBasisSize(),
            (byte)sourceElement.getBasisSize(),
            (byte)1,
            (byte)128
        );

        if ( kFromPool ) {
            if ( receiverElement.getBasisSize() * sourceElement.getBasisSize() == 1 ) {
                scalarPool.free(1);
            }
            else {
                matrixPool.free(K_SIZE);
            }
        }

        // Store interactions with the source patch for the progressive radiosity method
        // and with the receiving patch for gathering methods
        if ( galerkinState.galerkinIterationMethod == GalerkinIterationMethod.SOUTH_WELL ) {
            sourceElement.addInteraction(newLink);
        } else {
            receiverElement.addInteraction(newLink);
        }
    }
}
