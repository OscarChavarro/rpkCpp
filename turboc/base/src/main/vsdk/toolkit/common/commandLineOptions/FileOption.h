#ifndef __FILE_OPTION__
#define __FILE_OPTION__

#include "vsdk/toolkit/common/VSDK.h"

#include "vsdk/toolkit/common/commandLineOptions/StringOption.h"

/**
A text option whose value is a file name: the help calls the value `FILE`
*/
class FileOption : public StringOption {
  public:
    FileOption(const char *name, const char *description, const char *defaultValue);
};

#endif
