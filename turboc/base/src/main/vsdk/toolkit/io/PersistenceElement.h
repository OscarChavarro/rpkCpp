#ifndef __PERSISTENCE_ELEMENT__
#define __PERSISTENCE_ELEMENT__

#include "vsdk/toolkit/common/VSDK.h"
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
    static void writeInt32LE(OutputStream &os, int num);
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
    static const BOOLEAN bigEndianArchitecture;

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
    static BOOLEAN buildUtf8Char(const unsigned char arr[2], unsigned char outBytes[2]);
    static char *duplicateCString(const char *text);
    static char *joinCString2(const char *left, const char *right);
    static char *joinCString3(const char *first, const char *second, const char *third);
    static BOOLEAN containsCString(const char *text, const char *fragment);
    static BOOLEAN startsWithCString(const char *text, const char *prefix);
    static BOOLEAN endsWithCString(const char *text, const char *suffix);
    static BOOLEAN containsExistingLibrary(const char *pathList, char pathSeparator, const char *nativeLibname);
};

#endif
