#ifndef __RAY_CROSSING_QUERY__
#define __RAY_CROSSING_QUERY__

#include "java/lang/Double.h"

// Interval in the original affine ray parameterization, including its endpoints.
class RayCrossingQuery {
private:
    double minT;
    double maxT;
    double minimumChordSquared;
    // Compatibility cutoff in normalized-direction distance units.
    double minimumExteriorApproach;

public:
    RayCrossingQuery(double minT, double maxT, double minimumChordSquared = 0.0,
        double minimumExteriorApproach = Double::NEGATIVE_INFINITY);

    double getMinT() const { return minT; }
    void setMinT(double value) { minT = value; }
    double getMaxT() const { return maxT; }
    void setMaxT(double value) { maxT = value; }
    double getMinimumChordSquared() const { return minimumChordSquared; }
    void setMinimumChordSquared(double value) { minimumChordSquared = value; }
    double getMinimumExteriorApproach() const { return minimumExteriorApproach; }
    void setMinimumExteriorApproach(double value) { minimumExteriorApproach = value; }
};
#endif
