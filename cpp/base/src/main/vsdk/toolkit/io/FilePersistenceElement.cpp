#include <cerrno>
#include <cstdlib>
#include <cstring>

#include "java/io/ByteArrayInputStream.h"
#include "java/io/ByteArrayOutputStream.h"
#include "java/io/FileInputStream.h"
#include "java/io/FileOutputStream.h"
#include "java/io/IOException.h"
#include "java/lang/System.h"
#include "java/nio/channels/FileChannel.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/common/logging/Logger.h"

int
FilePersistenceElement::signedByte2unsignedInteger(unsigned char value) {
    return static_cast<int>(value);
}

int
FilePersistenceElement::readByteInt(java::InputStream &is) {
    unsigned char byteBuffer1byte[1] = {0};
    readBytes(is, byteBuffer1byte, 1);
    return static_cast<int>(static_cast<signed char>(byteBuffer1byte[0]));
}

int
FilePersistenceElement::readByteUnsignedInt(java::InputStream &is) {
    unsigned char byteBuffer1byte[1] = {0};
    readBytes(is, byteBuffer1byte, 1);
    return signedByte2unsignedInteger(byteBuffer1byte[0]);
}

void
FilePersistenceElement::writeByte(java::OutputStream &os, unsigned char value) {
    writeBytes(os, &value, 1);
}

void
FilePersistenceElement::writeBool(java::OutputStream &os, bool value) {
    writeByte(os, static_cast<unsigned char>(value ? 1 : 0));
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
FilePersistenceElement::readBytes(java::InputStream &is, unsigned char *bytesBuffer, int length) {
    if ( bytesBuffer == nullptr || length < 0 ) {
        Logger::reportMessage("FilePersistenceElement", Logger::ERROR, "readBytes", "invalid buffer");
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
    catch ( const java::IOException & ) {
        Logger::reportMessage("FilePersistenceElement", Logger::ERROR, "readBytes", "read error");
    }

    if ( offset < length ) {
        std::memset(bytesBuffer + offset, 0, static_cast<size_t>(length - offset));
        Logger::reportMessage("FilePersistenceElement", Logger::ERROR, "readBytes", "could not read requested length");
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
FilePersistenceElement::writeBytes(java::OutputStream &os, const unsigned char *bytesBuffer, int length) {
    if ( bytesBuffer == nullptr || length < 0 ) {
        Logger::reportMessage("FilePersistenceElement", Logger::ERROR, "writeBytes", "invalid arguments");
        return;
    }
    if ( length == 0 ) {
        return;
    }
    try {
        os.write(bytesBuffer, 0, length);
    }
    catch ( const java::IOException & ) {
        Logger::reportMessage("FilePersistenceElement", Logger::ERROR, "writeBytes", "write error");
    }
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
FilePersistenceElement::signedShort2byteArrayDirect(
    unsigned char *outArrayToBeExported,
    const int inStartIndexInsideArray,
    const int inNumberToConvert)
{
    unsigned char byteBuffer2byte[2] = {0};
    int i;
    const int length = 2;

    for ( i = 0; i < length; i++ ) {
        byteBuffer2byte[i] = static_cast<unsigned char>((inNumberToConvert & (0xFF << 8 * i)) >> (8 * i));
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
FilePersistenceElement::signedShort2byteArrayInvert(
    unsigned char *outArrayToBeExported,
    int inStartIndexInsideArray,
    int inNumberToConvert)
{
    unsigned char byteBuffer2byte[2] = {0};
    int i;
    const int length = 2;

    for ( i = 0; i < length; i++ ) {
        byteBuffer2byte[length - i - 1] = static_cast<unsigned char>((inNumberToConvert & (0xFF << 8 * i)) >> (8 * i));
    }

    int cnt;
    for ( i = inStartIndexInsideArray, cnt = 0;
          i < (inStartIndexInsideArray + length);
          i++, cnt++ ) {
        outArrayToBeExported[i] = byteBuffer2byte[cnt];
    }
}

int
FilePersistenceElement::byteArray2signedShortDirect(const unsigned char *arr, int start) {
    const int low = arr[start] & 0xff;
    const int high = arr[start + 1] & 0xff;
    return (high << 8 | low);
}

int
FilePersistenceElement::byteArray2signedShortInvert(const unsigned char *arr, int start) {
    const int low = arr[start] & 0xff;
    const int high = arr[start + 1] & 0xff;
    return (low << 8 | high);
}

long
FilePersistenceElement::byteArray2longDirect(const unsigned char *arr, int start) {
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
        accum |= (static_cast<long>(tmp[i] & 0xff)) << shiftBy;
        i++;
    }
    return accum;
}

void
FilePersistenceElement::signedInt2byteArrayDirect(unsigned char *arr, int start, long num) {
    int i;
    const int len = 4;
    unsigned char tmp[len];

    for ( i = 0; i < len; i++ ) {
        tmp[i] = static_cast<unsigned char>((num & (0xFFL << (8 * i))) >> (8 * i));
    }

    int cnt;
    for ( i = start, cnt = 0; i < (start + len); i++, cnt++ ) {
        arr[i] = tmp[cnt];
    }
}

void
FilePersistenceElement::signedInt2byteArrayInvert(unsigned char *arr, int start, long num) {
    int i;
    const int len = 4;
    unsigned char tmp[len];

    for ( i = 0; i < len; i++ ) {
        tmp[len - i - 1] = static_cast<unsigned char>((num & (0xFFL << (8 * i))) >> (8 * i));
    }

    int cnt;
    for ( i = start, cnt = 0; i < (start + len); i++, cnt++ ) {
        arr[i] = tmp[cnt];
    }
}

long
FilePersistenceElement::byteArray2longInvert(const unsigned char *arr, int start) {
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
        accum |= (static_cast<long>(tmp[i] & 0xff)) << shiftBy;
        i++;
    }
    return accum;
}

float
FilePersistenceElement::byteArray2floatDirect(const unsigned char *arr, int start) {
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
        accum |= static_cast<unsigned int>(tmp[i] & 0xff) << shiftBy;
        i++;
    }

    float out = 0.0F;
    std::memcpy(&out, &accum, sizeof(float));
    return out;
}

double
FilePersistenceElement::byteArray2doubleDirect(const unsigned char *arr, int start) {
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
        accum |= static_cast<unsigned long long>(tmp[i] & 0xff) << shiftBy;
        i++;
    }

    double out = 0.0;
    std::memcpy(&out, &accum, sizeof(double));
    return out;
}

float
FilePersistenceElement::byteArray2floatInvert(const unsigned char *arr, int start) {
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
        accum |= static_cast<unsigned int>(tmp[i] & 0xff) << shiftBy;
        i++;
    }

    float out = 0.0F;
    std::memcpy(&out, &accum, sizeof(float));
    return out;
}

double
FilePersistenceElement::byteArray2doubleInvert(const unsigned char *arr, int start) {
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
        accum |= static_cast<unsigned long long>(tmp[i] & 0xff) << shiftBy;
        i++;
    }

    double out = 0.0;
    std::memcpy(&out, &accum, sizeof(double));
    return out;
}

int
FilePersistenceElement::byteArray2signedShortBE(const unsigned char *arr, int start) {
    return byteArray2signedShortInvert(arr, start);
}

void
FilePersistenceElement::signedShort2byteArrayBE(unsigned char *arr, int start, int num) {
    signedShort2byteArrayInvert(arr, start, num);
}

void
FilePersistenceElement::signedShort2byteArrayLE(unsigned char *arr, int start, int num) {
    signedShort2byteArrayDirect(arr, start, num);
}

int
FilePersistenceElement::byteArray2signedShortLE(const unsigned char *arr, int start) {
    return byteArray2signedShortDirect(arr, start);
}

long
FilePersistenceElement::byteArray2longBE(const unsigned char *arr, int start) {
    return byteArray2longInvert(arr, start);
}

long
FilePersistenceElement::byteArray2longLE(const unsigned char *arr, int start) {
    return byteArray2longDirect(arr, start);
}

float
FilePersistenceElement::byteArray2floatBE(const unsigned char *arr, int start) {
    return byteArray2floatInvert(arr, start);
}

void
FilePersistenceElement::float2byteArrayBE(unsigned char *arr, int start, float num) {
    unsigned int bits = 0;
    std::memcpy(&bits, &num, sizeof(unsigned int));
    const long a = static_cast<long>(bits);
    signedInt2byteArrayInvert(arr, start, a);
}

void
FilePersistenceElement::float2byteArrayLE(unsigned char *arr, int start, float num) {
    unsigned int bits = 0;
    std::memcpy(&bits, &num, sizeof(unsigned int));
    const long a = static_cast<long>(bits);
    signedInt2byteArrayDirect(arr, start, a);
}

float
FilePersistenceElement::byteArray2floatLE(const unsigned char *arr, int start) {
    return byteArray2floatDirect(arr, start);
}

double
FilePersistenceElement::byteArray2doubleLE(const unsigned char *arr, int start) {
    return byteArray2doubleDirect(arr, start);
}

double
FilePersistenceElement::byteArray2doubleBE(const unsigned char *arr, int start) {
    return byteArray2doubleInvert(arr, start);
}

int
FilePersistenceElement::readSignedShortLE(java::InputStream &is) {
    unsigned char byteBuffer2byte[2] = {0};
    readBytes(is, byteBuffer2byte, 2);
    return byteArray2signedShortLE(byteBuffer2byte, 0);
}

int
FilePersistenceElement::readSignedShortBE(java::InputStream &is) {
    unsigned char arr[2] = {0, 0};
    readBytes(is, arr, 2);
    return byteArray2signedShortBE(arr, 0);
}

void
FilePersistenceElement::writeSignedShortBE(java::OutputStream &os, int num) {
    unsigned char byteBuffer2byte[2] = {0};
    signedShort2byteArrayBE(byteBuffer2byte, 0, num);
    writeBytes(os, byteBuffer2byte, 2);
}

void
FilePersistenceElement::writeSignedShortLE(java::OutputStream &os, int num) {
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
FilePersistenceElement::readLongLE(java::InputStream &is) {
    unsigned char bytesForLong[4] = {0};
    readBytes(is, bytesForLong, 4);
    return byteArray2longLE(bytesForLong, 0);
}

void
FilePersistenceElement::writeInt32LE(java::OutputStream &os, int num) {
    writeLongLE(os, static_cast<long>(num));
}

void
FilePersistenceElement::writeInt64LE(java::OutputStream &os, long long num) {
    const unsigned long long bits = static_cast<unsigned long long>(num);
    const int low = static_cast<int>(bits & 0xFFFFFFFFULL);
    const int high = static_cast<int>((bits >> 32) & 0xFFFFFFFFULL);
    writeInt32LE(os, low);
    writeInt32LE(os, high);
}

void
FilePersistenceElement::writeDoubleLE(java::OutputStream &os, double num) {
    unsigned long long bits = 0;
    std::memcpy(&bits, &num, sizeof(double));
    writeInt64LE(os, static_cast<long long>(bits));
}

/**
Pending to check. Is this really managing 64 bit long integers?
@param is
@return
*/
long
FilePersistenceElement::readLongBE(java::InputStream &is) {
    unsigned char bytesForLong[4] = {0};
    readBytes(is, bytesForLong, 4);
    return byteArray2longBE(bytesForLong, 0);
}

float
FilePersistenceElement::readFloatLE(java::InputStream &is) {
    unsigned char byteBuffer4byte[4] = {0};
    readBytes(is, byteBuffer4byte, 4);
    return byteArray2floatLE(byteBuffer4byte, 0);
}

double
FilePersistenceElement::readDoubleLE(java::InputStream &is) {
    unsigned char byteBuffer8byte[8] = {0};
    readBytes(is, byteBuffer8byte, 8);
    return byteArray2doubleLE(byteBuffer8byte, 0);
}

double
FilePersistenceElement::readDoubleBE(java::InputStream &is) {
    unsigned char byteBuffer8byte[8] = {0};
    readBytes(is, byteBuffer8byte, 8);
    return byteArray2doubleBE(byteBuffer8byte, 0);
}

float
FilePersistenceElement::readFloatBE(java::InputStream &is) {
    unsigned char byteBuffer4byte[4] = {0};
    readBytes(is, byteBuffer4byte, 4);
    return byteArray2floatBE(byteBuffer4byte, 0);
}

void
FilePersistenceElement::writeFloatBE(java::OutputStream &os, float num) {
    unsigned char byteBuffer4byte[4] = {0};
    float2byteArrayBE(byteBuffer4byte, 0, num);
    writeBytes(os, byteBuffer4byte, 4);
}

void
FilePersistenceElement::writeFloatLE(java::OutputStream &os, float num) {
    unsigned char byteBuffer4byte[4] = {0};
    float2byteArrayLE(byteBuffer4byte, 0, num);
    writeBytes(os, byteBuffer4byte, 4);
}

void
FilePersistenceElement::writeLongBE(java::OutputStream &os, long num) {
    unsigned char bytesForLong[4] = {0};
    signedInt2byteArrayInvert(bytesForLong, 0, num);
    writeBytes(os, bytesForLong, 4);
}

void
FilePersistenceElement::writeLongLE(java::OutputStream &os, long num) {
    unsigned char bytesForLong[4] = {0};
    signedInt2byteArrayDirect(bytesForLong, 0, num);
    writeBytes(os, bytesForLong, 4);
}

char *
FilePersistenceElement::readAsciiFixedSizeString(java::InputStream &is, int size) {
    if ( size <= 0 ) {
        return duplicateCString("");
    }

    char *msg = static_cast<char *>(std::malloc(static_cast<size_t>(size) + 1));
    if ( msg == nullptr ) {
        Logger::reportMessage("FilePersistenceElement", Logger::ERROR, "readAsciiFixedSizeString", "allocation failure");
        return duplicateCString("");
    }
    readBytes(is, reinterpret_cast<unsigned char *>(msg), size);
    msg[size] = '\0';

    unsigned char skip[1] = {0};
    readBytes(is, skip, 1);

    return msg;
}

char *
FilePersistenceElement::readAsciiString(java::InputStream &is) {
    unsigned char character[1] = {0};
    java::ArrayList<unsigned char> bytes(64);

    do {
        readBytes(is, character, 1);
        if ( character[0] != 0x00 ) {
            if ( !bytes.add(character[0]) ) {
                Logger::reportMessage("FilePersistenceElement", Logger::ERROR, "readAsciiString", "allocation failure");
                return duplicateCString("");
            }
        }
    } while ( character[0] != 0x00 );

    const size_t length = static_cast<size_t>(bytes.size());
    char *msg = static_cast<char *>(std::malloc(length + 1));
    if ( msg == nullptr ) {
        Logger::reportMessage("FilePersistenceElement", Logger::ERROR, "readAsciiString", "allocation failure");
        return duplicateCString("");
    }
    for ( long int i = 0; i < bytes.size(); i++ ) {
        msg[i] = static_cast<char>(bytes.get(i));
    }
    msg[length] = '\0';
    return msg;
}

char *
FilePersistenceElement::readUtf8String(java::InputStream &is) {
    // The bytes of the string are its UTF-8 encoding
    return readAsciiString(is);
}

char *
FilePersistenceElement::readUtf8Line(java::InputStream &is) {
    // The bytes of the line are its UTF-8 encoding
    return readAsciiLine(is);
}

char *
FilePersistenceElement::readAsciiLine(java::InputStream &is) {
    java::ArrayList<unsigned char> bytes(64);

    int character = is.read();
    while ( character >= 0 && character != '\n' ) {
        if ( character != '\r' && !bytes.add(static_cast<unsigned char>(character)) ) {
            Logger::reportMessage("FilePersistenceElement", Logger::ERROR, "readAsciiLine", "allocation failure");
            return duplicateCString("");
        }
        character = is.read();
    }

    const size_t length = static_cast<size_t>(bytes.size());
    char *msg = static_cast<char *>(std::malloc(length + 1));
    if ( msg == nullptr ) {
        Logger::reportMessage("FilePersistenceElement", Logger::ERROR, "readAsciiLine", "allocation failure");
        return duplicateCString("");
    }
    for ( long int i = 0; i < bytes.size(); i++ ) {
        msg[i] = static_cast<char>(bytes.get(i));
    }
    msg[length] = '\0';
    return msg;
}

bool
FilePersistenceElement::isInSet(unsigned char key, const unsigned char *set, int setLength) {
    for ( int i = 0; i < setLength; i++ ) {
        if ( key == set[i] ) {
            return true;
        }
    }
    return false;
}

char *
FilePersistenceElement::readAsciiToken(java::InputStream &is, const unsigned char *separators, int separatorsLength) {
    unsigned char character[1] = {0};
    java::ArrayList<unsigned char> bytes(64);

    do {
        readBytes(is, character, 1);
        if ( character[0] == 0x00 ) {
            break;
        }
        if ( !isInSet(character[0], separators, separatorsLength) ) {
            if ( !bytes.add(character[0]) ) {
                Logger::reportMessage("FilePersistenceElement", Logger::ERROR, "readAsciiToken", "allocation failure");
                return duplicateCString("");
            }
        }
    } while ( !isInSet(character[0], separators, separatorsLength) );

    const size_t length = static_cast<size_t>(bytes.size());
    char *msg = static_cast<char *>(std::malloc(length + 1));
    if ( msg == nullptr ) {
        Logger::reportMessage("FilePersistenceElement", Logger::ERROR, "readAsciiToken", "allocation failure");
        return duplicateCString("");
    }
    for ( long int i = 0; i < bytes.size(); i++ ) {
        msg[i] = static_cast<char>(bytes.get(i));
    }
    msg[length] = '\0';
    return msg;
}

void
FilePersistenceElement::writeAsciiString(java::OutputStream &writer, const char *cad) {
    const char *text = cad == nullptr ? "" : cad;
    const int textLength = static_cast<int>(std::strlen(text));
    if ( textLength > 0 ) {
        writeBytes(writer, reinterpret_cast<const unsigned char *>(text), textLength);
    }
    unsigned char end[1] = {'\0'};
    writeBytes(writer, end, 1);
}

void
FilePersistenceElement::writeUtf8String(java::OutputStream &writer, const char *cad) {
    const char *text = cad == nullptr ? "" : cad;
    const int textLength = static_cast<int>(std::strlen(text));
    if ( textLength > 0 ) {
        writeBytes(writer, reinterpret_cast<const unsigned char *>(text), textLength);
    }
    unsigned char end[1] = {'\0'};
    writeBytes(writer, end, 1);
}

void
FilePersistenceElement::writeAsciiLine(java::OutputStream &writer, const char *cad) {
    const char *text = cad == nullptr ? "" : cad;
    const int textLength = static_cast<int>(std::strlen(text));
    if ( textLength > 0 ) {
        writeBytes(writer, reinterpret_cast<const unsigned char *>(text), textLength);
    }
    unsigned char end[1] = {'\n'};
    writeBytes(writer, end, 1);
}

void
FilePersistenceElement::writeUtf8Line(java::OutputStream &writer, const char *cad) {
    const char *text = cad == nullptr ? "" : cad;
    const int textLength = static_cast<int>(std::strlen(text));
    if ( textLength > 0 ) {
        writeBytes(writer, reinterpret_cast<const unsigned char *>(text), textLength);
    }
    unsigned char end[1] = {'\n'};
    writeBytes(writer, end, 1);
}

char *
FilePersistenceElement::duplicateCString(const char *text) {
    const char *source = text == nullptr ? "" : text;
    const size_t length = std::strlen(source);
    char *copy = static_cast<char *>(std::malloc(length + 1));
    if ( copy == nullptr ) {
        return nullptr;
    }
    std::memcpy(copy, source, length + 1);
    return copy;
}


char *
FilePersistenceElement::joinCString3(const char *first, const char *second, const char *third) {
    const char *firstText = first == nullptr ? "" : first;
    const char *secondText = second == nullptr ? "" : second;
    const char *thirdText = third == nullptr ? "" : third;

    const size_t firstLength = std::strlen(firstText);
    const size_t secondLength = std::strlen(secondText);
    const size_t thirdLength = std::strlen(thirdText);
    char *joined = static_cast<char *>(std::malloc(firstLength + secondLength + thirdLength + 1));
    if ( joined == nullptr ) {
        return nullptr;
    }

    std::memcpy(joined, firstText, firstLength);
    std::memcpy(joined + firstLength, secondText, secondLength);
    std::memcpy(joined + firstLength + secondLength, thirdText, thirdLength);
    joined[firstLength + secondLength + thirdLength] = '\0';
    return joined;
}




bool
FilePersistenceElement::containsExistingLibrary(const char *pathList, char pathSeparator, const char *nativeLibname) {
    if ( pathList == nullptr || nativeLibname == nullptr || nativeLibname[0] == '\0' ) {
        return false;
    }

    const char *tokenStart = pathList;
    while ( tokenStart != nullptr ) {
        const char *cursor = tokenStart;
        while ( *cursor != '\0' && *cursor != pathSeparator ) {
            cursor++;
        }

        const size_t tokenLength = static_cast<size_t>(cursor - tokenStart);
        if ( tokenLength > 0 ) {
            char *token = static_cast<char *>(std::malloc(tokenLength + 1));
            if ( token != nullptr ) {
                std::memcpy(token, tokenStart, tokenLength);
                token[tokenLength] = '\0';

                char *fullPath = joinCString3(token, "/", nativeLibname);
                if ( fullPath != nullptr ) {
                    java::File candidate(fullPath);
                    if ( candidate.exists() && candidate.canRead() && candidate.isFile() ) {
                        std::free(fullPath);
                        std::free(token);
                        return true;
                    }
                    std::free(fullPath);
                }
                std::free(token);
            }
        }

        if ( *cursor == '\0' ) {
            break;
        }
        tokenStart = cursor + 1;
    }

    return false;
}

bool
FilePersistenceElement::verifyLibrary(const char *libname) {
    if ( libname == nullptr || libname[0] == '\0' ) {
        return false;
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
    if ( nativeLibname == nullptr ) {
        return false;
    }

    const char *paths = std::getenv("JAVA_LIBRARY_PATH");
    if ( paths == nullptr || paths[0] == '\0' ) {
        paths = std::getenv("LD_LIBRARY_PATH");
    }

    bool exists = false;
    if ( paths != nullptr && paths[0] != '\0' ) {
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
            if ( candidate != nullptr ) {
                java::File file(candidate);
                if ( file.exists() && file.canRead() && file.isFile() ) {
                    exists = true;
                    std::free(candidate);
                    break;
                }
                std::free(candidate);
            }
        }
    }
#endif

    std::free(nativeLibname);
    return exists;
}

bool
FilePersistenceElement::checkDirectory(const char *dirName) {
    if ( dirName == nullptr || dirName[0] == '\0' ) {
        java::System::err.print("Directory name is empty.\n");
        return false;
    }

    java::File directory(dirName);
    if ( directory.exists() && !directory.isDirectory() ) {
        java::System::err.printf(
            "Directory %s can not be created, because a file with that name already exists (not overwriten).\n",
            dirName);
        return false;
    }

    if ( !directory.exists() ) {
        if ( !directory.mkdirs() ) {
            java::System::err.printf(
                "Directory %s can not be created, check permisions and available free disk space.\n",
                dirName);
            return false;
        }
    }

    if ( !directory.canRead() || !directory.canWrite() ) {
        java::System::err.printf(
            "Directory %s is not accessible for read/write operations.\n",
            dirName);
        return false;
    }

    return true;
}

/**
Given a filename, this method extract its extension and return it.
\todo : This method will fail when directory path or filename contains
more than one dot.  Needs to be fixed.
@param fd
@return file extension
*/
char *
FilePersistenceElement::extractExtensionFromFile(const java::File &fd) {
    java::String javaFilename = fd.getName();
    const char *raw = javaFilename.c_str();
    if ( raw == nullptr || raw[0] == '\0' ) {
        javaFilename.dispose();
        return duplicateCString("");
    }

    const char *extension = raw;
    const char *cursor = raw;
    while ( true ) {
        const char *dot = std::strchr(cursor, '.');
        if ( dot == nullptr ) {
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

namespace {

// Access to the protected fields of `java::ByteArrayInputStream` (the index
// of the next byte and the end of the data), which Java gives to subclasses.
class ByteArrayInputStreamFields : public java::ByteArrayInputStream {
  public:
    static int java::ByteArrayInputStream::*position() { return &ByteArrayInputStreamFields::pos; }
    static int java::ByteArrayInputStream::*end() { return &ByteArrayInputStreamFields::count; }
};

// The channel of a file stream, or nullptr for other streams
java::FileChannel *
channelOf(java::InputStream &is) {
    java::FileInputStream *file = dynamic_cast<java::FileInputStream *>(&is);
    return file != nullptr ? file->getChannel() : nullptr;
}

java::FileChannel *
channelOf(java::OutputStream &os) {
    java::FileOutputStream *file = dynamic_cast<java::FileOutputStream *>(&os);
    return file != nullptr ? file->getChannel() : nullptr;
}

// False for a file stream whose file could not be opened
bool
isOpen(java::InputStream &is) {
    java::FileInputStream *file = dynamic_cast<java::FileInputStream *>(&is);
    return file == nullptr || file->getFD().valid();
}

bool
isOpen(java::OutputStream &os) {
    java::FileOutputStream *file = dynamic_cast<java::FileOutputStream *>(&os);
    return file == nullptr || file->getFD().valid();
}

}

int
FilePersistenceElement::readBytesChecked(java::InputStream &is, unsigned char *bytesBuffer, int length,
                                     int *bytesRead) {
    if ( bytesRead != nullptr ) {
        *bytesRead = 0;
    }
    if ( bytesBuffer == nullptr || length < 0 ) {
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
    catch ( const java::IOException & ) {
        status = PERSISTENCE_IO_ERROR;
    }
    if ( bytesRead != nullptr ) {
        *bytesRead = offset;
    }
    return status;
}

int
FilePersistenceElement::readAsciiLineChecked(java::InputStream &is, java::String *line) {
    if ( line == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    java::String text;
    unsigned char character[1] = {0};
    bool anyByte = false;
    while ( true ) {
        const int status = readBytesChecked(is, character, 1);
        if ( status != PERSISTENCE_OK ) {
            if ( status == PERSISTENCE_END_OF_STREAM && anyByte ) {
                break;
            }
            return status;
        }
        anyByte = true;
        if ( character[0] == '\n' ) {
            break;
        }
        if ( character[0] != '\r' && character[0] != 0x00 ) {
            text += static_cast<char>(character[0]);
        }
    }
    *line = text;
    return PERSISTENCE_OK;
}

int
FilePersistenceElement::writeBytesChecked(java::OutputStream &os, const unsigned char *bytesBuffer, int length) {
    if ( bytesBuffer == nullptr || length < 0 ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    if ( !isOpen(os) ) {
        return PERSISTENCE_IO_ERROR;
    }
    try {
        os.write(bytesBuffer, 0, length);
    }
    catch ( const java::IOException & ) {
        return PERSISTENCE_IO_ERROR;
    }
    return PERSISTENCE_OK;
}

int
FilePersistenceElement::flushChecked(java::OutputStream &os) {
    if ( !isOpen(os) ) {
        return PERSISTENCE_IO_ERROR;
    }
    try {
        os.flush();
    }
    catch ( const java::IOException & ) {
        return PERSISTENCE_IO_ERROR;
    }
    return PERSISTENCE_OK;
}

int
FilePersistenceElement::closeChecked(java::OutputStream &os) {
    if ( !isOpen(os) ) {
        return PERSISTENCE_IO_ERROR;
    }
    try {
        os.close();
    }
    catch ( const java::IOException & ) {
        return PERSISTENCE_IO_ERROR;
    }
    return PERSISTENCE_OK;
}

int
FilePersistenceElement::readInt8(java::InputStream &is, int *value) {
    unsigned char arr[1] = {0};
    if ( value == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 1);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2signedByte(arr, 0);
    }
    return status;
}

int
FilePersistenceElement::readUnsignedInt8(java::InputStream &is, int *value) {
    unsigned char arr[1] = {0};
    if ( value == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 1);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2unsignedByte(arr, 0);
    }
    return status;
}

int
FilePersistenceElement::readInt16LE(java::InputStream &is, int *value) {
    unsigned char arr[2] = {0, 0};
    if ( value == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 2);
    if ( status == PERSISTENCE_OK ) {
        *value = static_cast<int>(static_cast<short>(byteArray2unsignedShortLE(arr, 0)));
    }
    return status;
}

int
FilePersistenceElement::readInt16BE(java::InputStream &is, int *value) {
    unsigned char arr[2] = {0, 0};
    if ( value == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 2);
    if ( status == PERSISTENCE_OK ) {
        *value = static_cast<int>(static_cast<short>(byteArray2unsignedShortBE(arr, 0)));
    }
    return status;
}

int
FilePersistenceElement::readUnsignedInt16LE(java::InputStream &is, int *value) {
    unsigned char arr[2] = {0, 0};
    if ( value == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 2);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2unsignedShortLE(arr, 0);
    }
    return status;
}

int
FilePersistenceElement::readUnsignedInt16BE(java::InputStream &is, int *value) {
    unsigned char arr[2] = {0, 0};
    if ( value == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 2);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2unsignedShortBE(arr, 0);
    }
    return status;
}

int
FilePersistenceElement::readInt32LE(java::InputStream &is, int *value) {
    unsigned char arr[4] = {0, 0, 0, 0};
    if ( value == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 4);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2signedIntLE(arr, 0);
    }
    return status;
}

int
FilePersistenceElement::readInt32BE(java::InputStream &is, int *value) {
    unsigned char arr[4] = {0, 0, 0, 0};
    if ( value == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 4);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2signedIntBE(arr, 0);
    }
    return status;
}

int
FilePersistenceElement::readUnsignedInt32LE(java::InputStream &is, unsigned int *value) {
    unsigned char arr[4] = {0, 0, 0, 0};
    if ( value == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 4);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2unsignedIntLE(arr, 0);
    }
    return status;
}

int
FilePersistenceElement::readUnsignedInt32BE(java::InputStream &is, unsigned int *value) {
    unsigned char arr[4] = {0, 0, 0, 0};
    if ( value == nullptr ) {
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
FilePersistenceElement::seek(java::InputStream &is, long position) {
    if ( position < 0 ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    java::FileChannel *channel = channelOf(is);
    if ( channel != nullptr ) {
        if ( !channel->isOpen() ) {
            return PERSISTENCE_IO_ERROR;
        }
        try {
            channel->position(position);
        }
        catch ( const java::IOException & ) {
            return PERSISTENCE_IO_ERROR;
        }
        return PERSISTENCE_OK;
    }
    java::ByteArrayInputStream *bytes = dynamic_cast<java::ByteArrayInputStream *>(&is);
    if ( bytes != nullptr ) {
        if ( position > bytes->*ByteArrayInputStreamFields::end() ) {
            return PERSISTENCE_IO_ERROR;
        }
        bytes->*ByteArrayInputStreamFields::position() = static_cast<int>(position);
        return PERSISTENCE_OK;
    }
    return PERSISTENCE_NOT_SEEKABLE;
}

int
FilePersistenceElement::tell(java::InputStream &is, long *position) {
    if ( position == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    java::FileChannel *channel = channelOf(is);
    if ( channel != nullptr ) {
        if ( !channel->isOpen() ) {
            return PERSISTENCE_IO_ERROR;
        }
        try {
            *position = channel->position();
        }
        catch ( const java::IOException & ) {
            return PERSISTENCE_IO_ERROR;
        }
        return PERSISTENCE_OK;
    }
    java::ByteArrayInputStream *bytes = dynamic_cast<java::ByteArrayInputStream *>(&is);
    if ( bytes != nullptr ) {
        *position = bytes->*ByteArrayInputStreamFields::position();
        return PERSISTENCE_OK;
    }
    return PERSISTENCE_NOT_SEEKABLE;
}

int
FilePersistenceElement::skipBytes(java::InputStream &is, long count) {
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
    catch ( const java::IOException & ) {
        return PERSISTENCE_IO_ERROR;
    }
    return skipped < count ? PERSISTENCE_END_OF_STREAM : PERSISTENCE_OK;
}

int
FilePersistenceElement::length(java::InputStream &is, long *length) {
    if ( length == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    java::FileChannel *channel = channelOf(is);
    if ( channel != nullptr ) {
        if ( !channel->isOpen() ) {
            return PERSISTENCE_IO_ERROR;
        }
        try {
            *length = channel->size();
        }
        catch ( const java::IOException & ) {
            return PERSISTENCE_IO_ERROR;
        }
        return PERSISTENCE_OK;
    }
    java::ByteArrayInputStream *bytes = dynamic_cast<java::ByteArrayInputStream *>(&is);
    if ( bytes != nullptr ) {
        *length = bytes->*ByteArrayInputStreamFields::end();
        return PERSISTENCE_OK;
    }
    return PERSISTENCE_NOT_SEEKABLE;
}

int
FilePersistenceElement::seekOutput(java::OutputStream &os, long position) {
    if ( position < 0 ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    java::FileChannel *channel = channelOf(os);
    if ( channel == nullptr ) {
        return PERSISTENCE_NOT_SEEKABLE;
    }
    if ( !channel->isOpen() ) {
        return PERSISTENCE_IO_ERROR;
    }
    try {
        channel->position(position);
    }
    catch ( const java::IOException & ) {
        return PERSISTENCE_IO_ERROR;
    }
    return PERSISTENCE_OK;
}

int
FilePersistenceElement::tellOutput(java::OutputStream &os, long *position) {
    if ( position == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    java::FileChannel *channel = channelOf(os);
    if ( channel != nullptr ) {
        if ( !channel->isOpen() ) {
            return PERSISTENCE_IO_ERROR;
        }
        try {
            *position = channel->position();
        }
        catch ( const java::IOException & ) {
            return PERSISTENCE_IO_ERROR;
        }
        return PERSISTENCE_OK;
    }
    java::ByteArrayOutputStream *bytes = dynamic_cast<java::ByteArrayOutputStream *>(&os);
    if ( bytes != nullptr ) {
        *position = bytes->size();
        return PERSISTENCE_OK;
    }
    return PERSISTENCE_NOT_SEEKABLE;
}

// Byte arrays

int
FilePersistenceElement::byteArray2signedByte(const unsigned char *arr, int start) {
    return static_cast<int>(static_cast<signed char>(arr[start]));
}

int
FilePersistenceElement::byteArray2unsignedByte(const unsigned char *arr, int start) {
    return static_cast<int>(arr[start]);
}

int
FilePersistenceElement::byteArray2unsignedShortLE(const unsigned char *arr, int start) {
    return static_cast<int>(arr[start]) | (static_cast<int>(arr[start + 1]) << 8);
}

int
FilePersistenceElement::byteArray2unsignedShortBE(const unsigned char *arr, int start) {
    return (static_cast<int>(arr[start]) << 8) | static_cast<int>(arr[start + 1]);
}

unsigned int
FilePersistenceElement::byteArray2unsignedIntLE(const unsigned char *arr, int start) {
    return static_cast<unsigned int>(arr[start])
        | (static_cast<unsigned int>(arr[start + 1]) << 8)
        | (static_cast<unsigned int>(arr[start + 2]) << 16)
        | (static_cast<unsigned int>(arr[start + 3]) << 24);
}

unsigned int
FilePersistenceElement::byteArray2unsignedIntBE(const unsigned char *arr, int start) {
    return (static_cast<unsigned int>(arr[start]) << 24)
        | (static_cast<unsigned int>(arr[start + 1]) << 16)
        | (static_cast<unsigned int>(arr[start + 2]) << 8)
        | static_cast<unsigned int>(arr[start + 3]);
}

// Two's complement conversion without implementation-defined casts
static int
unsignedToSignedInt(unsigned int bits) {
    if ( bits <= 0x7fffffffU ) {
        return static_cast<int>(bits);
    }
    return -static_cast<int>(~bits) - 1;
}

int
FilePersistenceElement::byteArray2signedIntLE(const unsigned char *arr, int start) {
    return unsignedToSignedInt(byteArray2unsignedIntLE(arr, start));
}

int
FilePersistenceElement::byteArray2signedIntBE(const unsigned char *arr, int start) {
    return unsignedToSignedInt(byteArray2unsignedIntBE(arr, start));
}

void
FilePersistenceElement::signedInt2byteArrayLE(unsigned char *arr, int start, int num) {
    const unsigned int bits = static_cast<unsigned int>(num);
    arr[start] = static_cast<unsigned char>(bits & 0xff);
    arr[start + 1] = static_cast<unsigned char>((bits >> 8) & 0xff);
    arr[start + 2] = static_cast<unsigned char>((bits >> 16) & 0xff);
    arr[start + 3] = static_cast<unsigned char>((bits >> 24) & 0xff);
}

void
FilePersistenceElement::signedInt2byteArrayBE(unsigned char *arr, int start, int num) {
    const unsigned int bits = static_cast<unsigned int>(num);
    arr[start] = static_cast<unsigned char>((bits >> 24) & 0xff);
    arr[start + 1] = static_cast<unsigned char>((bits >> 16) & 0xff);
    arr[start + 2] = static_cast<unsigned char>((bits >> 8) & 0xff);
    arr[start + 3] = static_cast<unsigned char>(bits & 0xff);
}

void
FilePersistenceElement::writeUnsignedShortLE(java::OutputStream &os, int num) {
    unsigned char arr[2];
    arr[0] = static_cast<unsigned char>(num & 0xff);
    arr[1] = static_cast<unsigned char>((num >> 8) & 0xff);
    writeBytes(os, arr, 2);
}

void
FilePersistenceElement::writeUnsignedShortBE(java::OutputStream &os, int num) {
    unsigned char arr[2];
    arr[0] = static_cast<unsigned char>((num >> 8) & 0xff);
    arr[1] = static_cast<unsigned char>(num & 0xff);
    writeBytes(os, arr, 2);
}

void
FilePersistenceElement::writeInt32BE(java::OutputStream &os, int num) {
    unsigned char arr[4];
    signedInt2byteArrayBE(arr, 0, num);
    writeBytes(os, arr, 4);
}

void
FilePersistenceElement::writeUnsignedInt32LE(java::OutputStream &os, unsigned int num) {
    unsigned char arr[4];
    arr[0] = static_cast<unsigned char>(num & 0xff);
    arr[1] = static_cast<unsigned char>((num >> 8) & 0xff);
    arr[2] = static_cast<unsigned char>((num >> 16) & 0xff);
    arr[3] = static_cast<unsigned char>((num >> 24) & 0xff);
    writeBytes(os, arr, 4);
}

void
FilePersistenceElement::writeUnsignedInt32BE(java::OutputStream &os, unsigned int num) {
    unsigned char arr[4];
    arr[0] = static_cast<unsigned char>((num >> 24) & 0xff);
    arr[1] = static_cast<unsigned char>((num >> 16) & 0xff);
    arr[2] = static_cast<unsigned char>((num >> 8) & 0xff);
    arr[3] = static_cast<unsigned char>(num & 0xff);
    writeBytes(os, arr, 4);
}

// Instance channel

FilePersistenceElement::FilePersistenceElement():
    channelInput(nullptr), channelOutput(nullptr), ownsStreams(false), channelPosition(0)
{
}

FilePersistenceElement::FilePersistenceElement(java::InputStream *input):
    channelInput(input), channelOutput(nullptr), ownsStreams(false), channelPosition(0)
{
    long here = 0;
    if ( input != nullptr && tell(*input, &here) == PERSISTENCE_OK ) {
        channelPosition = here;
    }
}

FilePersistenceElement::FilePersistenceElement(java::OutputStream *output):
    channelInput(nullptr), channelOutput(output), ownsStreams(false), channelPosition(0)
{
    long here = 0;
    if ( output != nullptr && tellOutput(*output, &here) == PERSISTENCE_OK ) {
        channelPosition = here;
    }
}

FilePersistenceElement::~FilePersistenceElement()
{
    FilePersistenceElement::close();
}

FilePersistenceElement *
FilePersistenceElement::open(const char *fileName, OpenMode mode)
{
    if ( fileName == nullptr ) {
        return nullptr;
    }
    FilePersistenceElement *element = nullptr;
    if ( mode == OPEN_WRITE ) {
        java::FileOutputStream *stream = new java::FileOutputStream(fileName);
        if ( !stream->getFD().valid() ) {
            delete stream;
            return nullptr;
        }
        element = new FilePersistenceElement(stream);
    }
    else {
        java::FileInputStream *stream = new java::FileInputStream(fileName);
        if ( !stream->getFD().valid() ) {
            delete stream;
            return nullptr;
        }
        element = new FilePersistenceElement(stream);
    }
    element->ownsStreams = true;
    return element;
}

FilePersistenceElement *
FilePersistenceElement::ofBytes(const unsigned char *data, int length)
{
    FilePersistenceElement *element = new FilePersistenceElement(new java::ByteArrayInputStream(data, length));
    element->ownsStreams = true;
    return element;
}

bool
FilePersistenceElement::isSeekable()
{
    long here = 0;
    if ( channelInput != nullptr ) {
        return length(*channelInput, &here) == PERSISTENCE_OK;
    }
    return channelOutput != nullptr && channelOf(*channelOutput) != nullptr;
}

int
FilePersistenceElement::position(long *offset)
{
    if ( offset == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    *offset = channelPosition;
    return PERSISTENCE_OK;
}

int
FilePersistenceElement::seek(long offset)
{
    if ( offset < 0 ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    int status = PERSISTENCE_IO_ERROR;
    if ( channelInput != nullptr ) {
        long total = 0;
        if ( length(*channelInput, &total) == PERSISTENCE_OK && offset > total ) {
            return PERSISTENCE_END_OF_STREAM;
        }
        status = seek(*channelInput, offset);
    }
    else if ( channelOutput != nullptr ) {
        status = seekOutput(*channelOutput, offset);
    }
    if ( status == PERSISTENCE_OK ) {
        channelPosition = offset;
    }
    return status;
}

int
FilePersistenceElement::skip(long count)
{
    if ( count < 0 ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    if ( channelInput == nullptr ) {
        return PERSISTENCE_IO_ERROR;
    }
    long total = 0;
    if ( length(*channelInput, &total) == PERSISTENCE_OK ) {
        if ( channelPosition + count > total ) {
            seek(total);
            return PERSISTENCE_END_OF_STREAM;
        }
        return seek(channelPosition + count);
    }
    long skipped = 0;
    while ( skipped < count ) {
        long done = channelInput->skip(count - skipped);
        if ( done <= 0 ) {
            if ( channelInput->read() < 0 ) {
                break;
            }
            done = 1;
        }
        skipped += done;
    }
    channelPosition += skipped;
    return skipped < count ? PERSISTENCE_END_OF_STREAM : PERSISTENCE_OK;
}

int
FilePersistenceElement::length(long *size)
{
    if ( size == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    *size = -1;
    if ( channelInput != nullptr ) {
        if ( length(*channelInput, size) != PERSISTENCE_OK ) {
            *size = -1;
        }
        return PERSISTENCE_OK;
    }
    java::FileChannel *channel = channelOutput == nullptr ? nullptr : channelOf(*channelOutput);
    if ( channel != nullptr && channel->isOpen() ) {
        try {
            *size = channel->size();
        }
        catch ( const java::IOException & ) {
            return PERSISTENCE_IO_ERROR;
        }
    }
    return PERSISTENCE_OK;
}

int
FilePersistenceElement::readFully(unsigned char *buffer, int count)
{
    if ( channelInput == nullptr ) {
        return PERSISTENCE_IO_ERROR;
    }
    int done = 0;
    const int status = readBytesChecked(*channelInput, buffer, count, &done);
    channelPosition += done;
    return status;
}

int
FilePersistenceElement::readByteOrEnd()
{
    if ( channelInput == nullptr ) {
        return -1;
    }
    const int value = channelInput->read();
    if ( value >= 0 ) {
        channelPosition++;
    }
    return value;
}

int
FilePersistenceElement::writeFully(const unsigned char *buffer, int count)
{
    if ( channelOutput == nullptr ) {
        return PERSISTENCE_IO_ERROR;
    }
    const int status = writeBytesChecked(*channelOutput, buffer, count);
    if ( status == PERSISTENCE_OK ) {
        channelPosition += count;
    }
    return status;
}

void
FilePersistenceElement::reverseScalar(unsigned char *arr, int size)
{
    int i;
    for ( i = 0; i < size / 2; i++ ) {
        const unsigned char swap = arr[i];
        arr[i] = arr[size - 1 - i];
        arr[size - 1 - i] = swap;
    }
}

void
FilePersistenceElement::double2byteArrayLE(unsigned char *arr, int start, double num)
{
    unsigned long long bits = 0;
    std::memcpy(&bits, &num, sizeof(double));
    int i;
    for ( i = 0; i < 8; i++ ) {
        arr[start + i] = static_cast<unsigned char>((bits >> (8 * i)) & 0xff);
    }
}

int
FilePersistenceElement::readInt8(int *value)
{
    if ( value == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 1);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2signedByte(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readUInt8(int *value)
{
    if ( value == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 1);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2unsignedByte(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readInt16LE(int *value)
{
    if ( value == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 2);
    if ( status == PERSISTENCE_OK ) {
        // As Java, `(short)`: the helper does not extend the sign
        *value = static_cast<short>(byteArray2signedShortLE(scalar, 0));
    }
    return status;
}

int
FilePersistenceElement::readInt16BE(int *value)
{
    if ( value == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 2);
    if ( status == PERSISTENCE_OK ) {
        // As Java, `(short)`: the helper does not extend the sign
        *value = static_cast<short>(byteArray2signedShortBE(scalar, 0));
    }
    return status;
}

int
FilePersistenceElement::readUInt16LE(int *value)
{
    if ( value == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 2);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2unsignedShortLE(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readUInt16BE(int *value)
{
    if ( value == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 2);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2unsignedShortBE(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readInt32LE(int *value)
{
    if ( value == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 4);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2signedIntLE(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readInt32BE(int *value)
{
    if ( value == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 4);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2signedIntBE(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readUInt32LE(unsigned int *value)
{
    if ( value == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 4);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2unsignedIntLE(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readUInt32BE(unsigned int *value)
{
    if ( value == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 4);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2unsignedIntBE(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readInt64LE(long long *value)
{
    if ( value == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 8);
    if ( status == PERSISTENCE_OK ) {
        const unsigned long long low = byteArray2unsignedIntLE(scalar, 0);
        const unsigned long long high = byteArray2unsignedIntLE(scalar, 4);
        *value = static_cast<long long>((high << 32) | low);
    }
    return status;
}

int
FilePersistenceElement::readInt64BE(long long *value)
{
    if ( value == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 8);
    if ( status == PERSISTENCE_OK ) {
        const unsigned long long high = byteArray2unsignedIntBE(scalar, 0);
        const unsigned long long low = byteArray2unsignedIntBE(scalar, 4);
        *value = static_cast<long long>((high << 32) | low);
    }
    return status;
}

int
FilePersistenceElement::readFloat32LE(float *value)
{
    if ( value == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 4);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2floatLE(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readFloat32BE(float *value)
{
    if ( value == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 4);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2floatBE(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readFloat64LE(double *value)
{
    if ( value == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 8);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2doubleLE(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readFloat64BE(double *value)
{
    if ( value == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 8);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2doubleBE(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readBoolean(bool *value)
{
    if ( value == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 1);
    if ( status == PERSISTENCE_OK ) {
        *value = scalar[0] != 0;
    }
    return status;
}

int
FilePersistenceElement::readBytes(unsigned char *buffer, int offset, int count)
{
    if ( buffer == nullptr || offset < 0 || count < 0 ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    return readFully(buffer + offset, count);
}

int
FilePersistenceElement::readFixedSizeAsciiString(int size, java::String *text)
{
    if ( text == nullptr || size < 0 ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    char *bytes = static_cast<char *>(std::malloc(static_cast<size_t>(size) + 1));
    if ( bytes == nullptr ) {
        return PERSISTENCE_IO_ERROR;
    }
    const int status = readFully(reinterpret_cast<unsigned char *>(bytes), size);
    bytes[size] = '\0';
    if ( status == PERSISTENCE_OK ) {
        *text = bytes;
    }
    std::free(bytes);
    return status;
}

int
FilePersistenceElement::readDelimited(const unsigned char *separators, int separatorsLength, bool untilEnd,
                                      java::String *text)
{
    if ( text == nullptr || separators == nullptr || separatorsLength < 0 ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    java::ArrayList<unsigned char> bytes(64);
    int value = readByteOrEnd();
    const bool empty = value < 0;
    while ( value >= 0 && !isInSet(static_cast<unsigned char>(value), separators, separatorsLength) ) {
        if ( value != '\r' || separators[0] != '\n' ) {
            if ( !bytes.add(static_cast<unsigned char>(value)) ) {
                return PERSISTENCE_IO_ERROR;
            }
        }
        value = readByteOrEnd();
    }
    if ( value < 0 && (!untilEnd || empty) ) {
        return PERSISTENCE_END_OF_STREAM;
    }
    const size_t count = static_cast<size_t>(bytes.size());
    char *msg = static_cast<char *>(std::malloc(count + 1));
    if ( msg == nullptr ) {
        return PERSISTENCE_IO_ERROR;
    }
    for ( long int i = 0; i < bytes.size(); i++ ) {
        msg[i] = static_cast<char>(bytes.get(i));
    }
    msg[count] = '\0';
    *text = msg;
    std::free(msg);
    return PERSISTENCE_OK;
}

int
FilePersistenceElement::readAsciiString(java::String *text)
{
    const unsigned char terminator[1] = {0x00};
    return readDelimited(terminator, 1, false, text);
}

int
FilePersistenceElement::readUtf8String(java::String *text)
{
    return readAsciiString(text);
}

int
FilePersistenceElement::readAsciiLine(java::String *text)
{
    const unsigned char terminator[1] = {'\n'};
    return readDelimited(terminator, 1, true, text);
}

int
FilePersistenceElement::readUtf8Line(java::String *text)
{
    return readAsciiLine(text);
}

int
FilePersistenceElement::readAsciiToken(const unsigned char *separators, int separatorsLength, java::String *text)
{
    return readDelimited(separators, separatorsLength, true, text);
}

int
FilePersistenceElement::writeInt8(int value)
{
    scalar[0] = static_cast<unsigned char>(value & 0xff);
    return writeFully(scalar, 1);
}

int
FilePersistenceElement::writeInt16LE(int value)
{
    signedShort2byteArrayLE(scalar, 0, value);
    return writeFully(scalar, 2);
}

int
FilePersistenceElement::writeInt16BE(int value)
{
    signedShort2byteArrayBE(scalar, 0, value);
    return writeFully(scalar, 2);
}

int
FilePersistenceElement::writeInt32LE(int value)
{
    signedInt2byteArrayLE(scalar, 0, value);
    return writeFully(scalar, 4);
}

int
FilePersistenceElement::writeInt32BE(int value)
{
    signedInt2byteArrayBE(scalar, 0, value);
    return writeFully(scalar, 4);
}

int
FilePersistenceElement::writeInt64LE(long long value)
{
    const unsigned long long bits = static_cast<unsigned long long>(value);
    signedInt2byteArrayLE(scalar, 0, static_cast<int>(bits & 0xFFFFFFFFULL));
    signedInt2byteArrayLE(scalar, 4, static_cast<int>((bits >> 32) & 0xFFFFFFFFULL));
    return writeFully(scalar, 8);
}

int
FilePersistenceElement::writeInt64BE(long long value)
{
    const unsigned long long bits = static_cast<unsigned long long>(value);
    signedInt2byteArrayBE(scalar, 0, static_cast<int>((bits >> 32) & 0xFFFFFFFFULL));
    signedInt2byteArrayBE(scalar, 4, static_cast<int>(bits & 0xFFFFFFFFULL));
    return writeFully(scalar, 8);
}

int
FilePersistenceElement::writeFloat32LE(float value)
{
    float2byteArrayLE(scalar, 0, value);
    return writeFully(scalar, 4);
}

int
FilePersistenceElement::writeFloat32BE(float value)
{
    float2byteArrayBE(scalar, 0, value);
    return writeFully(scalar, 4);
}

int
FilePersistenceElement::writeFloat64LE(double value)
{
    double2byteArrayLE(scalar, 0, value);
    return writeFully(scalar, 8);
}

int
FilePersistenceElement::writeFloat64BE(double value)
{
    double2byteArrayLE(scalar, 0, value);
    reverseScalar(scalar, 8);
    return writeFully(scalar, 8);
}

int
FilePersistenceElement::writeBoolean(bool value)
{
    scalar[0] = value ? 1 : 0;
    return writeFully(scalar, 1);
}

int
FilePersistenceElement::writeBytes(const unsigned char *buffer, int offset, int count)
{
    if ( buffer == nullptr || offset < 0 || count < 0 ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    return writeFully(buffer + offset, count);
}

int
FilePersistenceElement::writeText(const char *text, unsigned char terminator)
{
    const int count = text == nullptr ? 0 : static_cast<int>(std::strlen(text));
    int status = writeFully(reinterpret_cast<const unsigned char *>(text == nullptr ? "" : text), count);
    if ( status == PERSISTENCE_OK ) {
        scalar[0] = terminator;
        status = writeFully(scalar, 1);
    }
    return status;
}

int
FilePersistenceElement::writeAsciiString(const char *text)
{
    return writeText(text, 0x00);
}

int
FilePersistenceElement::writeUtf8String(const char *text)
{
    return writeText(text, 0x00);
}

int
FilePersistenceElement::writeAsciiLine(const char *text)
{
    return writeText(text, '\n');
}

int
FilePersistenceElement::writeUtf8Line(const char *text)
{
    return writeText(text, '\n');
}

int
FilePersistenceElement::flush()
{
    return channelOutput == nullptr ? PERSISTENCE_OK : flushChecked(*channelOutput);
}

int
FilePersistenceElement::close()
{
    int status = PERSISTENCE_OK;
    if ( channelInput != nullptr ) {
        channelInput->close();
        if ( ownsStreams ) {
            delete channelInput;
        }
    }
    if ( channelOutput != nullptr ) {
        status = closeChecked(*channelOutput);
        if ( ownsStreams ) {
            delete channelOutput;
        }
    }
    channelInput = nullptr;
    channelOutput = nullptr;
    ownsStreams = false;
    return status;
}
