#ifndef __IRR_PHOTON__
#define __IRR_PHOTON__

#include "vsdk/toolkit/raycasting/photonMap/PhotonClass.h"
// IrrPhoton: photon with extra irradiance info
class IrrPhoton : public Photon {
  public:
    Vector3Dd m_normal;
    ColorRgb m_irradiance;

    inline Vector3Dd Normal() const;

    inline void setNormal(const Vector3Dd &normal);

    inline void SetIrradiance(const ColorRgb &irr);

    inline void
    copy(const Photon &photon);
};

inline Vector3Dd
IrrPhoton::Normal() const {
    return m_normal;
}

inline void
IrrPhoton::setNormal(const Vector3Dd &normal) {
    m_normal = normal;
}

inline void
IrrPhoton::SetIrradiance(const ColorRgb &irr) {
    m_irradiance = irr;
}

inline void
IrrPhoton::copy(const Photon &photon) {
    m_pos = photon.pos();
    m_power = photon.power();
    m_dir = photon.dir();
}

#endif
