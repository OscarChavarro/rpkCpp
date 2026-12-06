#ifndef __DEFAULT_PARSER__
#define __DEFAULT_PARSER__

#include <cstdlib>
#include <cstring>
#include "java/lang/Integer.h"

template<typename T>
struct DefaultParser {
    static bool parse(const char * /*input*/, T & /*out*/);
};

template <typename T>
inline bool
DefaultParser<T>::parse(const char * /*input*/, T & /*out*/) {
    return false;
}

template<>
struct DefaultParser<int> {
    static bool parse(const char *input, int &out);
};

inline bool
DefaultParser<int>::parse(const char *input, int &out) {
    if ( input == nullptr ) {
        return false;
    }
    char *endPointer = nullptr;
    const long parsedValue = strtol(input, &endPointer, 10);
    if ( endPointer == input || *endPointer != '\0' ) {
        return false;
    }
    if ( parsedValue < static_cast<long>(java::Integer::MIN_VALUE)
         || parsedValue > static_cast<long>(java::Integer::MAX_VALUE) ) {
        return false;
    }
    out = static_cast<int>(parsedValue);
    return true;
}

template<>
struct DefaultParser<long> {
    static bool parse(const char *input, long &out);
};

inline bool
DefaultParser<long>::parse(const char *input, long &out) {
    if ( input == nullptr ) {
        return false;
    }
    char *endPointer = nullptr;
    const long parsedValue = strtol(input, &endPointer, 10);
    if ( endPointer == input || *endPointer != '\0' ) {
        return false;
    }
    out = parsedValue;
    return true;
}

template<>
struct DefaultParser<double> {
    static bool parse(const char *input, double &out);
};

inline bool
DefaultParser<double>::parse(const char *input, double &out) {
    if ( input == nullptr ) {
        return false;
    }
    char *endPointer = nullptr;
    const double parsedValue = strtod(input, &endPointer);
    if ( endPointer == input || *endPointer != '\0' ) {
        return false;
    }
    out = parsedValue;
    return true;
}

template<>
struct DefaultParser<bool> {
  private:
    static char toLowerAscii(char c);

    static bool equalsIgnoreCase(const char *a, const char *b);

  public:
    static bool parse(const char *input, bool &out);
};

inline bool
DefaultParser<bool>::parse(const char *input, bool &out) {
    if ( input == nullptr ) {
        return false;
    }
    if ( equalsIgnoreCase(input, "true")
         || equalsIgnoreCase(input, "yes")
         || strcmp(input, "1") == 0 ) {
        out = true;
        return true;
    }
    if ( equalsIgnoreCase(input, "false")
         || equalsIgnoreCase(input, "no")
         || strcmp(input, "0") == 0 ) {
        out = false;
        return true;
    }
    return false;
}

inline char
DefaultParser<bool>::toLowerAscii(char c) {
    if ( c >= 'A' && c <= 'Z' ) {
        return static_cast<char>(c - 'A' + 'a');
    }
    return c;
}

inline bool
DefaultParser<bool>::equalsIgnoreCase(const char *a, const char *b) {
    if ( a == nullptr || b == nullptr ) {
        return false;
    }
    unsigned long i = 0;
    while ( a[i] != '\0' && b[i] != '\0' ) {
        if ( toLowerAscii(a[i]) != toLowerAscii(b[i]) ) {
            return false;
        }
        i++;
    }
    return a[i] == '\0' && b[i] == '\0';
}

template<>
struct DefaultParser<char *> {
    static bool parse(const char *input, char *&out);
};

inline bool
DefaultParser<char *>::parse(const char *input, char *&out) {
    if ( input == nullptr ) {
        return false;
    }
    out = const_cast<char *>(input);
    return true;
}

template<>
struct DefaultParser<const char *> {
    static bool parse(const char *input, const char *&out);
};

inline bool
DefaultParser<const char *>::parse(const char *input, const char *&out) {
    if ( input == nullptr ) {
        return false;
    }
    out = input;
    return true;
}

#endif
