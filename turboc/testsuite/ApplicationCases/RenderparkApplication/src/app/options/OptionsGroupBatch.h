#ifndef __OPTIONS_GROUP_BATCH__
#define __OPTIONS_GROUP_BATCH__

#include "app/options/BatchOptions.h"

class OptionsGroupBatch{
  private:
    static BatchOptions batchOptionsState;

    static void setIntTrue(int &value);

  public:
    static void parse( int *argc, char **argv, BatchOptions &batchOptions);

    static void batchParseOptions( int *argc, char **argv, BatchOptions *options);
};

#endif
