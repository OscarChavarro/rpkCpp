package vsdk.toolkit.raycasting.photonMap;

import vsdk.toolkit.environment.material.PhongMaterial;
import vsdk.toolkit.mathCore.numericalAnalysis.pseudoRandomNumberGeneration.Rand48;

import java.io.PrintStream;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.mathCore.linealAlgebra.CoordinateSystem;
import vsdk.toolkit.environment.geometry.elements.Numeric;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.material.ScatteringComponent;
import vsdk.toolkit.environment.material.SurfaceShadingPoint;
import vsdk.toolkit.environment.camera.CameraRaySampler;
import vsdk.toolkit.environment.geometry.elements.RpkRayHit;

public class PhotonMap {
    protected PhotonMapState photonMapState;
    protected boolean balanced;
    protected boolean balancingEnabled;

    protected boolean irradiancePrecomputationEnabled;
    protected boolean irradianceComputed;

    // kdtree storage

    protected int[] estimateNrp; // Points to GUI changeable value (comfort)
    protected int sampleNrp;
    protected int nrPhotons;
    protected int totalPhotons;
    protected long totalPaths; // Number of traced paths, not number of photons!!
    // Stored flux value still has to be divided by the total number of paths.

    protected PhotonKDTree kdtree;

    // A grid is permanently allocated for importance sampling
    protected SampleGrid2D grid;
    protected Vector3Dd sampleLastPos;

    // Space to hold the photons and distances for queries

    protected int nrpFound; // Number of photons in the array
    protected int nrpCosinePos; /* Number of photons in the array that have
                        direction * normal > 0, where normal is
                        the supplied reconstruction normal. */

    protected Photon[] photons;
    protected double[] distances;
    protected double[] cosines; // photon dir * reconstruction normal
    protected boolean cosinesOk; // indicates if cosines are computed

    // nearest photon queries must use these functions!
    protected int
    doQuery(
        Vector3Dd position,
        int numberOfPhotons,
        double maximumRadius,
        short excludeFlags)
    {
        cosinesOk = false;
        return kdtree.query(
            position,
            numberOfPhotons,
            photons,
            distances,
            maximumRadius,
            excludeFlags);
    }

    protected int doQuery(Vector3Dd pos) {
        cosinesOk = false;
        return kdtree.query(
            pos,
            estimateNrp[0] /*pmapstate.reconPhotons*/,
            photons,
            distances,
            (double)GetMaxR2(),
            (short)0);
    }

    protected IrrPhoton
    DoIrradianceQuery(Vector3Dd position, Vector3Dd normal, double maxR2) {
        return kdtree.normalPhotonQuery(position, normal, 0.8, maxR2);
    }

    protected IrrPhoton
    DoIrradianceQuery(Vector3Dd position, Vector3Dd normal) {
        return DoIrradianceQuery(position, normal, Double.MAX_VALUE);
    }

    // Compute cosines of photons with a supplied normal
    protected void computeCosines(Vector3Dd normal) {
        if ( !cosinesOk ) {
            nrpCosinePos = 0;

            for ( int i = 0; i < nrpFound; i++ ) {
                Vector3Dd dir = photons[i].dir();
                cosines[i] = dir.dotProduct(normal);
                if ( cosines[i] > 0 ) {
                    nrpCosinePos++;
                }
            }

            cosinesOk = true;
        }
    }

    // Add a photon taking possible irrPhoton into account
    protected void doAddPhoton(Photon photon, Vector3Dd normal, short flags) {
        if ( irradiancePrecomputationEnabled ) {
            IrrPhoton irrPhoton = new IrrPhoton();
            irrPhoton.copy(photon);
            irrPhoton.setNormal(normal);
            kdtree.addPoint(irrPhoton, flags);
        } else {
            kdtree.addPoint(photon, flags);
        }
    }

    public static boolean
    zeroAlbedo(PhongMaterial bsdf, RpkRayHit hit, int flags, double epsilon) {
        boolean[] shadingPointOk = {false};
        hit.shadingPoint(shadingPointOk, epsilon); // Only whether the shading normal is known matters
        if ( !shadingPointOk[0] || bsdf == null ) {
            return true;
        } else {
            final ColorRgb color = bsdf.scatteredPower(flags, null);
            return color.average() < epsilon;
        }
    }

    private static double getFalseMonochrome(double val, PhotonMapState photonMapState) {
        double max = photonMapState.falseColMax;

        if ( photonMapState.falseColLog != 0 ) {
            max = (double)Math.log(1.0 + max);
            val = (double)Math.log(1.0 + val);
        }

        double tmp = Math.min(val, max);
        tmp = (tmp / max);

        return tmp;
    }

    // Convert a value val given a maximum into some nice color
    public static ColorRgb getFalseColor(double val, PhotonMapState photonMapState) {
        ColorRgb col = new ColorRgb();
        double tmp;
        double r = 0;
        double g = 0;
        double b = 0;

        if ( photonMapState.falseColMono != 0 ) {
            tmp = PhotonMap.getFalseMonochrome(val, photonMapState);
            col = new ColorRgb(tmp, tmp, tmp);
            return col;
        }

        double max = photonMapState.falseColMax;

        if ( photonMapState.falseColLog != 0 ) {
            max = (double)Math.log(1.0 + max);
            val = (double)Math.log(1.0 + val);
        }

        tmp = Math.min(val, max);

        // Does some log scale ?

        tmp = 3.0 * (tmp / max);

        if ( tmp <= 1.0 ) {
            b = tmp;
        } else if ( tmp < 2.0 ) {
            g = tmp - 1.0;
            b = 1.0 - g;
        } else {
            r = tmp - 2.0;
            g = 1.0 - r;
        }

        col = new ColorRgb(r, g, b);
        return col;
    }

    public PhotonMap(PhotonMapState inPhotonMapState, int[] estimate_nrp, boolean doPrecomputeIrradiance) {
        photonMapState = inPhotonMapState;
        sampleNrp = 0;
        nrpCosinePos = 0;

        balanced = true;
        balancingEnabled = false;

        estimateNrp = estimate_nrp != null ? estimate_nrp : new int[] {0};

        irradiancePrecomputationEnabled = doPrecomputeIrradiance;
        irradianceComputed = false;

        kdtree = new PhotonKDTree(doPrecomputeIrradiance);

        totalPaths = 0;
        nrPhotons = 0;
        totalPhotons = 0;

        grid = new SampleGrid2D(2, 4);
        sampleLastPos = new Vector3Dd(Double.MAX_VALUE, Double.MAX_VALUE, Double.MAX_VALUE);

        photons = new Photon[PhotonMapState.MAXIMUM_RECON_PHOTONS];
        distances = new double[PhotonMapState.MAXIMUM_RECON_PHOTONS];
        cosines = new double[PhotonMapState.MAXIMUM_RECON_PHOTONS];

        nrpFound = 0;  // No valid photons in array
        cosinesOk = true;
    }

    public PhotonMap(PhotonMapState inPhotonMapState, int[] estimate_nrp) {
        this(inPhotonMapState, estimate_nrp, false);
    }

    public void dispose() {
        photons = null;
        distances = null;
        cosines = null;
        grid = null;
        kdtree = null;
    }

    public void setTotalPaths(long inTotalPaths) {
        totalPaths = inTotalPaths;
    }

    public void printStats(PrintStream stream) {
        if ( stream == null ) {
            return;
        }
        stream.printf("%d stored photons\n", nrPhotons);
    }

    public void getStats(StringBuilder p, int n) {
        if ( p == null || n <= 0 ) {
            return;
        }

        String text = String.format("%d stored photons, %d total, %d paths\n", nrPhotons, totalPhotons, totalPaths);
        int available = Math.max(0, n - p.length());
        if ( available <= 0 ) {
            return;
        }
        if ( text.length() > available ) {
            p.append(text, 0, available);
        } else {
            p.append(text);
        }
    }

    /**
Adding photons, returns if photon was added
*/
    public boolean addPhoton(Photon photon, Vector3Dd normal, short flags) {
        Rand48.drand48(); // Just to keep in sync with density controlled storage

        doAddPhoton(photon, normal, flags);
        nrPhotons++;
        totalPhotons++;
        balanced = false;
        irradianceComputed = false;

        return true;
    }

    private static double
    computeAcceptProb(
        double currentD,
        double requiredD,
        PhotonMapState photonMapState)
    {
        // Step function
        if ( photonMapState.acceptPdfType == PhotonMapDCAcceptPDFType.STEP ) {
            if ( currentD > requiredD ) {
                return 0.0;
            } else {
                return 1.0;
            }
        } else if ( photonMapState.acceptPdfType == PhotonMapDCAcceptPDFType.TRANS_COSINE ) {
            // Translated cosine
            double ratio = Math.min(1.0, currentD / requiredD); // in [0,1]

            return (0.5 * (1.0 + Math.cos(ratio * Math.PI)));
        } else {
            Logger.reportMessage(null, Logger.ERROR, "PhotonMap::computeAcceptProb", "Unknown accept pdf type");
            return 0.0;
        }
    }

    public void redistribute(Photon photon) {
        // redistribute this photon over the nearest neighbours
        // distances, photons and cosines should be filled correctly!
        // only photons are used for which direction * normal > 0

        // -- Check the flags
        // -- normal weighted average?

        ColorRgb deltaPower = new ColorRgb();
        double factor = 1.0 / (double)nrpCosinePos;

        ColorRgb pow = photon.power();
        deltaPower = pow.multiply(factor);

        for ( int i = 0; i < nrpFound; i++ ) {
            if ( cosines[i] > 0.0 ) {
                photons[i].addPower(deltaPower);
            }
        }
    }

    public boolean
    DC_AddPhoton(
        Photon photon,
        RpkRayHit hit,
        double requiredD,
        short flags)
    {
        // Get current density
        // Vector3Dd pos = photon.Pos();
        boolean stored;

        double currentD = getCurrentDensity(hit, photonMapState.distribPhotons);
        // photons and distances is valid now !!

        // Compute acceptance probability

        double acceptProb = PhotonMap.computeAcceptProb(currentD, requiredD, photonMapState);

        // Debug trace for acceptance probability and density values.

        // Roulette
        if ( Rand48.drand48() < acceptProb ) {
            // Store
            doAddPhoton(photon, hit.getNormal(), flags);
            nrPhotons++;
            balanced = false;
            irradianceComputed = false;
            stored = true;
        } else {
            // redistribute power over neighbours or ignore
            stored = false;
            redistribute(photon);
        }

        totalPhotons++; // All photons including non stored photons

        return stored;
    }

    /**
Get a maximum radius^2 to be used when locating photons
*/
    public double GetMaxR2() {
        /* A maximum radius^2 is chosen as follows:
         * The radiance of the reconstruction must be larger
         * than a fraction of the radiance contribution when
         * taking into account all the stored photons (N_all) (some kind
         * of ambient radiance). R_all is the radius including all photons.
         * R_all^2 / N_all is approximated by
         * photonMapState.sceneArea / M_PI * totalPaths
         * (This is an over estimation, which is ok for a maxr estimate)
         * BRDF eval are approximated by 1.
         */
        final double radFraction = 0.03;

        if ( totalPaths <= 0 ) {
            return Numeric.HUGE_DOUBLE_VALUE;
        }

        return ((double)estimateNrp[0] * photonMapState.sceneArea /
                    (Math.PI * (double)totalPaths * radFraction));
    }

    // Precompute Irradiance
    public void photonPrecomputeIrradiance(CameraRaySampler camera, IrrPhoton photon) {
        ColorRgb irradiance = new ColorRgb();
        irradiance = new ColorRgb(0.0, 0.0, 0.0);

        // Locate the nearest photons using a max radius limit
        Vector3Dd pos = photon.pos();
        nrpFound = doQuery(pos);

        if ( nrpFound > 3 ) {
            // Construct irradiance estimate
            double maxDistance = distances[0];

            for ( int i = 0; i < nrpFound; i++ ) {
                if ( photon.Normal().dotProduct(photons[i].dir()) > 0 ) {
                    ColorRgb power = photons[i].power();
                    irradiance = irradiance.add(power);
                }
            }

            // Now we have incoming radiance integrated over area estimate,
            // so we convert it to irradiance, maxDistance is already squared
            // An extra factor PI is added, that accounts for Albedo -> diffuse brdf...
            double factor = (1.0 / ((double)Math.PI * (double)Math.PI * maxDistance * (double)totalPaths));
            irradiance = irradiance.multiply(factor);
        }

        photon.SetIrradiance(irradiance);
    }

    // Precompute irradiance
    public void precomputeIrradiance() {
        System.err.printf("PhotonMap::precomputeIrradiance\n");
        if ( irradiancePrecomputationEnabled && !irradianceComputed ) {
            kdtree.iterateIrradiance(new vsdk.toolkit.common.dataStructures.KDTreeVisitor<IrrPhoton>() {
                public void visit(IrrPhoton photon) { photonPrecomputeIrradiance(null, photon); }
            });
            irradianceComputed = true;
        }
    }

    public boolean
    irradianceReconstruct(
        RpkRayHit hit,
        Vector3Dd outDir,
        ColorRgb diffuseAlbedo,
        ColorRgb[] result)
    {
        if ( !irradianceComputed ) {
            precomputeIrradiance();
        }

        Vector3Dd normal = hit.getNormal();
        Vector3Dd position = hit.getPoint();
        IrrPhoton photon = DoIrradianceQuery(position, normal);
        hit.setNormal(normal);

        if ( photon != null ) {
            result[0] = photon.irradiance.multiply(diffuseAlbedo);
            return true;
        } else {
            // No appropriate photon found
            return false;
        }
    }

    // reconstruct
    public ColorRgb reconstruct(
        RpkRayHit hit,
        Vector3Dd outDir,
        PhongMaterial bsdf,
        PhongMaterial inBsdf,
        PhongMaterial outBsdf,
        double epsilon)
    {
        // Find the nearest photons
        ColorRgb result = new ColorRgb();
        ColorRgb eval = new ColorRgb();
        ColorRgb col = new ColorRgb();

        result = new ColorRgb(0.0, 0.0, 0.0);

        ColorRgb diffuseAlbedo = new ColorRgb();
        ColorRgb glossyAlbedo = new ColorRgb();

        diffuseAlbedo = new ColorRgb(0.0, 0.0, 0.0);
        glossyAlbedo = new ColorRgb(0.0, 0.0, 0.0);

        boolean[] shadingPointOk = {false};
        SurfaceShadingPoint shadingPoint = hit.shadingPoint(shadingPointOk, epsilon);
        if ( bsdf != null && shadingPointOk[0] ) {
            diffuseAlbedo = new ColorRgb(bsdf.scatteredPower(ScatteringComponent.REFLECTION_DIFFUSE, null));
            // -- TODO Irradiance pre-computation for diffuse transmission
            glossyAlbedo = new ColorRgb(bsdf.scatteredPower(
                ScatteringComponent.TRANSMISSION_DIFFUSE | ScatteringComponent.SCATTERING_GLOSSY, null));
        }

        checkNBalance();

        if ( glossyAlbedo.average() < epsilon ) {
            if ( diffuseAlbedo.average() < epsilon ) {
                return result; // No reflectance
            } else {
                if ( irradiancePrecomputationEnabled ) {
                    final ColorRgb[] irradianceResult = new ColorRgb[] {new ColorRgb(0.0, 0.0, 0.0)};
                    if ( irradianceReconstruct(hit, outDir, diffuseAlbedo, irradianceResult) ) {
                        return irradianceResult[0];
                    } else {
                        // No appropriate irradiance photon -> do normal reconstruction
                    }
                }
            }
        }

        // Normal reconstruct...

        // Locate nearest photons using a max radius limit
        Vector3Dd position = hit.getPoint();
        nrpFound = doQuery(position);

        if ( nrpFound < 3 ) {
            return result;
        }

        // Construct radiance estimate
        double maxDistance = distances[0];

        for ( int i = 0; i < nrpFound; i++ ) {
            Vector3Dd dir = photons[i].dir();

            if ( bsdf == null || !shadingPointOk[0] ) {
                eval = new ColorRgb(0.0, 0.0, 0.0);
            } else {
                eval = new ColorRgb(bsdf.scatteringEvaluate(
                    shadingPoint, inBsdf, outBsdf, outDir, dir,
                    ScatteringComponent.SCATTERING_DIFFUSE | ScatteringComponent.SCATTERING_GLOSSY));
            }
            ColorRgb power = photons[i].power();

            col = eval.multiply(power);
            result = result.add(col);
        }

        // Now we have a radiance integrated over area estimate,
        // so we convert it to radiance, maxDistance is already squared

        double factor = 1.0 / ((double)Math.PI * maxDistance * (double)totalPaths);

        result = result.multiply(factor);

        return result;
    }

    public double getCurrentDensity(RpkRayHit hit, int requestedPhotons) {
        // Find the nearest photons
        if ( requestedPhotons == 0 ) {
            requestedPhotons = estimateNrp[0];
        }

        if ( requestedPhotons == 0 ) {
            return 0.0;
        }

        Vector3Dd position = hit.getPoint();
        nrpFound = doQuery(position, requestedPhotons, (double)GetMaxR2(), (short)0);

        if ( nrpFound < 3 ) {
            return 0.0;
        }

        // Construct density estimate
        double maxDistance = distances[0]; // Only valid since max heap is used in kdtree

        computeCosines(hit.getGeometricNormal()); // Shading normal?

        if ( nrpCosinePos <= 3 ) {
            return 0.0;
        }

        return (double)(nrpCosinePos / (Math.PI * maxDistance));
    }

    /**
Return a color coded density of the photon map
*/
    public ColorRgb getDensityColor(RpkRayHit hit) {
        double density = getCurrentDensity(hit, 0);

        return PhotonMap.getFalseColor(density, photonMapState);
    }

    // Sample values: Random values r,s are transformed into new
    // random values so that importance sampling using the photon
    // map is incorporated

    // IN: r,s in [0,1[
    //     coord: coordinate system that determines angles
    //     flags: component that will be sampled (GR or DR !!)
    //     n: phong exponent for GR

    // OUT: r,s are changed for importance sampling, probabilityDensityFunction is returned
    public double
    sample(Vector3Dd position, double[] r, double[] s, CoordinateSystem coord, int flag, double epsilon, double n) {
        // -- Epsilon in as a function of scene/camera measure ??
        if ( !Numeric.vectorsEqual(sampleLastPos, position, 0.0001) ) {
            // Need a new grid

            grid.init();

            // Find the nearest photons
            nrpFound = doQuery(position, sampleNrp, vsdk.toolkit.common.dataStructures.KDTree.KD_MAX_RADIUS, PhotonFlags.NO_IMPSAMP_PHOTON);

            double[] pr = new double[1];
            double[] ps = new double[1];

            for ( int i = 0; i < nrpFound; i++ ) {
                // Section [ARVO1995b].2: each photon direction is re-parameterized
                // in a local spherical frame before building the 2D sampling grid.
                photons[i].findRS(pr, ps, coord, flag, n, epsilon);

                ColorRgb color = photons[i].power();

                grid.add(pr[0], ps[0], color.average() / (double)nrPhotons);
            }

            grid.EnsureNonZeroEntries();
            sampleLastPos = position; // Caching
        }

        // Sample
        double[] probabilityDensityFunction = new double[1];
        grid.sample(r, s, probabilityDensityFunction, epsilon);

        return probabilityDensityFunction[0];
    }

    public void Balance() {
        kdtree.balance();
    }

    public void checkNBalance() {
        if ((!balanced) && (balancingEnabled || irradiancePrecomputationEnabled) ) {
            Balance();
            balanced = true;
        }
    }

    public void doBalancing(boolean state) {
        balancingEnabled = state;
    }
}
