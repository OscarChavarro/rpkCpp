#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterRelinkResult.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/TriangleElement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/linking/TriangleLink.h"

ClusterRelinkResult::ClusterRelinkResult(): clusters(), triangles(), kept(NULL) {}
ClusterRelinkResult::~ClusterRelinkResult() {
    for ( int i = 0; i < triangles.size(); i++ ) delete triangles.get(i);
}
void ClusterRelinkResult::addCluster(const ClusterLink &link) { clusters.add(link); }
void ClusterRelinkResult::addTriangle(TriangleLink *link) { triangles.add(link); }
void ClusterRelinkResult::keep(const ClusterLink *link) { kept = link; }
void ClusterRelinkResult::mergeInto(ArrayList<ClusterLink> *output) {
    if ( kept != NULL ) output->add(*kept);
    int i;
    for ( i = 0; i < clusters.size(); i++ ) output->add(clusters.get(i));
    for ( i = 0; i < triangles.size(); i++ ) {
        TriangleLink *link = triangles.get(i);
        link->getReceiver()->addLink(link);
    }
    triangles.clear();
}
