#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/common/linealAlgebra/CoordinateSystem.h"

/**
Creates a coordinate system with the given UNIT direction vector as inZ-axis.
When inZ is within epsilon of the world Z-axis, world X is taken as X-axis
*/
void
CoordinateSystem::setFromZAxis(const Vector3Dd *inZRef, double epsilon) {
    zAxis = *inZRef;

    // Equation [ARVO1995b](6): [x|y] = Normalize(x - (x·y) y).
    // X is a closed-form tangent orthogonal to Z (equivalent to [worldZ|Z], up to sign).
    double zz = Math::sqrt(1.0 - inZRef->z() * inZRef->z());

    if ( zz < epsilon ) {
        xAxis = Vector3Dd(1.0, 0.0, 0.0);
    } else {
        xAxis = Vector3Dd(inZRef->y() / zz, -inZRef->x() / zz, 0.0);
    }

    // Section [ARVO1995b].2: complete a local orthonormal frame to express spherical angles.
    yAxis = zAxis.crossProduct(xAxis);
}

/**
Given a unit vector and a coordinate system, this routine computes the spherical
coordinates phi and theta of the vector with respect to the coordinate system.
epsilon is the length tolerance used to normalize the projection of C onto the
XY plane
*/
void
CoordinateSystem::rectangularToSphericalCoord(const Vector3Dd *C_REF, double *phiRef, double *thetaRef, double epsilon) const {
    double z = C_REF->dotProduct(zAxis);
    if ( z > 1.0 ) {
        z = 1.0;
    }
    // Sometimes numerical errors cause this
    if ( z < -1.0 ) {
        z = -1.0;
    }

    *thetaRef = Math::acos(z);

    Vector3Dd c;

    // Equation [ARVO1995b](6): [C|Z] = Normalize(C - (C·Z) Z).
    c = (*C_REF).add(zAxis.multiply(((double)(-z))));
    c = c.normalized(epsilon);
    double x = c.dotProduct(xAxis);
    double y = c.dotProduct(yAxis);

    if ( x > 1.0 ) {
        x = 1.0;
    }
    // Sometimes numerical errors cause this
    if ( x < -1.0 ) {
        x = -1.0;
    }
    *phiRef = Math::acos(x);
    if ( y < 0.0 ) {
        *phiRef = 2.0 * M_PI - *phiRef;
    }
}

/**
Samples the hemisphere according to a cos_theta distribution
*/
Vector3Dd
CoordinateSystem::sampleHemisphereCosTheta(double xi1, double xi2, double *probabilityDensityFunctionRef) const {
    // Section [ARVO1995b].2: map (xi1, xi2) in [0,1]^2 to angular parameters on the sphere.
    double phi = 2.0 * ((double)(M_PI)) * ((double)(xi1));
    double cos_phi = Math::cos(phi);
    double sin_phi = Math::sin(phi);
    double cos_theta = ((double)(Math::sqrt(1.0 - xi2)));
    double sin_theta = ((double)(Math::sqrt(xi2)));

    Vector3Dd dir;
    dir = xAxis.multiply(cos_phi).add(yAxis.multiply(sin_phi));
    dir = dir.multiply(sin_theta).add(zAxis.multiply(cos_theta));

    *probabilityDensityFunctionRef = cos_theta / M_PI;

    return dir;
}

/**
Samples the hemisphere according to a cos_theta ^ n distribution
*/
Vector3Dd
CoordinateSystem::sampleHemisphereCosNTheta(
    double n,
    double xi1,
    double xi2,
    double *probabilityDensityFunctionRef) const
{
    // Section [ARVO1995b].2: same square-to-sphere mapping pattern with a different radial CDF.
    double phi = 2.0 * ((double)(M_PI)) * ((double)(xi1));
    double cosPhi = Math::cos(phi);
    double sinPhi = Math::sin(phi);
    double cosTheta = ((double)(Math::pow(xi2, 1.0 / (n + 1))));
    double sinTheta = ((double)(Math::sqrt(1.0 - cosTheta * cosTheta)));

    Vector3Dd dir;
    dir = xAxis.multiply(cosPhi).add(yAxis.multiply(sinPhi));
    dir = dir.multiply(sinTheta).add(zAxis.multiply(cosTheta));
    *probabilityDensityFunctionRef = (n + 1.0) * Math::pow(((double)(cosTheta)), n) / (2.0 * M_PI);

    return dir;
}
