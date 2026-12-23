#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/discontinuities/DiscontinuityTable.h"

DiscontinuityTable::DiscontinuityTable():
    segments(),
    regions(),
    unclassifiedPairs(0),
    unclassifiedByCause()
{
    for ( int i = 0; i < NUMBER_OF_UNCLASSIFIED_CAUSES; i++ ) {
        unclassifiedByCause[i] = 0;
    }
}

DiscontinuityTable::~DiscontinuityTable() {
    for ( long i = 0; i < regions.size(); i++ ) {
        delete regions.get(i);
    }
}

int
DiscontinuityTable::getNumberOfSegments() const {
    return ((int)(segments.size()));
}

const DiscontinuitySegment &
DiscontinuityTable::getSegment(int i) const {
    return segments.get(i);
}

void
DiscontinuityTable::setSegments(const ArrayList<DiscontinuitySegment> &newSegments) {
    segments.clear();
    for ( long i = 0; i < newSegments.size(); i++ ) {
        segments.add(newSegments.get(i));
    }
}

const ShadowRegions *
DiscontinuityTable::getRegions(int source) const {
    return source >= 0 && source < regions.size() ? regions.get(source) : NULL;
}

void
DiscontinuityTable::setRegions(int source, ShadowRegions *newRegions) {
    while ( regions.size() <= source ) {
        regions.add(NULL);
    }
    delete regions.get(source);
    regions.set(source, newRegions);
    if ( newRegions != NULL && !newRegions->isClassified() ) {
        unclassifiedPairs++;
    }
}

void
DiscontinuityTable::setUnclassified(int source, UnclassifiedCause cause) {
    setRegions(source, new ShadowRegions());
    unclassifiedByCause[cause]++;
}

int
DiscontinuityTable::getUnclassifiedPairs() const {
    return unclassifiedPairs;
}

int
DiscontinuityTable::getUnclassifiedPairs(UnclassifiedCause cause) const {
    return unclassifiedByCause[cause];
}
