package vsdk.toolkit.io.geometry.vrml;

import java.io.IOException;
import java.math.BigDecimal;
import java.math.MathContext;
import java.math.RoundingMode;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.IdentityHashMap;
import vsdk.toolkit.io.PersistenceElement;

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

Java port note: the text is written as UTF-8, the encoding the C++ port
keeps its strings in; numbers are formatted as the C++ port formats them
(`formatNumber`), not with the JDK's own formatting.
*/
public class WriterWrl {
    private static final int FLUSH_SIZE = 8192;

    private static final int VALUES_PER_LINE = 8;

    private PersistenceElement target;

    private int significantDigits;

    private StringBuilder text;

    private int indentation;

    private boolean failed;

    private IdentityHashMap<WrlNode, Integer> references;

    private IdentityHashMap<WrlNode, String> assignedNames;

    private HashMap<String, WrlNode> usedNames;

    private IdentityHashMap<WrlNode, Boolean> written;

    private int generatedCount;

    private WriterWrl(PersistenceElement inTarget, int inSignificantDigits)
    {
        this.target = inTarget;
        this.significantDigits = inSignificantDigits;
        this.text = new StringBuilder();
        this.indentation = 0;
        this.failed = inTarget == null;
        this.references = new IdentityHashMap<WrlNode, Integer>();
        this.assignedNames = new IdentityHashMap<WrlNode, String>();
        this.usedNames = new HashMap<String, WrlNode>();
        this.written = new IdentityHashMap<WrlNode, Boolean>();
        this.generatedCount = 0;
    }

    private void flush(boolean always)
    {
        if ( failed || text.length() == 0 || (!always && text.length() < FLUSH_SIZE) ) {
            return;
        }
        byte[] chunk = text.toString().getBytes(StandardCharsets.UTF_8);
        try {
            target.writeBytes(chunk, 0, chunk.length);
        }
        catch ( IOException e ) {
            failed = true;
        }
        text = new StringBuilder();
    }

    private void newLine()
    {
        for ( int i = 0; i < indentation; i++ ) {
            text.append("  ");
        }
    }

    private void countReferences(WrlNode node)
    {
        Integer count = references.get(node);
        if ( count != null ) {
            references.put(node, count + 1);
            return;
        }
        references.put(node, 1);
        for ( int i = 0; i < node.getFieldCount(); i++ ) {
            WrlFieldValue value = node.getField(i).getValue();
            for ( int j = 0; j < value.getNodeCount(); j++ ) {
                countReferences(value.getNode(j));
            }
        }
        for ( int i = 0; i < node.getInterfaceDeclarationCount(); i++ ) {
            WrlFieldValue value = node.getInterfaceDeclaration(i).getValue();
            for ( int j = 0; j < value.getNodeCount(); j++ ) {
                countReferences(value.getNode(j));
            }
        }
        for ( int i = 0; i < node.getStatementCount(); i++ ) {
            countStatementReferences(node.getStatement(i));
        }
    }

    private void countStatementReferences(WrlStatement statement)
    {
        if ( statement.getKind() == WrlStatementKind.WRL_NODE_STATEMENT ) {
            countReferences(statement.getNode());
        } else if ( statement.getKind() == WrlStatementKind.WRL_PROTO_STATEMENT ) {
            WrlPrototype prototype = statement.getPrototype();
            WrlNodeType type = prototype.getNodeType();
            for ( int i = 0; i < type.getDeclarationCount(); i++ ) {
                WrlFieldValue value = type.getDeclaration(i).getValue();
                for ( int j = 0; j < value.getNodeCount(); j++ ) {
                    countReferences(value.getNode(j));
                }
            }
            for ( int i = 0; i < prototype.getBodyStatementCount(); i++ ) {
                countStatementReferences(prototype.getBodyStatement(i));
            }
        } else {
            // A route names its nodes, which need a DEF name
            countReferences(statement.getRoute().getFromNode());
            countReferences(statement.getRoute().getToNode());
        }
    }

    /**
    The name a node is written with: its DEF name, made unique, or a generated
    one when it is used more than once; empty if it needs none. It is fixed
    when the node is first written, before any USE or ROUTE names it
    */
    private String nameOf(WrlNode node)
    {
        String assigned = assignedNames.get(node);
        if ( assigned != null ) {
            return assigned;
        }
        String name = "";
        if ( node.hasDefName() ) {
            name = node.getDefName();
            for ( int suffix = 2; usedNames.containsKey(name); suffix++ ) {
                name = node.getDefName() + "_" + String.valueOf(suffix);
            }
        } else {
            Integer count = references.get(node);
            if ( count == null || count < 2 ) {
                return "";
            }
            do {
                generatedCount++;
                name = String.valueOf("_") + String.valueOf(generatedCount);
            } while ( usedNames.containsKey(name) );
        }
        assignedNames.put(node, name);
        usedNames.put(name, node);
        return name;
    }

    private void writeStatement(WrlStatement statement)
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

    private void writeNode(WrlNode node)
    {
        String name = nameOf(node);
        if ( written.containsKey(node) ) {
            text.append("USE ");
            text.append(name);
            return;
        }
        written.put(node, true);
        if ( !name.isEmpty() ) {
            text.append("DEF ");
            text.append(name);
            text.append(' ');
        }
        text.append(node.getTypeName());
        if ( node.getFieldCount() == 0 && node.getInterfaceDeclarationCount() == 0 &&
             node.getStatementCount() == 0 ) {
            text.append(" { }");
            return;
        }
        text.append(" {\n");
        indentation++;
        for ( int i = 0; i < node.getInterfaceDeclarationCount(); i++ ) {
            newLine();
            writeDeclaration(node.getInterfaceDeclaration(i));
            text.append('\n');
        }
        for ( int i = 0; i < node.getFieldCount(); i++ ) {
            WrlNodeField field = node.getField(i);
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
        for ( int i = 0; i < node.getStatementCount(); i++ ) {
            newLine();
            writeStatement(node.getStatement(i));
            text.append('\n');
        }
        indentation--;
        newLine();
        text.append('}');
    }

    private void writePrototype(WrlPrototype prototype)
    {
        WrlNodeType type = prototype.getNodeType();
        text.append(prototype.isExternal() ? "EXTERNPROTO " : "PROTO ");
        text.append(prototype.getName());
        text.append(" [\n");
        indentation++;
        for ( int i = 0; i < type.getDeclarationCount(); i++ ) {
            newLine();
            writeDeclaration(type.getDeclaration(i));
            text.append('\n');
        }
        indentation--;
        newLine();
        text.append(']');
        if ( prototype.isExternal() ) {
            ArrayList<String> urls = new ArrayList<String>();
            for ( int i = 0; i < prototype.getUrlCount(); i++ ) {
                urls.add(prototype.getUrl(i));
            }
            text.append(' ');
            writeValue(WrlFieldValue.ofStrings(WrlFieldTypeId.WRL_MFSTRING, urls));
            return;
        }
        text.append(" {\n");
        indentation++;
        for ( int i = 0; i < prototype.getBodyStatementCount(); i++ ) {
            newLine();
            writeStatement(prototype.getBodyStatement(i));
            text.append('\n');
        }
        indentation--;
        newLine();
        text.append('}');
    }

    private void writeRoute(WrlRoute route)
    {
        text.append("ROUTE ");
        text.append(nameOf(route.getFromNode()));
        text.append('.');
        text.append(route.getFromEvent());
        text.append(" TO ");
        text.append(nameOf(route.getToNode()));
        text.append('.');
        text.append(route.getToEvent());
    }

    private void writeDeclaration(WrlFieldDeclaration declaration)
    {
        text.append(WrlFieldDeclaration.getAccessName(declaration.getAccess()));
        text.append(' ');
        text.append(WrlFieldType.getName(declaration.getType()));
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

    private void writeValue(WrlFieldValue value)
    {
        WrlFieldTypeId type = value.getType();
        if ( !WrlFieldType.isMultiple(type) ) {
            writeSingle(value, 0);
            return;
        }
        int count = value.getValueCount();
        if ( count == 0 ) {
            text.append("[ ]");
            return;
        }
        boolean nodes = type == WrlFieldTypeId.WRL_MFNODE;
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

    /**
    The index-th single value of a value
    */
    private void writeSingle(WrlFieldValue value, int index)
    {
        WrlFieldTypeId single = WrlFieldType.getSingleType(value.getType());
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
            int width = (int)(value.getNumber(0));
            int height = (int)(value.getNumber(1));
            int components = (int)(value.getNumber(2));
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
                text.append(hexadecimal((long)(value.getNumber(i)), 2 * components));
            }
            indentation--;
            return;
          }
          default: {
            int components = WrlFieldType.getComponents(single);
            for ( int i = 0; i < components; i++ ) {
                if ( i > 0 ) {
                    text.append(' ');
                }
                writeNumber(value.getNumber(index * components + i), single == WrlFieldTypeId.WRL_SFINT32);
            }
            return;
          }
        }
    }

    private void writeNumber(double value, boolean integer)
    {
        if ( integer ) {
            text.append((long)(value));
        } else {
            text.append(formatNumber(value, significantDigits));
        }
    }

    private void writeString(String value)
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

    /**
    As the overload with significant digits, with the shortest texts (0).
    C++ port note: a default argument there
    */
    public static boolean writeDocument(WrlDocument document, PersistenceElement target)
    {
        return writeDocument(document, target, 0);
    }

    /**
    @param significantDigits 0 for the shortest text that reads back as the
    same number, else 1 to 17 digits
    @return true when every byte was written
    */
    public static boolean writeDocument(WrlDocument document, PersistenceElement target, int significantDigits)
    {
        WriterWrl writer = new WriterWrl(target, significantDigits);
        for ( int i = 0; i < document.getStatementCount(); i++ ) {
            writer.countStatementReferences(document.getStatement(i));
        }
        writer.text.append(document.getHeader());
        writer.text.append('\n');
        for ( int i = 0; i < document.getStatementCount() && !writer.failed; i++ ) {
            writer.newLine();
            writer.writeStatement(document.getStatement(i));
            writer.text.append('\n');
            writer.flush(false);
        }
        writer.flush(true);
        return !writer.failed;
    }

    /**
    Text of a number as `writeDocument` writes it
    */
    public static String formatNumber(double value, int significantDigits)
    {
        String number = "";
        if ( significantDigits > 0 && Double.isFinite(value) ) {
            number = formatSignificant(value, significantDigits > 17 ? 17 : significantDigits);
        } else {
            number = shortestText(value);
        }
        // "10.0" . "10", "1.0E7" . "1E7": VRML reads both
        int point = number.indexOf(".0");
        if ( point >= 0 && (point + 2 == number.length() || number.charAt(point + 2) == 'E') ) {
            number = number.substring(0, point) + number.substring(point + 2);
        }
        return number;
    }

    /**
    "0x" and the hexadecimal digits of the value, at least `width` of them,
    as C's "0x%0*lX".
    Java port note: printf in the C++ port
    */
    private static String hexadecimal(long value, int width)
    {
        StringBuilder digits = new StringBuilder(Long.toHexString(value).toUpperCase());
        while ( digits.length() < width ) {
            digits.insert(0, '0');
        }
        return "0x" + digits;
    }

    /**
    The value rounded to `precision` significant digits, as C's "%.*g":
    the exact binary value is rounded half to even, as glibc does.
    Java port note: printf in the C++ port; Java's "%g" differs
    */
    private static String formatSignificant(double value, int precision)
    {
        boolean negative = value < 0.0 || (value == 0.0 && 1.0 / value < 0.0);
        String sign = negative ? "-" : "";
        if ( value == 0.0 ) {
            return sign + "0";
        }
        BigDecimal rounded = new BigDecimal(Math.abs(value)).round(
            new MathContext(precision, RoundingMode.HALF_EVEN));
        int exponent = rounded.precision() - rounded.scale() - 1;
        String text;
        if ( exponent < precision && exponent >= -4 ) {
            text = withoutTrailingZeros(
                rounded.setScale(precision - 1 - exponent, RoundingMode.HALF_EVEN).toPlainString());
        } else {
            String digits = rounded.unscaledValue().toString();
            while ( digits.length() < precision ) {
                digits = digits + "0";
            }
            String mantissa = withoutTrailingZeros(digits.substring(0, 1) + "." +
                digits.substring(1, precision));
            int magnitude = Math.abs(exponent);
            text = mantissa + (exponent < 0 ? "e-" : "e+") +
                (magnitude < 10 ? "0" : "") + magnitude;
        }
        return sign + text;
    }

    private static String withoutTrailingZeros(String text)
    {
        if ( text.indexOf('.') < 0 ) {
            return text;
        }
        int end = text.length();
        while ( text.charAt(end - 1) == '0' ) {
            end--;
        }
        if ( text.charAt(end - 1) == '.' ) {
            end--;
        }
        return text.substring(0, end);
    }

    /**
    The shortest decimal that reads back as the value, in the form of
    Java's Double.toString, as the C++ port's java::Double::toString writes
    it: the fewest significant digits (1 to 17, each count rounded half to
    even from the exact value) that read back the same.
    Java port note: the Double.toString of JDK 17 does not always give the
    shortest digits, so it is not used
    */
    private static String shortestText(double value)
    {
        if ( Double.isNaN(value) ) {
            return "NaN";
        }
        if ( Double.isInfinite(value) ) {
            return value > 0 ? "Infinity" : "-Infinity";
        }
        if ( value == 0.0 ) {
            return 1.0 / value < 0.0 ? "-0.0" : "0.0";
        }
        BigDecimal exact = new BigDecimal(Math.abs(value));
        BigDecimal rounded = exact;
        for ( int precision = 1; precision <= 17; precision++ ) {
            rounded = exact.round(new MathContext(precision, RoundingMode.HALF_EVEN));
            if ( Double.parseDouble(rounded.toString()) == Math.abs(value) ) {
                break;
            }
        }
        int exponent = rounded.precision() - rounded.scale() - 1;
        String digits = rounded.unscaledValue().toString();
        int digitCount = digits.length();
        while ( digitCount > 1 && digits.charAt(digitCount - 1) == '0' ) {
            digitCount--;
        }
        digits = digits.substring(0, digitCount);
        StringBuilder out = new StringBuilder(value < 0.0 ? "-" : "");
        double magnitude = Math.abs(value);
        if ( magnitude >= 1e-3 && magnitude < 1e7 ) {
            if ( exponent >= 0 ) {
                for ( int i = 0; i <= exponent; i++ ) {
                    out.append(i < digitCount ? digits.charAt(i) : '0');
                }
                out.append('.');
                if ( exponent + 1 >= digitCount ) {
                    out.append('0');
                } else {
                    out.append(digits.substring(exponent + 1));
                }
            } else {
                out.append("0.");
                for ( int i = 0; i < -exponent - 1; i++ ) {
                    out.append('0');
                }
                out.append(digits);
            }
            return out.toString();
        }
        out.append(digits.charAt(0));
        out.append('.');
        out.append(digitCount > 1 ? digits.substring(1) : "0");
        out.append('E');
        out.append(exponent);
        return out.toString();
    }
}
