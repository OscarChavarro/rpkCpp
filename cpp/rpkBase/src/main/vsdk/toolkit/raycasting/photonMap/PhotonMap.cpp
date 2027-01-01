#include <cstdio>
#include <cstdlib>

#include "java/lang/Double.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/material/ScatteringComponent.h"

#ifdef RAYTRACING_ENABLED

#include "java/lang/System.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/raycasting/photonMap/Photon.h"
#include "vsdk/toolkit/raycasting/photonMap/PhotonMap.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/pseudoRandomNumberGeneration/Rand48.h"
bool
PhotonMap::zeroAlbedo(const PhongMaterial *bsdf, RpkRayHit *hit, int flags, double epsilon) {
    bool shadingPointOk = false;
    hit->shadingPoint(&shadingPointOk, epsilon); // Only whether the shading normal is known matters
    if ( !shadingPointOk || bsdf == nullptr ) {
        return true;
    } else {
        const ColorRgb color = bsdf->scatteredPower(flags, nullptr);
        return color.average() < epsilon;
    }
}

double
PhotonMap::getFalseMonochrome(double val, const PhotonMapState &photonMapState) {
    double max = photonMapState.falseColMax;

    if ( photonMapState.falseColLog ) {
        max = static_cast<double>(java::Math::log(1.0 + max));
        val = static_cast<double>(java::Math::log(1.0 + val));
    }

    double tmp = java::Math::min(val, max);
    tmp = (tmp / max);

    return tmp;
}

ColorRgb
PhotonMap::getFalseColor(double val, const PhotonMapState &photonMapState) {
    double tmp;
    double r = 0;
    double g = 0;
    double b = 0;

    if ( photonMapState.falseColMono ) {
        tmp = PhotonMap::getFalseMonochrome(val, photonMapState);
        return ColorRgb(tmp, tmp, tmp);
    }

    double max = photonMapState.falseColMax;

    if ( photonMapState.falseColLog ) {
        max = static_cast<double>(java::Math::log(1.0 + max));
        val = static_cast<double>(java::Math::log(1.0 + val));
    }

    tmp = java::Math::min(val, max);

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

    return ColorRgb(r, g, b);
}

PhotonMap::PhotonMap(
    PhotonMapState &inPhotonMapState,
    int *estimate_nrp,
    bool doPrecomputeIrradiance):
    photonMapState(inPhotonMapState),
    sampleNrp(), nrpCosinePos()
{
    balanced = true;
    balancingEnabled = false;

    estimateNrp = estimate_nrp;

    irradiancePrecomputationEnabled = doPrecomputeIrradiance;
    irradianceComputed = false;

    kdtree = new PhotonKDTree(doPrecomputeIrradiance);

    totalPaths = 0;
    nrPhotons = 0;
    totalPhotons = 0;

    grid = new SampleGrid2D(2, 4);
    sampleLastPos = Vector3Dd(java::Double::MAX_VALUE, java::Double::MAX_VALUE, java::Double::MAX_VALUE);

    photons = new Photon *[PhotonMapState::MAXIMUM_RECON_PHOTONS];
    distances = new double[PhotonMapState::MAXIMUM_RECON_PHOTONS];
    cosines = new double[PhotonMapState::MAXIMUM_RECON_PHOTONS];

    nrpFound = 0;  // No valid photons in array
    cosinesOk = true;
}

PhotonMap::~PhotonMap() {
    delete kdtree;
    delete[] photons;
    delete[] distances;
    delete[] cosines;
}

void
PhotonMap::printStats(java::PrintStream *stream) const {
    if ( stream == nullptr ) {
        return;
    }
    stream->printf("%i stored photons\n", nrPhotons);
}

void
PhotonMap::getStats(char *p, int n) const {
    std::snprintf(
        p, n, "%i stored photons, %i total, %li paths\n", nrPhotons, totalPhotons, totalPaths);
}

void
PhotonMap::computeCosines(const Vector3Dd normal) {
    if ( !cosinesOk ) {
        nrpCosinePos = 0;

        for ( int i = 0; i < nrpFound; i++ ) {
            Vector3Dd dir = photons[i]->dir();
            cosines[i] = dir.dotProduct(normal);
            if ( cosines[i] > 0 ) {
                nrpCosinePos++;
            }
        }

        cosinesOk = true;
    }
}

// Adding photons
void
PhotonMap::doAddPhoton(
    Photon &photon,
    Vector3Dd normal,
    short flags)
{
    if ( irradiancePrecomputationEnabled ) {
        IrrPhoton irrPhoton;
        irrPhoton.copy(photon);
        irrPhoton.setNormal(normal);
        kdtree->addPoint(&irrPhoton, flags);
    } else {
        kdtree->addPoint(&photon, flags);
    }
}

/**
Adding photons, returns if photon was added
*/
bool
PhotonMap::addPhoton(Photon &photon, Vector3Dd normal, short flags) {
    Rand48::drand48(); // Just to keep in sync with density controlled storage

    doAddPhoton(photon, normal, flags);
    nrPhotons++;
    totalPhotons++;
    balanced = false;
    irradianceComputed = false;

    return true;
}

double
PhotonMap::computeAcceptProb(
    double currentD,
    double requiredD,
    const PhotonMapState &photonMapState) {
    // Step function
    if ( photonMapState.acceptPdfType == PhotonMapDCAcceptPDFType::STEP ) {
        if ( currentD > requiredD ) {
            return 0.0;
        } else {
            return 1.0;
        }
    } else if ( photonMapState.acceptPdfType == PhotonMapDCAcceptPDFType::TRANS_COSINE ) {
        // Translated cosine
        double ratio = java::Math::min(1.0, static_cast<double>(currentD / requiredD)); // in [0,1]

        return (0.5 * (1.0 + java::Math::cos(ratio * M_PI)));
    } else {
        Logger::reportMessage("PhotonMap", Logger::ERROR, "PhotonMap::computeAcceptProb", "Unknown accept pdf type");
        return 0.0;
    }
}

void
PhotonMap::redistribute(const Photon &photon) const {
    // redistribute this photon over the nearest neighbours
    // distances, photons and cosines should be filled correctly!
    // only photons are used for which direction * normal > 0

    // -- Check the flags
    // -- normal weighted average?

    double factor = 1.0 / static_cast<double>(nrpCosinePos);
    const ColorRgb deltaPower = photon.power().multiply(factor);

    for ( int i = 0; i < nrpFound; i++ ) {
        if ( cosines[i] > 0.0 ) {
            photons[i]->addPower(deltaPower);
        }
    }
}

bool
PhotonMap::DC_AddPhoton(
    Photon &photon,
    RpkRayHit &hit,
    double requiredD,
    short flags)
{
    // Get current density
    // Vector3Dd pos = photon.Pos();
    bool stored;

    double currentD = getCurrentDensity(hit, photonMapState.distribPhotons);
    // photons and distances is valid now !!

    // Compute acceptance probability

    double acceptProb = PhotonMap::computeAcceptProb(currentD, requiredD, photonMapState);

    // Debug trace for acceptance probability and density values.

    // Roulette
    if ( Rand48::drand48() < acceptProb ) {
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
double
PhotonMap::GetMaxR2() {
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
    const double radFraction = 0.03;

    double maxr2 = (static_cast<double>(*estimateNrp) * photonMapState.sceneArea /
                    (M_PI * static_cast<double>(totalPaths) * radFraction));

    return maxr2;
}

// Precompute Irradiance
void
PhotonMap::photonPrecomputeIrradiance(const CameraRaySampler */*camera*/, IrrPhoton *photon) {
    ColorRgb irradiance(0.0, 0.0, 0.0);

    // Locate the nearest photons using a max radius limit
    Vector3Dd pos = photon->pos();
    nrpFound = doQuery(&pos);

    if ( nrpFound > 3 ) {
        // Construct irradiance estimate
        double maxDistance = distances[0];

        for ( int i = 0; i < nrpFound; i++ ) {
            if ( photon->Normal().dotProduct(photons[i]->dir()) > 0 ) {
                irradiance = irradiance.add(photons[i]->power());
            }
        }

        // Now we have incoming radiance integrated over area estimate,
        // so we convert it to irradiance, maxDistance is already squared
        // An extra factor PI is added, that accounts for Albedo -> diffuse brdf...
        double factor = (1.0 / (static_cast<double>(M_PI) * static_cast<double>(M_PI) * maxDistance * static_cast<double>(totalPaths)));
        irradiance = irradiance.multiply(factor);
    }

    photon->SetIrradiance(irradiance);
}

void
PhotonMap::precomputeIrradiance() {
    java::System::err.printf("PhotonMap::precomputeIrradiance\n");
    if ( irradiancePrecomputationEnabled && !irradianceComputed ) {
        class IrradianceVisitor {
          private:
            PhotonMap &map;
          public:
            explicit IrradianceVisitor(PhotonMap &inMap): map(inMap) {}
            void visit(IrrPhoton &photon) { map.photonPrecomputeIrradiance(nullptr, &photon); }
        } visitor(*this);
        kdtree->iterateIrradiance(visitor);
        irradianceComputed = true;
    }
}

bool
PhotonMap::irradianceReconstruct(
    RpkRayHit *hit,
    const Vector3Dd &/*outDir*/,
    const ColorRgb &diffuseAlbedo,
    ColorRgb *result)
{
    if ( !irradianceComputed ) {
        precomputeIrradiance();
    }

    Vector3Dd normal = hit->getNormal();
    Vector3Dd position = hit->getPoint();
    const IrrPhoton *photon = DoIrradianceQuery(&position, &normal);
    hit->setNormal(&normal);

    if ( photon ) {
        *result = ColorRgb(
            photon->irradiance.getR() * diffuseAlbedo.getR(),
            photon->irradiance.getG() * diffuseAlbedo.getG(),
            photon->irradiance.getB() * diffuseAlbedo.getB());
        return true;
    } else {
        // No appropriate photon found
        return false;
    }
}

ColorRgb
PhotonMap::reconstruct(
    RpkRayHit *hit,
    Vector3Dd &outDir,
    const PhongMaterial *bsdf,
    const PhongMaterial *inBsdf,
    const PhongMaterial *outBsdf,
    double epsilon)
{
    // Find the nearest photons
    double resultR = 0.0;
    double resultG = 0.0;
    double resultB = 0.0;
    ColorRgb diffuseAlbedo(0.0, 0.0, 0.0);
    ColorRgb glossyAlbedo(0.0, 0.0, 0.0);

    bool shadingPointOk = false;
    SurfaceShadingPoint shadingPoint = hit->shadingPoint(&shadingPointOk, epsilon);
    if ( bsdf != nullptr && shadingPointOk ) {
        diffuseAlbedo = bsdf->scatteredPower(ScatteringComponent::REFLECTION_DIFFUSE, nullptr);
        // -- TODO Irradiance pre-computation for diffuse transmission
        glossyAlbedo = bsdf->scatteredPower(ScatteringComponent::TRANSMISSION_DIFFUSE | ScatteringComponent::SCATTERING_GLOSSY, nullptr);
    }

    checkNBalance();

    if ( glossyAlbedo.average() < epsilon ) {
        if ( diffuseAlbedo.average() < epsilon ) {
            return ColorRgb(resultR, resultG, resultB); // No reflectance
        } else {
            if ( irradiancePrecomputationEnabled ) {
                ColorRgb irradianceResult(0.0, 0.0, 0.0);
                if ( irradianceReconstruct(hit, outDir, diffuseAlbedo, &irradianceResult) ) {
                    return irradianceResult;
                } else {
                    // No appropriate irradiance photon -> do normal reconstruction
                }
            }
        }
    }

    // Normal reconstruct...

    // Locate nearest photons using a max radius limit
    Vector3Dd position = hit->getPoint();
    nrpFound = doQuery(&position);

    if ( nrpFound < 3 ) {
        return ColorRgb(resultR, resultG, resultB);
    }

    // Construct radiance estimate
    double maxDistance = distances[0];

    for ( int i = 0; i < nrpFound; i++ ) {
        Vector3Dd dir = photons[i]->dir();

        ColorRgb eval(0.0, 0.0, 0.0);
        if ( bsdf == nullptr || !shadingPointOk ) {
            eval = ColorRgb(0.0, 0.0, 0.0);
        } else {
            eval = bsdf->scatteringEvaluate(
                shadingPoint, inBsdf, outBsdf, outDir, dir, ScatteringComponent::SCATTERING_DIFFUSE | ScatteringComponent::SCATTERING_GLOSSY);
        }
        const ColorRgb power = photons[i]->power();
        const double colR = eval.getR() * power.getR();
        const double colG = eval.getG() * power.getG();
        const double colB = eval.getB() * power.getB();
        resultR = resultR + colR;
        resultG = resultG + colG;
        resultB = resultB + colB;
    }

    // Now we have a radiance integrated over area estimate,
    // so we convert it to radiance, maxDistance is already squared

    double factor = 1.0 / (static_cast<double>(M_PI) * maxDistance * static_cast<double>(totalPaths));

    return ColorRgb(resultR * factor, resultG * factor, resultB * factor);
}

double
PhotonMap::getCurrentDensity(RpkRayHit &hit, int requestedPhotons) {
    // Find the nearest photons
    if ( requestedPhotons == 0 ) {
        requestedPhotons = *estimateNrp;
    }

    if ( requestedPhotons == 0 ) {
        return 0.0;
    }

    Vector3Dd position = hit.getPoint();
    nrpFound = doQuery(&position, requestedPhotons, static_cast<double>(GetMaxR2()));

    if ( nrpFound < 3 ) {
        return 0.0;
    }

    // Construct density estimate
    double maxDistance = distances[0]; // Only valid since max heap is used in kdtree

    computeCosines(hit.getGeometricNormal()); // Shading normal?

    if ( nrpCosinePos <= 3 ) {
        return 0.0;
    }

    return static_cast<double>(nrpCosinePos / (M_PI * maxDistance));
}

/**
Return a color coded density of the photon map
*/
ColorRgb
PhotonMap::getDensityColor(RpkRayHit &hit) {
    double density = getCurrentDensity(hit, 0);

    return PhotonMap::getFalseColor(density, photonMapState);
}

double
PhotonMap::sample(
    Vector3Dd position,
    double *r,
    double *s,
    const CoordinateSystem *coord,
    int flag,
    double epsilon,
    double n)
{
    // -- Epsilon in as a function of scene/camera measure ??
    if ( !Numeric::vectorsEqual(sampleLastPos, position, 0.0001) ) {
        // Need a new grid

        grid->init();

        // Find the nearest photons
        nrpFound = doQuery(&position, sampleNrp, KDTree<Photon>::KD_MAX_RADIUS, NO_IMPSAMP_PHOTON);

        double pr;
        double ps;

        for ( int i = 0; i < nrpFound; i++ ) {
            // Section [ARVO1995b].2: each photon direction is re-parameterized
            // in a local spherical frame before building the 2D sampling grid.
            photons[i]->findRS(&pr, &ps, coord, flag, n, epsilon);

            const ColorRgb color = photons[i]->power();

            grid->add(pr, ps, color.average() / static_cast<double>(nrPhotons));
        }

        grid->EnsureNonZeroEntries();
        sampleLastPos = position; // Caching
    }

    // Sample
    double probabilityDensityFunction;
    grid->sample(r, s, &probabilityDensityFunction, epsilon);

    return probabilityDensityFunction;
}

#endif
