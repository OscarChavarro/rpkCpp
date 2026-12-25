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
  private:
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

  public:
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

    const Vector3Dd &getInDirT() const { return inDirT; }
    void setInDirT(const Vector3Dd &value) { inDirT = value; }
    const Vector3Dd &getInDirF() const { return inDirF; }
    void setInDirF(const Vector3Dd &value) { inDirF = value; }
    const Vector3Dd &getNormal() const { return normal; }
    void setNormal(const Vector3Dd &value) { normal = value; }
    double getGeometricFactor() const { return geometricFactor; }
    void setGeometricFactor(double value) { geometricFactor = value; }
    double getPdfFromPrev() const { return pdfFromPrev; }
    void setPdfFromPrev(double value) { pdfFromPrev = value; }
    double getPdfFromNext() const { return pdfFromNext; }
    void setPdfFromNext(double value) { pdfFromNext = value; }
    double getRrPdfFromNext() const { return rrPdfFromNext; }
    void setRrPdfFromNext(double value) { rrPdfFromNext = value; }
    double getAccmlRssnRlttFctrs() const { return accmlRssnRlttFctrs; }
    void setAccmlRssnRlttFctrs(double value) { accmlRssnRlttFctrs = value; }
    const ColorRgb &getBsdfEval() const { return bsdfEval; }
    void setBsdfEval(const ColorRgb &value) { bsdfEval = value; }
    int getUsedComponents() const { return usedComponents; }
    void setUsedComponents(int value) { usedComponents = value; }
    int getAccUsedComponents() const { return accUsedComponents; }
    void setAccUsedComponents(int value) { accUsedComponents = value; }
    PathRayType getRayType() const { return rayType; }
    void setRayType(PathRayType value) { rayType = value; }
    int getDepth() const { return depth; }
    void setDepth(int value) { depth = value; }
};

#endif
