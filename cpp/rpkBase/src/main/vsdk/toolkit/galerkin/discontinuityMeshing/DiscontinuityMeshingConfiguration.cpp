#include <unistd.h>

#include "vsdk/toolkit/galerkin/discontinuityMeshing/DiscontinuityMeshingConfiguration.h"

DiscontinuityMeshingConfiguration::DiscontinuityMeshingConfiguration():
    numberOfThreads(DEFAULT_NUMBER_OF_THREADS),
    linkErrorThreshold(DEFAULT_LINK_ERROR_THRESHOLD),
    minimumElementArea(DEFAULT_MINIMUM_ELEMENT_AREA),
    discontinuities(DEFAULT_DISCONTINUITIES),
    sourceLevels(DEFAULT_SOURCE_LEVELS),
    localPass(DEFAULT_LOCAL_PASS),
    shading(DEFAULT_SHADING),
    segmentsOutput(),
    elementsOutput(),
    memoryLimit(DEFAULT_MEMORY_LIMIT)
{
}

DiscontinuityMeshingConfiguration::DiscontinuityMeshingConfiguration(
    int inNumberOfThreads,
    double inLinkErrorThreshold,
    double inMinimumElementArea,
    DiscontinuityMode inDiscontinuities,
    int inSourceLevels,
    LocalPass inLocalPass,
    Shading inShading,
    const java::String &inSegmentsOutput,
    const java::String &inElementsOutput,
    double inMemoryLimit):
    numberOfThreads(inNumberOfThreads),
    linkErrorThreshold(inLinkErrorThreshold),
    minimumElementArea(inMinimumElementArea),
    discontinuities(inDiscontinuities),
    sourceLevels(inSourceLevels < 1 ? 1 : inSourceLevels),
    localPass(inLocalPass),
    shading(inShading),
    segmentsOutput(inSegmentsOutput),
    elementsOutput(inElementsOutput),
    memoryLimit(inMemoryLimit)
{
}

int
DiscontinuityMeshingConfiguration::getNumberOfThreads() const {
    return numberOfThreads;
}

double
DiscontinuityMeshingConfiguration::getLinkErrorThreshold() const {
    return linkErrorThreshold;
}

double
DiscontinuityMeshingConfiguration::getMinimumElementArea() const {
    return minimumElementArea;
}

DiscontinuityMeshingConfiguration::DiscontinuityMode
DiscontinuityMeshingConfiguration::getDiscontinuities() const {
    return discontinuities;
}

int
DiscontinuityMeshingConfiguration::getSourceLevels() const {
    return sourceLevels;
}

const java::String &
DiscontinuityMeshingConfiguration::getSegmentsOutput() const {
    return segmentsOutput;
}

int
DiscontinuityMeshingConfiguration::resolveNumberOfThreads() const {
    int threads = numberOfThreads;
    if ( threads <= 0 ) {
        threads = static_cast<int>(sysconf(_SC_NPROCESSORS_ONLN));
    }
    return threads < 1 ? 1 : threads;
}

const java::String &
DiscontinuityMeshingConfiguration::getElementsOutput() const {
    return elementsOutput;
}

double
DiscontinuityMeshingConfiguration::getMemoryLimit() const {
    return memoryLimit;
}

long long
DiscontinuityMeshingConfiguration::resolveMemoryLimitBytes(long long physicalBytes) const {
    if ( memoryLimit > 0.0 ) {
        return static_cast<long long>(memoryLimit * BYTES_PER_GIB);
    }
    return static_cast<long long>(DEFAULT_MEMORY_FRACTION * static_cast<double>(physicalBytes));
}

DiscontinuityMeshingConfiguration::LocalPass
DiscontinuityMeshingConfiguration::getLocalPass() const {
    return localPass;
}

DiscontinuityMeshingConfiguration::Shading
DiscontinuityMeshingConfiguration::getShading() const {
    return shading;
}
