#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterRelinkResult.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/TriangleElement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/linking/TriangleLink.h"

ClusterRelinkResult::ClusterRelinkResult(): clusters(), triangles(), keptRef(NULL) {}
ClusterRelinkResult::~ClusterRelinkResult() {
    for ( int i = 0; i < triangles.size(); i++ ) delete triangles.get(i);
}
void ClusterRelinkResult::addCluster(const ClusterLink &link) { clusters.add(link); }
void ClusterRelinkResult::addTriangle(TriangleLink *link) { triangles.add(link); }
void ClusterRelinkResult::keep(const ClusterLink *linkRef) { keptRef = linkRef; }
void ClusterRelinkResult::mergeInto(ArrayList<ClusterLink> *outputRef) {
    if ( keptRef != NULL ) outputRef->add(*keptRef);
    int i;
    for ( i = 0; i < clusters.size(); i++ ) outputRef->add(clusters.get(i));
    for ( i = 0; i < triangles.size(); i++ ) {
        /// BORROW: element of `triangles`; valid in this function; never deleted here.
        TriangleLink *linkRef = triangles.get(i);
        linkRef->getReceiver()->addLink(linkRef);
    }
    triangles.clear();
}
