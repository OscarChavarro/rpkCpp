#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/DiscontinuityMeshingConfiguration.h"

const double DiscontinuityMeshingConfiguration::DEFAULT_LINK_ERROR_THRESHOLD = 1e-5;
const double DiscontinuityMeshingConfiguration::DEFAULT_MINIMUM_ELEMENT_AREA = 1e-6;
const double DiscontinuityMeshingConfiguration::DEFAULT_MEMORY_LIMIT = 0.0;
const double DiscontinuityMeshingConfiguration::DEFAULT_MEMORY_FRACTION = 0.5;
const double DiscontinuityMeshingConfiguration::BYTES_PER_GIB = 1024.0 * 1024.0 * 1024.0;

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
    const String &inSegmentsOutput,
    const String &inElementsOutput,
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

const String &
DiscontinuityMeshingConfiguration::getSegmentsOutput() const {
    return segmentsOutput;
}

/**
Unlike the cpp port, which runs one thread per online processor when the
number of threads is 0 or less: this port has no threads (there are none
under DOS), so its solver always runs one worker
*/
int
DiscontinuityMeshingConfiguration::resolveNumberOfThreads() const {
    return 1;
}

const String &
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
        return ((long long)(memoryLimit * BYTES_PER_GIB));
    }
    return ((long long)(DEFAULT_MEMORY_FRACTION * ((double)(physicalBytes))));
}

DiscontinuityMeshingConfiguration::LocalPass
DiscontinuityMeshingConfiguration::getLocalPass() const {
    return localPass;
}

DiscontinuityMeshingConfiguration::Shading
DiscontinuityMeshingConfiguration::getShading() const {
    return shading;
}
