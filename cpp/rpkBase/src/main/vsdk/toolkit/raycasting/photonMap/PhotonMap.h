#ifndef __PHOTON_MAP__
#define __PHOTON_MAP__

#include "java/lang/Double.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "java/io/PrintStream.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/CoordinateSystem.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/material/PhongMaterial.h"
#include "vsdk/toolkit/environment/geometry/elements/RpkRayHit.h"
#include "vsdk/toolkit/raycasting/photonMap/PhotonClass.h"
#include "vsdk/toolkit/raycasting/photonMap/PhotonKDTree.h"
#include "vsdk/toolkit/raycasting/photonMap/PhotonMapState.h"
#include "vsdk/toolkit/raycasting/photonMap/SampleGrid2D.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"

class PhotonMap {
  private:
    static double getFalseMonochrome(double val, const PhotonMapState &photonMapState);
    static double computeAcceptProb(
        double currentD,
        double requiredD,
        const PhotonMapState &photonMapState);

  protected:
    PhotonMapState &photonMapState;
    bool balanced;
    bool balancingEnabled;

    bool irradiancePrecomputationEnabled;
    bool irradianceComputed;

    // kdtree storage

    int *estimateNrp; // Points to GUI changeable value (comfort)
    int sampleNrp;
    int nrPhotons;
    int totalPhotons;
    long totalPaths; // Number of traced paths, not number of photons!!
    // Stored flux value still has to be divided by the total number of paths.

    PhotonKDTree *kdtree;

    // A grid is permanently allocated for importance sampling
    SampleGrid2D *grid;
    Vector3Dd sampleLastPos;

    // Space to hold the photons and distances for queries

    int nrpFound; // Number of photons in the array
    int nrpCosinePos; /* Number of photons in the array that have
			direction * normal > 0, where normal is
			the supplied reconstruction normal. */

    Photon **photons;
    double *distances;
    double *cosines; // photon dir * reconstruction normal
    bool cosinesOk; // indicates if cosines are computed

    // nearest photon queries must use these functions!
    int
    doQuery(
        Vector3Dd *position,
        int numberOfPhotons,
        double maximumRadius,
        short excludeFlags = 0);

    int doQuery(Vector3Dd *pos);

    IrrPhoton *
    DoIrradianceQuery(Vector3Dd *position, const Vector3Dd *normal, double maxR2 = java::Double::MAX_VALUE);

    // Compute cosines of photons with a supplied normal
    void computeCosines(Vector3Dd normal);

    // Add a photon taking possible irrPhoton into account
    void doAddPhoton(Photon &photon, Vector3Dd normal, short flags);

  public:
    static bool
    zeroAlbedo(const PhongMaterial *bsdf, RpkRayHit *hit, int flags, double epsilon);

    // Convert a value val given a maximum into some nice color
    static ColorRgb getFalseColor(double val, const PhotonMapState &photonMapState);

    explicit PhotonMap(PhotonMapState &photonMapState, int *estimate_nrp, bool doPrecomputeIrradiance = false);
    virtual ~PhotonMap();

    void setTotalPaths(long inTotalPaths);

    virtual bool addPhoton(Photon &photon, Vector3Dd normal, short flags);

    bool DC_AddPhoton(Photon &photon, RpkRayHit &hit,
                      double requiredD, short flags = 0);

    void redistribute(const Photon &photon) const;

    // Get a maximum radius^2 for locating the nearest photons
    virtual double GetMaxR2();

    // Precompute irradiance
    virtual void precomputeIrradiance();

    // For 1 specific photon
    virtual void photonPrecomputeIrradiance(const CameraRaySampler *camera, IrrPhoton *photon);

    // reconstruct
    virtual ColorRgb reconstruct(RpkRayHit *hit, Vector3Dd &outDir,
                                 const PhongMaterial *bsdf, const PhongMaterial *inBsdf, const PhongMaterial *outBsdf, double epsilon);

    bool
    irradianceReconstruct(
        RpkRayHit *hit,
        const Vector3Dd &outDir,
        const ColorRgb &diffuseAlbedo,
        ColorRgb *result);

    virtual double getCurrentDensity(RpkRayHit &hit, int nrPhotons);

    // Return a color coded density of the photonmap
    virtual ColorRgb getDensityColor(RpkRayHit &hit);

    // Sample values: Random values r,s are transformed into new
    // random values so that importance sampling using the photon
    // map is incorporated

    // IN: r,s in [0,1[
    //     coord: coordinate system that determines angles
    //     flags: component that will be sampled (GR or DR !!)
    //     n: phong exponent for GR

    // OUT: r,s are changed for importance sampling, probabilityDensityFunction is returned
    double
    sample(Vector3Dd position, double *r, double *s, const CoordinateSystem *coord, int flag, double epsilon, double n = 1);

    // The map as reconstruct reads it, also for the GPU (cpp/rpkVulkan)

    /** Balances the kd-tree and precomputes the irradiance, as the first reconstruct does */
    void prepareReconstruction();
    /// BORROW: result: attribute `kdtree`; valid while this map lives; never deleted by the caller.
    const PhotonKDTree *getKdtree() const;
    bool isIrradiancePrecomputationEnabled() const;
    /** The number of photons of a radiance estimate */
    int getReconstructionPhotons() const;
    long getTotalPaths() const;

    // Utility functions

    void printStats(java::PrintStream *stream) const;

    void getStats(char *p, int n) const;

    void Balance();

    void checkNBalance();

    void doBalancing(bool state);
};

inline int
PhotonMap::doQuery(
    Vector3Dd *position,
    int numberOfPhotons,
    double maximumRadius,
    short excludeFlags) {
    cosinesOk = false;
    return kdtree->query(
        *position,
        numberOfPhotons,
        photons,
        distances,
        maximumRadius,
        excludeFlags);
}

inline int
PhotonMap::doQuery(Vector3Dd *pos) {
    cosinesOk = false;
    return kdtree->query(*pos, *estimateNrp /*pmapstate.reconPhotons*/,
                           photons, distances, static_cast<double>(GetMaxR2()));
}

inline IrrPhoton *
PhotonMap::DoIrradianceQuery(Vector3Dd *position, const Vector3Dd *normal, double maxR2) {
    return kdtree->normalPhotonQuery(position, normal, 0.8, maxR2);
}

inline void
PhotonMap::setTotalPaths(long inTotalPaths) {
    totalPaths = inTotalPaths;
}

inline void
PhotonMap::Balance() {
    kdtree->balance();
}

inline void
PhotonMap::checkNBalance() {
    if ((!balanced) && (balancingEnabled || irradiancePrecomputationEnabled) ) {
        Balance();
    }
}

inline void
PhotonMap::prepareReconstruction() {
    checkNBalance();
    if ( irradiancePrecomputationEnabled && !irradianceComputed ) {
        precomputeIrradiance();
    }
}

inline const PhotonKDTree *
PhotonMap::getKdtree() const {
    return kdtree;
}

inline bool
PhotonMap::isIrradiancePrecomputationEnabled() const {
    return irradiancePrecomputationEnabled;
}

inline int
PhotonMap::getReconstructionPhotons() const {
    return *estimateNrp;
}

inline long
PhotonMap::getTotalPaths() const {
    return totalPaths;
}

inline void
PhotonMap::doBalancing(bool state) {
    balancingEnabled = state;
}

#endif
