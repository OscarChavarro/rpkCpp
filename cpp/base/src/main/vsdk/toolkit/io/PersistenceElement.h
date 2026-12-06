#ifndef __PERSISTENCE_ELEMENT__
#define __PERSISTENCE_ELEMENT__

#include "java/lang/String.h"
#include "vsdk/toolkit/io/PersistenceLabel.h"

/**
Result of the checked operations of `PersistenceElement` and of the static
checked operations of `FilePersistenceElement` (the methods that return an
`int` status instead of logging the problem). They never throw.
*/
enum PersistenceStatus {
    PERSISTENCE_OK = 0,
    // the stream ended before the requested bytes
    PERSISTENCE_END_OF_STREAM,
    // the stream could not be opened or reported a read or write failure
    PERSISTENCE_IO_ERROR,
    // null buffer or value pointer, negative length, count or position
    PERSISTENCE_INVALID_ARGUMENT,
    // the stream can not position (or does not know its position or length)
    PERSISTENCE_NOT_SEEKABLE
};

/**
C++ port of `vsdk.toolkit.io.PersistenceElement`.

A positioned channel of typed data, bound to one source or destination of
bytes: a file, a stream, a memory buffer or a remote resource. Persistence
classes (readers and writers of file formats) use an instance of it to read
and write numbers and texts in their binary encodings, instead of working on
`java::InputStream`s and `java::OutputStream`s directly.

The methods name the width and the byte order of the data they read or
write. Every operation returns a `PersistenceStatus`: a read that finds the
end of the data before its last byte returns `PERSISTENCE_END_OF_STREAM`
(where Java throws `EOFException`).

Labels are hints given by persistence classes about the meaning of the data
between a call to `startLabel` and its `endLabel`. Implementations that have
no use for them keep the default bodies, which ignore them, so persistence
classes can always give them.
*/
class PersistenceElement {
  public:
    virtual ~PersistenceElement();

    /// True when `seek`, `position` and `length` are available
    virtual bool isSeekable() = 0;
    /// The offset, from the start of the data, of the next byte
    virtual int position(long *offset) = 0;
    /// Moves to an offset from the start of the data (as C's `fseek`)
    virtual int seek(long offset) = 0;
    /// Advances over the next bytes without interpreting them
    virtual int skip(long count) = 0;
    /// The size of the data in bytes, or -1 when it is not known
    virtual int length(long *size) = 0;

    virtual int readInt8(int *value) = 0;
    virtual int readUInt8(int *value) = 0;
    virtual int readInt16LE(int *value) = 0;
    virtual int readInt16BE(int *value) = 0;
    virtual int readUInt16LE(int *value) = 0;
    virtual int readUInt16BE(int *value) = 0;
    virtual int readInt32LE(int *value) = 0;
    virtual int readInt32BE(int *value) = 0;
    virtual int readUInt32LE(unsigned int *value) = 0;
    virtual int readUInt32BE(unsigned int *value) = 0;
    virtual int readInt64LE(long long *value) = 0;
    virtual int readInt64BE(long long *value) = 0;
    virtual int readFloat32LE(float *value) = 0;
    virtual int readFloat32BE(float *value) = 0;
    virtual int readFloat64LE(double *value) = 0;
    virtual int readFloat64BE(double *value) = 0;
    /// A byte: false when it is zero
    virtual int readBoolean(bool *value) = 0;
    virtual int readBytes(unsigned char *buffer, int offset, int count) = 0;
    /**
    Reads exactly `size` bytes and gives them as text, up to the first null
    character (the padding of fixed size names).
    */
    virtual int readFixedSizeAsciiString(int size, java::String *text) = 0;
    /// A text ended by a null character
    virtual int readAsciiString(java::String *text) = 0;
    /// A UTF-8 text ended by a null character
    virtual int readUtf8String(java::String *text) = 0;
    /// The bytes up to the next '\n', without the '\r's
    virtual int readAsciiLine(java::String *text) = 0;
    /// The bytes (UTF-8) up to the next '\n', without the '\r's
    virtual int readUtf8Line(java::String *text) = 0;
    /// The bytes up to the next of the separators, which is read and dropped
    virtual int readAsciiToken(const unsigned char *separators, int separatorsLength, java::String *text) = 0;

    virtual int writeInt8(int value) = 0;
    virtual int writeInt16LE(int value) = 0;
    virtual int writeInt16BE(int value) = 0;
    virtual int writeInt32LE(int value) = 0;
    virtual int writeInt32BE(int value) = 0;
    virtual int writeInt64LE(long long value) = 0;
    virtual int writeInt64BE(long long value) = 0;
    virtual int writeFloat32LE(float value) = 0;
    virtual int writeFloat32BE(float value) = 0;
    virtual int writeFloat64LE(double value) = 0;
    virtual int writeFloat64BE(double value) = 0;
    virtual int writeBoolean(bool value) = 0;
    virtual int writeBytes(const unsigned char *buffer, int offset, int count) = 0;
    /// The bytes of the text and a null character
    virtual int writeAsciiString(const char *text) = 0;
    /// The bytes (UTF-8) of the text and a null character
    virtual int writeUtf8String(const char *text) = 0;
    /// The bytes of the text and a '\n'
    virtual int writeAsciiLine(const char *text) = 0;
    /// The bytes (UTF-8) of the text and a '\n'
    virtual int writeUtf8Line(const char *text) = 0;
    virtual int flush() = 0;

    /**
    Starts a label over the data read or written until its `endLabel`.
    @param typeName the qualified name of the class of the entity the data
    describe, such as "vsdk.toolkit.common.linealAlgebra.Vector3D"
    @param name the role of the data in that entity, such as "position"
    @return the label to give to `endLabel`, owned by the element;
    `&PersistenceLabel::NONE` when the implementation ignores labels
    */
    virtual PersistenceLabel *startLabel(const char *typeName, const char *name);
    /// Ends a label given by `startLabel`, and the ones started after it
    virtual void endLabel(PersistenceLabel *label);

    virtual int close() = 0;
};

#endif
