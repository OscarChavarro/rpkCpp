#ifndef Phngm
#define Phngm

#include "vsdk/toolkit/material/PhongBidirectionalTransmittanceDistributionFunction.h"
#include "vsdk/toolkit/material/ShadingContext.h"

/**
Emittance Distribution Functions: the self-emitted radiance
distribution of light sources
*/
class PhongEmitDistFunc {
  private:
    ColorRgb Kd;
    ColorRgb kd;
    ColorRgb Ks;
    double Ns;

    bool isSpecular() const;

  public:
    explicit PhongEmitDistFunc(const ColorRgb *KdParameter, const ColorRgb *KsParameter, double NsParameter);
    virtual ~PhongEmitDistFunc();

    const ColorRgb &getKd() const;
    const ColorRgb &getKs() const;
    double getNs() const;

    static bool edfIsTextured();

    static bool
    edfShadingFrame(
        const ShadingContext &context,
        const Vector3Dd *X,
        const Vector3Dd *Y,
        const Vector3Dd *Z);

    ColorRgb phongEmittance(const ShadingContext *context, char flags) const;

    ColorRgb
    phongEdfEval(
        const ShadingContext *context,
        const Vector3Dd *out,
        char flags,
        double *probabilityDensityFunction) const;

    Vector3Dd
    phongEdfSample(
        const ShadingContext *context,
        char flags,
        double xi1,
        double xi2,
        ColorRgb *selfEmittedRadiance,
        double *probabilityDensityFunction) const;
};

inline const ColorRgb &
PhongEmitDistFunc::getKd() const {
    return Kd;
}

inline const ColorRgb &
PhongEmitDistFunc::getKs() const {
    return Ks;
}

inline double
PhongEmitDistFunc::getNs() const {
    return Ns;
}

#endif
