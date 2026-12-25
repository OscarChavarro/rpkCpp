#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/spatialIndex/BinnedSahSpatialIndex.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/GridSpatialIndex.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/SpatialGroupTree.h"
#include "vsdk/toolkit/environment/scene/PreparedScene.h"

PreparedScene::PreparedScene() : indexMethod(SceneIndexMethod::BRUTE_FORCE), index(0)
{
}

PreparedScene::~PreparedScene()
{
    delete index;
    index = 0;
}

int PreparedScene::addPrimitive(int type, const double* boxRef, int firstMaterialIndex)
{
    for ( int i = 0; i < 6; i++ ) {
        bounds.add(boxRef != 0 ? boxRef[i] : 0.0);
    }
    bounded.add(boxRef != 0 ? 1 : 0);
    types.add(type);
    firstMaterialIndices.add(firstMaterialIndex);
    return (int)types.size() - 1;
}

int PreparedScene::getPrimitiveAt(int position) const
{
    if ( indexMethod != SceneIndexMethod::WALD2007_BINNED_SAH ) {
        return position;
    }
    const ArrayList<int>& order =
        ((const BinnedSahSpatialIndex*)(index))->getHierarchy().getPrimitiveOrder();
    const int bounded = (int)order.size();
    return position < bounded ? order.get(position) : unboundedPrimitives.get(position - bounded);
}

void PreparedScene::collectUnboundedPrimitives()
{
    unboundedPrimitives.clear();
    for ( int i = 0; i < getNumberOfPrimitives(); i++ ) {
        if ( !isBounded(i) ) {
            unboundedPrimitives.add(i);
        }
    }
}

void PreparedScene::collectRuns()
{
    const int n = getNumberOfPrimitives();
    runEnds.clear();
    int i;
    for ( i = 0; i < n; i++ ) {
        runEnds.add(n);
    }
    for ( i = n - 2; i >= 0; i-- ) {
        const BOOLEAN sameType = getType(getPrimitiveAt(i)) == getType(getPrimitiveAt(i + 1));
        runEnds.set(i, sameType ? runEnds.get(i + 1) : i + 1);
    }
}

void PreparedScene::buildIndex(SceneIndexMethod::Value method)
{
    delete index;
    index = 0;
    indexMethod = method;
    collectUnboundedPrimitives();
    if ( method == SceneIndexMethod::BRUTE_FORCE ) {
        collectRuns();
        return;
    }
    if ( method == SceneIndexMethod::WALD2007_BINNED_SAH ) {
        index = new BinnedSahSpatialIndex(bounds, unboundedPrimitives);
        collectRuns();
        return;
    }

    // One group with all the bounded primitives
    double box[6] = {0, 0, 0, 0, 0, 0};
    BOOLEAN empty = TRUE;
    int i;
    for ( i = 0; i < getNumberOfPrimitives(); i++ ) {
        for ( int k = 0; isBounded(i) && k < 6; k++ ) {
            const double value = getBounds(i)[k];
            if ( empty || (k < 3 ? value < box[k] : value > box[k]) ) {
                box[k] = value;
            }
        }
        empty = empty && !isBounded(i);
    }
    SpatialGroupTree groups(bounds, box);
    for ( i = 0; i < getNumberOfPrimitives(); i++ ) {
        if ( isBounded(i) ) {
            groups.addPrimitive(0, i);
        }
    }
    index = new GridSpatialIndex(groups);
    collectRuns();
}

void PreparedScene::buildGridIndex(const SpatialGroupTree& groups)
{
    delete index;
    indexMethod = SceneIndexMethod::VOXEL_GRID;
    collectUnboundedPrimitives();
    index = new GridSpatialIndex(groups);
    collectRuns();
}
