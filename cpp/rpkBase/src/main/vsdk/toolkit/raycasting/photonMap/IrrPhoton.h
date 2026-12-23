#ifndef __IRR_PHOTON__
#define __IRR_PHOTON__

#include "vsdk/toolkit/raycasting/photonMap/PhotonClass.h"
// IrrPhoton: photon with extra irradiance info
class IrrPhoton : public Photon {
  public:
    Vector3Dd normal;
    ColorRgb irradiance;

    inline Vector3Dd Normal() const;

    inline void setNormal(const Vector3Dd &inNormal);

    inline void SetIrradiance(const ColorRgb &irr);

    inline void
    copy(const Photon &photon);
};

inline Vector3Dd
IrrPhoton::Normal() const {
    return normal;
}

inline void
IrrPhoton::setNormal(const Vector3Dd &inNormal) {
    normal = inNormal;
}

inline void
IrrPhoton::SetIrradiance(const ColorRgb &irr) {
    irradiance = irr;
}

inline void
IrrPhoton::copy(const Photon &photon) {
    position = photon.pos();
    photonPower = photon.power();
    photonDirection = photon.dir();
}

#endif
