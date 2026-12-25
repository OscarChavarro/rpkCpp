#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/discontinuities/DiscontinuitySegment.h"

DiscontinuitySegment::DiscontinuitySegment():
    start(),
    end(),
    type(D0),
    level(0),
    source(-1),
    generator(-1)
{
}

DiscontinuitySegment::DiscontinuitySegment(
    const Vector2Dd &inStart,
    const Vector2Dd &inEnd,
    Type inType,
    int inLevel,
    int inSource,
    int inGenerator):
    start(inStart),
    end(inEnd),
    type(inType),
    level(inLevel),
    source(inSource),
    generator(inGenerator)
{
}

const Vector2Dd &
DiscontinuitySegment::getStart() const {
    return start;
}

const Vector2Dd &
DiscontinuitySegment::getEnd() const {
    return end;
}

DiscontinuitySegment::Type
DiscontinuitySegment::getType() const {
    return type;
}

int
DiscontinuitySegment::getLevel() const {
    return level;
}

int
DiscontinuitySegment::getSource() const {
    return source;
}

int
DiscontinuitySegment::getGenerator() const {
    return generator;
}

DiscontinuitySegment
DiscontinuitySegment::withEnds(const Vector2Dd &newStart, const Vector2Dd &newEnd) const {
    return DiscontinuitySegment(newStart, newEnd, type, level, source, generator);
}

int
DiscontinuitySegment::compareTo(const DiscontinuitySegment &other) const {
    const int keys[4] = {((int)(type)) - ((int)(other.type)), level - other.level,
        source - other.source, generator - other.generator};
    int i;
    for ( i = 0; i < 4; i++ ) {
        if ( keys[i] != 0 ) {
            return keys[i] < 0 ? -1 : 1;
        }
    }
    const double coordinates[4] = {start.x() - other.start.x(), start.y() - other.start.y(),
        end.x() - other.end.x(), end.y() - other.end.y()};
    for ( i = 0; i < 4; i++ ) {
        if ( coordinates[i] != 0.0 ) {
            return coordinates[i] < 0.0 ? -1 : 1;
        }
    }
    return 0;
}
