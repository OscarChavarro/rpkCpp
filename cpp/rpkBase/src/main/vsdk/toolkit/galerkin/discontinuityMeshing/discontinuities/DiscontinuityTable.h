#ifndef __DISCONTINUITY_TABLE__
#define __DISCONTINUITY_TABLE__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/discontinuities/DiscontinuitySegment.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/discontinuities/ShadowRegions.h"

/**
The discontinuities of one patch: its segments, in canonical order, and its
shadow regions for every source polygon (null where no occluder lies
between the patch and the source, or the source does not face the patch).
Built by DiscontinuityLocator, once, before the solve, by the task that owns
the patch; read-only afterwards. Owns the regions.
*/
class DiscontinuityTable {
  private:
    java::ArrayList<DiscontinuitySegment> segments;
    java::ArrayList<ShadowRegions *> regions;
    int unclassifiedPairs;

    // Not copyable: declared, not defined
    DiscontinuityTable(const DiscontinuityTable &);
    DiscontinuityTable &operator=(const DiscontinuityTable &);

  public:
    DiscontinuityTable();
    ~DiscontinuityTable();

    int getNumberOfSegments() const;
    const DiscontinuitySegment &getSegment(int i) const;
    void setSegments(const java::ArrayList<DiscontinuitySegment> &newSegments);

    /** The regions of a source polygon, null when none */
    const ShadowRegions *getRegions(int source) const;

    /** Takes the regions of a source polygon, given in ascending source order */
    void setRegions(int source, ShadowRegions *newRegions);

    int getUnclassifiedPairs() const;
};

#endif
