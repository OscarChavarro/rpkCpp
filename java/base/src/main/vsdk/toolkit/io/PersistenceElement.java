package vsdk.toolkit.io;

import java.io.IOException;

/**
A `PersistenceElement` is a positioned channel of typed data, bound to one
source or destination of bytes: a file, a stream, a memory buffer or a
remote resource. Persistence classes (readers and writers of file formats)
use an instance of it to read and write numbers and texts in their binary
encodings, instead of working on `java.io` streams directly.

Because it is an interface, a persistence class does not depend on where the
bytes are: `FilePersistenceElement` reads and writes the local file system
and `java.io` streams, and other implementations can wrap it, for example to
monitor which data types are read at which positions.

The methods name the width and the byte order of the data they read or
write: `readInt32LE` reads a signed 32-bit integer in little-endian order,
`readFloat64BE` a double precision number in big-endian order. A read that
finds the end of the data before its last byte throws
`java.io.EOFException`.

Labels are hints given by persistence classes about the meaning of the data
between a call to `startLabel` and its `endLabel`, such as "this is the
position of a vertex". Implementations that have no use for them ignore
them, so persistence classes can always give them.
*/
public interface PersistenceElement extends AutoCloseable
{
    /** True when `seek`, `position` and `length` are available. */
    boolean isSeekable();

    /** The offset, from the start of the data, of the next byte. */
    long position() throws IOException;

    /** Moves to an offset from the start of the data (as C's `fseek`). */
    void seek(long position) throws IOException;

    /**
    Advances over the next bytes without interpreting them.
    @throws java.io.EOFException if the data end before them
    */
    void skip(long count) throws IOException;

    /** The size of the data in bytes, or -1 when it is not known. */
    long length() throws IOException;

    int readInt8() throws IOException;

    int readUInt8() throws IOException;

    int readInt16LE() throws IOException;

    int readInt16BE() throws IOException;

    int readUInt16LE() throws IOException;

    int readUInt16BE() throws IOException;

    int readInt32LE() throws IOException;

    int readInt32BE() throws IOException;

    long readUInt32LE() throws IOException;

    long readUInt32BE() throws IOException;

    long readInt64LE() throws IOException;

    long readInt64BE() throws IOException;

    float readFloat32LE() throws IOException;

    float readFloat32BE() throws IOException;

    double readFloat64LE() throws IOException;

    double readFloat64BE() throws IOException;

    /** A byte: false when it is zero. */
    boolean readBoolean() throws IOException;

    void readBytes(byte[] buffer, int offset, int length) throws IOException;

    /**
    Reads exactly `size` bytes and returns them as text, each byte as the
    character of its ISO-8859-1 code, up to the first null character (the
    padding of fixed size names).
    */
    String readFixedSizeAsciiString(int size) throws IOException;

    /** A text ended by a null character, each byte as an ISO-8859-1 code. */
    String readAsciiString() throws IOException;

    /** A UTF-8 text ended by a null character. */
    String readUtf8String() throws IOException;

    /** The bytes up to the next '\n', without the '\r's (ISO-8859-1). */
    String readAsciiLine() throws IOException;

    /** The bytes up to the next '\n', without the '\r's (UTF-8). */
    String readUtf8Line() throws IOException;

    /**
    The bytes up to the next of the separators (ISO-8859-1). The separator
    is read and dropped.
    */
    String readAsciiToken(byte[] separators) throws IOException;

    void writeInt8(int value) throws IOException;

    void writeInt16LE(int value) throws IOException;

    void writeInt16BE(int value) throws IOException;

    void writeInt32LE(int value) throws IOException;

    void writeInt32BE(int value) throws IOException;

    void writeInt64LE(long value) throws IOException;

    void writeInt64BE(long value) throws IOException;

    void writeFloat32LE(float value) throws IOException;

    void writeFloat32BE(float value) throws IOException;

    void writeFloat64LE(double value) throws IOException;

    void writeFloat64BE(double value) throws IOException;

    void writeBoolean(boolean value) throws IOException;

    void writeBytes(byte[] buffer, int offset, int length) throws IOException;

    /** The UTF-8 encoding of the text and a null character. */
    void writeAsciiString(String text) throws IOException;

    /** The UTF-8 encoding of the text and a null character. */
    void writeUtf8String(String text) throws IOException;

    /** The UTF-8 encoding of the text and a '\n'. */
    void writeAsciiLine(String text) throws IOException;

    /** The UTF-8 encoding of the text and a '\n'. */
    void writeUtf8Line(String text) throws IOException;

    void flush() throws IOException;

    /**
    Starts a label over the data read or written until its `endLabel`.
    @param type the class of the entity the data describe; the label gets
    its `getTypeName()`, such as `java.lang.String[]`
    @param name the role of the data in that entity, such as "position"
    @return the label to give to `endLabel`; `PersistenceLabel.NONE` when
    the implementation ignores labels
    */
    default PersistenceLabel startLabel(Class<?> type, String name)
    {
        return startLabel(type.getTypeName(), name);
    }

    /**
    Starts a label as `startLabel(Class, String)` does, for an entity that
    has no class of its own, such as a frame of an animation.
    @param typeName the name of the type of the entity: a qualified class
    name, or a name of the file format
    */
    default PersistenceLabel startLabel(String typeName, String name)
    {
        return PersistenceLabel.NONE;
    }

    /** Ends a label given by `startLabel`, and the ones started after it. */
    default void endLabel(PersistenceLabel label)
    {
    }

    @Override
    void close() throws IOException;
}

//===========================================================================
//= EOF                                                                     =
//===========================================================================
