#include <cstdio>

#include "java/lang/System.h"
#include "java/lang/Thread.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/discontinuities/DiscontinuityLocator.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/geometry/SourcePolygonBuilder.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/clustering/ClusterNode.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/clustering/ClusterRefinement.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/hierarchy/TriangleSplitter.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/conforming/ConformingTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunay/DelaunayTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/RefinedTriangulator.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/reconstruction/LocalMesh.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/solver/ParallelJacobiSolver.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/transport/TriangleFormFactor.h"

ParallelJacobiSolver::PhaseTask::PhaseTask(ParallelJacobiSolver *inSolver, Phase inPhase):
    WorkerPool::Task(),
    solver(inSolver),
    phase(inPhase)
{
}

void
ParallelJacobiSolver::PhaseTask::work(int worker) {
    solver->workOnPhase(phase, worker);
}

ParallelJacobiSolver::ParallelJacobiSolver(
    const DiscontinuityMeshingConfiguration &inConfiguration,
    const java::ArrayList<PatchMesh *> *inMeshes,
    const RpkGeometry *clusteredGeometry,
    const java::ArrayList<PatchMesh *> &meshesByFace,
    const SceneQuery *inSceneQuery,
    const SceneRadiometry *radiometry,
    int firstElementId):
    configuration(inConfiguration),
    meshes(inMeshes),
    clusters(clusteredGeometry, meshesByFace),
    clusterLinks(),
    clusterRelinkResults(nullptr),
    clusterGatherHeads(nullptr),
    clusterGatherNext(nullptr),
    clusterGatherTasks(nullptr),
    clusterGatherTaskCount(0),
    sceneQuery(inSceneQuery),
    receiverRule(RECEIVER_CUBATURE_DEGREE, CubatureFamily::NON_PRODUCT),
    sourceRule(SOURCE_CUBATURE_DEGREE, CubatureFamily::NON_PRODUCT),
    numberOfThreads(inConfiguration.resolveNumberOfThreads()),
    minimumArea(radiometry->getTotalArea() * inConfiguration.getMinimumElementArea()),
    powerErrorThresholdNumerator(
        radiometry->getMaxSelfEmittedPower().maximumComponent() * inConfiguration.getLinkErrorThreshold()),
    classifier(inConfiguration.getDiscontinuities() == DiscontinuityMeshingConfiguration::EVENT_DISCONTINUITIES),
    scratch(),
    pool(nullptr),
    memoryGuard(inConfiguration.resolveMemoryLimitBytes(MemoryGuard::physicalBytes())),
    sources(),
    occluderIndex(nullptr),
    currentLevel(0),
    nextMesh(0),
    nextClusterLink(0),
    nextLocalNode(0),
    localNodeStart(nullptr),
    nextElementId(firstElementId),
    iterationNumber(0),
    refinementRounds(0),
    numberOfLinks(0),
    epsilon(0.0),
    locationSeconds(0.0),
    globalSeconds(0.0),
    localSeconds(0.0),
    localTriangles(0)
{
    for ( int w = 0; w < numberOfThreads; w++ ) {
        scratch.add(new WorkerScratch(sceneQuery));
    }
    pool = new WorkerPool(numberOfThreads);
}

void
ParallelJacobiSolver::addPair(const ClusterPair &pair, java::ArrayList<ClusterLink> *output) {
    TriangleElement *receiver = pair.getReceiver().getTriangle();
    TriangleElement *source = pair.getSource().getTriangle();
    if ( receiver != nullptr && source != nullptr ) {
        if ( receiver->getMesh() == source->getMesh()
          || !receiver->getMesh()->getPatch()->facing(source->getMesh()->getPatch()) ) return;
        TriangleLink *link = TriangleFormFactor::createLink(receiver, source, receiverRule, sourceRule,
            classifier, sceneQuery, scratch.get(0), epsilon);
        if ( link != nullptr ) receiver->addLink(link);
    } else {
        output->add(ClusterLink(pair, sceneQuery, scratch.get(0), epsilon));
    }
}

void
ParallelJacobiSolver::initialClusterLinks() {
    java::ArrayList<ClusterPair> pairs;
    ClusterPair::buildInitial(clusters.getRoot(), &pairs);
    for ( int i = 0; i < pairs.size(); i++ ) addPair(pairs.get(i), &clusterLinks);
}

void
ParallelJacobiSolver::evaluateClusterLink(int index, WorkerScratch *work) {
    const ClusterLink &link = clusterLinks.get(index);
    const ClusterRefinement::Decision decision = ClusterRefinement::decide(
        link.getPair(), link.getTransport(), minimumArea, powerErrorThresholdNumerator);
    if ( decision == ClusterRefinement::KEEP ) return;
    work->countLinkToRefine();
    const ClusterEndpoint &endpoint = decision == ClusterRefinement::SPLIT_RECEIVER
        ? link.getPair().getReceiver() : link.getPair().getSource();
    TriangleElement *element = endpoint.getTriangle();
    if ( element != nullptr && element->isLeaf() ) work->getSplitRequests()->add(element);
}

void
ParallelJacobiSolver::addRelinkedPair(const ClusterPair &pair, ClusterRelinkResult *output, WorkerScratch *work) {
    TriangleElement *receiver = pair.getReceiver().getTriangle();
    TriangleElement *source = pair.getSource().getTriangle();
    if ( receiver != nullptr && source != nullptr ) {
        if ( receiver->getMesh() == source->getMesh()
          || !receiver->getMesh()->getPatch()->facing(source->getMesh()->getPatch()) ) return;
        TriangleLink *link = TriangleFormFactor::createLink(receiver, source, receiverRule, sourceRule,
            classifier, sceneQuery, work, epsilon);
        if ( link != nullptr ) output->addTriangle(link);
    } else {
        output->addCluster(ClusterLink(pair, sceneQuery, work, epsilon));
    }
}

void
ParallelJacobiSolver::relinkClusterLink(int index, WorkerScratch *work) {
    const ClusterLink &link = clusterLinks.get(index);
    const ClusterPair &pair = link.getPair();
    ClusterRelinkResult *output = &clusterRelinkResults[index];
    const ClusterRefinement::Decision decision = ClusterRefinement::decide(
        pair, link.getTransport(), minimumArea, powerErrorThresholdNumerator);
    const ClusterEndpoint &endpoint = decision == ClusterRefinement::SPLIT_RECEIVER
        ? pair.getReceiver() : pair.getSource();
    if ( decision == ClusterRefinement::KEEP || endpoint.getNumberOfChildren() == 0 ) {
        output->keep(&link);
        return;
    }
    for ( int j = 0; j < endpoint.getNumberOfChildren(); j++ ) {
        addRelinkedPair(decision == ClusterRefinement::SPLIT_RECEIVER
            ? ClusterPair(endpoint.getChild(j), pair.getSource())
            : ClusterPair(pair.getReceiver(), endpoint.getChild(j)), output, work);
    }
}

void
ParallelJacobiSolver::relinkClusterLinks() {
    const int count = static_cast<int>(clusterLinks.size());
    clusterRelinkResults = new ClusterRelinkResult[count];
    runPhase(Phase::RELINK);
    java::ArrayList<ClusterLink> next;
    for ( int i = 0; i < count; i++ ) clusterRelinkResults[i].mergeInto(&next);
    delete[] clusterRelinkResults;
    clusterRelinkResults = nullptr;
    clusterLinks = next;
}

void
ParallelJacobiSolver::clearClusterReceived(ClusterNode *node) {
    if ( node == nullptr ) return;
    node->setReceivedRadiance(ColorRgb());
    for ( int i = 0; i < node->getNumberOfChildren(); i++ ) clearClusterReceived(node->getChild(i));
}

void
ParallelJacobiSolver::gatherClusterReceiver(int index) {
    for ( int i = clusterGatherHeads[index]; i >= 0; i = clusterGatherNext[i] ) {
        const ClusterLink &link = clusterLinks.get(i);
        const ClusterEndpoint &source = link.getPair().getSource();
        const ClusterEndpoint &receiver = link.getPair().getReceiver();
        const ColorRgb &radiance = source.getCluster() != nullptr ? source.getCluster()->getRadiance()
            : source.getTriangle()->getRadiance();
        const ColorRgb contribution = radiance.multiply(link.getTransport().getFormFactor());
        if ( receiver.getCluster() != nullptr ) {
            ClusterNode *node = receiver.getCluster();
            node->setReceivedRadiance(node->getReceivedRadiance().add(contribution));
        } else {
            TriangleElement *element = receiver.getTriangle();
            element->setReceivedRadiance(element->getReceivedRadiance().add(contribution));
            element->setClusterReceived(element->getClusterReceived().add(contribution));
        }
    }
}

void
ParallelJacobiSolver::gatherClusterLinks() {
    clearClusterReceived(clusters.getRoot());
    const int keyCount = clusters.getNumberOfClusters() + nextElementId;
    clusterGatherHeads = new int[keyCount];
    int *tails = new int[keyCount];
    clusterGatherNext = new int[clusterLinks.size()];
    clusterGatherTasks = new int[clusters.getNumberOfClusters()];
    clusterGatherTaskCount = 0;
    for ( int i = 0; i < keyCount; i++ ) clusterGatherHeads[i] = tails[i] = -1;
    for ( int i = 0; i < clusterLinks.size(); i++ ) {
        const ClusterEndpoint &receiver = clusterLinks.get(i).getPair().getReceiver();
        const int id = receiver.getCluster() != nullptr ? receiver.getCluster()->getId()
            : clusters.getNumberOfClusters() + receiver.getTriangle()->getId();
        clusterGatherNext[i] = -1;
        if ( tails[id] < 0 ) clusterGatherHeads[id] = i;
        else clusterGatherNext[tails[id]] = i;
        tails[id] = i;
    }
    delete[] tails;
    for ( int i = 0; i < clusters.getNumberOfClusters(); i++ ) {
        if ( clusterGatherHeads[i] >= 0 ) clusterGatherTasks[clusterGatherTaskCount++] = i;
    }
    runPhase(Phase::GATHER);
    delete[] clusterGatherHeads;
    delete[] clusterGatherNext;
    delete[] clusterGatherTasks;
    clusterGatherHeads = clusterGatherNext = nullptr;
    clusterGatherTasks = nullptr;
    clusterGatherTaskCount = 0;
}

ParallelJacobiSolver::~ParallelJacobiSolver() {
    // The pool threads end before the scratch they use is deleted
    delete pool;
    delete occluderIndex;
    for ( int i = 0; i < scratch.size(); i++ ) {
        delete scratch.get(i);
    }
    for ( int i = 0; i < sources.size(); i++ ) {
        delete sources.get(i);
    }
}

/**
Runs one phase over every patch, on the workers, and waits for its end
*/
void
ParallelJacobiSolver::runPhase(Phase phase) {
    nextMesh.set(0);
    nextClusterLink.set(0);
    nextLocalNode.set(0);
    PhaseTask task(this, phase);
    pool->run(&task);
    memoryGuard.checkNow();
    stopIfOutOfMemory();
}

/**
A phase cut short by the memory guard leaves the solution inconsistent: the
process ends, with the reason, before the machine runs out of memory
*/
void
ParallelJacobiSolver::stopIfOutOfMemory() const {
    if ( !memoryGuard.isTripped() ) {
        return;
    }
    fprintf(stderr,
        "Discontinuity meshing: resident memory %.3f GiB over the limit of %.3f GiB "
        "(--discontinuity-meshing-memory-limit); the solve stops\n",
        static_cast<double>(memoryGuard.getTrippedBytes()) / BYTES_PER_GIB,
        static_cast<double>(memoryGuard.getLimitBytes()) / BYTES_PER_GIB);
    fflush(stdout);
    fflush(stderr);
    java::System::exit(OUT_OF_MEMORY_EXIT_STATUS);
}

void
ParallelJacobiSolver::workOnPhase(Phase phase, int worker) {
    WorkerScratch *workerScratch = scratch.get(worker);
    // Work is handed out in blocks of consecutive indices: one shared atomic
    // counter per item stalls the workers on its cache line. Every item
    // writes only its own results, so the blocks do not change them
    if ( phase == Phase::EVALUATE_CLUSTERS ) {
        const long long count = clusterLinks.size();
        for ( long long first = nextClusterLink.getAndAdd(CLUSTER_LINK_BLOCK); first < count;
              first = nextClusterLink.getAndAdd(CLUSTER_LINK_BLOCK) ) {
            const long long last = first + CLUSTER_LINK_BLOCK < count ? first + CLUSTER_LINK_BLOCK : count;
            if ( memoryGuard.check() ) {
                return;
            }
            for ( long long i = first; i < last; i++ ) {
                evaluateClusterLink(static_cast<int>(i), workerScratch);
            }
        }
        return;
    }
    if ( phase == Phase::LOCAL_SHADE ) {
        const long long count = localNodeStart[meshes->size()];
        for ( long long first = nextLocalNode.getAndAdd(LOCAL_NODE_BLOCK); first < count;
              first = nextLocalNode.getAndAdd(LOCAL_NODE_BLOCK) ) {
            if ( memoryGuard.check() ) {
                return;
            }
            shadeLocalNodes(first, first + LOCAL_NODE_BLOCK < count ? first + LOCAL_NODE_BLOCK : count,
                workerScratch);
        }
        return;
    }
    for ( long long i = nextMesh.getAndIncrement(); i < meshes->size(); i = nextMesh.getAndIncrement() ) {
        if ( memoryGuard.check() ) {
            return;
        }
        processMesh(phase, meshes->get(i), workerScratch);
    }
    if ( phase == Phase::RELINK || phase == Phase::GATHER ) {
        const long long count = phase == Phase::RELINK ? clusterLinks.size() : clusterGatherTaskCount;
        const long long block = phase == Phase::RELINK ? CLUSTER_LINK_BLOCK : CLUSTER_GATHER_BLOCK;
        for ( long long first = nextClusterLink.getAndAdd(block); first < count;
              first = nextClusterLink.getAndAdd(block) ) {
            const long long last = first + block < count ? first + block : count;
            if ( memoryGuard.check() ) {
                return;
            }
            for ( long long i = first; i < last; i++ ) {
                if ( phase == Phase::RELINK ) relinkClusterLink(static_cast<int>(i), workerScratch);
                else gatherClusterReceiver(clusterGatherTasks[i]);
            }
        }
    }
}

void
ParallelJacobiSolver::processMesh(Phase phase, PatchMesh *mesh, WorkerScratch *workerScratch) {
    switch ( phase ) {
        case Phase::EVALUATE_CLUSTERS:
        case Phase::LOCAL_SHADE:
            break; // Handled by workOnPhase
        case Phase::SOURCE_LEVELS:
            findDirectLight(mesh, workerScratch);
            break;
        case Phase::LOCATION:
            DiscontinuityLocator::locate(
                mesh,
                meshes,
                &sources,
                occluderIndex,
                configuration.getDiscontinuities() == DiscontinuityMeshingConfiguration::EVENT_DISCONTINUITIES,
                workerScratch->getClipper());
            mesh->assignSegmentsToRoots();
            break;
        case Phase::EVALUATE:
            for ( int i = 0; i < mesh->getNumberOfRoots(); i++ ) {
                evaluateTree(mesh->getRoot(i), workerScratch);
            }
            break;
        case Phase::RELINK:
            for ( int i = 0; i < mesh->getNumberOfRoots(); i++ ) {
                relinkTree(mesh->getRoot(i), workerScratch);
            }
            break;
        case Phase::GATHER:
            for ( int i = 0; i < mesh->getNumberOfRoots(); i++ ) {
                gatherTree(mesh->getRoot(i));
            }
            break;
        case Phase::PUSH_PULL:
            for ( int i = 0; i < mesh->getNumberOfRoots(); i++ ) {
                pushPullTree(mesh->getRoot(i), clusters.getReceivedForFace(mesh->getPatch()->getFaceIndex()), mesh);
            }
            break;
        case Phase::LOCAL_PASS:
            buildLocalMesh(mesh);
            break;
        case Phase::LOCAL_FINISH:
            mesh->getLocalMeshForUpdate()->finish();
            break;
    }
}

/**
Phase SOURCE_LEVELS: whether a reflecting patch that is not yet a source
receives light directly from a patch of the previous level (some cubature
node pair of their root elements is unoccluded)
*/
void
ParallelJacobiSolver::findDirectLight(PatchMesh *mesh, WorkerScratch *workerScratch) const {
    bool lit = false;
    if ( mesh->getSourceLevel() == 0 && mesh->getReflectance().maximumComponent() > 0.0 ) {
        for ( int s = 0; s < meshes->size() && !lit; s++ ) {
            PatchMesh *source = meshes->get(s);
            if ( source->getSourceLevel() != currentLevel - 1 || !mesh->getPatch()->facing(source->getPatch()) ) {
                continue;
            }
            for ( int i = 0; i < mesh->getNumberOfRoots() && !lit; i++ ) {
                for ( int j = 0; j < source->getNumberOfRoots() && !lit; j++ ) {
                    // Before the location: always with shadow rays
                    TriangleLink *link = TriangleFormFactor::createLink(
                        mesh->getRoot(i), source->getRoot(j), receiverRule, sourceRule, VisibilityClassifier(false),
                        sceneQuery, workerScratch, epsilon);
                    lit = link != nullptr;
                    delete link;
                }
            }
        }
    }
    mesh->setDirectlyLit(lit);
}

/**
Source levels (doc/discontinuityMeshing.md, "Source levels"), source
polygons and discontinuity location
*/
void
ParallelJacobiSolver::prepareDiscontinuities() {
    if ( configuration.getDiscontinuities() == DiscontinuityMeshingConfiguration::NO_DISCONTINUITIES ) {
        return;
    }
    if ( configuration.getDiscontinuities() == DiscontinuityMeshingConfiguration::EVENT_DISCONTINUITIES ) {
        for ( int m = 0; m < meshes->size(); m++ ) {
            if ( meshes->get(m)->getSelfEmittedRadiance().maximumComponent() > 0.0 ) {
                meshes->get(m)->setSourceLevel(1);
            }
        }
        for ( currentLevel = 2; currentLevel <= configuration.getSourceLevels(); currentLevel++ ) {
            runPhase(Phase::SOURCE_LEVELS);
            for ( int m = 0; m < meshes->size(); m++ ) {
                if ( meshes->get(m)->isDirectlyLit() ) {
                    meshes->get(m)->setSourceLevel(currentLevel);
                    meshes->get(m)->setDirectlyLit(false);
                }
            }
        }
        SourcePolygonBuilder::build(meshes, configuration.getSourceLevels(), &sources);
    }
    // Only needed by the location
    occluderIndex = new OccluderIndex(meshes);
    runPhase(Phase::LOCATION);
    delete occluderIndex;
    occluderIndex = nullptr;
}

/**
Constant basis error estimate of the link, based on [LISC1993] equation 2 with a
constant source radiance: rho_r B_s (F_max - F_min), F the point-to-source
form factor at the receiver nodes, against the power error threshold of the
Galerkin engine, relative max self-emitted power / (pi A_r). A partially
visible receiver that holds discontinuity segments of the source (or contact
lines) is split (along one of them, [LISC1993] section 5); otherwise, as the Galerkin engine, the larger
element is split while above the minimum area
*/
ParallelJacobiSolver::LinkDecision
ParallelJacobiSolver::decide(const TriangleLink *link) const {
    const TriangleElement *receiver = link->getReceiver();
    const TriangleElement *source = link->getSource();
    // The extrema are taken at cubature samples. They do not guarantee a
    // mathematical bound on form-factor or visibility variation between samples.
    const ColorRgb error = receiver->getMesh()->getReflectance()
        .multiply(source->getRadiance())
        .multiply(link->getMaximumPointFormFactor() - link->getMinimumPointFormFactor())
        .absolute();
    const double threshold = powerErrorThresholdNumerator / (M_PI * receiver->getArea());
    if ( error.maximumComponent() <= threshold ) {
        return LinkDecision::KEEP;
    }
    if ( link->getVisibility() == ShadowRegions::PARTIAL
      && receiver->getArea() > minimumArea
      && receiver->hasRelevantSegments(source->getMesh()->getSourcePolygonIndex()) ) {
        return LinkDecision::SPLIT_RECEIVER;
    }
    if ( receiver->getArea() > source->getArea() ) {
        return receiver->getArea() > minimumArea ? LinkDecision::SPLIT_RECEIVER : LinkDecision::KEEP;
    }
    return source->getArea() > minimumArea ? LinkDecision::SPLIT_SOURCE : LinkDecision::KEEP;
}

/**
Phase A over one tree: the elements that the links ask to split go to the
worker's requests
*/
void
ParallelJacobiSolver::evaluateTree(const TriangleElement *element, WorkerScratch *workerScratch) const {
    for ( int i = 0; i < element->getNumberOfLinks(); i++ ) {
        const TriangleLink *link = element->getLink(i);
        switch ( decide(link) ) {
            case LinkDecision::SPLIT_RECEIVER:
                workerScratch->countLinkToRefine();
                if ( link->getReceiver()->isLeaf() ) {
                    workerScratch->getSplitRequests()->add(link->getReceiver());
                }
                break;
            case LinkDecision::SPLIT_SOURCE:
                workerScratch->countLinkToRefine();
                if ( link->getSource()->isLeaf() ) {
                    workerScratch->getSplitRequests()->add(link->getSource());
                }
                break;
            default:
                break;
        }
    }
    for ( int i = 0; i < element->getNumberOfChildren(); i++ ) {
        evaluateTree(element->getChild(i), workerScratch);
    }
}

/**
Phase B: marks the requested leaves, then splits them in tree order. Returns
whether any link asked for a split (of a leaf, or of an element already
split, whose children take the link in phase C)
*/
bool
ParallelJacobiSolver::splitRequested() {
    bool anyLink = false;
    bool anyLeaf = false;
    for ( int w = 0; w < scratch.size(); w++ ) {
        if ( scratch.get(w)->getLinksToRefine() > 0 ) {
            anyLink = true;
        }
        scratch.get(w)->clearLinksToRefine();
        java::ArrayList<TriangleElement *> *requests = scratch.get(w)->getSplitRequests();
        for ( int i = 0; i < requests->size(); i++ ) {
            requests->get(i)->setSplitRequested(true);
            anyLeaf = true;
        }
        requests->clear();
    }
    if ( anyLeaf ) {
        for ( int m = 0; m < meshes->size(); m++ ) {
            for ( int i = 0; i < meshes->get(m)->getNumberOfRoots(); i++ ) {
                splitTree(meshes->get(m)->getRoot(i));
            }
        }
    }
    return anyLink;
}

void
ParallelJacobiSolver::splitTree(TriangleElement *element) {
    if ( element->isLeaf() ) {
        if ( element->isSplitRequested() ) {
            element->setSplitRequested(false);
            TriangleSplitter::split(element, &nextElementId, minimumArea, element->getMesh()->getLengthTolerance());
        }
        return;
    }
    for ( int i = 0; i < element->getNumberOfChildren(); i++ ) {
        splitTree(element->getChild(i));
    }
}

/**
Phase C over one tree: the children first, so that the links an element
hands down to its children wait for the next round. The decision of a link
is the one of phase A (same inputs)
*/
void
ParallelJacobiSolver::relinkTree(TriangleElement *element, WorkerScratch *workerScratch) {
    for ( int i = 0; i < element->getNumberOfChildren(); i++ ) {
        relinkTree(element->getChild(i), workerScratch);
    }
    if ( element->getNumberOfLinks() == 0 ) {
        return;
    }
    java::ArrayList<TriangleLink *> links;
    element->releaseLinks(&links);
    for ( int i = 0; i < links.size(); i++ ) {
        TriangleLink *link = links.get(i);
        const LinkDecision decision = decide(link);
        TriangleElement *receiver = link->getReceiver();
        TriangleElement *source = link->getSource();
        if ( decision == LinkDecision::SPLIT_RECEIVER && !receiver->isLeaf() ) {
            for ( int c = 0; c < receiver->getNumberOfChildren(); c++ ) {
                TriangleLink *child = TriangleFormFactor::createLink(
                    receiver->getChild(c), source, receiverRule, sourceRule, classifier, sceneQuery, workerScratch,
                    epsilon);
                if ( child != nullptr ) {
                    receiver->getChild(c)->addLink(child);
                }
            }
            delete link;
        } else if ( decision == LinkDecision::SPLIT_SOURCE && !source->isLeaf() ) {
            for ( int c = 0; c < source->getNumberOfChildren(); c++ ) {
                TriangleLink *child = TriangleFormFactor::createLink(
                    receiver, source->getChild(c), receiverRule, sourceRule, classifier, sceneQuery, workerScratch,
                    epsilon);
                if ( child != nullptr ) {
                    element->addLink(child);
                }
            }
            delete link;
        } else {
            element->addLink(link);
        }
    }
}

/**
Received radiance of every element of the tree: the sum over its links, in
list order, of the form factor times the source radiance of the previous
iteration
*/
void
ParallelJacobiSolver::gatherTree(TriangleElement *element) {
    ColorRgb received(0.0, 0.0, 0.0);
    element->setClusterReceived(ColorRgb());
    for ( int i = 0; i < element->getNumberOfLinks(); i++ ) {
        const TriangleLink *link = element->getLink(i);
        received = received.addScaled(link->getFormFactor(), link->getSource()->getRadiance());
    }
    element->setReceivedRadiance(received);
    const int clusterKey = clusters.getNumberOfClusters() + element->getId();
    if ( clusterGatherHeads[clusterKey] >= 0 ) gatherClusterReceiver(clusterKey);
    for ( int i = 0; i < element->getNumberOfChildren(); i++ ) {
        gatherTree(element->getChild(i));
    }
}

/**
Constant basis push-pull: the received radiance is pushed down to the
leaves, where B = E + rho (received), and the area average is pulled up
*/
ColorRgb
ParallelJacobiSolver::pushPullTree(TriangleElement *element, const ColorRgb &receivedAbove, const PatchMesh *mesh) {
    const ColorRgb received = receivedAbove.add(element->getReceivedRadiance());
    ColorRgb radiance;
    if ( element->isLeaf() ) {
        radiance = mesh->getSelfEmittedRadiance().add(mesh->getReflectance().multiply(received));
    } else {
        ColorRgb sum(0.0, 0.0, 0.0);
        for ( int i = 0; i < element->getNumberOfChildren(); i++ ) {
            TriangleElement *child = element->getChild(i);
            sum = sum.addScaled(child->getArea(), pushPullTree(child, received, mesh));
        }
        radiance = sum.multiply(1.0 / element->getArea());
    }
    element->setRadiance(radiance);
    return radiance;
}

long long
ParallelJacobiSolver::countLinks(const TriangleElement *element) {
    long long count = element->getNumberOfLinks();
    for ( int i = 0; i < element->getNumberOfChildren(); i++ ) {
        count += countLinks(element->getChild(i));
    }
    return count;
}

void
ParallelJacobiSolver::buildLocalMesh(PatchMesh *mesh) const {
    const DelaunayTriangulator delaunay;
    const ConformingTriangulator conforming;
    const RefinedTriangulator refined;
    const PolygonTriangulator *triangulator = &delaunay;
    if ( configuration.getLocalPass() == DiscontinuityMeshingConfiguration::CONFORMING_LOCAL_PASS ) {
        triangulator = &conforming;
    } else if ( configuration.getLocalPass() == DiscontinuityMeshingConfiguration::REFINED_LOCAL_PASS ) {
        triangulator = &refined;
    }
    mesh->setLocalMesh(new LocalMesh(mesh, *triangulator));
}

/**
Phase LOCAL_SHADE over the global node indices first to last - 1, which may
span several patches. Each node value depends only on the solved hierarchy,
so the blocks give the same values at any number of workers
*/
void
ParallelJacobiSolver::shadeLocalNodes(long long first, long long last, WorkerScratch *workerScratch) const {
    LinkShader::Method method = LinkShader::METHOD_D;
    if ( configuration.getShading() == DiscontinuityMeshingConfiguration::SHADING_A ) {
        method = LinkShader::METHOD_A;
    } else if ( configuration.getShading() == DiscontinuityMeshingConfiguration::SHADING_B ) {
        method = LinkShader::METHOD_B;
    }
    const bool recomputeVisibility =
        configuration.getDiscontinuities() == DiscontinuityMeshingConfiguration::EVENT_DISCONTINUITIES;
    // The patch of the first node: the last start not after it
    long low = 0;
    long high = meshes->size() - 1;
    while ( low < high ) {
        const long middle = (low + high + 1) / 2;
        if ( localNodeStart[middle] <= first ) {
            low = middle;
        } else {
            high = middle - 1;
        }
    }
    for ( long m = low; m < meshes->size() && localNodeStart[m] < last; m++ ) {
        const long long from = first > localNodeStart[m] ? first : localNodeStart[m];
        const long long to = last < localNodeStart[m + 1] ? last : localNodeStart[m + 1];
        if ( from < to ) {
            meshes->get(m)->getLocalMeshForUpdate()->shadeNodes(
                static_cast<int>(from - localNodeStart[m]), static_cast<int>(to - localNodeStart[m]),
                method, recomputeVisibility, sceneQuery, workerScratch, epsilon);
        }
    }
}

void
ParallelJacobiSolver::iterate(double inEpsilon) {
    epsilon = inEpsilon;
    long long start = java::System::nanoTime();
    if ( iterationNumber == 0 ) {
        prepareDiscontinuities();
        clusters.markDiscontinuities();
        locationSeconds = static_cast<double>(java::System::nanoTime() - start) * 1.0e-9;
        start = java::System::nanoTime();
        initialClusterLinks();
    }
    iterationNumber++;

    refinementRounds = 0;
    bool refining = true;
    while ( refining && refinementRounds < MAXIMUM_REFINEMENT_ROUNDS ) {
        runPhase(Phase::EVALUATE);
        runPhase(Phase::EVALUATE_CLUSTERS);
        refining = splitRequested();
        if ( refining ) {
            relinkClusterLinks();
            refinementRounds++;
        }
    }

    gatherClusterLinks();
    clusters.pushReceived();
    runPhase(Phase::PUSH_PULL);
    clusters.updateRadiance();

    numberOfLinks = clusterLinks.size();
    for ( int m = 0; m < meshes->size(); m++ ) {
        for ( int i = 0; i < meshes->get(m)->getNumberOfRoots(); i++ ) {
            numberOfLinks += countLinks(meshes->get(m)->getRoot(i));
        }
    }
    globalSeconds += static_cast<double>(java::System::nanoTime() - start) * 1.0e-9;
}

void
ParallelJacobiSolver::buildLocalPass() {
    if ( configuration.getLocalPass() == DiscontinuityMeshingConfiguration::NO_LOCAL_PASS ) {
        return;
    }
    const long long start = java::System::nanoTime();
    runPhase(Phase::LOCAL_PASS);
    localNodeStart = new long long[meshes->size() + 1];
    localNodeStart[0] = 0;
    for ( long m = 0; m < meshes->size(); m++ ) {
        localNodeStart[m + 1] = localNodeStart[m] + meshes->get(m)->getLocalMesh()->getNumberOfNodes();
    }
    runPhase(Phase::LOCAL_SHADE);
    delete[] localNodeStart;
    localNodeStart = nullptr;
    runPhase(Phase::LOCAL_FINISH);
    localSeconds = static_cast<double>(java::System::nanoTime() - start) * 1.0e-9;
    localTriangles = 0;
    for ( int m = 0; m < meshes->size(); m++ ) {
        localTriangles += meshes->get(m)->getLocalMesh()->getNumberOfTriangles();
    }
}

double
ParallelJacobiSolver::getLocationSeconds() const {
    return locationSeconds;
}

double
ParallelJacobiSolver::getGlobalSeconds() const {
    return globalSeconds;
}

double
ParallelJacobiSolver::getLocalSeconds() const {
    return localSeconds;
}

long long
ParallelJacobiSolver::getLocalTriangles() const {
    return localTriangles;
}

int
ParallelJacobiSolver::getIterationNumber() const {
    return iterationNumber;
}

int
ParallelJacobiSolver::getNumberOfElements() const {
    return nextElementId;
}

int
ParallelJacobiSolver::getNumberOfClusters() const {
    return clusters.getNumberOfClusters();
}

long long
ParallelJacobiSolver::getNumberOfLinks() const {
    return numberOfLinks;
}

long long
ParallelJacobiSolver::getNumberOfClusterLinks() const {
    return clusterLinks.size();
}

int
ParallelJacobiSolver::getRefinementRounds() const {
    return refinementRounds;
}

long long
ParallelJacobiSolver::getShadowRays() const {
    long long rays = 0;
    for ( int i = 0; i < scratch.size(); i++ ) {
        rays += scratch.get(i)->getShadowRays();
    }
    return rays;
}

const java::ArrayList<SourcePolygon *> &
ParallelJacobiSolver::getSources() const {
    return sources;
}
