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

The counts are numbers (exact up to 2^53).
*/
export class RenderRayStatistics {
    private rays = 0;
    private shadowRays = 0;
    private shadowCacheHits = 0;
    private reflectedRays = 0;
    private refractedRays = 0;
    private transmittedRays = 0;

    public constructor() {
        this.clear();
    }

    public clear(): void {
        this.rays = 0;
        this.shadowRays = 0;
        this.shadowCacheHits = 0;
        this.reflectedRays = 0;
        this.refractedRays = 0;
        this.transmittedRays = 0;
    }

    /** Adds the counters of other (for instance, of a worker thread) */
    public add(other: RenderRayStatistics): void {
        this.rays += other.rays;
        this.shadowRays += other.shadowRays;
        this.shadowCacheHits += other.shadowCacheHits;
        this.reflectedRays += other.reflectedRays;
        this.refractedRays += other.refractedRays;
        this.transmittedRays += other.transmittedRays;
    }

    /**
    TypeScript only (a worker has no shared heap, so it returns its counters
    to the owner, which adds them with `addCounters`): the counters, one
    number per counter, in a fixed order.
    */
    public exportCounters(): Float64Array {
        return Float64Array.from([
            this.rays,
            this.shadowRays,
            this.shadowCacheHits,
            this.reflectedRays,
            this.refractedRays,
            this.transmittedRays,
        ]);
    }

    /**
    TypeScript only: adds counters of another realm, as `exportCounters`
    gave them (as `add` does with an instance).
    */
    public addCounters(counters: Float64Array): void {
        this.rays += counters[0] ?? 0;
        this.shadowRays += counters[1] ?? 0;
        this.shadowCacheHits += counters[2] ?? 0;
        this.reflectedRays += counters[3] ?? 0;
        this.refractedRays += counters[4] ?? 0;
        this.transmittedRays += counters[5] ?? 0;
    }

    public recordRay(): void {
        this.rays++;
    }

    public recordShadowRay(): void {
        this.shadowRays++;
    }

    public recordShadowCacheHit(): void {
        this.shadowCacheHits++;
    }

    public recordReflectedRay(): void {
        this.reflectedRays++;
    }

    public recordRefractedRay(): void {
        this.refractedRays++;
    }

    public recordTransmittedRay(): void {
        this.transmittedRays++;
    }

    public getRays(): number {
        return this.rays;
    }

    public getShadowRays(): number {
        return this.shadowRays;
    }

    public getShadowCacheHits(): number {
        return this.shadowCacheHits;
    }

    public getReflectedRays(): number {
        return this.reflectedRays;
    }

    public getRefractedRays(): number {
        return this.refractedRays;
    }

    public getTransmittedRays(): number {
        return this.transmittedRays;
    }
}
