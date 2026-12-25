#include "vsdk/toolkit/common/commandLineOptions/FileOption.h"

FileOption::FileOption(const char *nameRef, const char *descriptionRef, const char *defaultValueRef):
    StringOption(nameRef, "FILE", descriptionRef, defaultValueRef)
{
}
