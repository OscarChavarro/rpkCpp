#ifndef __PATH_RAY_TYPE__
#define __PATH_RAY_TYPE__

/**
What a ray does at a vertex of a path: it can be reflected, it can enter a
material or leave it, or the path can end there
*/
enum PathRayType {
    STARTS,
    ENTERS,
    LEAVES,
    REFLECTS,
    STOPS,
    ENVIRONMENT
};

#endif
