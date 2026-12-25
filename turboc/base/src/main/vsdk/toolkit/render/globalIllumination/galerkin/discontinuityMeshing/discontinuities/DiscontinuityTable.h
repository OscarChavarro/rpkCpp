#ifndef __DISCONTINUITY_TABLE__
#define __DISCONTINUITY_TABLE__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/discontinuities/DiscontinuitySegment.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/discontinuities/ShadowRegions.h"

/**
The discontinuities of one patch: its segments, in canonical order, and its
shadow regions for every source polygon (null where no occluder lies
between the patch and the source, or the source does not face the patch).
Built by DiscontinuityLocator, once, before the solve, by the task that owns
the patch; read-only afterwards. Owns the regions.
*/
class DiscontinuityTable {
  public:
    /** Why the location left a (receiver, source) pair unclassified */
    enum UnclassifiedCause {
        // The Weiler-Atherton clipper abandoned a clip
        CLIP_ABANDONED = 0,
        // More occluders than the budget of a pair (decision 15)
        TOO_MANY_OCCLUDERS = 1,
        // More VE and EV segments than the budget of a pair (decision 15)
        TOO_MANY_SEGMENTS = 2
    };
    static const int NUMBER_OF_UNCLASSIFIED_CAUSES = 3;

  private:
    ArrayList<DiscontinuitySegment> segments;
    /// OWN: elements deleted in `DiscontinuityTable::setRegions`,
    /// `DiscontinuityTable::~DiscontinuityTable`.
    ArrayList<ShadowRegions *> regions;
    int unclassifiedPairs;
    int unclassifiedByCause[NUMBER_OF_UNCLASSIFIED_CAUSES];

    // Not copyable: declared, not defined
    DiscontinuityTable(const DiscontinuityTable &);
    DiscontinuityTable &operator=(const DiscontinuityTable &);

  public:
    DiscontinuityTable();
    ~DiscontinuityTable();

    int getNumberOfSegments() const;
    const DiscontinuitySegment &getSegment(int i) const;
    void setSegments(const ArrayList<DiscontinuitySegment> &newSegments);

    /** The regions of a source polygon, null when none */
    /// BORROW (return): element of `regions`; never deleted by the caller.
    const ShadowRegions *getRegions(int source) const;

    /** Takes the regions of a source polygon, given in ascending source order */
    /// OWN: `newRegions`: ownership passes to `regions`; deleted when replaced or in the
    /// destructor.
    void setRegions(int source, ShadowRegions *newRegions);

    /** Leaves the pair of a source unclassified (shadow rays), for the cause */
    void setUnclassified(int source, UnclassifiedCause cause);

    int getUnclassifiedPairs() const;
    int getUnclassifiedPairs(UnclassifiedCause cause) const;
};

#endif
