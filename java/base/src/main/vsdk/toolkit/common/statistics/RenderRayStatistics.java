package vsdk.toolkit.common.statistics;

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
public final class RenderRayStatistics {
    private long rays;
    private long shadowRays;
    private long shadowCacheHits;
    private long reflectedRays;
    private long refractedRays;
    private long transmittedRays;

    public RenderRayStatistics()
    {
        clear();
    }

    public void clear()
    {
        rays = 0;
        shadowRays = 0;
        shadowCacheHits = 0;
        reflectedRays = 0;
        refractedRays = 0;
        transmittedRays = 0;
    }

    /** Adds the counters of other (for instance, of a worker thread) */
    public void add(RenderRayStatistics other)
    {
        rays += other.rays;
        shadowRays += other.shadowRays;
        shadowCacheHits += other.shadowCacheHits;
        reflectedRays += other.reflectedRays;
        refractedRays += other.refractedRays;
        transmittedRays += other.transmittedRays;
    }

    public void recordRay() { rays++; }
    public void recordShadowRay() { shadowRays++; }
    public void recordShadowCacheHit() { shadowCacheHits++; }
    public void recordReflectedRay() { reflectedRays++; }
    public void recordRefractedRay() { refractedRays++; }
    public void recordTransmittedRay() { transmittedRays++; }

    public long getRays() { return rays; }
    public long getShadowRays() { return shadowRays; }
    public long getShadowCacheHits() { return shadowCacheHits; }
    public long getReflectedRays() { return reflectedRays; }
    public long getRefractedRays() { return refractedRays; }
    public long getTransmittedRays() { return transmittedRays; }
}
