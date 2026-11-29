#include "vsdk/toolkit/common/statistics/RaytraceCounters.h"
#include "vsdk/toolkit/common/statistics/RaytraceStatistics.h"

RaytraceCounters::RaytraceCounters()
{
    clear();
}

void
RaytraceCounters::clear()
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

void
RaytraceCounters::recordPrimaryRay()
{
    if ( RaytraceStatistics::isEnabled() ) primaryRays++;
}

void
RaytraceCounters::recordShadowRay()
{
    if ( RaytraceStatistics::isEnabled() ) shadowRays++;
}

void
RaytraceCounters::recordReflectionRay()
{
    if ( RaytraceStatistics::isEnabled() ) reflectionRays++;
}

void
RaytraceCounters::recordSceneTraversal()
{
    if ( RaytraceStatistics::isEnabled() ) sceneTraversals++;
}

void
RaytraceCounters::recordObjectIntersectionTest()
{
    if ( RaytraceStatistics::isEnabled() ) objectIntersectionTests++;
}

void
RaytraceCounters::recordInstanceLevelTraversal(long int nodeVisits, long int entryTests)
{
    if ( !RaytraceStatistics::isEnabled() ) return;
    instanceLevelTraversals++;
    instanceLevelNodeVisits += nodeVisits;
    instanceLevelEntryTests += entryTests;
}

void
RaytraceCounters::recordPrimitiveLevelTraversal(long int nodeVisits, long int primitiveTests)
{
    if ( !RaytraceStatistics::isEnabled() ) return;
    primitiveLevelTraversals++;
    primitiveLevelNodeVisits += nodeVisits;
    primitiveLevelPrimitiveTests += primitiveTests;
}

long long RaytraceCounters::getPrimaryRays() const { return primaryRays; }
long long RaytraceCounters::getShadowRays() const { return shadowRays; }
long long RaytraceCounters::getReflectionRays() const { return reflectionRays; }
long long RaytraceCounters::getSceneTraversals() const { return sceneTraversals; }
long long RaytraceCounters::getObjectIntersectionTests() const { return objectIntersectionTests; }
long long RaytraceCounters::getInstanceLevelTraversals() const { return instanceLevelTraversals; }
long long RaytraceCounters::getInstanceLevelNodeVisits() const { return instanceLevelNodeVisits; }
long long RaytraceCounters::getInstanceLevelEntryTests() const { return instanceLevelEntryTests; }
long long RaytraceCounters::getPrimitiveLevelTraversals() const { return primitiveLevelTraversals; }
long long RaytraceCounters::getPrimitiveLevelNodeVisits() const { return primitiveLevelNodeVisits; }
long long RaytraceCounters::getPrimitiveLevelPrimitiveTests() const { return primitiveLevelPrimitiveTests; }
