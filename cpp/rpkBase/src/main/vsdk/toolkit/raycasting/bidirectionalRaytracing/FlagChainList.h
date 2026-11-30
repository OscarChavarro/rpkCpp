#ifndef __FLAG_CHAIN_LIST__
#define __FLAG_CHAIN_LIST__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/BiPath.h"

class FlagChain;

/**
List of flag chains, in insertion order. All chains in a list have the same
length. The list owns copies of the chains added to it.
*/
class FlagChainList final {
  private:
    java::ArrayList<FlagChain *> chains;
    int length;
    int count;

  public:
    FlagChainList();
    ~FlagChainList();

    FlagChainList(const FlagChainList &) = delete;
    FlagChainList &operator=(const FlagChainList &) = delete;

    int getLength() const;
    int getCount() const;

    void add(const FlagChain &chain);
    void add(const FlagChainList *list);
    void addDisjoint(const FlagChain &chain);
    void clear();
    ColorRgb compute(BiPath *path) const;
    FlagChainList *simplify() const;
};

#endif
