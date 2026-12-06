#ifndef __OPTIONS_GROUP_RAYTRACING__
#define __OPTIONS_GROUP_RAYTRACING__

class OptionsGroupRaytracing final {
  private:
    static void makeMethodsHelpMessage(char *buffer);

  public:
    static void parse(
        int *argc,
        char **argv,
        char *rayTracerName);
};

#endif
