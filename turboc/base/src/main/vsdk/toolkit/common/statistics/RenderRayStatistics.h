#ifndef __RENDER_RAY_STATISTICS__
#define __RENDER_RAY_STATISTICS__

/**
Counters of the rays a renderer traces, by purpose: the rays traced for
their nearest hit (camera and secondary rays), the shadow (visibility) rays
and the shadow rays answered by an occluder cache, and the secondary rays a
ray tracer spawns at a surface: reflected (mirror and total internal
reflection), refracted (bent by a change of index of refraction) and
transmitted (crossing a transparent surface without bending).

Each renderer documents its unit for the shadow rays: `SimpleRaytracer`
counts one per shadow ray, a renderer that tests the occluders of a shadow
ray one by one (as POV-Ray) may count one per test.

Unlike `RaytraceStatistics` (acceleration structure profiling, switched on
by a system property), these counters are always on and have no shared
state: each thread or algorithm owns an instance, counts into it with plain
increments, and the owner of the totals adds the instances of its threads
with `add` once their work ends. A renderer reports the totals it needs.
*/
class RenderRayStatistics {
  private:
    long long rays;
    long long shadowRays;
    long long shadowCacheHits;
    long long reflectedRays;
    long long refractedRays;
    long long transmittedRays;

  public:
    RenderRayStatistics();

    void clear();
    /** Adds the counters of other (for instance, of a worker thread) */
    void add(const RenderRayStatistics &other);

    inline void recordRay();
    inline void recordShadowRay();
    inline void recordShadowCacheHit();
    inline void recordReflectedRay();
    inline void recordRefractedRay();
    inline void recordTransmittedRay();

    inline long long getRays() const;
    inline long long getShadowRays() const;
    inline long long getShadowCacheHits() const;
    inline long long getReflectedRays() const;
    inline long long getRefractedRays() const;
    inline long long getTransmittedRays() const;
};

inline void RenderRayStatistics::recordRay() { rays++; }
inline void RenderRayStatistics::recordShadowRay() { shadowRays++; }
inline void RenderRayStatistics::recordShadowCacheHit() { shadowCacheHits++; }
inline void RenderRayStatistics::recordReflectedRay() { reflectedRays++; }
inline void RenderRayStatistics::recordRefractedRay() { refractedRays++; }
inline void RenderRayStatistics::recordTransmittedRay() { transmittedRays++; }

inline long long RenderRayStatistics::getRays() const { return rays; }
inline long long RenderRayStatistics::getShadowRays() const { return shadowRays; }
inline long long RenderRayStatistics::getShadowCacheHits() const { return shadowCacheHits; }
inline long long RenderRayStatistics::getReflectedRays() const { return reflectedRays; }
inline long long RenderRayStatistics::getRefractedRays() const { return refractedRays; }
inline long long RenderRayStatistics::getTransmittedRays() const { return transmittedRays; }

#endif
