
#include "vsdk/toolkit/common/VSDK.h"
#ifndef __OPTIONS_GROUP_GALERKIN__
#define __OPTIONS_GROUP_GALERKIN__

class OptionsGroupGalerkin{
  private:
    static int trueValue;
    static int falseValue;

    static void iterationMethodOption(char *&value);
    static void shaftCullingOption(char *&value);
    static void clusteringStrategyOption(char *&value);
    static void hierarchicalOption(int &value);
    static void lazyOption(int &value);
    static void clusteringOption(int &value);
    static void importanceOption(int &value);
    static void ambientOption(int &value);

  public:
    static void galerkinParseOptions(int *argc, char **argv);
};

#endif
