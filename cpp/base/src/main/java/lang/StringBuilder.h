#ifndef __STRING_BUILDER__
#define __STRING_BUILDER__

#include "java/lang/Appendable.h"
#include "java/lang/String.h"
namespace java {

class StringBuilder : public Appendable {
  private:
    char *value;
    int lengthValue;
    int capacity;

    void
    ensureCapacity(int requiredLength);

    void
    assignText(const char *text, int textLength);

  public:
    StringBuilder();
    StringBuilder(const StringBuilder &other);
    explicit StringBuilder(const String &text);
    ~StringBuilder() override;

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

    StringBuilder &
    append(const String &text) override;

    StringBuilder &
    append(const String &text, int start, int end) override;

    StringBuilder &
    append(const char *text);

    StringBuilder &
    append(const char *text, int offset, int textLength);

    StringBuilder &
    append(char ch) override;

    StringBuilder &
    append(int value);

    StringBuilder &
    append(long value);

    StringBuilder &
    append(long long value);

    StringBuilder &
    append(unsigned int value);

    StringBuilder &
    append(unsigned long value);

    StringBuilder &
    append(unsigned long long value);

    /// As Java, with the text of `Double.toString` (i.e. "1.0")
    StringBuilder &
    append(double value);

    /// As Java: "true" or "false"
    StringBuilder &
    append(bool value);

    String
    toString() const;
};

}

#endif
