package vsdk.toolkit.common.statistics;

/**
The `RaytraceStatistics` counters of one thread: plain counters, written
only by the thread that owns them (a `RayQueryWorkspace`), so counting in a
parallel render writes nothing shared. The owner merges them into the
totals of `RaytraceStatistics` (`RaytraceStatistics.merge`) when its work
ends: `SimpleRaytracer` does it at the end of each `execute`, so the
threads of `ParallelRaytracer` merge once per band.

As `RaytraceStatistics`, every `record` call is one test of the enabled flag
when the statistics are disabled.
*/
public final class RaytraceCounters {
    private long primaryRays;
    private long shadowRays;
    private long reflectionRays;
    private long sceneTraversals;
    private long objectIntersectionTests;
    private long instanceLevelTraversals;
    private long instanceLevelNodeVisits;
    private long instanceLevelEntryTests;
    private long primitiveLevelTraversals;
    private long primitiveLevelNodeVisits;
    private long primitiveLevelPrimitiveTests;

    public RaytraceCounters()
    {
        clear();
    }

    public void clear()
    {
        primaryRays = 0;
        shadowRays = 0;
        reflectionRays = 0;
        sceneTraversals = 0;
        objectIntersectionTests = 0;
        instanceLevelTraversals = 0;
        instanceLevelNodeVisits = 0;
        instanceLevelEntryTests = 0;
        primitiveLevelTraversals = 0;
        primitiveLevelNodeVisits = 0;
        primitiveLevelPrimitiveTests = 0;
    }

    public void recordPrimaryRay()
    {
        if ( RaytraceStatistics.isEnabled() ) {
            primaryRays++;
        }
    }

    public void recordShadowRay()
    {
        if ( RaytraceStatistics.isEnabled() ) {
            shadowRays++;
        }
    }

    public void recordReflectionRay()
    {
        if ( RaytraceStatistics.isEnabled() ) {
            reflectionRays++;
        }
    }

    public void recordSceneTraversal()
    {
        if ( RaytraceStatistics.isEnabled() ) {
            sceneTraversals++;
        }
    }

    public void recordObjectIntersectionTest()
    {
        if ( RaytraceStatistics.isEnabled() ) {
            objectIntersectionTests++;
        }
    }

    /** One query of an instance level hierarchy */
    public void recordInstanceLevelTraversal(long nodeVisits, long entryTests)
    {
        if ( !RaytraceStatistics.isEnabled() ) {
            return;
        }
        instanceLevelTraversals++;
        instanceLevelNodeVisits += nodeVisits;
        instanceLevelEntryTests += entryTests;
    }

    /** One query of a primitive level hierarchy (or brute force loop) */
    public void recordPrimitiveLevelTraversal(long nodeVisits, long primitiveTests)
    {
        if ( !RaytraceStatistics.isEnabled() ) {
            return;
        }
        primitiveLevelTraversals++;
        primitiveLevelNodeVisits += nodeVisits;
        primitiveLevelPrimitiveTests += primitiveTests;
    }

    public long getPrimaryRays()
    {
        return primaryRays;
    }

    public long getShadowRays()
    {
        return shadowRays;
    }

    public long getReflectionRays()
    {
        return reflectionRays;
    }

    public long getSceneTraversals()
    {
        return sceneTraversals;
    }

    public long getObjectIntersectionTests()
    {
        return objectIntersectionTests;
    }

    public long getInstanceLevelTraversals()
    {
        return instanceLevelTraversals;
    }

    public long getInstanceLevelNodeVisits()
    {
        return instanceLevelNodeVisits;
    }

    public long getInstanceLevelEntryTests()
    {
        return instanceLevelEntryTests;
    }

    public long getPrimitiveLevelTraversals()
    {
        return primitiveLevelTraversals;
    }

    public long getPrimitiveLevelNodeVisits()
    {
        return primitiveLevelNodeVisits;
    }

    public long getPrimitiveLevelPrimitiveTests()
    {
        return primitiveLevelPrimitiveTests;
    }
}
