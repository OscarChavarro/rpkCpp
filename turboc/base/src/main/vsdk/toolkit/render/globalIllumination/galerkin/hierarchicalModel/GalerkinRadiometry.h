#ifndef __GALERKIN_RADIOMETRY__
#define __GALERKIN_RADIOMETRY__

#include "vsdk/toolkit/common/color/ColorRgb.h"

class GalerkinFaceTable;

/**
The radiometric summary of the faces of a solve that the solver takes as
reference: the total area of the faces, the maximum self-emitted radiance and
power of a face (the references of the refinement thresholds), and an
estimate of the average radiance of the scene (the initial and ambient
radiance). An input given by the host, either its own summary of the scene or
the one of fromFaces.

Value: immutable.
*/
class GalerkinRadiometry {
  private:
    double totalArea;
    ColorRgb maxSelfEmittedRadiance;
    ColorRgb maxSelfEmittedPower;
    ColorRgb estimatedAverageRadiance;

  public:
    /** The summary of no faces: all values zero */
    GalerkinRadiometry();
    GalerkinRadiometry(
        double inTotalArea,
        const ColorRgb &inMaxSelfEmittedRadiance,
        const ColorRgb &inMaxSelfEmittedPower,
        const ColorRgb &inEstimatedAverageRadiance);

    /**
    The summary of the faces of the table in a closed scene of diffuse faces
    without background radiation. The average radiance is estimated as the
    emitted power spread over the whole area, divided by the average
    absorption: (sum A Ed / (pi sum A)) / (1 - sum A rho / sum A), per channel
    */
    static GalerkinRadiometry fromFaces(const GalerkinFaceTable &faces);

    double getTotalArea() const;
    const ColorRgb &getMaxSelfEmittedRadiance() const;
    const ColorRgb &getMaxSelfEmittedPower() const;
    const ColorRgb &getEstimatedAverageRadiance() const;
};

#endif
