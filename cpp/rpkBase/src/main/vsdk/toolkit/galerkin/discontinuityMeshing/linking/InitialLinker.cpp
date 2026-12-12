#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/linking/InitialLinker.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/transport/TriangleFormFactor.h"

void
InitialLinker::linkReceiver(
    PatchMesh *receiver,
    const java::ArrayList<PatchMesh *> *meshes,
    const CubatureRule &receiverRule,
    const CubatureRule &sourceRule,
    const VisibilityClassifier &classifier,
    const SceneQuery *sceneQuery,
    WorkerScratch *scratch,
    double epsilon)
{
    for ( int s = 0; s < meshes->size(); s++ ) {
        PatchMesh *source = meshes->get(s);
        if ( source == receiver || !receiver->getPatch()->facing(source->getPatch()) ) {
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
                    sceneQuery,
                    scratch,
                    epsilon);
                if ( link != nullptr ) {
                    receiver->getRoot(i)->addLink(link);
                }
            }
        }
    }
}
