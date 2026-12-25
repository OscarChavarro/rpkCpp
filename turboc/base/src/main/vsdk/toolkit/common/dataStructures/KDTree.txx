
#include "java/lang/Float.h"
#include "java/lang/Math.h"
#include "java/lang/System.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/common/dataStructures/KDQuery.h"

template<typename T>
KDTree<T>::KDTree(bool CopyData) {
    numberOfNodes = 0;

    unbalancedCount = 0;
    root = NULL;

    balancedCount = 0;
    balancedRootNode = NULL;

    copyData = CopyData;

    firstLeaf = 0;
}

template<typename T>
void
KDTree<T>::deleteNodes(KDTreeNode<T> *node) {
    if ( node == NULL ) {
        return;
    }

    deleteNodes(node->getLoson());
    deleteNodes(node->getHison());

    delete node;
}

template<typename T>
void
KDTree<T>::deleteBNodes() {
    if ( balancedRootNode == NULL ) {
        return;
    }

    delete[] balancedRootNode;
    balancedRootNode = NULL;
}

template<typename T>
KDTree<T>::~KDTree() {
    deleteNodes(root);
    root = NULL;
    deleteBNodes();
    for ( long int i = 0; i < ownedData.size(); i++ ) {
        delete ownedData.get(i);
    }
}

/**
Add a point in the kd tree, this is always to the unbalanced part
*/
template<typename T>
void
KDTree<T>::addPoint(T *dataRef, short flags) {
    // Add the point to the unbalanced part
    /// ARENA: node of this tree, deleted in `KDTree::deleteNodes`; valid in this function.
    KDTreeNode<T> *nodeRef;
    bool belongsToLoson = false;
    /// OWN: new node, handed to its parent or to `root`; deleted in `KDTree::deleteNodes`.
    KDTreeNode<T> *newNode;
    /// BORROW: `nodeRef`; valid in this function; never deleted here.
    KDTreeNode<T> *parentRef;
    const Vector3Dd &position = dataRef->getKDPosition();
    const double newPoint[3] = {position.x(), position.y(), position.z()};
    int discriminator;

    newNode = new KDTreeNode<T>;
    if ( copyData ) {
        /// OWN: copy of the data, handed to `ownedData`.
        T *copy = new T(*dataRef);
        ownedData.add(copy);
        newNode->setData(copy);
    }
    else {
        newNode->setData(dataRef);
    }
    newNode->setRawFlags(flags);
    newNode->setDiscriminator(0); // Default

    newNode->setLoson(NULL);
    newNode->setHison(NULL);

    numberOfNodes++;
    unbalancedCount++;

    nodeRef = root;
    parentRef = NULL;

    while ( nodeRef != NULL ) {
        parentRef = nodeRef; // The parent

        discriminator = parentRef->discriminator();

        // Test discriminator
        belongsToLoson = newPoint[discriminator] <= coordinate(parentRef->getData(), discriminator);
        nodeRef = belongsToLoson ? parentRef->getLoson() : parentRef->getHison();
    }

    if ( (parentRef != NULL) && (parentRef->getLoson() == NULL) && (parentRef->getHison() == NULL) ) {
        // Choose an appropriate discriminator for the parent
        double dx;
        double dy;
        double dz;
        const Vector3Dd &parentPosition = parentRef->getData()->getKDPosition();
        const double customNodeData[3] = {parentPosition.x(), parentPosition.y(), parentPosition.z()};

        dx = Math::abs(newPoint[0] - customNodeData[0]);
        dy = Math::abs(newPoint[1] - customNodeData[1]);
        dz = Math::abs(newPoint[2] - customNodeData[2]);

        if ( dx > dy ) {
            if ( dx > dz ) {
                discriminator = 0;
            } else {
                discriminator = 2;
            }
        } else {
            if ( dy > dz ) {
                discriminator = 1;
            } else {
                discriminator = 2;
            }
        }

        parentRef->setDiscriminator(discriminator);

        // Choose correct side
        if ( newPoint[discriminator] <= customNodeData[discriminator] ) {
            parentRef->setLoson(newNode);
        } else {
            parentRef->setHison(newNode);
        }
    } else if ( parentRef == NULL ) {
        root = newNode;
    } else if ( belongsToLoson ) {
        // The discriminator is fixed...
        parentRef->setLoson(newNode);
    } else {
        parentRef->setHison(newNode);
    }
}

template<typename T>
void KDTree<T>::iterateNodes(KDTreeVisitor<T> &visitor) {
    if ( unbalancedCount > 0 ) {
        Logger::reportMessage("KDTree", Logger::ERROR, "KDTree::iterateNodes", "Cannot iterate unbalanced trees");
        return;
    }
    for ( int i = 0; i < balancedCount; ++i ) {
        visitor.visit(*balancedRootNode[i].getData());
    }
}

/**
Query the kd tree : both balanced and unbalanced parts taken into
account ! (The balanced part is searched first)
*/
template<typename T>
int
KDTree<T>::query(
    const Vector3Dd &position,
    int N,
    T **resultsRef,
    double *inDistancesRef,
    double radius,
    short excludeFlags)
{
    KDQuery<T> queryData;
    const double point[3] = {position.x(), position.y(), position.z()};
    int numberFound;
    /// OWN: deleted in this function; null when the caller gives the distances.
    double *localDistances = NULL;
    /// BORROW: parameter `inDistancesRef`, array `localDistances`; valid in this function; never
    /// deleted here.
    double *usedDistancesRef;

    if ( N <= 0 ) {
        return 0;
    }

    if ( inDistancesRef == NULL ) {
        if ( N > 1000 ) {
            Logger::reportMessage("KDTree", Logger::ERROR, "KDTree::query", "Too many nodes requested");
            return 0;
        }
        localDistances = new double[1000];
        usedDistancesRef = localDistances;
    } else {
        usedDistancesRef = inDistancesRef;
    }

    // Fill in static class data
    queryData.setPoint(point);
    queryData.setWantedN(N);
    queryData.setFoundN(0);
    queryData.setResults(resultsRef);
    queryData.setDistances(usedDistancesRef);
    queryData.setMaximumDistance(radius);
    queryData.setSqrRadius(radius);
    queryData.setExcludeFlags(excludeFlags);
    queryData.setNotFilled(true);

    if ( balancedRootNode != NULL ) balancedQueryRec(0, queryData);
    if ( root != NULL ) queryRec(root, queryData);

    numberFound = queryData.getFoundN();
    delete[] localDistances;
    return numberFound;
}

/**
Distance calculation
*/
template<typename T>
inline double
KDTree<T>::sqrDistance3D(const T *dataRef, const double *bRef) {
    double result;
    double tmp;

    const Vector3Dd &a = dataRef->getKDPosition();
    tmp = a.x() - bRef[0];
    result = tmp * tmp;

    tmp = a.y() - bRef[1];
    result += tmp * tmp;

    tmp = a.z() - bRef[2];
    result += tmp * tmp;

    return result;
}

/**
Max heap stuff
Adapted from patched POVRAY (megasrc), who took it from Sejwick
*/
template<typename T>
inline void
KDTree<T>::fixUp(KDQuery<T> &queryData) {
    // Ripple the node (qdat_s.foundN) upward. There are qdat_s.foundN + 1 nodes
    // in the tree
    int son;
    int parent;
    double tmpDist;
    /// BORROW: element of a list; valid in this function; never deleted here.
    T *tmpDataRef;

    son = queryData.getFoundN();
    parent = (son - 1) >> 1;  // Root of tree == index 0 so parent = any son - 1 / 2

    while ( (son > 0) && queryData.getDistances()[parent] < queryData.getDistances()[son] ) {
        tmpDist = queryData.getDistances()[parent];
        tmpDataRef = queryData.getResults()[parent];

        queryData.getDistances()[parent] = queryData.getDistances()[son];
        queryData.getResults()[parent] = queryData.getResults()[son];

        queryData.getDistances()[son] = tmpDist;
        queryData.getResults()[son] = tmpDataRef;

        son = parent;
        parent = (son - 1) >> 1;
    }
}

template<typename T>
inline void
KDTree<T>::mhInsert(KDQuery<T> &queryData, T *dataRef, double dist) {
    queryData.getDistances()[queryData.getFoundN()] = dist;
    queryData.getResults()[queryData.getFoundN()] = dataRef;

    KDTree<T>::fixUp(queryData);

    // If all the photons are filled, we can use the actual maximum distance
    queryData.setFoundN(queryData.getFoundN() + 1);
    if ( queryData.getFoundN() == queryData.getWantedN() ) {
        queryData.setMaximumDistance(queryData.getDistances()[0]);
        queryData.setNotFilled(false);
    }
}

template<typename T>
inline void
KDTree<T>::fixDown(KDQuery<T> &queryData) {
    // Ripple the top node, which may not be max anymore downwards
    // There are qdat_s.foundN nodes in the tree, starting at index 0
    int son;
    int parent;
    double tmpDist;
    /// BORROW: element of a list; valid in this function; never deleted here.
    T *tmpDataRef;

    int max = queryData.getFoundN();

    parent = 0;
    son = 1;

    while ( son < max ) {
        if ( queryData.getDistances()[son] <= queryData.getDistances()[parent] ) {
            if ((++son >= max) || queryData.getDistances()[son] <= queryData.getDistances()[parent] ) {
                return; // Node in place, left son and right son smaller
            }
        } else {
            if ((son + 1 < max) && queryData.getDistances()[son + 1] > queryData.getDistances()[son] ) {
                son++; // Take maximum of the two sons
            }
        }

        // Swap because son > parent
        tmpDist = queryData.getDistances()[parent];
        tmpDataRef = queryData.getResults()[parent];

        queryData.getDistances()[parent] = queryData.getDistances()[son];
        queryData.getResults()[parent] = queryData.getResults()[son];

        queryData.getDistances()[son] = tmpDist;
        queryData.getResults()[son] = tmpDataRef;

        parent = son;
        son = (parent << 1) + 1;
    }
}

template<typename T>
inline void
KDTree<T>::mhReplaceMax(KDQuery<T> &queryData, T *dataRef, double dist) {
    // Top = maximum element. Replace it with new and ripple down
    // The heap is full (foundN == wantedN), but this is not required

    *queryData.getDistances() = dist; // Top
    *queryData.getResults() = dataRef;

    KDTree<T>::fixDown(queryData);

    queryData.setMaximumDistance(*queryData.getDistances()); // Max = top of heap
}

/**
Query_rec for the unbalanced kd tree part
*/
template<typename T>
void
KDTree<T>::queryRec(const KDTreeNode<T> *nodeRef, KDQuery<T> &queryData) {
    int discriminator = nodeRef->discriminator();
    double dist;
    /// ARENA: node of this tree, deleted in `KDTree::deleteNodes`; valid in this function.
    const KDTreeNode<T> *nearNodeRef;
    /// ARENA: node of this tree, deleted in `KDTree::deleteNodes`; valid in this function.
    const KDTreeNode<T> *farNodeRef;

    dist = sqrDistance3D(nodeRef->getData(), queryData.getPoint());

    if ( dist < queryData.getMaximumDistance() && (nodeRef->getFlags() & queryData.getExcludeFlags()) == 0 ) {
        if ( queryData.isNotFilled() ) {
            // Add this point anyway, because we haven't got enough positions yet.
            // We have to check for the radius only here, since if N positions
            // are added, maximumDistance <= radius
            mhInsert(queryData, nodeRef->getData(), dist);
        } else {
            // Add point if distance < maximumDistance
            mhReplaceMax(queryData, nodeRef->getData(), dist);
        }
    }

    // Reuse distance
    dist = coordinate(nodeRef->getData(), discriminator) - queryData.getPoint()[discriminator];

    if ( dist >= 0.0 ) {
        nearNodeRef = nodeRef->getLoson();
        farNodeRef = nodeRef->getHison();
    } else {
        nearNodeRef = nodeRef->getHison();
        farNodeRef = nodeRef->getLoson();
    }

    // Always call near node recursively
    if ( nearNodeRef ) {
        queryRec(nearNodeRef, queryData);
    }

    dist *= dist; // Square distance to the separator plane
    if ( farNodeRef && (((queryData.getFoundN() < queryData.getWantedN()) &&
        (dist < queryData.getSqrRadius())) ||
        (dist < queryData.getMaximumDistance())) ) {
        // Discriminator line closer than maximumDistance : nearer positions can lie
        // on the far side. Or there are still not enough nodes found
        queryRec(farNodeRef, queryData);
    }
}

/**
Query_rec for the unbalanced kd tree part
*/
template<typename T>
void
KDTree<T>::balancedQueryRec(int index, KDQuery<T> &queryData) {
    const BalancedKDTreeNode<T> &node = balancedRootNode[index];
    int discr = node.discriminator();
    double dist;
    int nearIndex;
    int farIndex;

    // Recursive call to the child nodes

    // Test discr (reuse distance)
    if ( index < firstLeaf ) {
        dist = coordinate(node.getData(), discr) - queryData.getPoint()[discr];

        if ( dist >= 0.0 ) {
            nearIndex = (index << 1) + 1; // node loson
            farIndex = nearIndex + 1; // node hison
        } else {
            farIndex = (index << 1) + 1; // node loson
            nearIndex = farIndex + 1; // node hison
        }

        // Always call near node recursively
        if ( nearIndex < balancedCount ) {
            balancedQueryRec(nearIndex, queryData);
        }

        dist *= dist; // Square distance to the separator plane
        if ((farIndex < balancedCount) && (((queryData.isNotFilled()) && // qdat_s.foundN < qdat_s.wantedN
                                            (dist < queryData.getSqrRadius())) ||
                                         (dist < queryData.getMaximumDistance())) ) {
            // Discriminator line closer than maximumDistance : nearer positions can lie
            // on the far side. Or there are still not enough nodes found
            balancedQueryRec(farIndex, queryData);
        }
    }

    dist = sqrDistance3D(node.getData(), queryData.getPoint());

    if ( dist < queryData.getMaximumDistance() && (node.getFlags() & queryData.getExcludeFlags()) == 0 ) {
        if ( queryData.isNotFilled() ) {
            // Add this point anyway, because we haven't got enough positions yet.
            // We have to check for the radius only here, since if N positions
            // are added, maximumDistance <= radius
            mhInsert(queryData, node.getData(), dist);
        } else {
            // Add point if distance < maximumDistance
            mhReplaceMax(queryData, node.getData(), dist);
        }
    }
}

template<typename T>
void
KDTreeNode<T>::findMinMaxDepth(int depth, int *minDepthRef, int *maxDepthRef) const {
    if ( (losonRef == NULL) && (hisonRef == NULL) ) {
        *maxDepthRef = Math::max(*maxDepthRef, depth);
        *minDepthRef = Math::min(*minDepthRef, depth);
    } else {
        if ( losonRef ) {
            losonRef->findMinMaxDepth(depth + 1, minDepthRef, maxDepthRef);
        }
        if ( hisonRef ) {
            hisonRef->findMinMaxDepth(depth + 1, minDepthRef, maxDepthRef);
        }
    }
}

/**
This Quick select routine is adapted from the algorithm described in
"Numerical recipes in C", Second Edition,
Cambridge University Press, 1992, Section 8.5, ISBN 0-521-43108-5
*/
template<typename T>
inline void
KDTree<T>::bkdswap(BalancedKDTreeNode<T> rootRef[], int a, int b) {
    BalancedKDTreeNode<T> tmp = rootRef[a];
    rootRef[a] = rootRef[b];
    rootRef[b] = tmp;
}

template<typename T>
inline double
KDTree<T>::bkdval(BalancedKDTreeNode<T> rootRef[], int index, int discr) {
    return coordinate(rootRef[index].getData(), discr);
}

template<typename T>
inline void
KDTree<T>::eSwap(BalancedKDTreeNode<T> brootRef[], int a, int b) {
    KDTree<T>::bkdswap(brootRef, a, b);
}

template<typename T>
inline double
KDTree<T>::eVal(BalancedKDTreeNode<T> brootRef[], int index, int discr) {
    return KDTree<T>::bkdval(brootRef, index, discr);
}

template<typename T>
int
KDTree<T>::getBalancedMedian(int low, int high) {
    int N = high - low + 1;  // High inclusive

    if ( N <= 1 ) {
        return low;
    }

    int FL;
    // Add 0.1 because integer powers of 2 sometimes gave a smaller FL (8 -> 2)
    FL = (int)(Math::log(N + 0.1) / M_LN2);

    int P2FL = (1 << FL); // 2^FL
    int LASTN = N - (P2FL - 1);  // Number of elements on last level
    int LASTS_2 = P2FL / 2; // Half the room for elements on last level
    int left;

    if ( LASTN < LASTS_2 ) {
        // All in left subtree
        left = LASTN + (LASTS_2 - 1);
    } else {
        // Full bottom level in left subtree
        left = LASTS_2 + LASTS_2 - 1;
        // Rest in right subtree
    }

    return low + left;
}

/**
Return index of median element
*/
template<typename T>
int
KDTree<T>::quickSelect(BalancedKDTreeNode<T> brootRef[], int low, int high, int discr) {
    int median;
    int middle;
    int ll;
    int hh;

    median = KDTree<T>::getBalancedMedian(low, high);

    for ( ;; ) {
        if ( high <= low ) {
            // One element only
            return median;
        }

        if ( high == low + 1 ) {
            // Two elements only
            if ( eVal(brootRef, low, discr) > eVal(brootRef, high, discr) ) {
                eSwap(brootRef, low, high);
            }
            return median;
        }

        // Find median of low, middle and high volumeListsOfItems; swap into position low
        middle = (low + high + 1) / 2;
        if ( eVal(brootRef, middle, discr) > eVal(brootRef, high, discr) ) {
            eSwap(brootRef, middle, high);
        }
        if ( eVal(brootRef, low, discr) > eVal(brootRef, high, discr) ) {
            eSwap(brootRef, low, high);
        }
        if ( eVal(brootRef, middle, discr) > eVal(brootRef, low, discr) ) {
            eSwap(brootRef, middle, low);
        }

        // Swap low item (now in position middle) into position (low + 1)
        eSwap(brootRef, middle, low + 1);

        // Nibble from each end towards middle, swapping volumeListsOfItems when stuck
        ll = low + 1;
        hh = high;
        for ( ;; ) {
            do {
                ll++;
            } while ( eVal(brootRef, low, discr) > eVal(brootRef, ll, discr) );
            do {
                hh--;
            } while ( eVal(brootRef, hh, discr) > eVal(brootRef, low, discr) );

            if ( hh < ll ) {
                break;
            }

            eSwap(brootRef, ll, hh);
        }

        // Swap middle item (in position low) back into correct position
        eSwap(brootRef, low, hh);

        // Re-set active partition
        if ( hh <= median ) {
            low = ll;
        }
        if ( hh >= median ) {
            high = hh - 1;
        }
    }
}

/**
Balance the kd tree
*/
template<typename T>
void
KDTree<T>::copyUnbalancedRec(KDTreeNode<T> *nodeRef, BalancedKDTreeNode<T> *brootRef, int *pindexRef) {
    if ( nodeRef ) {
        brootRef[(*pindexRef)++].copy(*nodeRef);
        KDTree<T>::copyUnbalancedRec(nodeRef->getLoson(), brootRef, pindexRef);
        KDTree<T>::copyUnbalancedRec(nodeRef->getHison(), brootRef, pindexRef);
    }
}

template<typename T>
int
KDTree<T>::bestDiscriminator(BalancedKDTreeNode<T> brootRef[], int low, int high) {
    double bMin[3] = {Float::MAX_VALUE, Float::MAX_VALUE, Float::MAX_VALUE};
    double bMax[3] = {-Float::MAX_VALUE, -Float::MAX_VALUE, -Float::MAX_VALUE};
    double tmp;

    for ( int i = low; i <= high; i++ ) {
        tmp = bkdval(brootRef, i, 0);
        if ( bMin[0] > tmp ) {
            bMin[0] = tmp;
        }
        if ( bMax[0] < tmp ) {
            bMax[0] = tmp;
        }

        tmp = bkdval(brootRef, i, 1);
        if ( bMin[1] > tmp ) {
            bMin[1] = tmp;
        }
        if ( bMax[1] < tmp ) {
            bMax[1] = tmp;
        }

        tmp = bkdval(brootRef, i, 2);
        if ( bMin[2] > tmp ) {
            bMin[2] = tmp;
        }
        if ( bMax[2] < tmp ) {
            bMax[2] = tmp;
        }
    }

    int discr = 0;
    double spread = bMax[0] - bMin[0]; // X spread

    tmp = bMax[1] - bMin[1];
    if ( tmp > spread ) {
        discr = 1;
        spread = tmp;
    }

    tmp = bMax[2] - bMin[2];
    if ( tmp > spread ) {
        discr = 2;
    }

    return discr;
}

/**
balance the tree recursively
*/
template<typename T>
void
KDTree<T>::balanceRec(
    BalancedKDTreeNode<T> brootRef[],
    BalancedKDTreeNode<T> destRef[],
    int destIndex,
    int low,
    int high) // High inclusive!
{
    if ( low == high ) {
        // Put it in dest
        destRef[destIndex] = brootRef[low];
        destRef[destIndex].setDiscriminator(0); // Don't care
        return;
    }

    int discr = bestDiscriminator(brootRef, low, high);
    // Find the balance median element
    int median = quickSelect(brootRef, low, high, discr);

    // Put it in dest
    destRef[destIndex] = brootRef[median];
    destRef[destIndex].setDiscriminator(discr);

    // Recurse low and high array
    if ( low < median ) {
        // High inclusive!
        balanceRec(brootRef, destRef, (destIndex << 1) + 1, low, median - 1);
    }
    if ( high > median )
        balanceRec(brootRef, destRef, (destIndex << 1) + 2, median + 1, high);  // High inclusive!
}

/**
Balance the tree, it is possible that a part is already balanced!
*/
template<typename T>
void
KDTree<T>::balance() {
    // Make an unsorted BalancedKDTreeNode<T> array pointing to the nodes
    if ( unbalancedCount == 0 ) {
        // No balancing needed.
        return;
    }

    System::err.printf("Balancing kd-tree: %i nodes...\n", numberOfNodes);

    /// OWN: deleted in this function.
    BalancedKDTreeNode<T> *broot = new BalancedKDTreeNode<T>[numberOfNodes + 1];
    /// OWN: handed to `balancedRootNode`.
    BalancedKDTreeNode<T> *dest = new BalancedKDTreeNode<T>[numberOfNodes + 1];

    broot[numberOfNodes].setData(NULL);
    broot[numberOfNodes].setFlags(128);

    int index = 0;

    // Copy balanced
    for ( int i = 0; i < balancedCount; i++ ) {
        broot[index++] = balancedRootNode[i];
    }

    // Copy unbalanced
    copyUnbalancedRec(root, broot, &index);

    // Clear old balanced and unbalanced part (the data stays)
    deleteNodes(root);
    root = NULL;
    unbalancedCount = 0;

    deleteBNodes();

    balancedCount = numberOfNodes;

    dest[numberOfNodes].setData(NULL);
    dest[numberOfNodes].setFlags(64);

    // Now balance the tree recursively
    balanceRec(broot, dest, 0, 0, numberOfNodes - 1);  // High inclusive!

    balancedRootNode = dest;
    delete[] broot;

    firstLeaf = (balancedCount + 1) / 2;

    System::err.printf("done\n");
}
