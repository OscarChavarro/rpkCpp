#include "java/lang/System.h"
#include "vsdk/toolkit/raycasting/common/RayTracingTime.h"

const double RayTracingTime::NANOSECONDS_PER_SECOND = 1000000000.0;

RayTracingTime::RayTracingTime(): start(0), seconds(0.0)
{
}

void
RayTracingTime::begin() {
    start = java::System::nanoTime();
}

void
RayTracingTime::end() {
    seconds += static_cast<double>(java::System::nanoTime() - start) / NANOSECONDS_PER_SECOND;
}

double
RayTracingTime::getSeconds() const {
    return seconds;
}

void
RayTracingTime::print(const char *rayTracerName) const {
    java::System::out.printf("%s: net ray tracing time %.4f secs.\n", rayTracerName, seconds);
}
