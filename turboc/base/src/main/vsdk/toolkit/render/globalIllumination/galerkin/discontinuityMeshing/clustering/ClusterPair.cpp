#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterPair.h"

ClusterPair::ClusterPair(): receiver(), source() {}
ClusterPair::ClusterPair(const ClusterEndpoint &inReceiver, const ClusterEndpoint &inSource):
    receiver(inReceiver), source(inSource) {}
const ClusterEndpoint &ClusterPair::getReceiver() const { return receiver; }
const ClusterEndpoint &ClusterPair::getSource() const { return source; }

void ClusterPair::appendDisjoint(const ClusterEndpoint &receiver, const ClusterEndpoint &source,
    ArrayList<ClusterPair> *outputRef)
{
    if ( receiver.getLastFace() < source.getFirstFace() || source.getLastFace() < receiver.getFirstFace() ) {
        outputRef->add(ClusterPair(receiver, source));
        return;
    }
    // Both endpoints are triangles on the same patch: phase 1 excludes them.
    if ( receiver.getTriangle() != NULL && source.getTriangle() != NULL ) return;
    if ( receiver.getCluster() != NULL ) {
        for ( int i = 0; i < receiver.getNumberOfChildren(); i++ ) {
            appendDisjoint(receiver.getChild(i), source, outputRef);
        }
    } else {
        for ( int i = 0; i < source.getNumberOfChildren(); i++ ) {
            appendDisjoint(receiver, source.getChild(i), outputRef);
        }
    }
}

void ClusterPair::buildInitial(ClusterNode *rootRef, ArrayList<ClusterPair> *outputRef) {
    outputRef->clear();
    if ( rootRef != NULL ) appendDisjoint(ClusterEndpoint(rootRef), ClusterEndpoint(rootRef), outputRef);
}
