#ifndef __WRITER_WRL__
#define __WRITER_WRL__

#include "vsdk/toolkit/common/VSDK.h"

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
    enum { FLUSH_SIZE = 8192 };
    enum { VALUES_PER_LINE = 8 };

    /// BORROW: destination of the caller of `writeDocument`; valid during the write; never deleted
    /// here.
    PersistenceElement *targetRef;
    int significantDigits;
    StringBuilder text;
    int indentation;
    BOOLEAN failed;
    HashMap<const WrlNode *, int> references;
    HashMap<const WrlNode *, String> assignedNames;
    /// ARENA: node of the document tables; deleted with its `WrlDocument`.
    HashMap<String, const WrlNode *> usedNames;
    HashMap<const WrlNode *, BOOLEAN> written;
    int generatedCount;

    /// BORROW: `inTargetRef`: destination of the caller of `writeDocument`; valid during the write;
    /// never deleted here.
    WriterWrl(PersistenceElement *inTargetRef, int inSignificantDigits);

    void flush(BOOLEAN always);
    void newLine();
    /// ARENA: `nodeRef`: node of the document tables; deleted with its `WrlDocument`.
    void countReferences(const WrlNode *nodeRef);
    void countStatementReferences(const WrlStatement &statement);
    /// ARENA: `nodeRef`: node of the document tables; deleted with its `WrlDocument`.
    String nameOf(const WrlNode *nodeRef);

    void writeStatement(const WrlStatement &statement);
    /// ARENA: `nodeRef`: node of the document tables; deleted with its `WrlDocument`.
    void writeNode(const WrlNode *nodeRef);
    /// BORROW: `prototypeRef`: valid during the call; never deleted here.
    void writePrototype(const WrlPrototype *prototypeRef);
    /// BORROW: `routeRef`: valid during the call; never deleted here.
    void writeRoute(const WrlRoute *routeRef);
    void writeDeclaration(const WrlFieldDeclaration &declaration);
    void writeValue(const WrlFieldValue &value);
    void writeSingle(const WrlFieldValue &value, int index);
    void writeNumber(double value, BOOLEAN integer);
    void writeString(const String &value);

  public:
  private:
    WriterWrl(const WriterWrl &);
    WriterWrl &operator=(const WriterWrl &);
  public:

    /**
    @param significantDigits 0 for the shortest text that reads back as the
    same number, else 1 to 17 digits
    @return true when every byte was written
    */
    /// BORROW: `targetRef`: destination of the caller; valid during the write; never deleted here.
    static BOOLEAN writeDocument(const WrlDocument &document, PersistenceElement *targetRef, int significantDigits = 0);

    /// Text of a number as `writeDocument` writes it
    static String formatNumber(double value, int significantDigits);
};

#endif
