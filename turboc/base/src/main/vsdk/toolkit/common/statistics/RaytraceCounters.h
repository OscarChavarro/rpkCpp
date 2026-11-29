#ifndef __RAYTRACE_COUNTERS__
#define __RAYTRACE_COUNTERS__

/**
The `RaytraceStatistics` counters of one thread: plain counters, written
only by the thread that owns them (a `RayQueryWorkspace`), so counting in a
parallel render writes nothing shared. The owner merges them into the
totals of `RaytraceStatistics` (`RaytraceStatistics::merge`) when its work
ends: `SimpleRaytracer` does it at the end of each `execute`, so the
threads of `ParallelRaytracer` merge once per band.

As `RaytraceStatistics`, every `record` call is one test of the enabled flag
when the statistics are disabled.
*/
class RaytraceCounters {
  private:
    long long primaryRays;
    long long shadowRays;
    long long reflectionRays;
    long long sceneTraversals;
    long long objectIntersectionTests;
    long long instanceLevelTraversals;
    long long instanceLevelNodeVisits;
    long long instanceLevelEntryTests;
    long long primitiveLevelTraversals;
    long long primitiveLevelNodeVisits;
    long long primitiveLevelPrimitiveTests;

  public:
    RaytraceCounters();

    void clear();

    void recordPrimaryRay();
    void recordShadowRay();
    void recordReflectionRay();
    void recordSceneTraversal();
    void recordObjectIntersectionTest();
    /** One query of an instance level hierarchy */
    void recordInstanceLevelTraversal(long int nodeVisits, long int entryTests);
    /** One query of a primitive level hierarchy (or brute force loop) */
    void recordPrimitiveLevelTraversal(long int nodeVisits, long int primitiveTests);

    long long getPrimaryRays() const;
    long long getShadowRays() const;
    long long getReflectionRays() const;
    long long getSceneTraversals() const;
    long long getObjectIntersectionTests() const;
    long long getInstanceLevelTraversals() const;
    long long getInstanceLevelNodeVisits() const;
    long long getInstanceLevelEntryTests() const;
    long long getPrimitiveLevelTraversals() const;
    long long getPrimitiveLevelNodeVisits() const;
    long long getPrimitiveLevelPrimitiveTests() const;
};

#endif
