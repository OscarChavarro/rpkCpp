/**
The real importance map storage
*/

#ifndef __IMPORTANCE_MAP__
#define __IMPORTANCE_MAP__

#ifdef RAYTRACING_ENABLED

#include "vsdk/toolkit/raycasting/photonMap/PhotonMap.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"

class ImportanceMap: public PhotonMap {
  private:
    double m_maxImp;
    double m_avgImp;
    double m_totalMaxDistance;
    int m_preReconPhotons;
    double *m_impScalePtr;

  protected:
    void
    ComputeAllRequiredDensities(
        const CameraRaySampler *camera,
        Vector3Dd &pos,
        const Vector3Dd &normal,
        double *imp,
        double *pot,
        double *diff);

  public:
    // Constructor: always use irradiance per computation
    ImportanceMap(PhotonMapState &photonMapState, int *estimate_nrp, double *impScalePtr);

    // Override some photon map functions
    bool addPhoton(Photon &photon, Vector3Dd normal, short flags) override;

    void photonPrecomputeIrradiance(const CameraRaySampler *camera, IrrPhoton *photon) override;
    void precomputeIrradiance() override;

    // New functions
    double reconstructImportance(Vector3Dd, const Vector3Dd &normal) const;
    double getImpReqDensity(const CameraRaySampler *camera, const Vector3Dd &pos, const Vector3Dd &normal) const;
    double getRequiredDensity(const CameraRaySampler *camera, Vector3Dd pos, Vector3Dd normal);
};

inline
ImportanceMap::ImportanceMap(PhotonMapState &photonMapState, int *estimate_nrp, double *impScalePtr) : PhotonMap(photonMapState, estimate_nrp, true), m_maxImp(), m_avgImp(), m_totalMaxDistance(), m_preReconPhotons() {
    m_impScalePtr = impScalePtr;
}

#endif

#endif
