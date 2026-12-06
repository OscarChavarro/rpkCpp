#ifndef __OPTIONS_GROUP_RAYTRACING_METHOD__
#define __OPTIONS_GROUP_RAYTRACING_METHOD__

class OptionsGroupRaytracingMethod final {
  private:
    static char *raytracingMethodsString;
    static char *rayTracerName;

    static void mainRayTracingOption(char *&value);

  public:
    static void rayTracingParseOptions(
        int *argc,
        char **argv,
        char raytracingMethodsStringOut[],
        char *rayTracerNameOut);
};

#endif
