#ifndef __RAY_TRACING_TIME__
#define __RAY_TRACING_TIME__

/**
The net time of the ray tracing of an image: the intervals between `begin`
and `end`, which enclose only the tracing of the pixels (the scene tables,
the preparation of the samplers and the export of the image stay outside).
Every ray tracer, of the CPU and of the GPU, prints it the same way.
*/
class RayTracingTime final {
  private:
    static const double NANOSECONDS_PER_SECOND;

    long long start;
    double seconds;

  public:
    RayTracingTime();

    void begin();
    /** Adds the interval since the last `begin` */
    void end();
    double getSeconds() const;
    /** Prints "<name>: net ray tracing time S secs." with four decimals */
    void print(const char *rayTracerName) const;
};

#endif
