#include <stdlib.h>
#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/ByteArrayInputStream.h"
#include "java/io/ByteArrayOutputStream.h"
#include "java/io/FileInputStream.h"
#include "java/io/FileOutputStream.h"
#include "java/io/IOException.h"
#include "java/lang/StringBuilder.h"
#include "java/lang/System.h"
#include "java/nio/channels/FileChannel.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/io/PersistenceElement.h"

const BOOLEAN PersistenceElement::bigEndianArchitecture = FALSE;

int
PersistenceElement::signedByte2unsignedInteger(unsigned char value) {
    return ((int)(value));
}

int
PersistenceElement::readByteInt(InputStream &is) {
    unsigned char byteBuffer1byte[1] = {0};
    readBytes(is, byteBuffer1byte, 1);
    return ((int)(((signed char)(byteBuffer1byte[0]))));
}

int
PersistenceElement::readByteUnsignedInt(InputStream &is) {
    unsigned char byteBuffer1byte[1] = {0};
    readBytes(is, byteBuffer1byte, 1);
    return signedByte2unsignedInteger(byteBuffer1byte[0]);
}

void
PersistenceElement::writeByte(OutputStream &os, unsigned char value) {
    writeBytes(os, &value, 1);
}

void
PersistenceElement::writeBool(OutputStream &os, BOOLEAN value) {
    writeByte(os, ((unsigned char)(value ? 1 : 0)));
}

/**
Given a previously initialized array of bytes, this method fills it
with information readed from the given input stream.  If it is not
enough information to read (or a read fails), the rest of the array is
zero-filled and the error is logged.
@param is
@param bytesBuffer
*/
void
PersistenceElement::readBytes(InputStream &is, unsigned char *bytesBuffer, int length) {
    if ( bytesBuffer == NULL || length < 0 ) {
        Logger::reportMessage("PersistenceElement", Logger::ERROR, "readBytes", "invalid buffer");
        return;
    }
    int offset = 0;
    int numRead = 0;
    try {
        do {
            numRead = is.read(bytesBuffer, offset, (length - offset));
            if ( numRead <= 0 ) {
                break;
            }
            offset += numRead;
        } while ( offset < length && numRead >= 0 );
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const IOException & ) {
        Logger::reportMessage("PersistenceElement", Logger::ERROR, "readBytes", "read error");
    }
#endif

    if ( offset < length ) {
        memset(bytesBuffer + offset, 0, ((size_t)(length - offset)));
        Logger::reportMessage("PersistenceElement", Logger::ERROR, "readBytes", "could not read requested length");
    }
}

/**
Given a previously initialized array of bytes, this method writes it
to the given output stream.  A failed write is logged (use
`writeBytesChecked` to know about it).
@param os
@param bytesBuffer
*/
void
PersistenceElement::writeBytes(OutputStream &os, const unsigned char *bytesBuffer, int length) {
    if ( bytesBuffer == NULL || length < 0 ) {
        Logger::reportMessage("PersistenceElement", Logger::ERROR, "writeBytes", "invalid arguments");
        return;
    }
    if ( length == 0 ) {
        return;
    }
    try {
        os.write(bytesBuffer, 0, length);
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const IOException & ) {
        Logger::reportMessage("PersistenceElement", Logger::ERROR, "writeBytes", "write error");
    }
#endif
}

/**
Receives an signed 16 bits integer (C++ short) and exports its data to a
signed 8 bit byte array in direct endianess order.
@param outArrayToBeExported     byte array to be exported
@param inStartIndexInsideArray  index inside byte array to export data from
@param inNumberToConvert        signed 16 bits integer

Pending to check: verify if inNumberToConvert parameter could be used
of short type.
*/
void
PersistenceElement::signedShort2byteArrayDirect(
    unsigned char *outArrayToBeExported,
    int inStartIndexInsideArray,
    int inNumberToConvert)
{
    unsigned char byteBuffer2byte[2] = {0};
    int i;
    const int length = 2;

    for ( i = 0; i < length; i++ ) {
        byteBuffer2byte[i] = ((unsigned char)((inNumberToConvert & (0xFF << 8 * i)) >> (8 * i)));
    }

    int cnt;
    for ( i = inStartIndexInsideArray, cnt = 0;
          i < (inStartIndexInsideArray + length);
          i++, cnt++ ) {
        outArrayToBeExported[i] = byteBuffer2byte[cnt];
    }
}

/**
Receives an signed 16 bits integer (C++ short) and exports its data to a
signed 8 bit byte array in reverse endianess order.
@param outArrayToBeExported     byte array to be exported
@param inStartIndexInsideArray  index inside byte array to export data from
@param inNumberToConvert        signed 16 bits integer

Pending to check: verify if inNumberToConvert parameter could be used
of short type.
*/
void
PersistenceElement::signedShort2byteArrayInvert(
    unsigned char *outArrayToBeExported,
    int inStartIndexInsideArray,
    int inNumberToConvert)
{
    unsigned char byteBuffer2byte[2] = {0};
    int i;
    const int length = 2;

    for ( i = 0; i < length; i++ ) {
        byteBuffer2byte[length - i - 1] = ((unsigned char)((inNumberToConvert & (0xFF << 8 * i)) >> (8 * i)));
    }

    int cnt;
    for ( i = inStartIndexInsideArray, cnt = 0;
          i < (inStartIndexInsideArray + length);
          i++, cnt++ ) {
        outArrayToBeExported[i] = byteBuffer2byte[cnt];
    }
}

int
PersistenceElement::byteArray2signedShortDirect(const unsigned char *arr, int start) {
    const int low = arr[start] & 0xff;
    const int high = arr[start + 1] & 0xff;
    return (high << 8 | low);
}

int
PersistenceElement::byteArray2signedShortInvert(const unsigned char *arr, int start) {
    const int low = arr[start] & 0xff;
    const int high = arr[start + 1] & 0xff;
    return (low << 8 | high);
}

long
PersistenceElement::byteArray2longDirect(const unsigned char *arr, int start) {
    int i;
    const int len = 4;
    int cnt = 0;
    unsigned char tmp[len];

    for ( i = start; i < (start + len); i++ ) {
        tmp[cnt] = arr[i];
        cnt++;
    }

    long accum = 0;
    i = 0;
    for ( int shiftBy = 0; shiftBy < 32; shiftBy += 8 ) {
        accum |= (((long)(tmp[i] & 0xff))) << shiftBy;
        i++;
    }
    return accum;
}

void
PersistenceElement::signedInt2byteArrayDirect(unsigned char *arr, int start, long num) {
    int i;
    const int len = 4;
    unsigned char tmp[len];

    for ( i = 0; i < len; i++ ) {
        tmp[i] = ((unsigned char)((num & (0xFFL << (8 * i))) >> (8 * i)));
    }

    int cnt;
    for ( i = start, cnt = 0; i < (start + len); i++, cnt++ ) {
        arr[i] = tmp[cnt];
    }
}

void
PersistenceElement::signedInt2byteArrayInvert(unsigned char *arr, int start, long num) {
    int i;
    const int len = 4;
    unsigned char tmp[len];

    for ( i = 0; i < len; i++ ) {
        tmp[len - i - 1] = ((unsigned char)((num & (0xFFL << (8 * i))) >> (8 * i)));
    }

    int cnt;
    for ( i = start, cnt = 0; i < (start + len); i++, cnt++ ) {
        arr[i] = tmp[cnt];
    }
}

long
PersistenceElement::byteArray2longInvert(const unsigned char *arr, int start) {
    int i;
    const int len = 4;
    int cnt = 3;
    unsigned char tmp[len];

    for ( i = start; i < (start + len); i++ ) {
        tmp[cnt] = arr[i];
        cnt--;
    }

    long accum = 0;
    i = 0;
    for ( int shiftBy = 0; shiftBy < 32; shiftBy += 8 ) {
        accum |= (((long)(tmp[i] & 0xff))) << shiftBy;
        i++;
    }
    return accum;
}

float
PersistenceElement::byteArray2floatDirect(const unsigned char *arr, int start) {
    int i;
    const int len = 4;
    int cnt;
    unsigned char tmp[len];

    for ( i = start, cnt = 0; i < (start + len); i++, cnt++ ) {
        tmp[cnt] = arr[i];
    }

    unsigned int accum = 0;
    i = 0;
    for ( int shiftBy = 0; shiftBy < 32; shiftBy += 8 ) {
        accum |= ((unsigned int)(tmp[i] & 0xff)) << shiftBy;
        i++;
    }

    float out = 0.0F;
    memcpy(&out, &accum, sizeof(float));
    return out;
}

double
PersistenceElement::byteArray2doubleDirect(const unsigned char *arr, int start) {
    int i;
    const int len = 8;
    int cnt;
    unsigned char tmp[len];

    for ( i = start, cnt = 0; i < (start + len); i++, cnt++ ) {
        tmp[cnt] = arr[i];
    }

    unsigned long long accum = 0;
    i = 0;
    for ( int shiftBy = 0; shiftBy < 64; shiftBy += 8 ) {
        accum |= ((unsigned long long)(tmp[i] & 0xff)) << shiftBy;
        i++;
    }

    double out = 0.0;
    memcpy(&out, &accum, sizeof(double));
    return out;
}

float
PersistenceElement::byteArray2floatInvert(const unsigned char *arr, int start) {
    int i;
    const int len = 4;
    int cnt = 3;
    unsigned char tmp[len];
    for ( i = start; i < (start + len); i++ ) {
        tmp[cnt] = arr[i];
        cnt--;
    }

    unsigned int accum = 0;
    i = 0;
    for ( int shiftBy = 0; shiftBy < 32; shiftBy += 8 ) {
        accum |= ((unsigned int)(tmp[i] & 0xff)) << shiftBy;
        i++;
    }

    float out = 0.0F;
    memcpy(&out, &accum, sizeof(float));
    return out;
}

double
PersistenceElement::byteArray2doubleInvert(const unsigned char *arr, int start) {
    int i;
    const int len = 8;
    int cnt = 7;
    unsigned char tmp[len];
    for ( i = start; i < (start + len); i++ ) {
        tmp[cnt] = arr[i];
        cnt--;
    }

    unsigned long long accum = 0;
    i = 0;
    for ( int shiftBy = 0; shiftBy < 64; shiftBy += 8 ) {
        accum |= ((unsigned long long)(tmp[i] & 0xff)) << shiftBy;
        i++;
    }

    double out = 0.0;
    memcpy(&out, &accum, sizeof(double));
    return out;
}

int
PersistenceElement::byteArray2signedShortBE(const unsigned char *arr, int start) {
    if ( bigEndianArchitecture ) {
        return byteArray2signedShortDirect(arr, start);
    }
    return byteArray2signedShortInvert(arr, start);
}

void
PersistenceElement::signedShort2byteArrayBE(unsigned char *arr, int start, int num) {
    if ( bigEndianArchitecture ) {
        signedShort2byteArrayDirect(arr, start, num);
    }
    signedShort2byteArrayInvert(arr, start, num);
}

void
PersistenceElement::signedShort2byteArrayLE(unsigned char *arr, int start, int num) {
    if ( bigEndianArchitecture ) {
        signedShort2byteArrayInvert(arr, start, num);
    }
    signedShort2byteArrayDirect(arr, start, num);
}

int
PersistenceElement::byteArray2signedShortLE(const unsigned char *arr, int start) {
    if ( bigEndianArchitecture ) {
        return byteArray2signedShortInvert(arr, start);
    }
    return byteArray2signedShortDirect(arr, start);
}

long
PersistenceElement::byteArray2longBE(const unsigned char *arr, int start) {
    if ( bigEndianArchitecture ) {
        return byteArray2longDirect(arr, start);
    }
    return byteArray2longInvert(arr, start);
}

long
PersistenceElement::byteArray2longLE(const unsigned char *arr, int start) {
    if ( bigEndianArchitecture ) {
        return byteArray2longInvert(arr, start);
    }
    return byteArray2longDirect(arr, start);
}

float
PersistenceElement::byteArray2floatBE(const unsigned char *arr, int start) {
    if ( bigEndianArchitecture ) {
        return ((float)(byteArray2longDirect(arr, start)));
    }
    return ((float)(byteArray2longInvert(arr, start)));
}

void
PersistenceElement::float2byteArrayBE(unsigned char *arr, int start, float num) {
    unsigned int bits = 0;
    memcpy(&bits, &num, sizeof(unsigned int));
    const long a = ((long)(bits));
    if ( bigEndianArchitecture ) {
        signedInt2byteArrayDirect(arr, start, a);
    }
    signedInt2byteArrayInvert(arr, start, a);
}

void
PersistenceElement::float2byteArrayLE(unsigned char *arr, int start, float num) {
    unsigned int bits = 0;
    memcpy(&bits, &num, sizeof(unsigned int));
    const long a = ((long)(bits));
    if ( bigEndianArchitecture ) {
        signedInt2byteArrayInvert(arr, start, a);
    }
    signedInt2byteArrayDirect(arr, start, a);
}

float
PersistenceElement::byteArray2floatLE(const unsigned char *arr, int start) {
    if ( bigEndianArchitecture ) {
        return byteArray2floatInvert(arr, start);
    }
    return byteArray2floatDirect(arr, start);
}

double
PersistenceElement::byteArray2doubleLE(const unsigned char *arr, int start) {
    if ( bigEndianArchitecture ) {
        return byteArray2doubleInvert(arr, start);
    }
    return byteArray2doubleDirect(arr, start);
}

double
PersistenceElement::byteArray2doubleBE(const unsigned char *arr, int start) {
    if ( bigEndianArchitecture ) {
        return byteArray2doubleDirect(arr, start);
    }
    return byteArray2doubleInvert(arr, start);
}

int
PersistenceElement::readSignedShortLE(InputStream &is) {
    unsigned char byteBuffer2byte[2] = {0};
    readBytes(is, byteBuffer2byte, 2);
    return byteArray2signedShortLE(byteBuffer2byte, 0);
}

int
PersistenceElement::readSignedShortBE(InputStream &is) {
    unsigned char arr[2] = {0, 0};
    readBytes(is, arr, 2);
    return byteArray2signedShortBE(arr, 0);
}

void
PersistenceElement::writeSignedShortBE(OutputStream &os, int num) {
    unsigned char byteBuffer2byte[2] = {0};
    signedShort2byteArrayBE(byteBuffer2byte, 0, num);
    writeBytes(os, byteBuffer2byte, 2);
}

void
PersistenceElement::writeSignedShortLE(OutputStream &os, int num) {
    unsigned char byteBuffer2byte[2] = {0};
    signedShort2byteArrayLE(byteBuffer2byte, 0, num);
    writeBytes(os, byteBuffer2byte, 2);
}

/**
Pending to check. Is this really managing 64 bit long integers?
@param is
@return
*/
long
PersistenceElement::readLongLE(InputStream &is) {
    unsigned char bytesForLong[4] = {0};
    readBytes(is, bytesForLong, 4);
    return byteArray2longLE(bytesForLong, 0);
}

void
PersistenceElement::writeInt32LE(OutputStream &os, int num) {
    writeLongLE(os, ((long)(num)));
}

void
PersistenceElement::writeInt64LE(OutputStream &os, long long num) {
    const unsigned long long bits = ((unsigned long long)(num));
    const int low = ((int)(bits & VSDK_ULL(0xFFFFFFFF)));
    const int high = ((int)((bits >> 32) & VSDK_ULL(0xFFFFFFFF)));
    writeInt32LE(os, low);
    writeInt32LE(os, high);
}

void
PersistenceElement::writeDoubleLE(OutputStream &os, double num) {
    unsigned long long bits = 0;
    memcpy(&bits, &num, sizeof(double));
    writeInt64LE(os, ((long long)(bits)));
}

/**
Pending to check. Is this really managing 64 bit long integers?
@param is
@return
*/
long
PersistenceElement::readLongBE(InputStream &is) {
    unsigned char bytesForLong[4] = {0};
    readBytes(is, bytesForLong, 4);
    return byteArray2longBE(bytesForLong, 0);
}

float
PersistenceElement::readFloatLE(InputStream &is) {
    unsigned char byteBuffer4byte[4] = {0};
    readBytes(is, byteBuffer4byte, 4);
    return byteArray2floatLE(byteBuffer4byte, 0);
}

double
PersistenceElement::readDoubleLE(InputStream &is) {
    unsigned char byteBuffer8byte[8] = {0};
    readBytes(is, byteBuffer8byte, 8);
    return byteArray2doubleLE(byteBuffer8byte, 0);
}

double
PersistenceElement::readDoubleBE(InputStream &is) {
    unsigned char byteBuffer8byte[8] = {0};
    readBytes(is, byteBuffer8byte, 8);
    return byteArray2doubleBE(byteBuffer8byte, 0);
}

float
PersistenceElement::readFloatBE(InputStream &is) {
    unsigned char byteBuffer4byte[4] = {0};
    readBytes(is, byteBuffer4byte, 4);
    const long i = byteArray2longBE(byteBuffer4byte, 0);
    const unsigned int j = ((unsigned int)(i));
    float out = 0.0F;
    memcpy(&out, &j, sizeof(float));
    return out;
}

void
PersistenceElement::writeFloatBE(OutputStream &os, float num) {
    unsigned char byteBuffer4byte[4] = {0};
    float2byteArrayBE(byteBuffer4byte, 0, num);
    writeBytes(os, byteBuffer4byte, 4);
}

void
PersistenceElement::writeFloatLE(OutputStream &os, float num) {
    unsigned char byteBuffer4byte[4] = {0};
    float2byteArrayLE(byteBuffer4byte, 0, num);
    writeBytes(os, byteBuffer4byte, 4);
}

void
PersistenceElement::writeLongBE(OutputStream &os, long num) {
    unsigned char bytesForLong[4] = {0};
    if ( bigEndianArchitecture ) {
        signedInt2byteArrayDirect(bytesForLong, 0, num);
    }
    signedInt2byteArrayInvert(bytesForLong, 0, num);
    writeBytes(os, bytesForLong, 4);
}

void
PersistenceElement::writeLongLE(OutputStream &os, long num) {
    unsigned char bytesForLong[4] = {0};
    if ( bigEndianArchitecture ) {
        signedInt2byteArrayInvert(bytesForLong, 0, num);
    }
    signedInt2byteArrayDirect(bytesForLong, 0, num);
    writeBytes(os, bytesForLong, 4);
}

char *
PersistenceElement::readAsciiFixedSizeString(InputStream &is, int size) {
    if ( size <= 0 ) {
        return duplicateCString("");
    }

    char *msg = ((char *)(malloc(((size_t)(size)) + 1)));
    if ( msg == NULL ) {
        Logger::reportMessage("PersistenceElement", Logger::ERROR, "readAsciiFixedSizeString", "allocation failure");
        return duplicateCString("");
    }
    readBytes(is, ((unsigned char *)(msg)), size);
    msg[size] = '\0';

    unsigned char skip[1] = {0};
    readBytes(is, skip, 1);

    return msg;
}

char *
PersistenceElement::readAsciiString(InputStream &is) {
    unsigned char character[1] = {0};
    ArrayList<unsigned char> bytes(64);

    do {
        readBytes(is, character, 1);
        if ( character[0] != 0x00 ) {
            if ( !bytes.add(character[0]) ) {
                Logger::reportMessage("PersistenceElement", Logger::ERROR, "readAsciiString", "allocation failure");
                return duplicateCString("");
            }
        }
    } while ( character[0] != 0x00 );

    const size_t length = ((size_t)(bytes.size()));
    char *msg = ((char *)(malloc(length + 1)));
    if ( msg == NULL ) {
        Logger::reportMessage("PersistenceElement", Logger::ERROR, "readAsciiString", "allocation failure");
        return duplicateCString("");
    }
    for ( long int i = 0; i < bytes.size(); i++ ) {
        msg[i] = ((char)(bytes.get(i)));
    }
    msg[length] = '\0';
    return msg;
}

BOOLEAN
PersistenceElement::buildUtf8Char(const unsigned char arr[2], unsigned char outBytes[2]) {
    const int a = signedByte2unsignedInteger(arr[0]);
    const int b = signedByte2unsignedInteger(arr[1]);

    if ( ((a >> 5) == 0x06) && ((b >> 6) == 0x02) ) {
        outBytes[0] = arr[0];
        outBytes[1] = arr[1];
        return TRUE;
    }

    return FALSE;
}

char *
PersistenceElement::readUtf8String(InputStream &is) {
    unsigned char character[1] = {0};
    unsigned char pair[2] = {0, 0};
    unsigned char utf8Char[2] = {0, 0};
    ArrayList<unsigned char> bytes(64);

    do {
        readBytes(is, character, 1);

        if ( character[0] != 0x00 && ((character[0] >> 7) == 0) ) {
            if ( !bytes.add(character[0]) ) {
                Logger::reportMessage("PersistenceElement", Logger::ERROR, "readUtf8String", "allocation failure");
                return duplicateCString("");
            }
        } else if ( character[0] != 0x00 ) {
            pair[0] = character[0];
            readBytes(is, character, 1);
            if ( character[0] == 0x00 ) {
                break;
            }
            pair[1] = character[0];
            if ( buildUtf8Char(pair, utf8Char) ) {
                if ( !bytes.add(utf8Char[0]) || !bytes.add(utf8Char[1]) ) {
                    Logger::reportMessage("PersistenceElement", Logger::ERROR, "readUtf8String", "allocation failure");
                    return duplicateCString("");
                }
            } else {
                System::err.print("* UNHANDLED UTF sequence while reading UTF-8 string\n");
            }
        }
    } while ( character[0] != 0x00 );

    const size_t length = ((size_t)(bytes.size()));
    char *msg = ((char *)(malloc(length + 1)));
    if ( msg == NULL ) {
        Logger::reportMessage("PersistenceElement", Logger::ERROR, "readUtf8String", "allocation failure");
        return duplicateCString("");
    }
    for ( long int i = 0; i < bytes.size(); i++ ) {
        msg[i] = ((char)(bytes.get(i)));
    }
    msg[length] = '\0';
    return msg;
}

char *
PersistenceElement::readUtf8Line(InputStream &is) {
    unsigned char character[1] = {0};
    unsigned char pair[2] = {0, 0};
    unsigned char utf8Char[2] = {0, 0};
    ArrayList<unsigned char> bytes(64);

    do {
        readBytes(is, character, 1);
        if ( character[0] == 0x00 ) {
            break;
        }

        if ( character[0] != '\n' && character[0] != '\r' && ((character[0] >> 7) == 0) ) {
            if ( !bytes.add(character[0]) ) {
                Logger::reportMessage("PersistenceElement", Logger::ERROR, "readUtf8Line", "allocation failure");
                return duplicateCString("");
            }
        } else if ( character[0] != '\n' && character[0] != '\r' ) {
            pair[0] = character[0];
            readBytes(is, character, 1);
            if ( character[0] == 0x00 ) {
                break;
            }
            pair[1] = character[0];
            if ( buildUtf8Char(pair, utf8Char) ) {
                if ( !bytes.add(utf8Char[0]) || !bytes.add(utf8Char[1]) ) {
                    Logger::reportMessage("PersistenceElement", Logger::ERROR, "readUtf8Line", "allocation failure");
                    return duplicateCString("");
                }
            }
        }
    } while ( character[0] != '\n' );

    const size_t length = ((size_t)(bytes.size()));
    char *msg = ((char *)(malloc(length + 1)));
    if ( msg == NULL ) {
        Logger::reportMessage("PersistenceElement", Logger::ERROR, "readUtf8Line", "allocation failure");
        return duplicateCString("");
    }
    for ( long int i = 0; i < bytes.size(); i++ ) {
        msg[i] = ((char)(bytes.get(i)));
    }
    msg[length] = '\0';
    return msg;
}

char *
PersistenceElement::readAsciiLine(InputStream &is) {
    unsigned char character[1] = {0};
    ArrayList<unsigned char> bytes(64);

    while ( TRUE ) {
        readBytes(is, character, 1);
        if ( character[0] == 0x00 ) {
            break;
        }

        if ( character[0] != '\n' && character[0] != '\r' ) {
            if ( !bytes.add(character[0]) ) {
                Logger::reportMessage("PersistenceElement", Logger::ERROR, "readAsciiLine", "allocation failure");
                return duplicateCString("");
            }
        }

        if ( character[0] == '\n' ) {
            break;
        }
    }

    const size_t length = ((size_t)(bytes.size()));
    char *msg = ((char *)(malloc(length + 1)));
    if ( msg == NULL ) {
        Logger::reportMessage("PersistenceElement", Logger::ERROR, "readAsciiLine", "allocation failure");
        return duplicateCString("");
    }
    for ( long int i = 0; i < bytes.size(); i++ ) {
        msg[i] = ((char)(bytes.get(i)));
    }
    msg[length] = '\0';
    return msg;
}

BOOLEAN
PersistenceElement::isInSet(unsigned char key, const unsigned char *set, int setLength) {
    for ( int i = 0; i < setLength; i++ ) {
        if ( key == set[i] ) {
            return TRUE;
        }
    }
    return FALSE;
}

char *
PersistenceElement::readAsciiToken(InputStream &is, const unsigned char *separators, int separatorsLength) {
    unsigned char character[1] = {0};
    ArrayList<unsigned char> bytes(64);

    do {
        readBytes(is, character, 1);
        if ( character[0] == 0x00 ) {
            break;
        }
        if ( !isInSet(character[0], separators, separatorsLength) ) {
            if ( !bytes.add(character[0]) ) {
                Logger::reportMessage("PersistenceElement", Logger::ERROR, "readAsciiToken", "allocation failure");
                return duplicateCString("");
            }
        }
    } while ( !isInSet(character[0], separators, separatorsLength) );

    const size_t length = ((size_t)(bytes.size()));
    char *msg = ((char *)(malloc(length + 1)));
    if ( msg == NULL ) {
        Logger::reportMessage("PersistenceElement", Logger::ERROR, "readAsciiToken", "allocation failure");
        return duplicateCString("");
    }
    for ( long int i = 0; i < bytes.size(); i++ ) {
        msg[i] = ((char)(bytes.get(i)));
    }
    msg[length] = '\0';
    return msg;
}

void
PersistenceElement::writeAsciiString(OutputStream &writer, const char *cad) {
    const char *text = cad == NULL ? "" : cad;
    const int textLength = ((int)(strlen(text)));
    if ( textLength > 0 ) {
        writeBytes(writer, ((const unsigned char *)(text)), textLength);
    }
    unsigned char end[1] = {'\0'};
    writeBytes(writer, end, 1);
}

void
PersistenceElement::writeUtf8String(OutputStream &writer, const char *cad) {
    const char *text = cad == NULL ? "" : cad;
    const int textLength = ((int)(strlen(text)));
    if ( textLength > 0 ) {
        writeBytes(writer, ((const unsigned char *)(text)), textLength);
    }
    unsigned char end[1] = {'\0'};
    writeBytes(writer, end, 1);
}

void
PersistenceElement::writeAsciiLine(OutputStream &writer, const char *cad) {
    const char *text = cad == NULL ? "" : cad;
    const int textLength = ((int)(strlen(text)));
    if ( textLength > 0 ) {
        writeBytes(writer, ((const unsigned char *)(text)), textLength);
    }
    unsigned char end[1] = {'\n'};
    writeBytes(writer, end, 1);
}

void
PersistenceElement::writeUtf8Line(OutputStream &writer, const char *cad) {
    const char *text = cad == NULL ? "" : cad;
    const int textLength = ((int)(strlen(text)));
    if ( textLength > 0 ) {
        writeBytes(writer, ((const unsigned char *)(text)), textLength);
    }
    unsigned char end[1] = {'\n'};
    writeBytes(writer, end, 1);
}

char *
PersistenceElement::duplicateCString(const char *text) {
    const char *source = text == NULL ? "" : text;
    const size_t length = strlen(source);
    char *copy = ((char *)(malloc(length + 1)));
    if ( copy == NULL ) {
        return NULL;
    }
    memcpy(copy, source, length + 1);
    return copy;
}

char *
PersistenceElement::joinCString2(const char *left, const char *right) {
    const char *leftText = left == NULL ? "" : left;
    const char *rightText = right == NULL ? "" : right;

    const size_t leftLength = strlen(leftText);
    const size_t rightLength = strlen(rightText);
    char *joined = ((char *)(malloc(leftLength + rightLength + 1)));
    if ( joined == NULL ) {
        return NULL;
    }

    memcpy(joined, leftText, leftLength);
    memcpy(joined + leftLength, rightText, rightLength);
    joined[leftLength + rightLength] = '\0';
    return joined;
}

char *
PersistenceElement::joinCString3(const char *first, const char *second, const char *third) {
    const char *firstText = first == NULL ? "" : first;
    const char *secondText = second == NULL ? "" : second;
    const char *thirdText = third == NULL ? "" : third;

    const size_t firstLength = strlen(firstText);
    const size_t secondLength = strlen(secondText);
    const size_t thirdLength = strlen(thirdText);
    char *joined = ((char *)(malloc(firstLength + secondLength + thirdLength + 1)));
    if ( joined == NULL ) {
        return NULL;
    }

    memcpy(joined, firstText, firstLength);
    memcpy(joined + firstLength, secondText, secondLength);
    memcpy(joined + firstLength + secondLength, thirdText, thirdLength);
    joined[firstLength + secondLength + thirdLength] = '\0';
    return joined;
}

BOOLEAN
PersistenceElement::containsCString(const char *text, const char *fragment) {
    if ( text == NULL || fragment == NULL ) {
        return FALSE;
    }
    return strstr(text, fragment) != NULL;
}

BOOLEAN
PersistenceElement::startsWithCString(const char *text, const char *prefix) {
    if ( text == NULL || prefix == NULL ) {
        return FALSE;
    }
    const size_t textLength = strlen(text);
    const size_t prefixLength = strlen(prefix);
    if ( prefixLength > textLength ) {
        return FALSE;
    }
    return strncmp(text, prefix, prefixLength) == 0;
}

BOOLEAN
PersistenceElement::endsWithCString(const char *text, const char *suffix) {
    if ( text == NULL || suffix == NULL ) {
        return FALSE;
    }
    const size_t textLength = strlen(text);
    const size_t suffixLength = strlen(suffix);
    if ( suffixLength > textLength ) {
        return FALSE;
    }
    return strncmp(text + textLength - suffixLength, suffix, suffixLength) == 0;
}

BOOLEAN
PersistenceElement::containsExistingLibrary(const char *pathList, char pathSeparator, const char *nativeLibname) {
    if ( pathList == NULL || nativeLibname == NULL || nativeLibname[0] == '\0' ) {
        return FALSE;
    }

    const char *tokenStart = pathList;
    while ( tokenStart != NULL ) {
        const char *cursor = tokenStart;
        while ( *cursor != '\0' && *cursor != pathSeparator ) {
            cursor++;
        }

        const size_t tokenLength = ((size_t)(cursor - tokenStart));
        if ( tokenLength > 0 ) {
            char *token = ((char *)(malloc(tokenLength + 1)));
            if ( token != NULL ) {
                memcpy(token, tokenStart, tokenLength);
                token[tokenLength] = '\0';

                char *fullPath = joinCString3(token, "/", nativeLibname);
                if ( fullPath != NULL ) {
                    File candidate(fullPath);
                    if ( candidate.exists() && candidate.canRead() && candidate.isFile() ) {
                        free(fullPath);
                        free(token);
                        return TRUE;
                    }
                    free(fullPath);
                }
                free(token);
            }
        }

        if ( *cursor == '\0' ) {
            break;
        }
        tokenStart = cursor + 1;
    }

    return FALSE;
}

BOOLEAN
PersistenceElement::verifyLibrary(const char *libname) {
    if ( libname == NULL || libname[0] == '\0' ) {
        return FALSE;
    }

    const char *prefix = "";
    const char *suffix = "";
    char separator = ':';
#if defined(_WIN32)
    suffix = ".dll";
    separator = ';';
#elif defined(__APPLE__)
    prefix = "lib";
    suffix = ".dylib";
#else
    prefix = "lib";
    suffix = ".so";
#endif

    char *nativeLibname = joinCString3(prefix, libname, suffix);
    if ( nativeLibname == NULL ) {
        return FALSE;
    }

    const char *paths = getenv("JAVA_LIBRARY_PATH");
    if ( paths == NULL || paths[0] == '\0' ) {
        paths = getenv("LD_LIBRARY_PATH");
    }

    BOOLEAN exists = FALSE;
    if ( paths != NULL && paths[0] != '\0' ) {
        exists = containsExistingLibrary(paths, separator, nativeLibname);
    }

#if !defined(_WIN32)
    if ( !exists ) {
        const char *fallbackUnixPaths[] = {
            "/lib", "/usr/lib", "/usr/local/lib", "/usr/X11R6/lib",
            "/usr/X11R6/lib64", "/usr/openwin/lib", "/usr/dt/lib",
            "/lib64", "/usr/lib64", "/usr/local/lib64"
        };
        for ( size_t i = 0; i < sizeof(fallbackUnixPaths) / sizeof(fallbackUnixPaths[0]); i++ ) {
            char *candidate = joinCString3(fallbackUnixPaths[i], "/", nativeLibname);
            if ( candidate != NULL ) {
                File file(candidate);
                if ( file.exists() && file.canRead() && file.isFile() ) {
                    exists = TRUE;
                    free(candidate);
                    break;
                }
                free(candidate);
            }
        }
    }
#endif

    free(nativeLibname);
    return exists;
}

BOOLEAN
PersistenceElement::checkDirectory(const char *dirName) {
    if ( dirName == NULL || dirName[0] == '\0' ) {
        System::err.print("Directory name is empty.\n");
        return FALSE;
    }

    File directory(dirName);
    if ( directory.exists() && !directory.isDirectory() ) {
        System::err.printf(
            "Directory %s can not be created, because a file with that name already exists (not overwriten).\n",
            dirName);
        return FALSE;
    }

    if ( !directory.exists() ) {
        if ( !directory.mkdirs() ) {
            System::err.printf(
                "Directory %s can not be created, check permisions and available free disk space.\n",
                dirName);
            return FALSE;
        }
    }

    if ( !directory.canRead() || !directory.canWrite() ) {
        System::err.printf(
            "Directory %s is not accessible for read/write operations.\n",
            dirName);
        return FALSE;
    }

    return TRUE;
}

/**
Given a filename, this method extract its extension and return it.
\todo : This method will fail when directory path or filename contains
more than one dot.  Needs to be fixed.
@param fd
@return file extension
*/
char *
PersistenceElement::extractExtensionFromFile(const File &fd) {
    String javaFilename = fd.getName();
    const char *raw = javaFilename.c_str();
    if ( raw == NULL || raw[0] == '\0' ) {
        javaFilename.dispose();
        return duplicateCString("");
    }

    const char *extension = raw;
    const char *cursor = raw;
    while ( TRUE ) {
        const char *dot = strchr(cursor, '.');
        if ( dot == NULL ) {
            break;
        }
        extension = dot + 1;
        cursor = dot + 1;
    }

    char *output = duplicateCString(extension);
    javaFilename.dispose();
    return output;
}

// Checked operations (see PersistenceStatus)

// Pointer to an `int` field of `ByteArrayInputStream`
typedef int ByteArrayInputStream::*_ByteArrayInputStreamField;

// Access to the protected fields of `ByteArrayInputStream` (the index
// of the next byte and the end of the data), which Java gives to subclasses.
class _ByteArrayInputStreamFields : public ByteArrayInputStream {
  public:
    static _ByteArrayInputStreamField position() { return &_ByteArrayInputStreamFields::pos; }
    static _ByteArrayInputStreamField end() { return &_ByteArrayInputStreamFields::count; }

  private:
    _ByteArrayInputStreamFields();
};

// The channel of a file stream, or NULL for other streams
static FileChannel *
channelOf(InputStream &is) {
    return is.instanceOf(FileInputStream::CLASS) ?
        ((FileInputStream *)(&is))->getChannel() : (FileChannel *)NULL;
}

static FileChannel *
channelOf(OutputStream &os) {
    return os.instanceOf(FileOutputStream::CLASS) ?
        ((FileOutputStream *)(&os))->getChannel() : (FileChannel *)NULL;
}

// False for a file stream whose file could not be opened
static BOOLEAN
isOpen(InputStream &is) {
    return !is.instanceOf(FileInputStream::CLASS) ||
        ((FileInputStream *)(&is))->getFD().valid();
}

static BOOLEAN
isOpen(OutputStream &os) {
    return !os.instanceOf(FileOutputStream::CLASS) ||
        ((FileOutputStream *)(&os))->getFD().valid();
}

static ByteArrayInputStream *
byteArrayOf(InputStream &is) {
    return is.instanceOf(ByteArrayInputStream::CLASS) ?
        (ByteArrayInputStream *)(&is) : (ByteArrayInputStream *)NULL;
}

int
PersistenceElement::readBytesChecked(InputStream &is, unsigned char *bytesBuffer, int length,
                                     int *bytesRead) {
    if ( bytesRead != NULL ) {
        *bytesRead = 0;
    }
    if ( bytesBuffer == NULL || length < 0 ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    if ( !isOpen(is) ) {
        return PERSISTENCE_IO_ERROR;
    }
    int offset = 0;
    int status = PERSISTENCE_OK;
    try {
        while ( offset < length ) {
            const int n = is.read(bytesBuffer, offset, length - offset);
            if ( n <= 0 ) {
                break;
            }
            offset += n;
        }
        if ( offset < length ) {
            status = PERSISTENCE_END_OF_STREAM;
        }
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const IOException & ) {
        status = PERSISTENCE_IO_ERROR;
    }
#endif
    if ( bytesRead != NULL ) {
        *bytesRead = offset;
    }
    return status;
}

int
PersistenceElement::readAsciiLineChecked(InputStream &is, String *line) {
    if ( line == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    StringBuilder text;
    unsigned char character[1] = {0};
    BOOLEAN anyByte = FALSE;
    while ( TRUE ) {
        const int status = readBytesChecked(is, character, 1);
        if ( status != PERSISTENCE_OK ) {
            if ( status == PERSISTENCE_END_OF_STREAM && anyByte ) {
                break;
            }
            return status;
        }
        anyByte = TRUE;
        if ( character[0] == '\n' ) {
            break;
        }
        if ( character[0] != '\r' && character[0] != 0x00 ) {
            text.append((char)(character[0]));
        }
    }
    *line = text.toString();
    return PERSISTENCE_OK;
}

int
PersistenceElement::writeBytesChecked(OutputStream &os, const unsigned char *bytesBuffer, int length) {
    if ( bytesBuffer == NULL || length < 0 ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    if ( !isOpen(os) ) {
        return PERSISTENCE_IO_ERROR;
    }
    try {
        os.write(bytesBuffer, 0, length);
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const IOException & ) {
        return PERSISTENCE_IO_ERROR;
    }
#endif
    return PERSISTENCE_OK;
}

int
PersistenceElement::flushChecked(OutputStream &os) {
    if ( !isOpen(os) ) {
        return PERSISTENCE_IO_ERROR;
    }
    try {
        os.flush();
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const IOException & ) {
        return PERSISTENCE_IO_ERROR;
    }
#endif
    return PERSISTENCE_OK;
}

int
PersistenceElement::closeChecked(OutputStream &os) {
    if ( !isOpen(os) ) {
        return PERSISTENCE_IO_ERROR;
    }
    try {
        os.close();
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const IOException & ) {
        return PERSISTENCE_IO_ERROR;
    }
#endif
    return PERSISTENCE_OK;
}

int
PersistenceElement::readInt8(InputStream &is, int *value) {
    unsigned char arr[1] = {0};
    if ( value == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 1);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2signedByte(arr, 0);
    }
    return status;
}

int
PersistenceElement::readUnsignedInt8(InputStream &is, int *value) {
    unsigned char arr[1] = {0};
    if ( value == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 1);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2unsignedByte(arr, 0);
    }
    return status;
}

int
PersistenceElement::readInt16LE(InputStream &is, int *value) {
    unsigned char arr[2] = {0, 0};
    if ( value == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 2);
    if ( status == PERSISTENCE_OK ) {
        *value = ((int)(((short)(byteArray2unsignedShortLE(arr, 0)))));
    }
    return status;
}

int
PersistenceElement::readInt16BE(InputStream &is, int *value) {
    unsigned char arr[2] = {0, 0};
    if ( value == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 2);
    if ( status == PERSISTENCE_OK ) {
        *value = ((int)(((short)(byteArray2unsignedShortBE(arr, 0)))));
    }
    return status;
}

int
PersistenceElement::readUnsignedInt16LE(InputStream &is, long *value) {
    unsigned char arr[2] = {0, 0};
    if ( value == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 2);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2unsignedShortLE(arr, 0);
    }
    return status;
}

int
PersistenceElement::readUnsignedInt16BE(InputStream &is, long *value) {
    unsigned char arr[2] = {0, 0};
    if ( value == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 2);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2unsignedShortBE(arr, 0);
    }
    return status;
}

int
PersistenceElement::readInt32LE(InputStream &is, long *value) {
    unsigned char arr[4] = {0, 0, 0, 0};
    if ( value == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 4);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2signedIntLE(arr, 0);
    }
    return status;
}

int
PersistenceElement::readInt32BE(InputStream &is, long *value) {
    unsigned char arr[4] = {0, 0, 0, 0};
    if ( value == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 4);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2signedIntBE(arr, 0);
    }
    return status;
}

int
PersistenceElement::readUnsignedInt32LE(InputStream &is, unsigned long *value) {
    unsigned char arr[4] = {0, 0, 0, 0};
    if ( value == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 4);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2unsignedIntLE(arr, 0);
    }
    return status;
}

int
PersistenceElement::readUnsignedInt32BE(InputStream &is, unsigned long *value) {
    unsigned char arr[4] = {0, 0, 0, 0};
    if ( value == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 4);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2unsignedIntBE(arr, 0);
    }
    return status;
}

// Positioning

int
PersistenceElement::seek(InputStream &is, long position) {
    if ( position < 0 ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    FileChannel *channel = channelOf(is);
    if ( channel != NULL ) {
        if ( !channel->isOpen() ) {
            return PERSISTENCE_IO_ERROR;
        }
        try {
            channel->position(position);
        }
#ifndef VSDK_WITHOUT_EXCEPTIONS
        catch ( const IOException & ) {
            return PERSISTENCE_IO_ERROR;
        }
#endif
        return PERSISTENCE_OK;
    }
    ByteArrayInputStream *bytes = byteArrayOf(is);
    if ( bytes != NULL ) {
        if ( position > bytes->*_ByteArrayInputStreamFields::end() ) {
            return PERSISTENCE_IO_ERROR;
        }
        bytes->*_ByteArrayInputStreamFields::position() = ((int)(position));
        return PERSISTENCE_OK;
    }
    return PERSISTENCE_NOT_SEEKABLE;
}

int
PersistenceElement::tell(InputStream &is, long *position) {
    if ( position == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    FileChannel *channel = channelOf(is);
    if ( channel != NULL ) {
        if ( !channel->isOpen() ) {
            return PERSISTENCE_IO_ERROR;
        }
        try {
            *position = channel->position();
        }
#ifndef VSDK_WITHOUT_EXCEPTIONS
        catch ( const IOException & ) {
            return PERSISTENCE_IO_ERROR;
        }
#endif
        return PERSISTENCE_OK;
    }
    ByteArrayInputStream *bytes = byteArrayOf(is);
    if ( bytes != NULL ) {
        *position = bytes->*_ByteArrayInputStreamFields::position();
        return PERSISTENCE_OK;
    }
    return PERSISTENCE_NOT_SEEKABLE;
}

int
PersistenceElement::skipBytes(InputStream &is, long count) {
    if ( count < 0 ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    long here = 0;
    long total = 0;
    if ( tell(is, &here) == PERSISTENCE_OK && length(is, &total) == PERSISTENCE_OK ) {
        // A seekable stream: stop at the end of the data
        const long target = here + count > total ? total : here + count;
        const int status = seek(is, target);
        if ( status != PERSISTENCE_OK ) {
            return status;
        }
        return target < here + count ? PERSISTENCE_END_OF_STREAM : PERSISTENCE_OK;
    }
    if ( !isOpen(is) ) {
        return PERSISTENCE_IO_ERROR;
    }
    long skipped = 0;
    try {
        while ( skipped < count ) {
            const long n = is.skip(count - skipped);
            if ( n <= 0 ) {
                break;
            }
            skipped += n;
        }
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const IOException & ) {
        return PERSISTENCE_IO_ERROR;
    }
#endif
    return skipped < count ? PERSISTENCE_END_OF_STREAM : PERSISTENCE_OK;
}

int
PersistenceElement::length(InputStream &is, long *length) {
    if ( length == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    FileChannel *channel = channelOf(is);
    if ( channel != NULL ) {
        if ( !channel->isOpen() ) {
            return PERSISTENCE_IO_ERROR;
        }
        try {
            *length = channel->size();
        }
#ifndef VSDK_WITHOUT_EXCEPTIONS
        catch ( const IOException & ) {
            return PERSISTENCE_IO_ERROR;
        }
#endif
        return PERSISTENCE_OK;
    }
    ByteArrayInputStream *bytes = byteArrayOf(is);
    if ( bytes != NULL ) {
        *length = bytes->*_ByteArrayInputStreamFields::end();
        return PERSISTENCE_OK;
    }
    return PERSISTENCE_NOT_SEEKABLE;
}

int
PersistenceElement::seekOutput(OutputStream &os, long position) {
    if ( position < 0 ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    FileChannel *channel = channelOf(os);
    if ( channel == NULL ) {
        return PERSISTENCE_NOT_SEEKABLE;
    }
    if ( !channel->isOpen() ) {
        return PERSISTENCE_IO_ERROR;
    }
    try {
        channel->position(position);
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const IOException & ) {
        return PERSISTENCE_IO_ERROR;
    }
#endif
    return PERSISTENCE_OK;
}

int
PersistenceElement::tellOutput(OutputStream &os, long *position) {
    if ( position == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    FileChannel *channel = channelOf(os);
    if ( channel != NULL ) {
        if ( !channel->isOpen() ) {
            return PERSISTENCE_IO_ERROR;
        }
        try {
            *position = channel->position();
        }
#ifndef VSDK_WITHOUT_EXCEPTIONS
        catch ( const IOException & ) {
            return PERSISTENCE_IO_ERROR;
        }
#endif
        return PERSISTENCE_OK;
    }
    if ( os.instanceOf(ByteArrayOutputStream::CLASS) ) {
        *position = ((ByteArrayOutputStream *)(&os))->size();
        return PERSISTENCE_OK;
    }
    return PERSISTENCE_NOT_SEEKABLE;
}

// Byte arrays

int
PersistenceElement::byteArray2signedByte(const unsigned char *arr, int start) {
    return ((int)(((signed char)(arr[start]))));
}

int
PersistenceElement::byteArray2unsignedByte(const unsigned char *arr, int start) {
    return ((int)(arr[start]));
}

long
PersistenceElement::byteArray2unsignedShortLE(const unsigned char *arr, int start) {
    return ((long)(arr[start])) | (((long)(arr[start + 1])) << 8);
}

long
PersistenceElement::byteArray2unsignedShortBE(const unsigned char *arr, int start) {
    return (((long)(arr[start])) << 8) | ((long)(arr[start + 1]));
}

unsigned long
PersistenceElement::byteArray2unsignedIntLE(const unsigned char *arr, int start) {
    return ((unsigned long)(arr[start]))
        | (((unsigned long)(arr[start + 1])) << 8)
        | (((unsigned long)(arr[start + 2])) << 16)
        | (((unsigned long)(arr[start + 3])) << 24);
}

unsigned long
PersistenceElement::byteArray2unsignedIntBE(const unsigned char *arr, int start) {
    return (((unsigned long)(arr[start])) << 24)
        | (((unsigned long)(arr[start + 1])) << 16)
        | (((unsigned long)(arr[start + 2])) << 8)
        | ((unsigned long)(arr[start + 3]));
}

// Two's complement conversion without implementation-defined casts
static long
unsignedToSignedInt(unsigned long bits) {
    if ( bits <= 0x7fffffffUL ) {
        return ((long)(bits));
    }
    return -((long)(0xffffffffUL - bits)) - 1;
}

long
PersistenceElement::byteArray2signedIntLE(const unsigned char *arr, int start) {
    return unsignedToSignedInt(byteArray2unsignedIntLE(arr, start));
}

long
PersistenceElement::byteArray2signedIntBE(const unsigned char *arr, int start) {
    return unsignedToSignedInt(byteArray2unsignedIntBE(arr, start));
}

void
PersistenceElement::signedInt2byteArrayLE(unsigned char *arr, int start, long num) {
    const unsigned long bits = ((unsigned long)(num));
    arr[start] = ((unsigned char)(bits & 0xff));
    arr[start + 1] = ((unsigned char)((bits >> 8) & 0xff));
    arr[start + 2] = ((unsigned char)((bits >> 16) & 0xff));
    arr[start + 3] = ((unsigned char)((bits >> 24) & 0xff));
}

void
PersistenceElement::signedInt2byteArrayBE(unsigned char *arr, int start, long num) {
    const unsigned long bits = ((unsigned long)(num));
    arr[start] = ((unsigned char)((bits >> 24) & 0xff));
    arr[start + 1] = ((unsigned char)((bits >> 16) & 0xff));
    arr[start + 2] = ((unsigned char)((bits >> 8) & 0xff));
    arr[start + 3] = ((unsigned char)(bits & 0xff));
}

void
PersistenceElement::writeUnsignedShortLE(OutputStream &os, long num) {
    unsigned char arr[2];
    arr[0] = ((unsigned char)(num & 0xff));
    arr[1] = ((unsigned char)((num >> 8) & 0xff));
    writeBytes(os, arr, 2);
}

void
PersistenceElement::writeUnsignedShortBE(OutputStream &os, long num) {
    unsigned char arr[2];
    arr[0] = ((unsigned char)((num >> 8) & 0xff));
    arr[1] = ((unsigned char)(num & 0xff));
    writeBytes(os, arr, 2);
}

void
PersistenceElement::writeInt32BE(OutputStream &os, long num) {
    unsigned char arr[4];
    signedInt2byteArrayBE(arr, 0, num);
    writeBytes(os, arr, 4);
}

void
PersistenceElement::writeUnsignedInt32LE(OutputStream &os, unsigned long num) {
    unsigned char arr[4];
    arr[0] = ((unsigned char)(num & 0xff));
    arr[1] = ((unsigned char)((num >> 8) & 0xff));
    arr[2] = ((unsigned char)((num >> 16) & 0xff));
    arr[3] = ((unsigned char)((num >> 24) & 0xff));
    writeBytes(os, arr, 4);
}

void
PersistenceElement::writeUnsignedInt32BE(OutputStream &os, unsigned long num) {
    unsigned char arr[4];
    arr[0] = ((unsigned char)((num >> 24) & 0xff));
    arr[1] = ((unsigned char)((num >> 16) & 0xff));
    arr[2] = ((unsigned char)((num >> 8) & 0xff));
    arr[3] = ((unsigned char)(num & 0xff));
    writeBytes(os, arr, 4);
}
