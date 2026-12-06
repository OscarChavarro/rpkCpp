#ifndef __SPAR_LIST__
#define __SPAR_LIST__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/BiPath.h"
#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/SparConfig.h"

class Spar;

struct SparContribution final {
    ColorRgb radiance;
    ColorRgb bptRadiance;
};

/**
Sequence of the Spar objects that handle a path, visited in order. It does
not own them.
*/
class SparList final {
  private:
    java::ArrayList<Spar *> spars;

    // Not copyable: declared, not defined
    SparList(const SparList &);
    SparList &operator=(const SparList &);

  public:
    SparList();
    ~SparList();

    // Inserts spar before the current first one (as Java's List.addFirst)
    void addFirst(Spar *spar);
    void clear();

    SparContribution
    handlePath(
        SparConfig *config,
        BiPath *path);
};

#endif
