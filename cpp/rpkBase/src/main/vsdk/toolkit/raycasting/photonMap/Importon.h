#ifndef __IMPORTON__
#define __IMPORTON__

#include "vsdk/toolkit/raycasting/photonMap/IrrPhoton.h"

// Importon: identical to IrrPhoton, but with some extra functions
class Importon : public IrrPhoton {
  public:
    inline void
    SetAll(double imp, double /*pot*/, double /*foot*/);

    inline void
    PSetAll(double imp, double /*pot*/, double /*foot*/);

    Importon(
        Vector3Dd pos,
        double importance,
        double potential,
        double footprint,
        const Vector3Dd &dir);

    inline double
    Importance() const;

    inline double
    PImportance() const;
};

inline void
Importon::SetAll(double imp, double /*pot*/, double /*foot*/) {
    // Abuse photonPower for importance estimates.
    // -- AT LEAST 3 COLOR components needed!  Watch out with compact photon repr.
    photonPower = ColorRgb(imp, imp, imp);
}

inline void
Importon::PSetAll(double imp, double /*pot*/, double /*foot*/) {
    // Abuse photonPower for importance estimates.
    // -- AT LEAST 3 COLOR components needed!  Watch out with compact photon repr.
    irradiance = ColorRgb(imp, imp, imp);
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
    return static_cast<double>(photonPower.getR());
}

inline double
Importon::PImportance() const {
    return static_cast<double>(irradiance.getR());
}

#endif
