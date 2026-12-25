#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterLink.h"

ClusterLink::ClusterLink(): pair(), transport() {}
ClusterLink::ClusterLink(const ClusterPair &inPair, const GalerkinVisibilityQuery *visibilityQueryRef, WorkerScratch *scratchRef, double epsilon):
    pair(inPair), transport()
{
    transport.evaluate(pair, visibilityQueryRef, scratchRef, epsilon);
}
const ClusterPair &ClusterLink::getPair() const { return pair; }
const ClusterTransport &ClusterLink::getTransport() const { return transport; }
