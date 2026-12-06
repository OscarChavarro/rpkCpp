#ifndef __PHOTON_CLASS__
#define __PHOTON_CLASS__

#include "vsdk/toolkit/common/linealAlgebra/CoordinateSystem.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/raycasting/photonMap/PhotonMapState.h"

// Non-compact photon representation
class Photon {
  protected:
    Vector3Dd m_pos;  // Position
    ColorRgb m_power;  // power represented by this photon
    //  double m_dcWeight; // Weight for density control
    Vector3Dd m_dir;  // Direction

  public:
    Photon();

    Photon(Vector3Dd pos, const ColorRgb &power, const Vector3Dd &dir);

    inline Vector3Dd
    pos() const;

    inline ColorRgb
    power() const;

    inline void
    addPower(const ColorRgb &col);

    inline Vector3Dd
    dir() const;

    const Vector3Dd &getKDPosition() const;

    // Importance sampling utility functions

    // Find the r,s values in a [0,1[^2 square corresponding to the photon
    void findRS(double *r, double *s, const CoordinateSystem *coord, int flag, double n, double epsilon) const;
};

inline
Photon::Photon() {
}

inline
Photon::Photon(Vector3Dd pos, const ColorRgb &power, const Vector3Dd &dir) : m_pos(pos), m_power(power), m_dir(dir) {
}

inline Vector3Dd
Photon::pos() const {
    return m_pos;
}

inline ColorRgb
Photon::power() const {
    return m_power;
}

inline void
Photon::addPower(const ColorRgb &col) {
    m_power = m_power.add(col);
}

inline Vector3Dd
Photon::dir() const {
    return m_dir;
}

inline const Vector3Dd &
Photon::getKDPosition() const {
    return m_pos;
}

#endif
