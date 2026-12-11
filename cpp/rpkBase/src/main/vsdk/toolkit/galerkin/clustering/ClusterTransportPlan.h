#ifndef __CLUSTER_TRANSPORT_PLAN__
#define __CLUSTER_TRANSPORT_PLAN__

#include "vsdk/toolkit/common/color/ColorRgb.h"

/**
What the light transport over one interaction with clusters takes from the
scratch visibility renderer, computed ahead (by a parallel Jacobi worker)
so that the transport itself, which sums into elements shared by other
interactions, is done afterwards in the serial order: the radiance a source
cluster emits towards the receiver and, for a receiver cluster seen from
outside, the area of a sample of its virtual screen and the samples each of
its visible top-level elements covers. Those counts are a range of a sample
pool of the worker (an ArrayList<ElementSamples>), given by its first index
and length, so that planning allocates no memory per interaction. A part that
was not computed ahead is computed by the transport itself.
*/
class ClusterTransportPlan final {
  private:
    bool sourceRadianceKnown;
    ColorRgb sourceRadiance;
    bool receiverSamplesKnown;
    double pixelArea;
    int pool;
    long int firstSample;
    long int numberOfSamples;

  public:
    ClusterTransportPlan();

    bool hasSourceRadiance() const;
    ColorRgb getSourceRadiance() const;

    void
    setSourceRadiance(ColorRgb radiance);

    bool hasReceiverSamples() const;
    double getPixelArea() const;
    int getPool() const;
    long int getFirstSample() const;
    long int getNumberOfSamples() const;

    void
    setReceiverSamples(double inPixelArea, int inPool, long int inFirstSample, long int inNumberOfSamples);
};

inline
ClusterTransportPlan::ClusterTransportPlan() : sourceRadianceKnown(false), sourceRadiance(0.0, 0.0, 0.0), receiverSamplesKnown(false), pixelArea(0.0), pool(-1), firstSample(0), numberOfSamples(0) {
}

inline bool
ClusterTransportPlan::hasSourceRadiance() const {
    return sourceRadianceKnown;
}

inline ColorRgb
ClusterTransportPlan::getSourceRadiance() const {
    return sourceRadiance;
}

inline void
ClusterTransportPlan::setSourceRadiance(ColorRgb radiance) {
    sourceRadianceKnown = true;
    sourceRadiance = radiance;
}

inline bool
ClusterTransportPlan::hasReceiverSamples() const {
    return receiverSamplesKnown;
}

inline double
ClusterTransportPlan::getPixelArea() const {
    return pixelArea;
}

inline int
ClusterTransportPlan::getPool() const {
    return pool;
}

inline long int
ClusterTransportPlan::getFirstSample() const {
    return firstSample;
}

inline long int
ClusterTransportPlan::getNumberOfSamples() const {
    return numberOfSamples;
}

inline void
ClusterTransportPlan::setReceiverSamples(double inPixelArea, int inPool, long int inFirstSample, long int inNumberOfSamples) {
    receiverSamplesKnown = true;
    pixelArea = inPixelArea;
    pool = inPool;
    firstSample = inFirstSample;
    numberOfSamples = inNumberOfSamples;
}

#endif
