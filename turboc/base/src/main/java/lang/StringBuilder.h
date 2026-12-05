#ifndef __STRING_BUILDER__
#define __STRING_BUILDER__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Appendable.h"
#include "java/lang/String.h"

class StringBuilder : public Appendable {
  private:
char *value;
int lengthValue;
int capacity;

void
ensureCapacity(int requiredLength);

void
assignText(const char *text, int textLength);

  protected:
void
appendText(const String &text);

void
appendRange(const String &text, int start, int end);

void
appendCharacter(char ch);

  public:
StringBuilder();
StringBuilder(const StringBuilder &other);
explicit StringBuilder(const String &text);
~StringBuilder();

void
dispose();

StringBuilder &
operator=(const StringBuilder &other);

int
length() const;

char
charAt(int index) const;

/**
As Java `StringBuilder.setLength`: truncates the text, or extends it
with null characters (which end the text given by `toString`, a C
string).
@throws IndexOutOfBoundsException when `newLength` is negative
*/
void
setLength(int newLength);

StringBuilder *
asStringBuilder();

StringBuilder &
append(const String &text);

/**
Appends the characters of `text` from `start` to `end` (not included).
@throws IndexOutOfBoundsException when they are not in the text
*/
StringBuilder &
append(const String &text, int start, int end);

StringBuilder &
append(const char *text);

StringBuilder &
append(const char *text, int offset, int textLength);

StringBuilder &
append(char ch);

StringBuilder &
append(int value);

StringBuilder &
append(long value);

#ifdef VSDK_HAS_LONG_LONG
StringBuilder &
append(long long value);
#endif

/// As Java, with the text of `Double.toString` (i.e. "1.0")
StringBuilder &
append(double value);

/// As Java's append(boolean): "true" or "false" (BOOLEAN is an int, so
/// it cannot overload append)
StringBuilder &
appendBoolean(BOOLEAN value);

String
toString() const;
};


#endif
