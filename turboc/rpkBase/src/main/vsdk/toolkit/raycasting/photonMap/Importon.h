#ifndef __IMPORTON__
#define __IMPORTON__

#include "vsdk/toolkit/raycasting/photonMap/IrrPhoton.h"

// Importon: identical to IrrPhoton, but with some extra functions
class Importon : public IrrPhoton {
  public:
    void
    SetAll(double imp, double /*pot*/, double /*foot*/);

    void
    PSetAll(double imp, double /*pot*/, double /*foot*/);

    Importon(
        Vector3Dd pos,
        double importance,
        double potential,
        double footprint,
        const Vector3Dd &dir);

    double
    Importance() const;

    double
    PImportance() const;
};

inline void
Importon::SetAll(double imp, double /*pot*/, double /*foot*/) {
    // Abuse photonPower for importance estimates.
    // -- AT LEAST 3 COLOR components needed!  Watch out with compact photon repr.
    photonPower = ColorRgb(imp, 0.0, 0.0);
}

inline void
Importon::PSetAll(double imp, double /*pot*/, double /*foot*/) {
    // Abuse photonPower for importance estimates.
    // -- AT LEAST 3 COLOR components needed!  Watch out with compact photon repr.
    irradiance = ColorRgb(imp, 0.0, 0.0);
}

inline
Importon::Importon(
        Vector3Dd pos,
        double importance,
        double potential,
        double footprint,
        const Vector3Dd &dir) {
    position = pos;
    photonDirection = dir;

    SetAll(importance, potential, footprint);
}

inline double
Importon::Importance() const {
    return photonPower.getR();
}

inline double
Importon::PImportance() const {
    return irradiance.getR();
}

#endif
