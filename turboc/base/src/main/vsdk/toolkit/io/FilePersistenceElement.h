#ifndef __FILE_PERSISTENCE_ELEMENT__
#define __FILE_PERSISTENCE_ELEMENT__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/File.h"
#include "java/io/InputStream.h"
#include "java/io/OutputStream.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/io/PersistenceElement.h"


/**
The `PersistenceElement` of `InputStream`s, `OutputStream`s, local
files and memory buffers (C++ port of `vsdk.toolkit.io.FilePersistenceElement`).

An instance reads one input stream or writes one output stream. The streams
given to the constructors are not owned: the element closes them in `close`,
as in Java, but does not delete them. `open` and `ofBytes` create the stream,
which the element owns and deletes. The streams over a file and a
`ByteArrayInputStream` can seek; other streams can not, but they still count
the bytes that went through them.

The class also keeps, as static operations, the low level persistence
operations every persistence class used before `PersistenceElement` became
an interface: conversions between bit streams and the basic numeric data
types (composed with shifts, so they give the same result on little-endian
and big-endian hardware), texts over streams, and the checked operations,
which return a `PersistenceStatus`. Persistence classes that still use them
derive from this class and use its protected constructor.

The private "Direct" methods convert the bytes in little-endian order and
the "Invert" ones in big-endian order.
*/
class FilePersistenceElement : public PersistenceElement {
  protected:
    // For the persistence classes that derive from this class to use its
    // static operations: the instance can not read or write
    FilePersistenceElement();

  public:
    enum OpenMode {
        OPEN_READ,
        // the file is created, or truncated when it exists
        OPEN_WRITE
    };

    explicit FilePersistenceElement(InputStream *input);
    explicit FilePersistenceElement(OutputStream *output);
    ~FilePersistenceElement();

    /**
    @return the element of a local file, to be deleted by the caller, or
    NULL when the file can not be opened
    */
    static FilePersistenceElement *open(const char *fileName, OpenMode mode);
    /**
    @return an element reading the bytes, to be deleted by the caller; the
    bytes are not copied, and must live as long as the element
    */
    static FilePersistenceElement *ofBytes(const unsigned char *data, int length);

    BOOLEAN isSeekable();
    int position(long *offset);
    int seek(long offset);
    int skip(long count);
    int length(long *size);

    int readInt8(int *value);
    int readUInt8(int *value);
    int readInt16LE(int *value);
    int readInt16BE(int *value);
    int readUInt16LE(long *value);
    int readUInt16BE(long *value);
    int readInt32LE(long *value);
    int readInt32BE(long *value);
    int readUInt32LE(unsigned long *value);
    int readUInt32BE(unsigned long *value);
    int readInt64LE(long long *value);
    int readInt64BE(long long *value);
    int readFloat32LE(float *value);
    int readFloat32BE(float *value);
    int readFloat64LE(double *value);
    int readFloat64BE(double *value);
    int readBoolean(BOOLEAN *value);
    int readBytes(unsigned char *buffer, int offset, int count);
    int readFixedSizeAsciiString(int size, String *text);
    int readAsciiString(String *text);
    int readUtf8String(String *text);
    int readAsciiLine(String *text);
    int readUtf8Line(String *text);
    int readAsciiToken(const unsigned char *separators, int separatorsLength, String *text);

    int writeInt8(int value);
    int writeInt16LE(int value);
    int writeInt16BE(int value);
    int writeInt32LE(long value);
    int writeInt32BE(long value);
    int writeInt64LE(long long value);
    int writeInt64BE(long long value);
    int writeFloat32LE(float value);
    int writeFloat32BE(float value);
    int writeFloat64LE(double value);
    int writeFloat64BE(double value);
    int writeBoolean(BOOLEAN value);
    int writeBytes(const unsigned char *buffer, int offset, int count);
    int writeAsciiString(const char *text);
    int writeUtf8String(const char *text);
    int writeAsciiLine(const char *text);
    int writeUtf8Line(const char *text);
    int flush();
    int close();



    static int readByteInt(InputStream &is);
    static int readByteUnsignedInt(InputStream &is);
    static void writeByte(OutputStream &os, unsigned char value);
    static void writeBool(OutputStream &os, BOOLEAN value);

    static void readBytes(InputStream &is, unsigned char *bytesBuffer, int length);

    static void writeBytes(OutputStream &os, const unsigned char *bytesBuffer, int length);

    static int byteArray2signedShortBE(const unsigned char *arr, int start);
    static void signedShort2byteArrayBE(unsigned char *arr, int start, int num);
    static void signedShort2byteArrayLE(unsigned char *arr, int start, int num);
    static int byteArray2signedShortLE(const unsigned char *arr, int start);

    static long byteArray2longBE(const unsigned char *arr, int start);
    static long byteArray2longLE(const unsigned char *arr, int start);

    static float byteArray2floatBE(const unsigned char *arr, int start);
    static void float2byteArrayBE(unsigned char *arr, int start, float num);
    static void float2byteArrayLE(unsigned char *arr, int start, float num);
    static float byteArray2floatLE(const unsigned char *arr, int start);

    static double byteArray2doubleLE(const unsigned char *arr, int start);
    static double byteArray2doubleBE(const unsigned char *arr, int start);

    static int readSignedShortLE(InputStream &is);
    static int readSignedShortBE(InputStream &is);
    static void writeSignedShortBE(OutputStream &os, int num);
    static void writeSignedShortLE(OutputStream &os, int num);

    static long readLongLE(InputStream &is);
    static void writeInt32LE(OutputStream &os, long num);
    static void writeInt64LE(OutputStream &os, long long num);
    static void writeDoubleLE(OutputStream &os, double num);

    static long readLongBE(InputStream &is);

    static float readFloatLE(InputStream &is);
    static double readDoubleLE(InputStream &is);
    static double readDoubleBE(InputStream &is);
    static float readFloatBE(InputStream &is);

    static void writeFloatBE(OutputStream &os, float num);
    static void writeFloatLE(OutputStream &os, float num);
    static void writeLongBE(OutputStream &os, long num);
    static void writeLongLE(OutputStream &os, long num);

    static char *readAsciiFixedSizeString(InputStream &is, int size);
    // Strings end with a null character and lines with '\n', without their
    // '\r's (the last line may lack its '\n', and at the end of the stream a
    // line is empty). They are returned as copies to free with free(); the
    // ones of the Utf8 methods have the UTF-8 encoding of the text.
    static char *readAsciiString(InputStream &is);
    static char *readUtf8String(InputStream &is);
    static char *readUtf8Line(InputStream &is);
    static char *readAsciiLine(InputStream &is);
    static char *readAsciiToken(InputStream &is, const unsigned char *separators, int separatorsLength);

    static void writeAsciiString(OutputStream &writer, const char *cad);
    static void writeUtf8String(OutputStream &writer, const char *cad);
    static void writeAsciiLine(OutputStream &writer, const char *cad);
    static void writeUtf8Line(OutputStream &writer, const char *cad);
    static BOOLEAN verifyLibrary(const char *libname);

    // Checked operations: they return a `PersistenceStatus` and give the value
    // through the last parameter (untouched unless the result is
    // PERSISTENCE_OK). Unlike `readBytes`, a short read is reported, not
    // logged nor filled with zeros silently.
    // C++ port note: the unsigned 16 bit and the 32 bit values are `long`
    // here (`int` in the cpp port), since `int` has 16 bits on Turbo C++.

    static int readBytesChecked(InputStream &is, unsigned char *bytesBuffer, int length,
                                int *bytesRead = NULL);
    static int writeBytesChecked(OutputStream &os, const unsigned char *bytesBuffer, int length);

    static int readInt8(InputStream &is, int *value);
    static int readUnsignedInt8(InputStream &is, int *value);
    static int readInt16LE(InputStream &is, int *value);
    static int readInt16BE(InputStream &is, int *value);
    static int readUnsignedInt16LE(InputStream &is, long *value);
    static int readUnsignedInt16BE(InputStream &is, long *value);
    static int readInt32LE(InputStream &is, long *value);
    static int readInt32BE(InputStream &is, long *value);
    static int readUnsignedInt32LE(InputStream &is, unsigned long *value);
    static int readUnsignedInt32BE(InputStream &is, unsigned long *value);

    // A text line without its end ('\n'); '\r' and NUL bytes are dropped, as
    // in `readAsciiLine`. PERSISTENCE_END_OF_STREAM when the stream ends
    // before the first byte, so an empty last line is told apart from the end.
    static int readAsciiLineChecked(InputStream &is, String *line);

    // Flush and close an output stream, giving a failure (`IOException`)
    // as PERSISTENCE_IO_ERROR.
    static int flushChecked(OutputStream &os);
    static int closeChecked(OutputStream &os);

    // Positioning, on the streams that support it: `FileInputStream` and
    // `FileOutputStream` (through their `FileChannel`), `ByteArrayInputStream`
    // and `ByteArrayOutputStream` (`tellOutput` only). Other streams give
    // PERSISTENCE_NOT_SEEKABLE. `skipBytes` stops at the end of the data:
    // skipping past it gives PERSISTENCE_END_OF_STREAM.

    static int seek(InputStream &is, long position);
    static int tell(InputStream &is, long *position);
    static int skipBytes(InputStream &is, long count);
    static int length(InputStream &is, long *length);
    static int seekOutput(OutputStream &os, long position);
    static int tellOutput(OutputStream &os, long *position);

    // Byte arrays: the cases missing above, independent of the byte order of
    // the machine.

    static int byteArray2signedByte(const unsigned char *arr, int start);
    static int byteArray2unsignedByte(const unsigned char *arr, int start);
    static long byteArray2unsignedShortLE(const unsigned char *arr, int start);
    static long byteArray2unsignedShortBE(const unsigned char *arr, int start);
    static long byteArray2signedIntLE(const unsigned char *arr, int start);
    static long byteArray2signedIntBE(const unsigned char *arr, int start);
    static unsigned long byteArray2unsignedIntLE(const unsigned char *arr, int start);
    static unsigned long byteArray2unsignedIntBE(const unsigned char *arr, int start);
    static void signedInt2byteArrayLE(unsigned char *arr, int start, long num);
    static void signedInt2byteArrayBE(unsigned char *arr, int start, long num);

    static void writeUnsignedShortLE(OutputStream &os, long num);
    static void writeUnsignedShortBE(OutputStream &os, long num);
    static void writeInt32BE(OutputStream &os, long num);
    static void writeUnsignedInt32LE(OutputStream &os, unsigned long num);
    static void writeUnsignedInt32BE(OutputStream &os, unsigned long num);
    static BOOLEAN checkDirectory(const char *dirName);

  protected:
    static char *extractExtensionFromFile(const File &fd);

  private:
    InputStream *channelInput;
    OutputStream *channelOutput;
    BOOLEAN ownsStreams;
    long channelPosition;
    unsigned char scalar[8];

    FilePersistenceElement(const FilePersistenceElement &other);
    FilePersistenceElement &operator=(const FilePersistenceElement &other);

    int readFully(unsigned char *buffer, int count);
    int readByteOrEnd();
    int writeFully(const unsigned char *buffer, int count);
    int writeText(const char *text, unsigned char terminator);
    int readDelimited(const unsigned char *separators, int separatorsLength, BOOLEAN untilEnd, String *text);
    static void double2byteArrayLE(unsigned char *arr, int start, double num);
    static void reverseScalar(unsigned char *arr, int size);


    static void signedShort2byteArrayDirect(unsigned char *outArrayToBeExported, int inStartIndexInsideArray, int inNumberToConvert);

    static void signedShort2byteArrayInvert(unsigned char *outArrayToBeExported, int inStartIndexInsideArray, int inNumberToConvert);

    static int byteArray2signedShortDirect(const unsigned char *arr, int start);
    static int byteArray2signedShortInvert(const unsigned char *arr, int start);

    static long byteArray2longDirect(const unsigned char *arr, int start);
    static long byteArray2longInvert(const unsigned char *arr, int start);

    static void signedInt2byteArrayDirect(unsigned char *arr, int start, long num);
    static void signedInt2byteArrayInvert(unsigned char *arr, int start, long num);
    static int signedByte2unsignedInteger(unsigned char value);

    static float byteArray2floatDirect(const unsigned char *arr, int start);
    static double byteArray2doubleDirect(const unsigned char *arr, int start);
    static float byteArray2floatInvert(const unsigned char *arr, int start);
    static double byteArray2doubleInvert(const unsigned char *arr, int start);

    static BOOLEAN isInSet(unsigned char key, const unsigned char *set, int setLength);
    static char *duplicateCString(const char *text);
    static char *joinCString3(const char *first, const char *second, const char *third);
    static BOOLEAN containsExistingLibrary(const char *pathList, char pathSeparator, const char *nativeLibname);
};

#endif
