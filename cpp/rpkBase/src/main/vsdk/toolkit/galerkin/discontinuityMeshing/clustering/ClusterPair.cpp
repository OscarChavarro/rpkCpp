#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/clustering/ClusterPair.h"

ClusterPair::ClusterPair(): receiver(), source() {}
ClusterPair::ClusterPair(const ClusterEndpoint &inReceiver, const ClusterEndpoint &inSource):
    receiver(inReceiver), source(inSource) {}
const ClusterEndpoint &ClusterPair::getReceiver() const { return receiver; }
const ClusterEndpoint &ClusterPair::getSource() const { return source; }

void ClusterPair::appendDisjoint(const ClusterEndpoint &receiver, const ClusterEndpoint &source,
    java::ArrayList<ClusterPair> *output)
{
    if ( receiver.getLastFace() < source.getFirstFace() || source.getLastFace() < receiver.getFirstFace() ) {
        output->add(ClusterPair(receiver, source));
        return;
    }
    // Both endpoints are triangles on the same patch: phase 1 excludes them.
    if ( receiver.getTriangle() != nullptr && source.getTriangle() != nullptr ) return;
    if ( receiver.getCluster() != nullptr ) {
        for ( int i = 0; i < receiver.getNumberOfChildren(); i++ ) {
            appendDisjoint(receiver.getChild(i), source, output);
        }
    } else {
        for ( int i = 0; i < source.getNumberOfChildren(); i++ ) {
            appendDisjoint(receiver, source.getChild(i), output);
        }
    }
}

void ClusterPair::buildInitial(ClusterNode *root, java::ArrayList<ClusterPair> *output) {
    output->clear();
    if ( root != nullptr ) appendDisjoint(ClusterEndpoint(root), ClusterEndpoint(root), output);
}
