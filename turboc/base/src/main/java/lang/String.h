#ifndef __STRING__
#define __STRING__

#include "vsdk/toolkit/common/VSDK.h"

class String {
  private:
/// OWN: deleted in `String::assignText`, `String::dispose`.
char *value;

/// BORROW: `textRef`: valid during the call; never deleted here.
void
assignText(const char *textRef);

  public:
String();
String(const String &other);
/// BORROW: `textRef`: valid during the call; never deleted here.
String(const char *textRef);
~String();

void
dispose();

String &
operator=(const String &other);

/// BORROW: `otherRef`: valid during the call; never deleted here.
String &
operator=(const char *otherRef);

/// BORROW (return): characters of this text, or a constant when empty; valid until it changes or
/// ends; never deleted.
const char *
c_str() const;

int
length() const;

BOOLEAN
isEmpty() const;

char
charAt(int index) const;

BOOLEAN
equals(const String &other) const;

/// BORROW: `otherRef`: valid during the call; never deleted here.
BOOLEAN
equals(const char *otherRef) const;

String
substring(int beginIndex) const;

String
substring(int beginIndex, int endIndex) const;

int
indexOf(char token, int fromIndex = 0) const;

/// BORROW: `prefixRef`: valid during the call; never deleted here.
BOOLEAN
startsWith(const char *prefixRef) const;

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

BOOLEAN
contains(const String &text) const;

BOOLEAN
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

BOOLEAN
equalsIgnoreCase(const String &other) const;

/**
@return the text without leading and trailing characters up to the
space (as Java `trim`)
*/
String
trim() const;

String
concat(const String &other) const;

/// BORROW: `otherRef`: valid during the call; never deleted here.
String
concat(const char *otherRef) const;

String
operator+(const String &other) const;

/// BORROW: `otherRef`: valid during the call; never deleted here.
String
operator+(const char *otherRef) const;

String &
operator+=(const String &other);

/// BORROW: `otherRef`: valid during the call; never deleted here.
String &
operator+=(const char *otherRef);

#ifdef VSDK_HAS_LONG_LONG
static String
valueOf(long long value);

static String
valueOf(unsigned long long value);
#endif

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
};

/** Equality of two values (see vsdkEquals in Objects.h) */
inline BOOLEAN
vsdkEquals(const String &a, const String &b)
{
    return a.equals(b);
}

/** Natural order of two values (see _naturalOrderValueLess in Comparator.h) */
inline int
_naturalOrderValueLess(const String &a, const String &b)
{
    return a.compareTo(b) < 0;
}

/// BORROW: `leftRef`: valid during the call; never deleted here.
String operator+(const char *leftRef, const String &right);


#endif
