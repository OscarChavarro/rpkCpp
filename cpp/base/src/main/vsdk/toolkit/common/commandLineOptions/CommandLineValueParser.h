#ifndef __COMMAND_LINE_VALUE_PARSER__
#define __COMMAND_LINE_VALUE_PARSER__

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
    @return true when `text` is a decimal integer that fits in an `int`;
    then `value` gets it
    */
    static bool parseInteger(const java::String &text, int *value);

    /**
    @return true when `text` is a decimal integer that fits in a `long`
    */
    static bool parseLong(const java::String &text, long *value);

    /**
    @return true when `text` is a number for `strtod` (decimal or
    exponent notation; `inf` and `nan` are rejected)
    */
    static bool parseDouble(const java::String &text, double *value);

    /**
    Parses `count` numbers with `parseDouble`.
    @return -1 when all of them are numbers, or the index of the first one
    that is not
    */
    static int parseDoubles(const java::String *texts, int count, double *values);

    /**
    Splits `text` at the commas: `count` gets the number of pieces, and
    `pieces` (an array of at least `capacity` strings) the first `capacity`
    of them.
    */
    static void splitAtCommas(const java::String &text, java::String *pieces, int capacity, int *count);
};

#endif
