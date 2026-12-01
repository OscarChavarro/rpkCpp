#include "vsdk/toolkit/common/statistics/RenderRayStatistics.h"

RenderRayStatistics::RenderRayStatistics()
{
    clear();
}

void
RenderRayStatistics::clear()
{
    rays = 0;
    shadowRays = 0;
    shadowCacheHits = 0;
    reflectedRays = 0;
    refractedRays = 0;
    transmittedRays = 0;
}

void
RenderRayStatistics::add(const RenderRayStatistics &other)
{
    rays += other.rays;
    shadowRays += other.shadowRays;
    shadowCacheHits += other.shadowCacheHits;
    reflectedRays += other.reflectedRays;
    refractedRays += other.refractedRays;
    transmittedRays += other.transmittedRays;
}
