#ifndef __OPTIONS_GROUP_BATCH__
#define __OPTIONS_GROUP_BATCH__

#include "options/BatchOptions.h"

class OptionsGroupBatch final {
  private:
    static BatchOptions batchOptionsState;

    static void setIntTrue(int &value);

  public:
    static void parse(
        int *argc,
        char **argv,
        BatchOptions &batchOptions);

    static void batchParseOptions(
        int *argc,
        char **argv,
        BatchOptions *options);
};

#endif
