/**
Implementation of the special importance map functions
*/
#include "java/lang/Math.h"
#include "java/lang/System.h"

#ifdef RAYTRACING_ENABLED

#include "vsdk/toolkit/raycasting/photonMap/ImportanceMap.h"
#include "vsdk/toolkit/raycasting/photonMap/Importon.h"
#include "vsdk/toolkit/common/logging/Logger.h"

bool
ImportanceMap::addPhoton(
    Photon &photon,
    Vector3Dd normal,
    short flags)
{
    return PhotonMap::addPhoton(photon, normal, flags);
}

// reconstruct
double
ImportanceMap::reconstructImportance(Vector3Dd /*pos*/, const Vector3Dd &normal) const  {
    double maxDistance;
    double result = 0.0;
    double importance;
    double factor;

    // Nearest photons must be found beforehand!

    // Construct radiance estimate
    maxDistance = distances[0];

    for ( int i = 0; i < nrpFound; i++ ) {
        const Photon *importon = photons[i];

        Vector3Dd dir = importon->dir();

        // No bsdf eval : incoming importance !!!!!!
        importance = static_cast<double>(importon->power().getR());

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

    factor = 1.0 / (static_cast<double>(M_PI) * maxDistance * static_cast<double>(totalPaths));
    result *= factor;

    return result;
}

double
ImportanceMap::getImpReqDensity(const CameraRaySampler *camera, const Vector3Dd &pos, const Vector3Dd &normal) const {
    // reconstruct importance
    double density = reconstructImportance(pos, normal);

    // We want impScale photons per pixel density, account for
    // the pixel area here

    density /= camera->getViewPlaneWidth() / camera->getViewportXSize() * (camera->getViewPlaneHeight() / camera->getViewportYSize());

    return density;
}

double
ImportanceMap::getRequiredDensity(const CameraRaySampler *camera, Vector3Dd pos, Vector3Dd normal) {
    if ( nrPhotons == 0 ) {
        return photonMapState.constantRD;
    }  // Safety, if no importance map was constructed

    double density;

    checkNBalance();

    if ( irradiancePrecomputationEnabled ) {
        if ( !irradianceComputed || (preReconPhotons != *estimateNrp))
            precomputeIrradiance();

        const IrrPhoton *photon = DoIrradianceQuery(&pos, &normal, totalMaxDistance);

        if ( photon ) {
            switch ( photonMapState.importanceOption ) {
                case PhotonMapImportanceOptions::USE_IMPORTANCE:
                    density = static_cast<double>(photon->irradiance.getR());
                    density *= *impScalePtr;
                    break;
                default:
                    Logger::reportMessage("ImportanceMap", Logger::ERROR, "ImportanceMap::getRequiredDensity", "Unsupported importance option");
                    return 0;
            }
        } else
            density = 0;
    } else {
        // normal query or no irradiance photon found

        // Query photons, to be used by the appropriate req dest method
        nrpFound = doQuery(&pos);

        if ( nrpFound < 3 )
            return 0; // State for minimumImpRD

        switch ( photonMapState.importanceOption ) {
            case PhotonMapImportanceOptions::USE_IMPORTANCE:
                density = getImpReqDensity(camera, pos, normal);
                density *= *impScalePtr;
                break;
            default:
                Logger::reportMessage("ImportanceMap", Logger::ERROR, "ImportanceMap::getRequiredDensity", "Unsupported importance option");
                return 0;
        }
    }

    // Minimum required density
    if ( density < photonMapState.minimumImpRD )
        density = photonMapState.minimumImpRD;
    return density;
}

void
ImportanceMap::ComputeAllRequiredDensities(
    const CameraRaySampler *camera,
    Vector3Dd &pos,
    const Vector3Dd &normal,
    double *imp,
    double *pot,
    double *diff)
{
    // Query photons, to be used by the appropriate req dest method
    nrpFound = doQuery(&pos);
    if ( nrpFound < 5 ) {
        // not enough photons
        *imp = *pot = *diff = 0.0;
    }

    *imp = getImpReqDensity(camera, pos, normal);
}

void
ImportanceMap::photonPrecomputeIrradiance(const CameraRaySampler *camera, IrrPhoton *photon) {
    double imp;
    double pot;
    double diff{};
    Vector3Dd pos = photon->pos();
    Vector3Dd normal = photon->Normal();

    ComputeAllRequiredDensities(camera, pos, normal, &imp, &pot, &diff);

    // Abuse pot for tail enhancement
    pot = distances[0]; // Only valid since max heap is used in kd-tree
    totalMaxDistance = java::Math::max(pot, totalMaxDistance);

    photon->SetIrradiance(ColorRgb(imp, imp, imp));
    if ( imp > maxImp ) {
        maxImp = imp;
    }

    avgImp += imp;
}

void
ImportanceMap::precomputeIrradiance() {
    java::System::err.printf("ImportanceMap::precomputeIrradiance\n");
    maxImp = 0;
    avgImp = 0;
    preReconPhotons = *estimateNrp;
    totalMaxDistance = 0.0;
    irradianceComputed = false;

    PhotonMap::precomputeIrradiance();

    avgImp /= static_cast<double>(nrPhotons);
    totalMaxDistance *= 20.0 / static_cast<double>(*estimateNrp);
}

#endif
