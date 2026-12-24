#ifndef __BINNED_SAH_TRAVERSAL__
#define __BINNED_SAH_TRAVERSAL__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahHierarchy.h"

/**
Traversal loop of a `BinnedSahHierarchy`, a template on the class of the leaf
visitor: with a class known at compile time the leaf test is inlined in the
loop, without a virtual call per primitive.

C++ port note: legacy compilers have no member templates, so the class itself
is a template on the class of the visitor, i.e.
`BinnedSahTraversal<MyVisitor>::traverseNodes(...)`.
*/
template <class Visitor>
class BinnedSahTraversal {
  public:
    /** The `visitLeaf` of the visitors with `BOOLEAN visit(int primitive, double &inOutBestT)` */
    static BOOLEAN visitPrimitives(Visitor &visitor, const int *order, int first, int count,
        double &inOutBestT, long int &entryTests);

    /** `Visitor` has `BOOLEAN visitLeaf(const int *order, int first, int count, double &inOutBestT,
    long int &entryTests)`; true ends the traversal */
    static BOOLEAN traverseNodes(
        const double *bounds,
        const int *links,
        const int *order,
        const Ray &ray,
        Visitor &visitor,
        double &inOutBestT,
        long int &nodeVisits,
        long int &entryTests,
        int *nodeStack,
        double *distanceStack);
};

template <class Visitor>
BOOLEAN
BinnedSahTraversal<Visitor>::visitPrimitives(Visitor &visitor, const int *order, const int first, const int count,
    double &inOutBestT, long int &entryTests)
{
    for (int i = first; i < first + count; i++) {
        if (visitor.visit(order[i], inOutBestT)) {
            entryTests += i - first + 1;
            return TRUE;
        }
    }
    entryTests += count;
    return FALSE;
}

/**
The traversal loop of every query, on a non empty hierarchy: a stack, nearest
child first, nodes farther than the closest hit skipped. Counts node visits and leaf entries locally; returns false on stack
overflow. The stacks are those of one level of the workspace.
*/
template <class Visitor>
BOOLEAN
BinnedSahTraversal<Visitor>::traverseNodes(
    const double *bounds,
    const int *links,
    const int *order,
    const Ray &ray,
    Visitor &visitor,
    double &inOutBestT,
    long int &nodeVisits,
    long int &entryTests,
    int *nodeStack,
    double *distanceStack)
{
    const BinnedSahHierarchy::RaySlab slab(ray);
    const double rootDistance = slab.entry(bounds, 0, inOutBestT);
    if (rootDistance < 0.0) {
        return TRUE;
    }
    int sp = 0;
    nodeStack[sp] = 0;
    distanceStack[sp] = rootDistance;
    sp++;
    while (sp > 0) {
        sp--;
        if (distanceStack[sp] > inOutBestT) {
            continue;
        }
        const int node = nodeStack[sp];
        const int leftOrFirst = links[2L * node];
        const int count = links[2L * node + 1];
        nodeVisits++;
        if (count > 0) {
            if (visitor.visitLeaf(order, leftOrFirst, count, inOutBestT, entryTests)) {
                return TRUE;
            }
            continue;
        }
        int left = leftOrFirst;
        int right = left + 1;
        double dl = slab.entry(bounds, left, inOutBestT);
        double dr = slab.entry(bounds, right, inOutBestT);
        // Push the farther child first, so the nearer one is visited first.
        if (dl >= 0.0 && dr >= 0.0 && dl < dr) {
            const int swapNode = left;
            left = right;
            right = swapNode;
            const double swapDistance = dl;
            dl = dr;
            dr = swapDistance;
        }
        if (sp + 2 > BinnedSahHierarchy::STACK_SIZE) {
            return FALSE;
        }
        if (dl >= 0.0) {
            nodeStack[sp] = left;
            distanceStack[sp] = dl;
            sp++;
        }
        if (dr >= 0.0) {
            nodeStack[sp] = right;
            distanceStack[sp] = dr;
            sp++;
        }
    }
    return TRUE;
}

#endif
