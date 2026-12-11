#include "vsdk/toolkit/common/commandLineOptions/FileOption.h"

FileOption::FileOption(const char *name, const char *description, const char *defaultValue):
    StringOption(name, "FILE", description, defaultValue)
{
}
