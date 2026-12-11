#ifndef __COMMAND_LINE_VALUE_PARSER__
#define __COMMAND_LINE_VALUE_PARSER__

#include "vsdk/toolkit/common/VSDK.h"

#include "java/lang/String.h"

/**
Conversions of command line values that report failure instead of throwing:
the whole text must be the number, with no leading or trailing characters.
Numbers are read with the C library (`strtol`, `strtod`), so a decimal text
gives the same double as before the framework existed.
*/
class CommandLineValueParser {
  private:
    CommandLineValueParser();

  public:
    /**
    @return TRUE when `text` is a decimal integer that fits in an `int`;
    then `value` gets it
    */
    static BOOLEAN parseInteger(const String &text, int *value);

    /**
    @return TRUE when `text` is a decimal integer that fits in a `long`
    */
    static BOOLEAN parseLong(const String &text, long *value);

    /**
    @return TRUE when `text` is a number for `strtod` (decimal or
    exponent notation; `inf` and `nan` are rejected)
    */
    static BOOLEAN parseDouble(const String &text, double *value);

    /**
    Parses `count` numbers with `parseDouble`.
    @return -1 when all of them are numbers, or the index of the first one
    that is not
    */
    static int parseDoubles(const String *texts, int count, double *values);

    /**
    Splits `text` at the commas: `count` gets the number of pieces, and
    `pieces` (an array of at least `capacity` strings) the first `capacity`
    of them.
    */
    static void splitAtCommas(const String &text, String *pieces, int capacity, int *count);
};

#endif
