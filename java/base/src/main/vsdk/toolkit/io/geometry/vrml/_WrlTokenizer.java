package vsdk.toolkit.io.geometry.vrml;

import java.io.ByteArrayOutputStream;
import java.io.EOFException;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import vsdk.toolkit.io.PersistenceElement;

/**
Lexical analysis of VRML 97 (Annex A.1): reads the bytes of a
`PersistenceElement` and gives tokens. Commas, blanks and comments are
white space; strings may span lines and take the escapes \" and \\. Ids
may hold any UTF-8 character but the ones the grammar excludes.

Java port note: the C++ port keeps the bytes of words and strings as they
are; here they are decoded as UTF-8 (VRML 97, 4.3) into Java strings, which
`WriterWrl` encodes back.
*/
public class _WrlTokenizer {
    private static final int BUFFER_SIZE = 8192;

    private PersistenceElement source;

    private byte[] buffer;

    private int bufferLength;

    private int bufferPosition;

    private long remaining;

    private boolean lengthKnown;

    private boolean exhausted;

    private boolean readFailed;

    private int line;

    private _WrlToken lookahead;

    private boolean hasLookahead;

    /**
    Reads the next bytes: whole blocks when the length of the data is known,
    else one byte at a time, since a short read does not tell how many bytes
    it got
    */
    private void fill()
    {
        bufferPosition = 0;
        bufferLength = 0;
        if ( exhausted ) {
            return;
        }
        if ( lengthKnown ) {
            int count = remaining < BUFFER_SIZE ? (int)(remaining) : BUFFER_SIZE;
            if ( count <= 0 ) {
                exhausted = true;
                return;
            }
            try {
                source.readBytes(buffer, 0, count);
            }
            catch ( IOException e ) {
                readFailed = true;
                exhausted = true;
                return;
            }
            remaining -= count;
            bufferLength = count;
            return;
        }
        while ( bufferLength < BUFFER_SIZE ) {
            int value;
            try {
                value = source.readUInt8();
            }
            catch ( EOFException e ) {
                exhausted = true;
                break;
            }
            catch ( IOException e ) {
                readFailed = true;
                exhausted = true;
                break;
            }
            buffer[bufferLength++] = (byte)(value);
        }
    }

    private int peekByte()
    {
        if ( bufferPosition >= bufferLength ) {
            fill();
            if ( bufferLength == 0 ) {
                return -1;
            }
        }
        return buffer[bufferPosition] & 0xFF;
    }

    private int nextByte()
    {
        int c = peekByte();
        if ( c >= 0 ) {
            bufferPosition++;
            if ( c == '\n' ) {
                line++;
            }
        }
        return c;
    }

    private _WrlToken scan()
    {
        int c = peekByte();
        while ( c >= 0 ) {
            if ( isWhiteSpace(c) ) {
                nextByte();
            } else if ( c == '#' ) {
                while ( c >= 0 && c != '\n' ) {
                    nextByte();
                    c = peekByte();
                }
            } else {
                break;
            }
            c = peekByte();
        }

        int start = line;
        if ( c < 0 ) {
            return new _WrlToken(_WrlTokenKind.WRL_TOKEN_END, "", start);
        }

        ByteArrayOutputStream text = new ByteArrayOutputStream();
        if ( c == '{' || c == '}' || c == '[' || c == ']' ) {
            nextByte();
            return new _WrlToken(_WrlTokenKind.WRL_TOKEN_SYMBOL, String.valueOf((char)(c)), start);
        }
        if ( c == '"' ) {
            nextByte();
            c = nextByte();
            while ( c >= 0 && c != '"' ) {
                if ( c == '\\' ) {
                    c = nextByte();
                    if ( c < 0 ) {
                        break;
                    }
                }
                text.write(c);
                c = nextByte();
            }
            if ( c < 0 ) {
                return new _WrlToken(_WrlTokenKind.WRL_TOKEN_ERROR, String.valueOf("string not terminated before the end of the file"), start);
            }
            return new _WrlToken(_WrlTokenKind.WRL_TOKEN_STRING, utf8(text), start);
        }
        if ( c == '.' ) {
            nextByte();
            if ( !isDigit(peekByte()) ) {
                return new _WrlToken(_WrlTokenKind.WRL_TOKEN_SYMBOL, String.valueOf("."), start);
            }
            text.write('.');
            c = peekByte();
        }
        if ( text.size() > 0 || isDigit(c) || c == '+' || c == '-' ) {
            while ( c >= 0 && isNumberCharacter(c) ) {
                text.write(c);
                nextByte();
                c = peekByte();
            }
            return new _WrlToken(_WrlTokenKind.WRL_TOKEN_NUMBER, utf8(text), start);
        }
        if ( isIdCharacter(c) ) {
            while ( c >= 0 && isIdCharacter(c) ) {
                text.write(c);
                nextByte();
                c = peekByte();
            }
            return new _WrlToken(_WrlTokenKind.WRL_TOKEN_WORD, utf8(text), start);
        }
        nextByte();
        return new _WrlToken(_WrlTokenKind.WRL_TOKEN_ERROR,
            "unexpected character '" + (char)(c) + "'", start);
    }

    private static String utf8(ByteArrayOutputStream bytes)
    {
        return new String(bytes.toByteArray(), StandardCharsets.UTF_8);
    }

    private static boolean isWhiteSpace(int c)
    {
        return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == ',';
    }

    /**
    IdRestChars of Annex A.3: any character but 0x00-0x20 " # ' , . [ \ ] { } and 0x7f
    */
    private static boolean isIdCharacter(int c)
    {
        if ( c <= 0x20 || c == 0x7f ) {
            return false;
        }
        switch ( c ) {
          case '"': case '#': case '\'': case ',': case '.':
          case '[': case '\\': case ']': case '{': case '}':
            return false;
          default:
            return true;
        }
    }

    private static boolean isNumberCharacter(int c)
    {
        return isDigit(c) || c == '.' || c == '+' || c == '-' || c == 'x' || c == 'X' ||
            (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
    }

    private static boolean isDigit(int c)
    {
        return c >= '0' && c <= '9';
    }

    public _WrlTokenizer(PersistenceElement inSource)
    {
        this.source = inSource;
        this.bufferLength = 0;
        this.bufferPosition = 0;
        this.remaining = 0;
        this.lengthKnown = false;
        this.exhausted = false;
        this.readFailed = false;
        this.line = 1;
        this.lookahead = new _WrlToken();
        this.hasLookahead = false;
        this.buffer = new byte[BUFFER_SIZE];
        if ( source != null && source.isSeekable() ) {
            try {
                long size = source.length();
                long offset = source.position();
                if ( size >= 0 ) {
                    lengthKnown = true;
                    remaining = size - offset;
                }
            }
            catch ( IOException e ) {
                lengthKnown = false;
            }
        }
        if ( source == null ) {
            exhausted = true;
        }
    }

    /**
    The first line, without its end; call it before any token
    */
    public String readFirstLine()
    {
        ByteArrayOutputStream text = new ByteArrayOutputStream();
        int c = nextByte();
        while ( c >= 0 && c != '\n' ) {
            if ( c != '\r' ) {
                text.write(c);
            }
            c = nextByte();
        }
        return utf8(text);
    }

    public _WrlToken peek()
    {
        if ( !hasLookahead ) {
            lookahead = scan();
            hasLookahead = true;
        }
        return lookahead;
    }

    public _WrlToken next()
    {
        if ( hasLookahead ) {
            hasLookahead = false;
            return lookahead;
        }
        return scan();
    }

    /**
    True when the source reported a read error
    */
    public boolean hasReadFailed()
    {
        return readFailed;
    }
}
