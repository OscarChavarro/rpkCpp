#ifndef __PERSISTENCE_ELEMENT__
#define __PERSISTENCE_ELEMENT__

#include "java/io/File.h"
#include "java/io/InputStream.h"
#include "java/io/OutputStream.h"

/**
Result of the checked operations of `PersistenceElement` (the methods that
return an `int` status instead of logging the problem). They never throw.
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
A `PersistenceElement` in VitralSDK is a software element with
algorithms and data structures (i.e. a class) with the specific functionality
of providing persistence operations for a data Entity.

The PersistenceElement abstract class provides an interface for *Persistence
style classes. This serves three purposes:
  - To help in design level organization of persistence classes (this eases the
    study of the class hierarchy)
  - To provide a place to locate operations common to all persistence classes
    and persistence private utility/supporting classes.  In particular, this
    class contains basic low level persistence operations for converting bit
    streams from and to basic numeric data types. Note that this code is NOT
    portable, as it needs explicit programmer configuration for little-endian
    or big-endian hardware platform (programmer should take care about how
    to configure attribute bigEndianArchitecture).
  - To provide means of accessing some operating system's native library
    files and other basic file system management.

Note that there are several methods used to handle byte arrays and change
between little endian and bit endian orders. When the copies are done on
the same order (from little endian to little endian or from big endian to
big endian) the "Direct" versions are used. When copies are done on the
reverse order (from little endian to big endian or from big endian to
little endian) the "Invert" versions are used.
*/
class PersistenceElement {
  protected:
    // As the Java abstract class: not instantiable by itself, but concrete
    // persistence classes (e.g. `FontReader` implementations) derive from it
    PersistenceElement() {}

  public:
    virtual ~PersistenceElement() {}

    static int readByteInt(java::InputStream &is);
    static int readByteUnsignedInt(java::InputStream &is);
    static void writeByte(java::OutputStream &os, unsigned char value);
    static void writeBool(java::OutputStream &os, bool value);

    static void readBytes(java::InputStream &is, unsigned char *bytesBuffer, int length);

    static void writeBytes(java::OutputStream &os, const unsigned char *bytesBuffer, int length);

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

    static int readSignedShortLE(java::InputStream &is);
    static int readSignedShortBE(java::InputStream &is);
    static void writeSignedShortBE(java::OutputStream &os, int num);
    static void writeSignedShortLE(java::OutputStream &os, int num);

    static long readLongLE(java::InputStream &is);
    static void writeInt32LE(java::OutputStream &os, int num);
    static void writeInt64LE(java::OutputStream &os, long long num);
    static void writeDoubleLE(java::OutputStream &os, double num);

    static long readLongBE(java::InputStream &is);

    static float readFloatLE(java::InputStream &is);
    static double readDoubleLE(java::InputStream &is);
    static double readDoubleBE(java::InputStream &is);
    static float readFloatBE(java::InputStream &is);

    static void writeFloatBE(java::OutputStream &os, float num);
    static void writeFloatLE(java::OutputStream &os, float num);
    static void writeLongBE(java::OutputStream &os, long num);
    static void writeLongLE(java::OutputStream &os, long num);

    static char *readAsciiFixedSizeString(java::InputStream &is, int size);
    static char *readAsciiString(java::InputStream &is);
    static char *readUtf8String(java::InputStream &is);
    static char *readUtf8Line(java::InputStream &is);
    static char *readAsciiLine(java::InputStream &is);
    static char *readAsciiToken(java::InputStream &is, const unsigned char *separators, int separatorsLength);

    static void writeAsciiString(java::OutputStream &writer, const char *cad);
    static void writeUtf8String(java::OutputStream &writer, const char *cad);
    static void writeAsciiLine(java::OutputStream &writer, const char *cad);
    static void writeUtf8Line(java::OutputStream &writer, const char *cad);
    static bool verifyLibrary(const char *libname);

    // Checked operations: they return a `PersistenceStatus` and give the value
    // through the last parameter (untouched unless the result is
    // PERSISTENCE_OK). Unlike `readBytes`, a short read is reported, not
    // logged nor filled with zeros silently.

    static int readBytesChecked(java::InputStream &is, unsigned char *bytesBuffer, int length,
                                int *bytesRead = nullptr);
    static int writeBytesChecked(java::OutputStream &os, const unsigned char *bytesBuffer, int length);

    static int readInt8(java::InputStream &is, int *value);
    static int readUnsignedInt8(java::InputStream &is, int *value);
    static int readInt16LE(java::InputStream &is, int *value);
    static int readInt16BE(java::InputStream &is, int *value);
    static int readUnsignedInt16LE(java::InputStream &is, int *value);
    static int readUnsignedInt16BE(java::InputStream &is, int *value);
    static int readInt32LE(java::InputStream &is, int *value);
    static int readInt32BE(java::InputStream &is, int *value);
    static int readUnsignedInt32LE(java::InputStream &is, unsigned int *value);
    static int readUnsignedInt32BE(java::InputStream &is, unsigned int *value);

    // A text line without its end ('\n'); '\r' and NUL bytes are dropped, as
    // in `readAsciiLine`. PERSISTENCE_END_OF_STREAM when the stream ends
    // before the first byte, so an empty last line is told apart from the end.
    static int readAsciiLineChecked(java::InputStream &is, java::String *line);

    // Flush and close an output stream, giving a failure (`IOException`)
    // as PERSISTENCE_IO_ERROR.
    static int flushChecked(java::OutputStream &os);
    static int closeChecked(java::OutputStream &os);

    // Positioning, on the streams that support it: `FileInputStream` and
    // `FileOutputStream` (through their `FileChannel`), `ByteArrayInputStream`
    // and `ByteArrayOutputStream` (`tellOutput` only). Other streams give
    // PERSISTENCE_NOT_SEEKABLE. `skipBytes` stops at the end of the data:
    // skipping past it gives PERSISTENCE_END_OF_STREAM.

    static int seek(java::InputStream &is, long position);
    static int tell(java::InputStream &is, long *position);
    static int skipBytes(java::InputStream &is, long count);
    static int length(java::InputStream &is, long *length);
    static int seekOutput(java::OutputStream &os, long position);
    static int tellOutput(java::OutputStream &os, long *position);

    // Byte arrays: the cases missing above, independent of the byte order of
    // the machine.

    static int byteArray2signedByte(const unsigned char *arr, int start);
    static int byteArray2unsignedByte(const unsigned char *arr, int start);
    static int byteArray2unsignedShortLE(const unsigned char *arr, int start);
    static int byteArray2unsignedShortBE(const unsigned char *arr, int start);
    static int byteArray2signedIntLE(const unsigned char *arr, int start);
    static int byteArray2signedIntBE(const unsigned char *arr, int start);
    static unsigned int byteArray2unsignedIntLE(const unsigned char *arr, int start);
    static unsigned int byteArray2unsignedIntBE(const unsigned char *arr, int start);
    static void signedInt2byteArrayLE(unsigned char *arr, int start, int num);
    static void signedInt2byteArrayBE(unsigned char *arr, int start, int num);

    static void writeUnsignedShortLE(java::OutputStream &os, int num);
    static void writeUnsignedShortBE(java::OutputStream &os, int num);
    static void writeInt32BE(java::OutputStream &os, int num);
    static void writeUnsignedInt32LE(java::OutputStream &os, unsigned int num);
    static void writeUnsignedInt32BE(java::OutputStream &os, unsigned int num);
    static bool checkDirectory(const char *dirName);

  protected:
    static char *extractExtensionFromFile(const java::File &fd);

  private:
    static const bool bigEndianArchitecture;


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

    static bool isInSet(unsigned char key, const unsigned char *set, int setLength);
    static bool buildUtf8Char(const unsigned char arr[2], unsigned char outBytes[2]);
    static char *duplicateCString(const char *text);
    static char *joinCString2(const char *left, const char *right);
    static char *joinCString3(const char *first, const char *second, const char *third);
    static bool containsCString(const char *text, const char *fragment);
    static bool startsWithCString(const char *text, const char *prefix);
    static bool endsWithCString(const char *text, const char *suffix);
    static bool containsExistingLibrary(const char *pathList, char pathSeparator, const char *nativeLibname);
};


#endif
