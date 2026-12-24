/**
Definition of the light list class
this class can be used for sampling lights
*/

#ifndef __LIGHT_LIST__
#define __LIGHT_LIST__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/render/sampling/WeightedChoice.h"
#include "vsdk/toolkit/environment/geometry/elements/Patch.h"

class LightList final {
  private:
    // Lights in insertion order (the order in which they are sampled). The
    // virtual ones are there only when they are included.
    java::ArrayList<Patch *> lights;

    WeightedChoice flux; // By emitted flux (L * A * PI)
    WeightedChoice importance; // By importance at lastPoint
    bool includeVirtual;
    Vector3Dd lastPoint;
    Vector3Dd lastNormal;

    Patch *sampleFrom(const WeightedChoice &choice, double *x1, double *pdf) const;

    void computeLightImportance(const Vector3Dd *point, const Vector3Dd *normal, double epsilon);

    static double
    computeOneLightImportance(
        const Patch *light,
        const Vector3Dd *point,
        const Vector3Dd *normal,
        double emittedFlux);

    // Specialisations by patch type (normal or virtual) of ComputeOneLightImportance
    static double
    computeOneLightImportanceVirtual(
        const Patch *light,
        const Vector3Dd *,
        const Vector3Dd *,
        double);

    static double
    computeOneLightImportanceReal(
        const Patch *light,
        const Vector3Dd *point,
        const Vector3Dd *normal,
        double emittedFlux);

    // specialisations by patch type (normal or virtual) of EvalPDF
    double evalPdfVirtual(const Patch *light, const Vector3Dd *) const;

    double evalPdfReal(const Patch *light, const Vector3Dd *) const;

    // Not copyable: declared, not defined
    LightList(const LightList &);
    LightList &operator=(const LightList &);

  public:
    // Iteration over lights, not multi-thread!

    // Discrete sampling of light sources

    // A getPatchList must be supplied for building a light list.
    // Non emitting patches (edf == nullptr) are NOT put in the list.
    explicit LightList(const java::ArrayList<Patch *> *list, bool includeVirtualPatches = false);

    ~LightList();

    long size() const;
    Patch *lightAt(long index) const;

    // Normal sampling : uniform over emitted power
    Patch *sample(double *x1, double *pdf);

    // Normal PDF evaluation : uniform over emitted power
    double evalPdf(const Patch *light, const Vector3Dd *point, double epsilon) const;

    // Importance sampling routines
    Patch *sampleImportant(const Vector3Dd *point, const Vector3Dd *normal, double *x1, double *pdf, double epsilon);

    double evalPdfImportant(const Patch *light, const Vector3Dd *, const Vector3Dd *litPoint, const Vector3Dd *normal, double epsilon);
};

#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/LightListIterator.h"

#endif
