#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/clustering/ClusterRelinkResult.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/hierarchy/TriangleElement.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/linking/TriangleLink.h"

ClusterRelinkResult::ClusterRelinkResult(): clusters(), triangles(), kept(nullptr) {}
ClusterRelinkResult::~ClusterRelinkResult() {
    for ( int i = 0; i < triangles.size(); i++ ) delete triangles.get(i);
}
void ClusterRelinkResult::addCluster(const ClusterLink &link) { clusters.add(link); }
void ClusterRelinkResult::addTriangle(TriangleLink *link) { triangles.add(link); }
void ClusterRelinkResult::keep(const ClusterLink *link) { kept = link; }
void ClusterRelinkResult::mergeInto(java::ArrayList<ClusterLink> *output) {
    if ( kept != nullptr ) output->add(*kept);
    for ( int i = 0; i < clusters.size(); i++ ) output->add(clusters.get(i));
    for ( int i = 0; i < triangles.size(); i++ ) {
        TriangleLink *link = triangles.get(i);
        link->getReceiver()->addLink(link);
    }
    triangles.clear();
}
