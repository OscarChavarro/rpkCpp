#ifndef __WRL_TOKENIZER__
#define __WRL_TOKENIZER__

#include "vsdk/toolkit/common/VSDK.h"

#include "java/lang/String.h"
#include "vsdk/toolkit/io/PersistenceElement.h"

enum _WrlTokenKind {
    /// An Id or a keyword
    WRL_TOKEN_WORD,
    /// The text of something that starts like a number; checked by the parser
    WRL_TOKEN_NUMBER,
    /// A quoted string, without its quotes and escapes
    WRL_TOKEN_STRING,
    /// One of { } [ ] .
    WRL_TOKEN_SYMBOL,
    WRL_TOKEN_END,
    /// A byte that can not start a token, or a string without its end
    WRL_TOKEN_ERROR
};

/// One token of a VRML file and the line where it starts
class _WrlToken {
  private:
    _WrlTokenKind kind;
    String text;
    int line;

  public:
    _WrlToken();
    _WrlToken(_WrlTokenKind inKind, const String &inText, int inLine);

    _WrlTokenKind getKind() const;
    const String &getText() const;
    int getLine() const;
    /// A word or a symbol with exactly that text (never a string)
    /// BORROW: `wordOrSymbolRef`: valid during the call; never deleted here.
    BOOLEAN is(const char *wordOrSymbolRef) const;
};

/**
Lexical analysis of VRML 97 (Annex A.1): reads the bytes of a
`PersistenceElement` and gives tokens. Commas, blanks and comments are
white space; strings may span lines and take the escapes \" and \\. Ids
may hold any UTF-8 character but the ones the grammar excludes.
*/
class _WrlTokenizer {
  private:
    enum { BUFFER_SIZE = 8192 };

    /// BORROW: data of the caller of the parser; must outlive this tokenizer; never deleted here.
    PersistenceElement *sourceRef;
    unsigned char buffer[BUFFER_SIZE];
    int bufferLength;
    int bufferPosition;
    long remaining;
    BOOLEAN lengthKnown;
    BOOLEAN exhausted;
    BOOLEAN readFailed;
    int line;
    _WrlToken lookahead;
    BOOLEAN hasLookahead;

    void fill();
    int peekByte();
    int nextByte();
    _WrlToken scan();

    static BOOLEAN isWhiteSpace(int c);
    static BOOLEAN isIdCharacter(int c);
    static BOOLEAN isNumberCharacter(int c);
    static BOOLEAN isDigit(int c);

  public:
    /// BORROW: `inSourceRef`: data of the caller of the parser; must outlive this tokenizer; never
    /// deleted here.
    explicit _WrlTokenizer(PersistenceElement *inSourceRef);
  private:
    _WrlTokenizer(const _WrlTokenizer &);
    _WrlTokenizer &operator=(const _WrlTokenizer &);
  public:

    /// The first line, without its end; call it before any token
    String readFirstLine();

    const _WrlToken &peek();
    _WrlToken next();

    /// True when the source reported a read error
    BOOLEAN hasReadFailed() const;
};

#endif
