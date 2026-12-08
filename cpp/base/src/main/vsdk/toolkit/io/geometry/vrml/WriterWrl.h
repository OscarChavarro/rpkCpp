#ifndef __WRITER_WRL__
#define __WRITER_WRL__

#include "java/lang/String.h"
#include "java/lang/StringBuilder.h"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlDocument.h"

/**
Writer of a `WrlDocument` as the text of a VRML 97 file, through a
`PersistenceElement` only. The output is canonical: two spaces of
indentation, one field per line, only the fields that were written in the
document, numbers in their shortest text that reads back the same (or with
a fixed count of significant digits), SFImage pixels in hexadecimal. A node
is written whole the first time and with USE afterwards. Each written name
belongs to one node: a node used more than once without a DEF name gets
one (`_1`, ...), and a DEF name already taken by another node gets a
suffix (`name_2`, ...), as the copies of an expanded PROTO body need.
Reading the output gives the same document.
*/
class WriterWrl {
  private:
    static const int FLUSH_SIZE = 8192;
    static const int VALUES_PER_LINE = 8;

    PersistenceElement *target;
    int significantDigits;
    java::StringBuilder text;
    int indentation;
    bool failed;
    java::HashMap<const WrlNode *, int> references;
    java::HashMap<const WrlNode *, java::String> assignedNames;
    java::HashMap<java::String, const WrlNode *> usedNames;
    java::HashMap<const WrlNode *, bool> written;
    int generatedCount;

    WriterWrl(PersistenceElement *inTarget, int inSignificantDigits);

    void flush(bool always);
    void newLine();
    void countReferences(const WrlNode *node);
    void countStatementReferences(const WrlStatement &statement);
    java::String nameOf(const WrlNode *node);

    void writeStatement(const WrlStatement &statement);
    void writeNode(const WrlNode *node);
    void writePrototype(const WrlPrototype *prototype);
    void writeRoute(const WrlRoute *route);
    void writeDeclaration(const WrlFieldDeclaration &declaration);
    void writeValue(const WrlFieldValue &value);
    void writeSingle(const WrlFieldValue &value, int index);
    void writeNumber(double value, bool integer);
    void writeString(const java::String &value);

  public:
    WriterWrl(const WriterWrl &) = delete;
    WriterWrl &operator=(const WriterWrl &) = delete;

    /**
    @param significantDigits 0 for the shortest text that reads back as the
    same number, else 1 to 17 digits
    @return true when every byte was written
    */
    static bool writeDocument(const WrlDocument &document, PersistenceElement *target, int significantDigits = 0);

    /// Text of a number as `writeDocument` writes it
    static java::String formatNumber(double value, int significantDigits);
};

#endif
