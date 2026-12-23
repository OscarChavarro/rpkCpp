#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/linking/InitialLinker.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/transport/TriangleFormFactor.h"

void
InitialLinker::linkReceiver(
    PatchMesh *receiver,
    const ArrayList<PatchMesh *> *meshes,
    const CubatureRule &receiverRule,
    const CubatureRule &sourceRule,
    const VisibilityClassifier &classifier,
    const GalerkinVisibilityQuery *visibilityQuery,
    WorkerScratch *scratch,
    double epsilon)
{
    for ( int s = 0; s < meshes->size(); s++ ) {
        PatchMesh *source = meshes->get(s);
        if ( source == receiver || !receiver->getFace().facing(source->getFace()) ) {
            continue;
        }
        for ( int i = 0; i < receiver->getNumberOfRoots(); i++ ) {
            for ( int j = 0; j < source->getNumberOfRoots(); j++ ) {
                TriangleLink *link = TriangleFormFactor::createLink(
                    receiver->getRoot(i),
                    source->getRoot(j),
                    receiverRule,
                    sourceRule,
                    classifier,
                    visibilityQuery,
                    scratch,
                    epsilon);
                if ( link != NULL ) {
                    receiver->getRoot(i)->addLink(link);
                }
            }
        }
    }
}
