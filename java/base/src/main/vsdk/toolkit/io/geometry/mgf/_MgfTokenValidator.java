package vsdk.toolkit.io.geometry.mgf;

/**
The number and name formats of MGF words. The C++ reader reads the numbers
with strtod and strtol: parseFloat and parseInt give their results here.
*/
public class _MgfTokenValidator {
    private static boolean isAsciiCode(int value)
    {
        return value >= 0 && value <= 127;
    }

    private static boolean isAsciiGraph(int value)
    {
        return value >= 33 && value <= 126;
    }

    // C's isspace
    private static boolean isSpace(char c)
    {
        return c == ' ' || c == '\t' || c == '\n' || c == '\u000B' || c == '\f' || c == '\r';
    }

    private static boolean isDigit(char c)
    {
        return c >= '0' && c <= '9';
    }

    // The character at index, '\0' past the end, as in a C string
    private static char at(String text, int index)
    {
        return index < text.length() ? text.charAt(index) : '\0';
    }

    /**
    Skip integer in string
    @return the index after it, or -1 when there is none
    */
    private static int skipInt(String text, int start)
    {
        int index = start;
        while ( isSpace(at(text, index)) ) {
            index++;
        }
        if ( at(text, index) == '-' || at(text, index) == '+' ) {
            index++;
        }
        if ( !isDigit(at(text, index)) ) {
            return -1;
        }
        do {
            index++;
        } while ( isDigit(at(text, index)) );
        return index;
    }

    /**
    Skip double in string
    @return the index after it, or -1 when there is none
    */
    private static int skipFloat(String text, int start)
    {
        int startIndex = start;
        while ( isSpace(at(text, startIndex)) ) {
            startIndex++;
        }
        if ( at(text, startIndex) == '-' || at(text, startIndex) == '+' ) {
            startIndex++;
        }
        int currentIndex = startIndex;
        while ( isDigit(at(text, currentIndex)) ) {
            currentIndex++;
        }
        if ( at(text, currentIndex) == '.' ) {
            currentIndex++;
            startIndex++;
            while ( isDigit(at(text, currentIndex)) ) {
                currentIndex++;
            }
        }
        if ( currentIndex == startIndex ) {
            return -1;
        }
        if ( at(text, currentIndex) == 'e' || at(text, currentIndex) == 'E' ) {
            return skipInt(text, currentIndex + 1);
        }
        return currentIndex;
    }

    /**
    Check integer format with delimiter set (the end of the text is one)
    */
    public static boolean isIntDelimited(String text, String delimiters)
    {
        int cp = skipInt(text, 0);
        return cp >= 0 && (cp == text.length() || delimiters.indexOf(text.charAt(cp)) >= 0);
    }

    /**
    Check double format with delimiter set (the end of the text is one)
    */
    public static boolean isFloatDelimited(String text, String delimiters)
    {
        int cp = skipFloat(text, 0);
        return cp >= 0 && (cp == text.length() || delimiters.indexOf(text.charAt(cp)) >= 0);
    }

    /**
    Check double format
    */
    public static boolean isFloat(String text)
    {
        return skipFloat(text, 0) == text.length();
    }

    /**
    Check integer format
    */
    public static boolean isInt(String text)
    {
        return skipInt(text, 0) == text.length();
    }

    /**
    Check for legal identifier name
    */
    public static boolean isName(String text)
    {
        int index = 0;
        while ( at(text, index) == '_' ) {
            // skip leading underscores
            index++;
        }
        char first = at(text, index);
        if ( !isAsciiCode(first) || !Character.isLetter(first) ) {
            // start with a letter
            return false;
        }
        int tokenIndex = index + 1;
        while ( isAsciiCode(at(text, tokenIndex)) && isAsciiGraph(at(text, tokenIndex)) ) {
            // all visible characters
            tokenIndex++;
        }
        return tokenIndex == text.length(); // nothing else
    }

    /**
    The value strtod gives for a word of the isFloat format: the decimal
    number rounded to the nearest double. 0 when the word does not start
    with one.
    */
    public static double parseFloat(String text)
    {
        int index = 0;
        while ( isSpace(at(text, index)) ) {
            index++;
        }
        int start = index;
        if ( at(text, index) == '-' || at(text, index) == '+' ) {
            index++;
        }
        int digits = 0;
        while ( isDigit(at(text, index)) ) {
            index++;
            digits++;
        }
        if ( at(text, index) == '.' ) {
            index++;
            while ( isDigit(at(text, index)) ) {
                index++;
                digits++;
            }
        }
        if ( digits == 0 ) {
            return 0.0;
        }
        if ( at(text, index) == 'e' || at(text, index) == 'E' ) {
            int exponent = index + 1;
            if ( at(text, exponent) == '-' || at(text, exponent) == '+' ) {
                exponent++;
            }
            if ( isDigit(at(text, exponent)) ) {
                index = exponent;
                while ( isDigit(at(text, index)) ) {
                    index++;
                }
            }
        }
        return Double.parseDouble(text.substring(start, index));
    }

    /**
    The value strtol (base 10) gives: the leading integer, saturated to the
    range of a 64 bit long; 0 when the word does not start with one
    */
    public static long parseInt(String text)
    {
        int index = 0;
        while ( isSpace(at(text, index)) ) {
            index++;
        }
        boolean negative = false;
        if ( at(text, index) == '-' || at(text, index) == '+' ) {
            negative = at(text, index) == '-';
            index++;
        }
        long value = 0;
        boolean saturated = false;
        while ( isDigit(at(text, index)) ) {
            int digit = at(text, index) - '0';
            if ( !saturated ) {
                if ( value > (Long.MAX_VALUE - digit) / 10 ) {
                    saturated = true;
                }
                else {
                    value = value * 10 + digit;
                }
            }
            index++;
        }
        if ( saturated ) {
            return negative ? Long.MIN_VALUE : Long.MAX_VALUE;
        }
        return negative ? -value : value;
    }
}
