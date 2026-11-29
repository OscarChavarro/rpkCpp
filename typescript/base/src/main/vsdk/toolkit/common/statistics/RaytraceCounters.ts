import { RaytraceStatistics } from "./RaytraceStatistics.js";

/**
The `RaytraceStatistics` counters of one thread: plain counters, written
only by the thread that owns them (a `RayQueryWorkspace`), so counting in a
parallel render writes nothing shared. The owner merges them into the
totals of `RaytraceStatistics` (`RaytraceStatistics.merge`) when its work
ends: `SimpleRaytracer` does it at the end of each `execute`, so the
threads of `ParallelRaytracer` merge once per band.

As `RaytraceStatistics`, every `record` call is one test of the enabled flag
when the statistics are disabled. The counts are numbers (exact up to
2^53), added to the `bigint` totals by `merge`.
*/
export class RaytraceCounters {
    private primaryRays = 0;
    private shadowRays = 0;
    private reflectionRays = 0;
    private sceneTraversals = 0;
    private objectIntersectionTests = 0;
    private instanceLevelTraversals = 0;
    private instanceLevelNodeVisits = 0;
    private instanceLevelEntryTests = 0;
    private primitiveLevelTraversals = 0;
    private primitiveLevelNodeVisits = 0;
    private primitiveLevelPrimitiveTests = 0;

    public constructor() {
        this.clear();
    }

    public clear(): void {
        this.primaryRays = 0;
        this.shadowRays = 0;
        this.reflectionRays = 0;
        this.sceneTraversals = 0;
        this.objectIntersectionTests = 0;
        this.instanceLevelTraversals = 0;
        this.instanceLevelNodeVisits = 0;
        this.instanceLevelEntryTests = 0;
        this.primitiveLevelTraversals = 0;
        this.primitiveLevelNodeVisits = 0;
        this.primitiveLevelPrimitiveTests = 0;
    }

    public recordPrimaryRay(): void {
        if (RaytraceStatistics.isEnabled()) {
            this.primaryRays++;
        }
    }

    public recordShadowRay(): void {
        if (RaytraceStatistics.isEnabled()) {
            this.shadowRays++;
        }
    }

    public recordReflectionRay(): void {
        if (RaytraceStatistics.isEnabled()) {
            this.reflectionRays++;
        }
    }

    public recordSceneTraversal(): void {
        if (RaytraceStatistics.isEnabled()) {
            this.sceneTraversals++;
        }
    }

    public recordObjectIntersectionTest(): void {
        if (RaytraceStatistics.isEnabled()) {
            this.objectIntersectionTests++;
        }
    }

    /** One query of an instance level hierarchy */
    public recordInstanceLevelTraversal(nodeVisits: number, entryTests: number): void {
        if (!RaytraceStatistics.isEnabled()) {
            return;
        }
        this.instanceLevelTraversals++;
        this.instanceLevelNodeVisits += nodeVisits;
        this.instanceLevelEntryTests += entryTests;
    }

    /** One query of a primitive level hierarchy (or brute force loop) */
    public recordPrimitiveLevelTraversal(nodeVisits: number, primitiveTests: number): void {
        if (!RaytraceStatistics.isEnabled()) {
            return;
        }
        this.primitiveLevelTraversals++;
        this.primitiveLevelNodeVisits += nodeVisits;
        this.primitiveLevelPrimitiveTests += primitiveTests;
    }

    public getPrimaryRays(): number {
        return this.primaryRays;
    }

    public getShadowRays(): number {
        return this.shadowRays;
    }

    public getReflectionRays(): number {
        return this.reflectionRays;
    }

    public getSceneTraversals(): number {
        return this.sceneTraversals;
    }

    public getObjectIntersectionTests(): number {
        return this.objectIntersectionTests;
    }

    public getInstanceLevelTraversals(): number {
        return this.instanceLevelTraversals;
    }

    public getInstanceLevelNodeVisits(): number {
        return this.instanceLevelNodeVisits;
    }

    public getInstanceLevelEntryTests(): number {
        return this.instanceLevelEntryTests;
    }

    public getPrimitiveLevelTraversals(): number {
        return this.primitiveLevelTraversals;
    }

    public getPrimitiveLevelNodeVisits(): number {
        return this.primitiveLevelNodeVisits;
    }

    public getPrimitiveLevelPrimitiveTests(): number {
        return this.primitiveLevelPrimitiveTests;
    }
}
