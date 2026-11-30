#ifndef __LIGHT_LIST_ITERATOR__
#define __LIGHT_LIST_ITERATOR__

#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/LightList.h"
#include "vsdk/toolkit/environment/geometry/elements/Patch.h"

/**
Forward cursor over the lights of a LightList, in insertion order. First()
restarts it; Next() returns null after the last light.
*/
class LightListIterator {
  private:
    const LightList *lightList;
    long nextIndex;

  public:
    explicit LightListIterator(const LightList &list);

    Patch *First(const LightList &list);
    Patch *Next();
};

#endif
