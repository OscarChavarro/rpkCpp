#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/Cpp98Support.h"
#include <math.h>
#include <stdio.h>
#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/vrml/WriterWrl.h"

WriterWrl::WriterWrl(PersistenceElement *inTarget, int inSignificantDigits):
    target(inTarget),
    significantDigits(inSignificantDigits),
    text(),
    indentation(0),
    failed(inTarget == NULL),
    references(),
    assignedNames(),
    usedNames(),
    written(),
    generatedCount(0)
{
}

BOOLEAN
WriterWrl::writeDocument(const WrlDocument &document, PersistenceElement *target, int significantDigits)
{
    WriterWrl writer(target, significantDigits);
    int i;
    for ( i = 0; i < document.getStatementCount(); i++ ) {
        writer.countStatementReferences(document.getStatement(i));
    }
    writer.text.append(document.getHeader());
    writer.text.append('\n');
    for ( i = 0; i < document.getStatementCount() && !writer.failed; i++ ) {
        writer.newLine();
        writer.writeStatement(document.getStatement(i));
        writer.text.append('\n');
        writer.flush(FALSE);
    }
    writer.flush(TRUE);
    return !writer.failed;
}

String
WriterWrl::formatNumber(double value, int significantDigits)
{
    String number;
    if ( significantDigits > 0 && Cpp98Support::isFinite(value) ) {
        char buffer[40];
        snprintf(buffer, sizeof(buffer), "%.*g", significantDigits > 17 ? 17 : significantDigits, value);
        number = buffer;
    } else {
        number = Double::toString(value);
    }
    // "10.0" -> "10", "1.0E7" -> "1E7": VRML reads both
    int point = number.indexOf(".0");
    if ( point >= 0 && (point + 2 == number.length() || number.charAt(point + 2) == 'E') ) {
        number = number.substring(0, point) + number.substring(point + 2);
    }
    return number;
}

void
WriterWrl::flush(BOOLEAN always)
{
    if ( failed || text.length() == 0 || (!always && text.length() < FLUSH_SIZE) ) {
        return;
    }
    String chunk = text.toString();
    if ( target->writeBytes(((const unsigned char *)(chunk.c_str())), 0, chunk.length()) !=
         PERSISTENCE_OK ) {
        failed = TRUE;
    }
    text = StringBuilder();
}

void
WriterWrl::newLine()
{
    for ( int i = 0; i < indentation; i++ ) {
        text.append("  ");
    }
}

//= DEF and USE ===============================================================

void
WriterWrl::countReferences(const WrlNode *node)
{
    int *count = references.get(node);
    if ( count != NULL ) {
        (*count)++;
        return;
    }
    references.put(node, 1);
    int i;
    for ( i = 0; i < node->getFieldCount(); i++ ) {
        const WrlFieldValue &value = node->getField(i).getValue();
        for ( int j = 0; j < value.getNodeCount(); j++ ) {
            countReferences(value.getNode(j));
        }
    }
    for ( i = 0; i < node->getInterfaceDeclarationCount(); i++ ) {
        const WrlFieldValue &value = node->getInterfaceDeclaration(i).getValue();
        for ( int j = 0; j < value.getNodeCount(); j++ ) {
            countReferences(value.getNode(j));
        }
    }
    for ( i = 0; i < node->getStatementCount(); i++ ) {
        countStatementReferences(node->getStatement(i));
    }
}

void
WriterWrl::countStatementReferences(const WrlStatement &statement)
{
    if ( statement.getKind() == WRL_NODE_STATEMENT ) {
        countReferences(statement.getNode());
    } else if ( statement.getKind() == WRL_PROTO_STATEMENT ) {
        const WrlPrototype *prototype = statement.getPrototype();
        const WrlNodeType *type = prototype->getNodeType();
        int i;
        for ( i = 0; i < type->getDeclarationCount(); i++ ) {
            const WrlFieldValue &value = type->getDeclaration(i).getValue();
            for ( int j = 0; j < value.getNodeCount(); j++ ) {
                countReferences(value.getNode(j));
            }
        }
        for ( i = 0; i < prototype->getBodyStatementCount(); i++ ) {
            countStatementReferences(prototype->getBodyStatement(i));
        }
    } else {
        // A route names its nodes, which need a DEF name
        countReferences(statement.getRoute()->getFromNode());
        countReferences(statement.getRoute()->getToNode());
    }
}

/**
The name a node is written with: its DEF name, made unique, or a generated
one when it is used more than once; empty if it needs none. It is fixed
when the node is first written, before any USE or ROUTE names it
*/
String
WriterWrl::nameOf(const WrlNode *node)
{
    const String *assigned = assignedNames.get(node);
    if ( assigned != NULL ) {
        return *assigned;
    }
    String name;
    if ( node->hasDefName() ) {
        name = node->getDefName();
        for ( int suffix = 2; usedNames.containsKey(name); suffix++ ) {
            name = node->getDefName() + "_" + String::valueOf(suffix);
        }
    } else {
        const int *count = references.get(node);
        if ( count == NULL || *count < 2 ) {
            return String();
        }
        do {
            generatedCount++;
            name = String("_") + String::valueOf(generatedCount);
        } while ( usedNames.containsKey(name) );
    }
    assignedNames.put(node, name);
    usedNames.put(name, node);
    return name;
}

//= Statements ================================================================

void
WriterWrl::writeStatement(const WrlStatement &statement)
{
    switch ( statement.getKind() ) {
      case WRL_NODE_STATEMENT:
        writeNode(statement.getNode());
        break;
      case WRL_PROTO_STATEMENT:
        writePrototype(statement.getPrototype());
        break;
      default:
        writeRoute(statement.getRoute());
        break;
    }
}

void
WriterWrl::writeNode(const WrlNode *node)
{
    String name = nameOf(node);
    if ( written.containsKey(node) ) {
        text.append("USE ");
        text.append(name);
        return;
    }
    written.put(node, TRUE);
    if ( !name.isEmpty() ) {
        text.append("DEF ");
        text.append(name);
        text.append(' ');
    }
    text.append(node->getTypeName());
    if ( node->getFieldCount() == 0 && node->getInterfaceDeclarationCount() == 0 &&
         node->getStatementCount() == 0 ) {
        text.append(" { }");
        return;
    }
    text.append(" {\n");
    indentation++;
    int i;
    for ( i = 0; i < node->getInterfaceDeclarationCount(); i++ ) {
        newLine();
        writeDeclaration(node->getInterfaceDeclaration(i));
        text.append('\n');
    }
    for ( i = 0; i < node->getFieldCount(); i++ ) {
        const WrlNodeField &field = node->getField(i);
        newLine();
        text.append(field.getName());
        if ( field.isMapped() ) {
            text.append(" IS ");
            text.append(field.getIsTarget());
        } else {
            text.append(' ');
            writeValue(field.getValue());
        }
        text.append('\n');
    }
    for ( i = 0; i < node->getStatementCount(); i++ ) {
        newLine();
        writeStatement(node->getStatement(i));
        text.append('\n');
    }
    indentation--;
    newLine();
    text.append('}');
}

void
WriterWrl::writePrototype(const WrlPrototype *prototype)
{
    const WrlNodeType *type = prototype->getNodeType();
    text.append(prototype->isExternal() ? "EXTERNPROTO " : "PROTO ");
    text.append(prototype->getName());
    text.append(" [\n");
    indentation++;
    int i;
    for ( i = 0; i < type->getDeclarationCount(); i++ ) {
        newLine();
        writeDeclaration(type->getDeclaration(i));
        text.append('\n');
    }
    indentation--;
    newLine();
    text.append(']');
    if ( prototype->isExternal() ) {
        ArrayList<String> urls;
        for ( int i = 0; i < prototype->getUrlCount(); i++ ) {
            urls.add(prototype->getUrl(i));
        }
        text.append(' ');
        writeValue(WrlFieldValue::ofStrings(WRL_MFSTRING, urls));
        return;
    }
    text.append(" {\n");
    indentation++;
    for ( i = 0; i < prototype->getBodyStatementCount(); i++ ) {
        newLine();
        writeStatement(prototype->getBodyStatement(i));
        text.append('\n');
    }
    indentation--;
    newLine();
    text.append('}');
}

void
WriterWrl::writeRoute(const WrlRoute *route)
{
    text.append("ROUTE ");
    text.append(nameOf(route->getFromNode()));
    text.append('.');
    text.append(route->getFromEvent());
    text.append(" TO ");
    text.append(nameOf(route->getToNode()));
    text.append('.');
    text.append(route->getToEvent());
}

void
WriterWrl::writeDeclaration(const WrlFieldDeclaration &declaration)
{
    text.append(WrlFieldDeclaration::getAccessName(declaration.getAccess()));
    text.append(' ');
    text.append(WrlFieldType::getName(declaration.getType()));
    text.append(' ');
    text.append(declaration.getName());
    if ( declaration.isMapped() ) {
        text.append(" IS ");
        text.append(declaration.getIsTarget());
    } else if ( declaration.hasValue() ) {
        text.append(' ');
        writeValue(declaration.getValue());
    }
}

//= Values ====================================================================

void
WriterWrl::writeValue(const WrlFieldValue &value)
{
    WrlFieldTypeId type = value.getType();
    if ( !WrlFieldType::isMultiple(type) ) {
        writeSingle(value, 0);
        return;
    }
    int count = value.getValueCount();
    if ( count == 0 ) {
        text.append("[ ]");
        return;
    }
    BOOLEAN nodes = type == WRL_MFNODE;
    if ( count == 1 && !nodes ) {
        writeSingle(value, 0);
        return;
    }
    if ( !nodes && count <= VALUES_PER_LINE ) {
        text.append("[ ");
        for ( int i = 0; i < count; i++ ) {
            if ( i > 0 ) {
                text.append(", ");
            }
            writeSingle(value, i);
        }
        text.append(" ]");
        return;
    }
    text.append("[\n");
    indentation++;
    for ( int i = 0; i < count; i++ ) {
        if ( nodes || i % VALUES_PER_LINE == 0 ) {
            if ( i > 0 ) {
                text.append('\n');
            }
            newLine();
        } else {
            text.append(' ');
        }
        writeSingle(value, i);
        if ( !nodes && i + 1 < count ) {
            text.append(',');
        }
    }
    text.append('\n');
    indentation--;
    newLine();
    text.append(']');
}

/// The index-th single value of a value
void
WriterWrl::writeSingle(const WrlFieldValue &value, int index)
{
    WrlFieldTypeId single = WrlFieldType::getSingleType(value.getType());
    switch ( single ) {
      case WRL_SFBOOL:
        text.append(value.getNumber(index) != 0.0 ? "TRUE" : "FALSE");
        return;
      case WRL_SFSTRING:
        writeString(value.getString(index));
        return;
      case WRL_SFNODE:
        if ( value.getNodeCount() == 0 ) {
            text.append("NULL");
        } else {
            writeNode(value.getNode(index));
        }
        return;
      case WRL_SFIMAGE: {
        int width = ((int)(value.getNumber(0)));
        int height = ((int)(value.getNumber(1)));
        int components = ((int)(value.getNumber(2)));
        text.append(width);
        text.append(' ');
        text.append(height);
        text.append(' ');
        text.append(components);
        indentation++;
        for ( int i = 3; i < value.getNumberCount(); i++ ) {
            if ( (i - 3) % width == 0 ) {
                text.append('\n');
                newLine();
            } else {
                text.append(' ');
            }
            char buffer[16];
            snprintf(buffer, sizeof(buffer), "0x%0*lX", 2 * components,
                ((unsigned long)(value.getNumber(i))));
            text.append(buffer);
        }
        indentation--;
        return;
      }
      default: {
        int components = WrlFieldType::getComponents(single);
        for ( int i = 0; i < components; i++ ) {
            if ( i > 0 ) {
                text.append(' ');
            }
            writeNumber(value.getNumber(index * components + i), single == WRL_SFINT32);
        }
        return;
      }
    }
}

void
WriterWrl::writeNumber(double value, BOOLEAN integer)
{
    if ( integer ) {
        // An SFInt32 fits in a long, also in the 32 bit long of Turbo C++
        text.append(((long)(value)));
    } else {
        text.append(formatNumber(value, significantDigits));
    }
}

void
WriterWrl::writeString(const String &value)
{
    text.append('"');
    for ( int i = 0; i < value.length(); i++ ) {
        char c = value.charAt(i);
        if ( c == '"' || c == '\\' ) {
            text.append('\\');
        }
        text.append(c);
    }
    text.append('"');
}
