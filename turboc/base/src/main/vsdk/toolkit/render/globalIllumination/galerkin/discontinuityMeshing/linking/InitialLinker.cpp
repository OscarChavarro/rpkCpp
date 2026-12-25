#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/linking/InitialLinker.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/transport/TriangleFormFactor.h"

void
InitialLinker::linkReceiver(
    PatchMesh *receiverRef,
    const ArrayList<PatchMesh *> *meshesRef,
    const CubatureRule &receiverRule,
    const CubatureRule &sourceRule,
    const VisibilityClassifier &classifier,
    const GalerkinVisibilityQuery *visibilityQueryRef,
    WorkerScratch *scratchRef,
    double epsilon)
{
    for ( int s = 0; s < meshesRef->size(); s++ ) {
        /// BORROW: element of `meshesRef`; valid in this function; never deleted here.
        PatchMesh *sourceRef = meshesRef->get(s);
        if ( sourceRef == receiverRef || !receiverRef->getFace().facing(sourceRef->getFace()) ) {
            continue;
        }
        for ( int i = 0; i < receiverRef->getNumberOfRoots(); i++ ) {
            for ( int j = 0; j < sourceRef->getNumberOfRoots(); j++ ) {
                /// OWN: handed to list `links`.
                TriangleLink *link = TriangleFormFactor::createLink(
                    receiverRef->getRoot(i),
                    sourceRef->getRoot(j),
                    receiverRule,
                    sourceRule,
                    classifier,
                    visibilityQueryRef,
                    scratchRef,
                    epsilon);
                if ( link != NULL ) {
                    receiverRef->getRoot(i)->addLink(link);
                }
            }
        }
    }
}
