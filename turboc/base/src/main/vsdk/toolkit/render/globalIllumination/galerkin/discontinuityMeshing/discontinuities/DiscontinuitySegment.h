#ifndef __DISCONTINUITY_SEGMENT__
#define __DISCONTINUITY_SEGMENT__

#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"

/**
A discontinuity segment on a patch, in the frame of the patch
(doc/discontinuityMeshing.md, "Discontinuity location"): a contact line
(D0, [BAUM1991]) or the trace of a VE or EV event of a source
([LISC1992]). It records its source polygon and level (none for D0) and
what generated it: the source vertex of a VE event, the occluder patch of an
EV event, the touching patch of a D0 line. Immutable.
*/
class DiscontinuitySegment {
  public:
    enum Type {
        D0 = 0,
        VE = 1,
        EV = 2
    };

  private:
    Vector2Dd start;
    Vector2Dd end;
    Type type;
    int level;
    int source;
    int generator;

  public:
    DiscontinuitySegment();
    DiscontinuitySegment(
        const Vector2Dd &inStart,
        const Vector2Dd &inEnd,
        Type inType,
        int inLevel,
        int inSource,
        int inGenerator);

    const Vector2Dd &getStart() const;
    const Vector2Dd &getEnd() const;
    Type getType() const;
    int getLevel() const;
    int getSource() const;
    int getGenerator() const;

    /** The same segment with other end points */
    DiscontinuitySegment withEnds(const Vector2Dd &newStart, const Vector2Dd &newEnd) const;

    /** Canonical order: type, level, source, generator, then the coordinates of the ends */
    int compareTo(const DiscontinuitySegment &other) const;
};

#endif
