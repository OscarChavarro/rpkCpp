#include "vsdk/toolkit/io/geometry/mgf/MgfError.h"

// Numbered as Ward's parser; this reader does not give codes 10 and 11
const char *const MgfError::MESSAGES[MGF_NUMBER_OF_ERRORS] = {
    "No error",
    "Unknown entity",
    "Wrong number of arguments",
    "Wrong argument type",
    "Illegal argument value",
    "Undefined reference",
    "Cannot open input file",
    "Error in included file",
    "Out of memory",
    "Seek failure",
    "Illegal material specification",
    "Input line too long",
    "Unmatched context close"
};

const char *
MgfError::message(int code) {
    return MESSAGES[code];
}
