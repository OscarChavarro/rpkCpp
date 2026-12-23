#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/common/logging/LoggerFormat.h"
#include "vsdk/toolkit/raycasting/photonMap/PhotonClass.h"
#include "vsdk/toolkit/environment/material/ScatteringComponent.h"
void
Photon::findRS(
    double *r,
    double *s,
    const CoordinateSystem *coord,
    int flag, double n, double epsilon) const
{
    // Determine angles
    double phi;
    double theta;
    // Equation [ARVO1995b](6): rectangularToSphericalCoord projects onto the
    // plane orthogonal to the local Z-axis before recovering (phi, theta).
    coord->rectangularToSphericalCoord(&photonDirection, &phi, &theta, epsilon);

    // Compute r, s
    if ( flag == ScatteringComponent::REFLECTION_DIFFUSE ) {
        *s = phi / (2 * M_PI);
        double tmp = Math::cos(theta);
        *r = -tmp * tmp + 1;
    } else if ( flag == ScatteringComponent::REFLECTION_GLOSSY ) {
        *s = phi / (2 * M_PI);
        *r = Math::pow(Math::cos(theta), ((double)(n)) + 1.0);
    } else {
        Logger::reportMessage("Photon", Logger::ERROR, "Photon::findRS", LoggerFormat::format("Component %i not implemented yet", flag));
    }
}
