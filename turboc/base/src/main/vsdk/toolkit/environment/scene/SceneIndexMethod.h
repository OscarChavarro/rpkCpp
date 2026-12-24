#ifndef __SCENE_INDEX_METHOD__
#define __SCENE_INDEX_METHOD__

/**
How a `PreparedScene` finds the primitives a ray may hit. Every method gives
the same hits; they differ in how many primitives they test.

C++ port note: the enum class of the cpp port is a plain enum nested in a
class (SceneIndexMethod::BRUTE_FORCE, of type SceneIndexMethod::Value).
*/
class SceneIndexMethod { public: enum Value {
    /** Every primitive, in the order of the table */
    BRUTE_FORCE,
    /** Binned SAH bounding volume hierarchy [WALD2007] */
    WALD2007_BINNED_SAH,
    /** Hierarchy of uniform grids [SNYD1987] */
    VOXEL_GRID
}; };

#endif
