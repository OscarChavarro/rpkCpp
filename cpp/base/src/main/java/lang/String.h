#ifndef __STRING__
#define __STRING__

#include <cstdarg>
namespace java {

class String {
  private:
    char *value;

    void
    assignText(const char *text);

  public:

    String();
    String(const String &other);
    String(const char *text);
    ~String();

    void
    dispose();

    String &
    operator=(const String &other);

    String &
    operator=(const char *other);

    const char *
    c_str() const;

    int
    length() const;

    bool
    isEmpty() const;

    char
    charAt(int index) const;

    bool
    equals(const String &other) const;

    bool
    equals(const char *other) const;

    String
    substring(int beginIndex) const;

    String
    substring(int beginIndex, int endIndex) const;

    int
    indexOf(char token, int fromIndex = 0) const;

    bool
    startsWith(const char *prefix) const;

    /**
    Emulation of `String.startsWith(String, int)`.
    @return true if `prefix` occurs at `offset`
    */
    bool
    startsWith(const char *prefix, int offset) const;

    /**
    @return the index of the first occurrence of the text, or -1
    */
    int
    indexOf(const String &text, int fromIndex = 0) const;

    /**
    As Java `String.lastIndexOf(int)`.
    @return the index of the last occurrence of the character, or -1
    */
    int
    lastIndexOf(char token) const;

    /**
    As Java `String.lastIndexOf(int, int)`: searches backward from
    `fromIndex` (-1 when `fromIndex` is negative).
    */
    int
    lastIndexOf(char token, int fromIndex) const;

    /**
    As Java `String.lastIndexOf(String)`: the length for an empty text.
    */
    int
    lastIndexOf(const String &text) const;

    /**
    As Java `String.lastIndexOf(String, int)`: the last occurrence that
    starts at `fromIndex` or before (-1 when `fromIndex` is negative).
    */
    int
    lastIndexOf(const String &text, int fromIndex) const;

    /**
    As Java `String.compareTo`: lexicographic order of the bytes.
    @return a negative number, zero or a positive number when this string
    goes before, is equal to or goes after `other`
    */
    int
    compareTo(const String &other) const;

    bool
    contains(const String &text) const;

    bool
    endsWith(const String &suffix) const;

    /**
    Emulation of `String.replace(CharSequence, CharSequence)`: replaces every
    occurrence of the target, from the start to the end.
    */
    String
    replace(const String &target, const String &replacement) const;

    /// ASCII only, as the texts of the port are
    String
    toUpperCase() const;

    /// ASCII only, as the texts of the port are
    String
    toLowerCase() const;

    bool
    equalsIgnoreCase(const String &other) const;

    /**
    @return the text without leading and trailing characters up to the
    space (as Java `trim`)
    */
    String
    trim() const;

    String
    concat(const String &other) const;

    String
    concat(const char *other) const;

    String
    operator+ (const String &other) const;

    String
    operator+ (const char *other) const;

    String &
    operator+= (const String &other);

    String &
    operator+= (const char *other);

    String
    operator+ (char other) const;

    String &
    operator+= (char other);

    static String
    valueOf(long long value);

    static String
    valueOf(unsigned long long value);

    static String
    valueOf(long value);

    static String
    valueOf(unsigned long value);

    static String
    valueOf(int value);

    static String
    valueOf(unsigned int value);

    static String
    valueOf(double value);

    static String
    valueOf(float value);

    /**
    Emulation of `String.format`, with the conversions of C `printf`.
    */
    static String
    format(const char *format, ...);

};

String operator+ (const char *left, const String &right);

}

#endif
