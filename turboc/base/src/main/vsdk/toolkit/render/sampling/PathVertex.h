#ifndef __PATH_VERTEX__
#define __PATH_VERTEX__

#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/render/sampling/PathRayType.h"

/**
What a stochastic raytracer records of each vertex of a path, whatever its
scene and its materials are: directions, geometry factor, densities and the
scattering value. A renderer extends it with its own hit and materials.

Densities are measured over the area of the surfaces, except the ones named
as direction densities, which are measured over solid angle, as a BSDF
samples them.
*/
class PathVertex {
  public:
    Vector3Dd inDirT; // Incoming direction, towards the surface
    Vector3Dd inDirF; // The same one, from the surface
    Vector3Dd normal;

    double geometricFactor; // Geometry factor from the previous vertex to this one
    double pdfFromPrev; // Density of this vertex, sampled from the previous one
    double pdfFromNext; // Density of this vertex, sampled from the next one
    double rrPdfFromNext; // Survival probability of the roulette there: the
    // length of the path in that direction is not known beforehand
    double accmlRssnRlttFctrs;

    ColorRgb bsdfEval;

    int usedComponents; // Scattering components sampled at this vertex
    int accUsedComponents; // The ones of all the previous vertices of the path

    PathRayType rayType;
    int depth; // The first vertex of a path has depth 0

    PathVertex() :
        geometricFactor(0), pdfFromPrev(0), pdfFromNext(0), rrPdfFromNext(0),
        accmlRssnRlttFctrs(0), usedComponents(0), accUsedComponents(0),
        rayType(STARTS), depth(0)
    {
    }

    /**
    Converts a direction density to an area density
    @param cosine of the angle between the direction and the normal of the
    surface it reaches
    */
    static double areaDensity(double directionDensity, double cosine, double squaredDistance)
    {
        return directionDensity * cosine / squaredDistance;
    }

    /**
    Fills the geometry factor and the density of a vertex reached from the
    previous one
    @param cosineAtPrevious,cosineHere of the angles between the direction and
    each normal
    */
    void arrive(double directionDensity, double cosineAtPrevious, double cosineHere, double squaredDistance)
    {
        geometricFactor = cosineAtPrevious * cosineHere / squaredDistance;
        pdfFromPrev = areaDensity(directionDensity, cosineHere, squaredDistance);
    }

    /**
    Area density of the previous vertex when this one samples it, from the
    density of the direction that goes back to it
    @param cosineHere of the angle between that direction and this normal
    */
    double previousAreaDensity(double directionDensity, double cosineHere) const
    {
        return directionDensity * geometricFactor / cosineHere;
    }
};

#endif
