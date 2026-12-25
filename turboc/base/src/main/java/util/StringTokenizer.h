#ifndef __STRING_TOKENIZER__
#define __STRING_TOKENIZER__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

class StringTokenizer {
  private:
    /// OWN: deleted in `StringTokenizer::dispose`.
    char *text;
    /// OWN: deleted in `StringTokenizer::dispose`.
    char *delimiters;
    int cursor;

    BOOLEAN
    isDelimiter(char ch) const;

    int
    findTokenStart(int from) const;

    int
    findTokenEnd(int from) const;

  public:
    /// BORROW: `delimitersRef`: valid during the call; never deleted here.
    explicit StringTokenizer(const String &text, const char *delimitersRef = " \t\n\r\f");
    ~StringTokenizer();

    void
    dispose();

    BOOLEAN
    hasMoreTokens() const;

    String
    nextToken();
private:
    // Not copyable: declared and not defined
    StringTokenizer(const StringTokenizer&);
    StringTokenizer& operator=(const StringTokenizer&);
};


#endif
