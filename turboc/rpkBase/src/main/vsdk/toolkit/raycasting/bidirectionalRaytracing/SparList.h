#ifndef __SPAR_LIST__
#define __SPAR_LIST__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/BiPath.h"
#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/SparConfig.h"

class Spar;

/**
Sequence of the Spar objects that handle a path, visited in order. It does not own them
*/
class SparList {
  private:
    ArrayList<Spar *> spars;

    // Not copyable (C++98 form of the cpp port's deleted members)
    SparList(const SparList &);
    SparList &operator=(const SparList &);

  public:
    SparList();
    ~SparList();

    // Inserts spar before the current first one (as Java's List.addFirst)
    void addFirst(Spar *spar);
    void clear();

    void
    handlePath( SparConfig *config, BiPath *path, ColorRgb *fRad, ColorRgb *fBpt);
};

#endif
