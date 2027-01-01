/**
The real importance map storage
*/

package vsdk.toolkit.raycasting.photonMap;

import vsdk.toolkit.common.color.ColorRgb;

import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.CameraRaySampler;

public class ImportanceMap extends PhotonMap {
    private double maxImp;
    private double avgImp;
    private double totalMaxDistance;
    private int preReconPhotons;
    private double[] impScalePtr;

    // Constructor: always use irradiance per computation
    public ImportanceMap(PhotonMapState photonMapState, int[] estimate_nrp, double[] inImpScalePtr) {
        super(photonMapState, estimate_nrp, true);
        maxImp = 0.0;
        avgImp = 0.0;
        totalMaxDistance = 0.0;
        preReconPhotons = 0;
        impScalePtr = inImpScalePtr;
    }

    // Override some photon map functions
    @Override
    public boolean addPhoton(Photon photon, Vector3Dd normal, short flags) {
        return super.addPhoton(photon, normal, flags);
    }

    // reconstruct
    public double reconstructImportance(Vector3Dd pos, Vector3Dd normal) {
        double maxDistance;
        double result = 0.0;
        double importance;
        double factor;

        // Nearest photons must be found beforehand!

        // Construct radiance estimate
        maxDistance = distances[0];

        for ( int i = 0; i < nrpFound; i++ ) {
            Photon importon = photons[i];

            Vector3Dd dir = importon.dir();

            // No bsdf eval : incoming importance !!!!!!
            importance = (double)importon.power().getR();

            double cos_theta = dir.dotProduct(normal);
            if ( cos_theta > 0.0 ) {
                result += importance;
            }
        }

        // Now we have a 'importance' integrated over area estimate,
        // so we convert it to 'importance/potential', maxDistance is already squared

        if ( maxDistance < 1e-5 ) {
            return 0;
        }

        factor = 1.0 / ((double)Math.PI * maxDistance * (double)totalPaths);
        result *= factor;

        return result;
    }

    public double getImpReqDensity(CameraRaySampler camera, Vector3Dd pos, Vector3Dd normal) {
        // reconstruct importance
        double density = reconstructImportance(pos, normal);

        // We want impScale photons per pixel density, account for
        // the pixel area here

        density /= camera.getViewPlaneWidth() / camera.getViewportXSize() * (camera.getViewPlaneHeight() / camera.getViewportYSize());

        return density;
    }

    public double getRequiredDensity(CameraRaySampler camera, Vector3Dd pos, Vector3Dd normal) {
        if ( nrPhotons == 0 ) {
            return photonMapState.constantRD;
        }  // Safety, if no importance map was constructed

        double density;

        checkNBalance();

        if ( irradiancePrecomputationEnabled ) {
            if ( !irradianceComputed || (preReconPhotons != estimateNrp[0])) {
                precomputeIrradiance();
            }

            IrrPhoton photon = DoIrradianceQuery(pos, normal, totalMaxDistance);

            if ( photon != null ) {
                switch ( photonMapState.importanceOption ) {
                    case PhotonMapImportanceOptions.USE_IMPORTANCE:
                        density = (double)photon.irradiance.getR();
                        density *= impScalePtr[0];
                        break;
                    default:
                        Logger.reportMessage(this, Logger.ERROR, "ImportanceMap::getRequiredDensity", "Unsupported importance option");
                        return 0;
                }
            } else {
                density = 0;
            }
        } else {
            // normal query or no irradiance photon found

            // Query photons, to be used by the appropriate req dest method
            nrpFound = doQuery(pos);

            if ( nrpFound < 3 ) {
                return 0; // State for minimumImpRD
            }

            switch ( photonMapState.importanceOption ) {
                case PhotonMapImportanceOptions.USE_IMPORTANCE:
                    density = getImpReqDensity(camera, pos, normal);
                    density *= impScalePtr[0];
                    break;
                default:
                    Logger.reportMessage(this, Logger.ERROR, "ImportanceMap::getRequiredDensity", "Unsupported importance option");
                    return 0;
            }
        }

        // Minimum required density
        if ( density < photonMapState.minimumImpRD ) {
            density = photonMapState.minimumImpRD;
        }
        return density;
    }

    protected void
    ComputeAllRequiredDensities(
        CameraRaySampler camera,
        Vector3Dd pos,
        Vector3Dd normal,
        double[] imp,
        double[] pot,
        double[] diff)
    {
        // Query photons, to be used by the appropriate req dest method
        nrpFound = doQuery(pos);
        if ( nrpFound < 5 ) {
            // not enough photons
            imp[0] = 0.0;
            pot[0] = 0.0;
            diff[0] = 0.0;
            return;
        }

        imp[0] = getImpReqDensity(camera, pos, normal);
    }

    @Override
    public void photonPrecomputeIrradiance(CameraRaySampler camera, IrrPhoton photon) {
        double[] imp = new double[1];
        double[] pot = new double[1];
        double[] diff = new double[1];
        Vector3Dd pos = photon.pos();
        Vector3Dd normal = photon.Normal();

        ComputeAllRequiredDensities(camera, pos, normal, imp, pot, diff);

        // Abuse pot for tail enhancement
        pot[0] = distances[0]; // Only valid since max heap is used in kd-tree
        totalMaxDistance = Math.max(pot[0], totalMaxDistance);

        photon.SetIrradiance(new vsdk.toolkit.common.color.ColorRgb(imp[0], imp[0], imp[0]));
        if ( imp[0] > maxImp ) {
            maxImp = imp[0];
        }

        avgImp += imp[0];
    }

    @Override
    public void precomputeIrradiance() {
        System.err.printf("ImportanceMap::precomputeIrradiance\n");
        maxImp = 0;
        avgImp = 0;
        preReconPhotons = estimateNrp[0];
        totalMaxDistance = 0.0;
        irradianceComputed = false;

        super.precomputeIrradiance();

        if ( nrPhotons > 0 ) {
            avgImp /= (double)nrPhotons;
        }
        if ( estimateNrp[0] > 0 ) {
            totalMaxDistance *= 20.0 / (double)estimateNrp[0];
        }
    }
}
