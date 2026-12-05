import { InputStream } from "../../../java/io/InputStream.js";
import { OutputStream } from "../../../java/io/OutputStream.js";
import { ByteArrayInputStream } from "../../../java/io/ByteArrayInputStream.js";
import { ByteArrayOutputStream } from "../../../java/io/ByteArrayOutputStream.js";
import type { FileDescriptor } from "../../../java/io/FileDescriptor.js";
import { IOException } from "../../../java/io/IOException.js";
import type { FileChannel } from "../../../java/nio/channels/FileChannel.js";
import { Float } from "../../../java/lang/Float.js";
import { Double } from "../../../java/lang/Double.js";
import { VSDK } from "../common/VSDK.js";
import { Logger } from "../common/logging/Logger.js";
import { EOFException } from "../../../java/io/EOFException.js";
import { IllegalArgumentException } from "../../../java/lang/IllegalArgumentException.js";
import { PersistenceStatus } from "./PersistenceStatus.js";

/**
The streams over a file (`FileInputStream` and `FileOutputStream`), which live
in `@vitral/fs`: they are told apart by their `getFD` and `getChannel`.
*/
interface FileStream {
    getFD(): FileDescriptor;
    getChannel(): FileChannel;
}

function fileStreamOf(stream: InputStream | OutputStream): FileStream | null {
    const candidate = stream as Partial<FileStream>;
    return typeof candidate.getFD === "function" && typeof candidate.getChannel === "function"
        ? (candidate as FileStream)
        : null;
}

/** The channel of a file stream, or null for other streams. */
function channelOf(stream: InputStream | OutputStream): FileChannel | null {
    return fileStreamOf(stream)?.getChannel() ?? null;
}

/** False for a file stream whose file is not open. */
function isOpen(stream: InputStream | OutputStream): boolean {
    return fileStreamOf(stream)?.getFD().valid() ?? true;
}

/**
Runs an operation over a stream.
@return PERSISTENCE_IO_ERROR when it throws `IOException`, PERSISTENCE_OK
otherwise
*/
function attempt(operation: () => void): PersistenceStatus {
    try {
        operation();
    } catch (error) {
        if (!(error instanceof IOException)) {
            throw error;
        }
        return PersistenceStatus.PERSISTENCE_IO_ERROR;
    }
    return PersistenceStatus.PERSISTENCE_OK;
}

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

This class is the platform-neutral half of the Java original: the three
methods bound to `java.io.File` (`verifyLibrary`, `checkDirectory` and
`extractExtensionFromFile`) live in the `@vitral/fs` subclass of the same
name, because a browser frontend has no local filesystem to reach them with.
*/
export abstract class PersistenceElement {
    private static readonly bigEndianArchitecture = false;

    // Those are not thread safe / re-entrant... each different thread should
    // use its own arrays
    private static readonly byteBuffer1byte = new Uint8Array(1);
    private static readonly byteBuffer2byte = new Uint8Array(2);
    private static readonly byteBuffer4byte = new Uint8Array(4);
    private static readonly byteBuffer8byte = new Uint8Array(8);

    // Long int should use an 8-sized array, not a 4-sized. Check.
    private static readonly bytesForLong = new Uint8Array(4);

    private static signedByte2unsignedInteger(value: number): number {
        return value & 0xff;
    }

    /**
    Java's `(char)` cast of a (signed) byte: bytes 0x80..0xff sign-extend to
    the chars U+FF80..U+FFFF.
    */
    private static byteToJavaChar(value: number): string {
        return globalThis.String.fromCharCode(value >= 0x80 ? value | 0xff00 : value);
    }

    public static readByteInt(is: InputStream): number {
        PersistenceElement.readBytes(is, PersistenceElement.byteBuffer1byte);
        return VSDK.unsigned8BitInteger2signedByte(PersistenceElement.byteBuffer1byte[0] as number);
    }

    public static readByteUnsignedInt(is: InputStream): number {
        PersistenceElement.readBytes(is, PersistenceElement.byteBuffer1byte);
        return PersistenceElement.signedByte2unsignedInteger(PersistenceElement.byteBuffer1byte[0] as number);
    }

    public static writeByte(os: OutputStream, value: number): void {
        PersistenceElement.byteBuffer1byte[0] = value;
        PersistenceElement.writeBytes(os, PersistenceElement.byteBuffer1byte);
    }

    public static writeBool(os: OutputStream, value: boolean): void {
        PersistenceElement.writeByte(os, value ? 1 : 0);
    }

    /**
    Given a previously initialized array of bytes, this method fills it
    with information readed from the given input stream.

    `readBytes(is, bytesBuffer)` fills the whole array and throws
    `EOFException` when the stream ends first. `readBytes(is, bytesBuffer,
    length)` fills the first `length` bytes; when the stream ends first, it
    reports the error through `Logger`, fills the rest with zeros and
    returns.
    */
    public static readBytes(is: InputStream, bytesBuffer: Uint8Array | null): void;
    public static readBytes(is: InputStream, bytesBuffer: Uint8Array | null, length: number): void;
    public static readBytes(is: InputStream, bytesBuffer: Uint8Array | null, length?: number): void {
        if (length !== undefined) {
            PersistenceElement.readBytesUpTo(is, bytesBuffer, length);
            return;
        }
        if (bytesBuffer === null) {
            throw new IllegalArgumentException("bytesBuffer can not be null");
        }

        let offset = 0;
        let numRead = 0;
        const fullLength = bytesBuffer.length;
        do {
            numRead = is.readBytes(bytesBuffer, offset, fullLength - offset);
            if (numRead <= 0) {
                break;
            }
            offset += numRead;
        } while (offset < fullLength && numRead >= 0);

        if (offset < fullLength) {
            throw new EOFException("Could not read requested length (" + offset + "/" + fullLength + ")");
        }
    }

    private static readBytesUpTo(is: InputStream, bytesBuffer: Uint8Array | null, length: number): void {
        if (bytesBuffer === null || length < 0) {
            Logger.reportMessage(null, Logger.ERROR, "PersistenceElement::readBytes", "invalid buffer");
            return;
        }

        let offset = 0;
        let numRead = 0;
        do {
            try {
                numRead = is.readBytes(bytesBuffer, offset, length - offset);
            } catch {
                Logger.reportMessage(null, Logger.ERROR, "PersistenceElement::readBytes", "read error");
                numRead = -1;
            }
            if (numRead <= 0) {
                break;
            }
            offset += numRead;
        } while (offset < length && numRead >= 0);

        if (offset < length) {
            for (let i = offset; i < length; i++) {
                bytesBuffer[i] = 0;
            }
            Logger.reportMessage(
                null,
                Logger.ERROR,
                "PersistenceElement::readBytes",
                "could not read requested length (" + offset + "/" + length + ")",
            );
        }
    }

    /**
    Given a previously initialized array of bytes, this method writes it
    to the given output stream. `writeBytes(os, bytesBuffer, length)` writes
    the first `length` bytes, and reports invalid arguments and write
    failures through `Logger` (use `writeBytesChecked` to know about them).
    */
    public static writeBytes(os: OutputStream, bytesBuffer: Uint8Array): void;
    public static writeBytes(os: OutputStream, bytesBuffer: Uint8Array | null, length: number): void;
    public static writeBytes(os: OutputStream, bytesBuffer: Uint8Array | null, length?: number): void {
        if (length === undefined) {
            const buffer = bytesBuffer as Uint8Array;
            os.writeBytes(buffer, 0, buffer.length);
            return;
        }
        if (bytesBuffer === null || length < 0) {
            Logger.reportMessage(null, Logger.ERROR, "PersistenceElement::writeBytes", "invalid arguments");
            return;
        }
        if (length === 0) {
            return;
        }
        try {
            os.writeBytes(bytesBuffer, 0, length);
        } catch {
            Logger.reportMessage(null, Logger.ERROR, "PersistenceElement::writeBytes", "write error");
        }
    }

    /**
    Receives an signed 16 bits integer (C++ short) and exports its data to a
    signed 8 bit byte array in direct endianess order.

    Pending to check: verify if inNumberToConvert parameter could be used
    of short type.
    */
    private static signedShort2byteArrayDirect(
        outArrayToBeExported: Uint8Array,
        inStartIndexInsideArray: number,
        inNumberToConvert: number,
    ): void {
        let i: number;
        const length = 2;

        // Convert number to array
        for (i = 0; i < length; i++) {
            PersistenceElement.byteBuffer2byte[i] = (inNumberToConvert & (0xff << (8 * i))) >> (8 * i);
        }

        // Export subarray to end array
        let cnt: number;
        for (i = inStartIndexInsideArray, cnt = 0; i < inStartIndexInsideArray + length; i++, cnt++) {
            outArrayToBeExported[i] = PersistenceElement.byteBuffer2byte[cnt] as number;
        }
    }

    /**
    Receives an signed 16 bits integer (C++ short) and exports its data to a
    signed 8 bit byte array in reverse endianess order.

    Pending to check: verify if inNumberToConvert parameter could be used
    of short type.
    */
    private static signedShort2byteArrayInvert(
        outArrayToBeExported: Uint8Array,
        inStartIndexInsideArray: number,
        inNumberToConvert: number,
    ): void {
        let i: number;
        const lenght = 2;

        // Convert number to array
        for (i = 0; i < lenght; i++) {
            PersistenceElement.byteBuffer2byte[lenght - i - 1] = (inNumberToConvert & (0xff << (8 * i))) >> (8 * i);
        }

        // Export subarray to end array
        let cnt: number;
        for (i = inStartIndexInsideArray, cnt = 0; i < inStartIndexInsideArray + lenght; i++, cnt++) {
            outArrayToBeExported[i] = PersistenceElement.byteBuffer2byte[cnt] as number;
        }
    }

    private static byteArray2signedShortDirect(arr: Uint8Array, start: number): number {
        const low = (arr[start] as number) & 0xff;
        const high = (arr[start + 1] as number) & 0xff;
        return (high << 8) | low;
    }

    private static byteArray2signedShortInvert(arr: Uint8Array, start: number): number {
        const low = (arr[start] as number) & 0xff;
        const high = (arr[start + 1] as number) & 0xff;
        return (low << 8) | high;
    }

    private static byteArray2longDirect(arr: Uint8Array, start: number): number {
        let i: number;
        const len = 4;
        let cnt = 0;
        const tmp = new Uint8Array(len);
        for (i = start; i < start + len; i++) {
            tmp[cnt] = arr[i] as number;
            cnt++;
        }
        let accum = 0n;
        i = 0;
        for (let shiftBy = 0; shiftBy < 32; shiftBy += 8) {
            accum |= BigInt((tmp[i] as number) & 0xff) << BigInt(shiftBy);
            i++;
        }
        return Number(accum);
    }

    private static signedInt2byteArrayDirect(arr: Uint8Array, start: number, num: number): void {
        let i: number;
        const len = 4;
        const tmp = new Uint8Array(len);

        // Convert number to array
        for (i = 0; i < len; i++) {
            tmp[i] = (num & (0xff << (8 * i))) >> (8 * i);
        }

        // Export subarray to end array
        let cnt: number;
        for (i = start, cnt = 0; i < start + len; i++, cnt++) {
            arr[i] = tmp[cnt] as number;
        }
    }

    private static signedInt2byteArrayInvert(arr: Uint8Array, start: number, num: number): void {
        let i: number;
        const len = 4;
        const tmp = new Uint8Array(len);

        // Convert number to array
        for (i = 0; i < len; i++) {
            tmp[len - i - 1] = (num & (0xff << (8 * i))) >> (8 * i);
        }

        // Export subarray to end array
        let cnt: number;
        for (i = start, cnt = 0; i < start + len; i++, cnt++) {
            arr[i] = tmp[cnt] as number;
        }
    }

    private static byteArray2longInvert(arr: Uint8Array, start: number): number {
        let i: number;
        const len = 4;
        let cnt = 3;
        const tmp = new Uint8Array(len);
        for (i = start; i < start + len; i++) {
            tmp[cnt] = arr[i] as number;
            cnt--;
        }
        let accum = 0n;
        i = 0;
        for (let shiftBy = 0; shiftBy < 32; shiftBy += 8) {
            accum |= BigInt((tmp[i] as number) & 0xff) << BigInt(shiftBy);
            i++;
        }
        return Number(accum);
    }

    private static byteArray2floatDirect(arr: Uint8Array, start: number): number {
        let i: number;
        const len = 4;
        let cnt: number;
        const tmp = new Uint8Array(len);

        for (i = start, cnt = 0; i < start + len; i++, cnt++) {
            tmp[cnt] = arr[i] as number;
        }
        let accum = 0;
        i = 0;
        for (let shiftBy = 0; shiftBy < 32; shiftBy += 8) {
            accum |= ((tmp[i] as number) & 0xff) << shiftBy;
            i++;
        }
        return Float.intBitsToFloat(accum);
    }

    private static byteArray2doubleDirect(arr: Uint8Array, start: number): number {
        let i: number;
        const len = 8;
        let cnt: number;
        const tmp = new Uint8Array(len);

        for (i = start, cnt = 0; i < start + len; i++, cnt++) {
            tmp[cnt] = arr[i] as number;
        }
        let accum = 0n;
        i = 0;
        for (let shiftBy = 0; shiftBy < 64; shiftBy += 8) {
            accum |= BigInt((tmp[i] as number) & 0xff) << BigInt(shiftBy);
            i++;
        }
        return Double.longBitsToDouble(BigInt.asIntN(64, accum));
    }

    private static byteArray2floatInvert(arr: Uint8Array, start: number): number {
        let i: number;
        const len = 4;
        let cnt = 3;
        const tmp = new Uint8Array(len);
        for (i = start; i < start + len; i++) {
            tmp[cnt] = arr[i] as number;
            cnt--;
        }
        let accum = 0;
        i = 0;
        for (let shiftBy = 0; shiftBy < 32; shiftBy += 8) {
            accum |= ((tmp[i] as number) & 0xff) << shiftBy;
            i++;
        }
        return Float.intBitsToFloat(accum);
    }

    private static byteArray2doubleInvert(arr: Uint8Array, start: number): number {
        let i: number;
        const len = 8;
        let cnt = 7;
        const tmp = new Uint8Array(len);
        for (i = start; i < start + len; i++) {
            tmp[cnt] = arr[i] as number;
            cnt--;
        }
        let accum = 0n;
        i = 0;
        for (let shiftBy = 0; shiftBy < 64; shiftBy += 8) {
            accum |= BigInt((tmp[i] as number) & 0xff) << BigInt(shiftBy);
            i++;
        }
        return Double.longBitsToDouble(BigInt.asIntN(64, accum));
    }

    /**
    This method is responsible of taking into account the endianess of the
    original data
    @return integer representation for given bit stream on big endian order
    */
    public static byteArray2signedShortBE(arr: Uint8Array, start: number): number {
        if (PersistenceElement.bigEndianArchitecture) {
            return PersistenceElement.byteArray2signedShortDirect(arr, start);
        }
        return PersistenceElement.byteArray2signedShortInvert(arr, start);
    }

    public static signedShort2byteArrayBE(arr: Uint8Array, start: number, num: number): void {
        if (PersistenceElement.bigEndianArchitecture) {
            PersistenceElement.signedShort2byteArrayDirect(arr, start, num);
        }
        PersistenceElement.signedShort2byteArrayInvert(arr, start, num);
    }

    public static signedShort2byteArrayLE(arr: Uint8Array, start: number, num: number): void {
        if (PersistenceElement.bigEndianArchitecture) {
            PersistenceElement.signedShort2byteArrayInvert(arr, start, num);
        }
        PersistenceElement.signedShort2byteArrayDirect(arr, start, num);
    }

    /**
    This method is responsible of taking into account the endianess of the
    original data
    @return integer representation for given bit stream on little endian order
    */
    public static byteArray2signedShortLE(arr: Uint8Array, start: number): number {
        if (PersistenceElement.bigEndianArchitecture) {
            return PersistenceElement.byteArray2signedShortInvert(arr, start);
        }
        return PersistenceElement.byteArray2signedShortDirect(arr, start);
    }

    /**
    This method is responsible of taking into account the endianess of the
    original data
    @return long integer representation for given bit stream on big endian order
    */
    public static byteArray2longBE(arr: Uint8Array, start: number): number {
        if (PersistenceElement.bigEndianArchitecture) {
            return PersistenceElement.byteArray2longDirect(arr, start);
        }
        return PersistenceElement.byteArray2longInvert(arr, start);
    }

    /**
    This method is responsible of taking into account the endianess of the
    original data
    @return long integer representation for given bit stream on little
    endian order
    */
    public static byteArray2longLE(arr: Uint8Array, start: number): number {
        if (PersistenceElement.bigEndianArchitecture) {
            return PersistenceElement.byteArray2longInvert(arr, start);
        }
        return PersistenceElement.byteArray2longDirect(arr, start);
    }

    /**
    This method is responsible of taking into account the endianess of the
    original data
    @return single precision float number representation for given bit stream
    on big endian order
    */
    public static byteArray2floatBE(arr: Uint8Array, start: number): number {
        // Java returns the long integer, widened to float (not reinterpreted)
        if (PersistenceElement.bigEndianArchitecture) {
            return Math.fround(PersistenceElement.byteArray2longDirect(arr, start));
        }
        return Math.fround(PersistenceElement.byteArray2longInvert(arr, start));
    }

    public static float2byteArrayBE(arr: Uint8Array, start: number, num: number): void {
        const a = Float.floatToIntBits(num);
        if (PersistenceElement.bigEndianArchitecture) {
            PersistenceElement.signedInt2byteArrayDirect(arr, start, a);
        }
        PersistenceElement.signedInt2byteArrayInvert(arr, start, a);
    }

    public static float2byteArrayLE(arr: Uint8Array, start: number, num: number): void {
        const a = Float.floatToIntBits(num);
        if (PersistenceElement.bigEndianArchitecture) {
            PersistenceElement.signedInt2byteArrayInvert(arr, start, a);
        }
        PersistenceElement.signedInt2byteArrayDirect(arr, start, a);
    }

    /**
    This method is responsible of taking into account the endianess of the
    original data
    @return single precision float representation for given bit stream on
    little endian order
    */
    public static byteArray2floatLE(arr: Uint8Array, start: number): number {
        if (PersistenceElement.bigEndianArchitecture) {
            return PersistenceElement.byteArray2floatInvert(arr, start);
        }
        return PersistenceElement.byteArray2floatDirect(arr, start);
    }

    /**
    This method is responsible of taking into account the endianess of the
    original data
    @return double precission float representation for given bit stream on
    little endian order
    */
    public static byteArray2doubleLE(arr: Uint8Array, start: number): number {
        if (PersistenceElement.bigEndianArchitecture) {
            return PersistenceElement.byteArray2doubleInvert(arr, start);
        }
        return PersistenceElement.byteArray2doubleDirect(arr, start);
    }

    /**
    @return double precission float representation for given bit stream on
    bit endian order
    */
    public static byteArray2doubleBE(arr: Uint8Array, start: number): number {
        if (PersistenceElement.bigEndianArchitecture) {
            return PersistenceElement.byteArray2doubleDirect(arr, start);
        }
        return PersistenceElement.byteArray2doubleInvert(arr, start);
    }

    public static readSignedShortLE(is: InputStream): number {
        PersistenceElement.readBytes(is, PersistenceElement.byteBuffer2byte);
        return PersistenceElement.byteArray2signedShortLE(PersistenceElement.byteBuffer2byte, 0);
    }

    public static readSignedShortBE(is: InputStream): number {
        const arr = new Uint8Array(2);
        PersistenceElement.readBytes(is, arr);
        return PersistenceElement.byteArray2signedShortBE(arr, 0);
    }

    public static writeSignedShortBE(os: OutputStream, num: number): void {
        PersistenceElement.signedShort2byteArrayBE(PersistenceElement.byteBuffer2byte, 0, num);
        PersistenceElement.writeBytes(os, PersistenceElement.byteBuffer2byte);
    }

    public static writeSignedShortLE(os: OutputStream, num: number): void {
        PersistenceElement.signedShort2byteArrayLE(PersistenceElement.byteBuffer2byte, 0, num);
        PersistenceElement.writeBytes(os, PersistenceElement.byteBuffer2byte);
    }

    /**
    Pending to check. Is this really managing 64 bit long integers?
    */
    public static readLongLE(is: InputStream): number {
        PersistenceElement.readBytes(is, PersistenceElement.bytesForLong);
        return PersistenceElement.byteArray2longLE(PersistenceElement.bytesForLong, 0);
    }

    public static writeInt32LE(os: OutputStream, num: number): void {
        PersistenceElement.writeLongLE(os, num);
    }

    public static writeInt64LE(os: OutputStream, num: bigint): void {
        const low = Number(BigInt.asIntN(32, num & 0xffffffffn));
        const high = Number(BigInt.asIntN(32, (BigInt.asUintN(64, num) >> 32n) & 0xffffffffn));
        PersistenceElement.writeInt32LE(os, low);
        PersistenceElement.writeInt32LE(os, high);
    }

    public static writeDoubleLE(os: OutputStream, num: number): void {
        const bits = Double.doubleToLongBits(num);
        PersistenceElement.writeInt64LE(os, bits);
    }

    /**
    Pending to check. Is this really managing 64 bit long integers?
    */
    public static readLongBE(is: InputStream): number {
        PersistenceElement.readBytes(is, PersistenceElement.bytesForLong);
        return PersistenceElement.byteArray2longBE(PersistenceElement.bytesForLong, 0);
    }

    public static readFloatLE(is: InputStream): number {
        PersistenceElement.readBytes(is, PersistenceElement.byteBuffer4byte);
        return PersistenceElement.byteArray2floatLE(PersistenceElement.byteBuffer4byte, 0);
    }

    public static readDoubleLE(is: InputStream): number {
        PersistenceElement.readBytes(is, PersistenceElement.byteBuffer8byte);
        return PersistenceElement.byteArray2doubleLE(PersistenceElement.byteBuffer8byte, 0);
    }

    public static readDoubleBE(is: InputStream): number {
        PersistenceElement.readBytes(is, PersistenceElement.byteBuffer8byte);
        return PersistenceElement.byteArray2doubleBE(PersistenceElement.byteBuffer8byte, 0);
    }

    public static readFloatBE(is: InputStream): number {
        PersistenceElement.readBytes(is, PersistenceElement.byteBuffer4byte);
        const i = PersistenceElement.byteArray2longBE(PersistenceElement.byteBuffer4byte, 0);
        const j = i | 0;
        return Float.intBitsToFloat(j);
    }

    public static writeFloatBE(os: OutputStream, num: number): void {
        PersistenceElement.float2byteArrayBE(PersistenceElement.byteBuffer4byte, 0, num);
        PersistenceElement.writeBytes(os, PersistenceElement.byteBuffer4byte);
    }

    public static writeFloatLE(os: OutputStream, num: number): void {
        PersistenceElement.float2byteArrayLE(PersistenceElement.byteBuffer4byte, 0, num);
        PersistenceElement.writeBytes(os, PersistenceElement.byteBuffer4byte);
    }

    public static writeLongBE(os: OutputStream, num: number): void {
        if (PersistenceElement.bigEndianArchitecture) {
            PersistenceElement.signedInt2byteArrayDirect(PersistenceElement.bytesForLong, 0, num);
        }
        PersistenceElement.signedInt2byteArrayInvert(PersistenceElement.bytesForLong, 0, num);
        PersistenceElement.writeBytes(os, PersistenceElement.bytesForLong);
    }

    public static writeLongLE(os: OutputStream, num: number): void {
        if (PersistenceElement.bigEndianArchitecture) {
            PersistenceElement.signedInt2byteArrayInvert(PersistenceElement.bytesForLong, 0, num);
        }
        PersistenceElement.signedInt2byteArrayDirect(PersistenceElement.bytesForLong, 0, num);
        PersistenceElement.writeBytes(os, PersistenceElement.bytesForLong);
    }

    public static readAsciiFixedSizeString(is: InputStream, size: number): string {
        if (size <= 0) {
            return "";
        }

        // Alternative implementation by Leidy Lozano:
        const bytesForString = new Uint8Array(size);
        PersistenceElement.readBytes(is, bytesForString);

        const msg = new TextDecoder("utf-8").decode(bytesForString);

        const skip = new Uint8Array(1);
        PersistenceElement.readBytes(is, skip);

        return msg;
    }

    public static readAsciiString(is: InputStream): string {
        const character = new Uint8Array(1);
        let letter: string;
        let msg = "";

        do {
            PersistenceElement.readBytes(is, character);
            letter = PersistenceElement.byteToJavaChar(character[0] as number);
            if (character[0] !== 0x00) {
                msg = msg + letter;
            }
        } while (character[0] !== 0x00);

        return msg;
    }

    public static readUtf8String(is: InputStream): string {
        const character = new Uint8Array(1);
        let letter: number;
        let msg = "";
        const a = new Uint8Array(2);

        do {
            PersistenceElement.readBytes(is, character);
            letter = character[0] as number;
            if (character[0] !== 0x00 && letter >> 7 === 0) {
                msg = msg + globalThis.String.fromCharCode(letter);
            } else if (character[0] !== 0x00) {
                a[0] = character[0] as number;
                if (is.available() >= 1) {
                    PersistenceElement.readBytes(is, character);
                    a[1] = character[0] as number;
                    const cc = PersistenceElement.buildUtf8Char(a);
                    if (cc !== null) {
                        msg += cc;
                    } else {
                        console.log(
                            "* UNHANDLED UTF! ********************************************************** ->" + msg,
                        );
                    }
                }
            }
        } while (character[0] !== 0x00);

        return msg;
    }

    public static buildUtf8Char(arr: Uint8Array): string | null {
        const outBytes = new Uint8Array(2);
        if (!PersistenceElement.buildUtf8CharBytes(arr, outBytes)) {
            return null;
        }
        return new TextDecoder("utf-8").decode(outBytes);
    }

    /** Java's private `buildUtf8Char(byte[], byte[])`. */
    private static buildUtf8CharBytes(arr: Uint8Array, outBytes: Uint8Array): boolean {
        const a = PersistenceElement.signedByte2unsignedInteger(arr[0] as number);
        const b = PersistenceElement.signedByte2unsignedInteger(arr[1] as number);

        if (a >> 5 === 0x06 && b >> 6 === 0x02) {
            outBytes[0] = arr[0] as number;
            outBytes[1] = arr[1] as number;
            return true;
        }

        return false;
    }

    public static readUtf8Line(is: InputStream): string {
        const character = new Uint8Array(1);
        let letter: number;
        let msg = "";
        const a = new Uint8Array(2);

        do {
            if (is.available() < 1) return "";
            PersistenceElement.readBytes(is, character);
            letter = character[0] as number;
            if (character[0] !== 0x0a && character[0] !== 0x0d && letter >> 7 === 0) {
                msg += globalThis.String.fromCharCode(letter);
            } else if (character[0] !== 0x0a && character[0] !== 0x0d) {
                a[0] = character[0] as number;
                if (is.available() >= 1) {
                    PersistenceElement.readBytes(is, character);
                    a[1] = character[0] as number;
                    const cc = PersistenceElement.buildUtf8Char(a);
                    if (cc !== null) {
                        msg += cc;
                    }
                }
            }
        } while (character[0] !== 0x0a);

        return msg;
    }

    public static readAsciiLine(is: InputStream): string {
        const character = new Uint8Array(1);
        let letter: string;
        let stringBuffer = "";

        do {
            PersistenceElement.readBytes(is, character);
            letter = PersistenceElement.byteToJavaChar(character[0] as number);
            if (character[0] !== 0x0a && character[0] !== 0x0d) {
                stringBuffer += letter;
            }
        } while (character[0] !== 0x0a);

        return stringBuffer;
    }

    private static isInSet(key: number, set: Uint8Array, setLength: number = set.length): boolean {
        for (let i = 0; i < setLength; i++) {
            if (key === set[i]) {
                return true;
            }
        }
        return false;
    }

    /**
    `readAsciiToken(is, separators)` reads with `readBytes(is, character)`,
    so the end of the stream throws `EOFException`. `readAsciiToken(is,
    separators, separatorsLength)` reads with `readBytes(is, character, 1)`
    and stops at a zero byte, which is also what the end of the stream
    yields.
    */
    public static readAsciiToken(is: InputStream, separators: Uint8Array): string;
    public static readAsciiToken(is: InputStream, separators: Uint8Array, separatorsLength: number): string;
    public static readAsciiToken(is: InputStream, separators: Uint8Array, separatorsLength?: number): string {
        const character = new Uint8Array(1);
        let msg = "";

        if (separatorsLength === undefined) {
            do {
                PersistenceElement.readBytes(is, character);
                if (!PersistenceElement.isInSet(character[0] as number, separators)) {
                    msg = msg + PersistenceElement.byteToJavaChar(character[0] as number);
                }
            } while (!PersistenceElement.isInSet(character[0] as number, separators));
            return msg;
        }

        do {
            PersistenceElement.readBytes(is, character, 1);
            if (character[0] === 0x00) {
                break;
            }
            if (!PersistenceElement.isInSet(character[0] as number, separators, separatorsLength)) {
                msg = msg + PersistenceElement.byteToJavaChar(character[0] as number);
            }
        } while (!PersistenceElement.isInSet(character[0] as number, separators, separatorsLength));

        return msg;
    }

    public static writeAsciiString(writer: OutputStream, cad: string | null): void {
        const text = cad === null ? "" : cad;
        const arr = new TextEncoder().encode(text);
        PersistenceElement.writeBytes(writer, arr, arr.length);

        const end = new Uint8Array(1);
        end[0] = 0x00;
        PersistenceElement.writeBytes(writer, end, 1);
    }

    public static writeUtf8String(writer: OutputStream, cad: string | null): void {
        const text = cad === null ? "" : cad;
        const arr = new TextEncoder().encode(text);
        PersistenceElement.writeBytes(writer, arr, arr.length);

        const end = new Uint8Array(1);
        end[0] = 0x00;
        PersistenceElement.writeBytes(writer, end, 1);
    }

    public static writeAsciiLine(writer: OutputStream, cad: string | null): void {
        const text = cad === null ? "" : cad;
        const arr = new TextEncoder().encode(text);
        PersistenceElement.writeBytes(writer, arr, arr.length);

        const end = new Uint8Array(1);
        end[0] = 0x0a;
        PersistenceElement.writeBytes(writer, end, 1);
    }

    public static writeUtf8Line(writer: OutputStream, cad: string | null): void {
        const text = cad === null ? "" : cad;
        const arr = new TextEncoder().encode(text);
        PersistenceElement.writeBytes(writer, arr, arr.length);

        const end = new Uint8Array(1);
        end[0] = 0x0a;
        PersistenceElement.writeBytes(writer, end, 1);
    }

    // Checked operations: they return a `PersistenceStatus` and give the value
    // through the last parameter, a one-element array (untouched unless the
    // result is PERSISTENCE_OK). Unlike `readBytes`, a short read is reported,
    // not thrown, logged nor filled with zeros silently.

    public static readBytesChecked(
        is: InputStream,
        bytesBuffer: Uint8Array | null,
        length: number,
        bytesRead: number[] | null = null,
    ): PersistenceStatus {
        if (bytesRead !== null) {
            bytesRead[0] = 0;
        }
        if (bytesBuffer === null || length < 0 || length > bytesBuffer.length) {
            return PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT;
        }
        if (!isOpen(is)) {
            return PersistenceStatus.PERSISTENCE_IO_ERROR;
        }
        let offset = 0;
        let status = attempt(() => {
            while (offset < length) {
                const n = is.readBytes(bytesBuffer, offset, length - offset);
                if (n <= 0) {
                    break;
                }
                offset += n;
            }
        });
        if (status === PersistenceStatus.PERSISTENCE_OK && offset < length) {
            status = PersistenceStatus.PERSISTENCE_END_OF_STREAM;
        }
        if (bytesRead !== null) {
            bytesRead[0] = offset;
        }
        return status;
    }

    /**
    A text line without its end ('\n'); '\r' and NUL bytes are dropped.
    PERSISTENCE_END_OF_STREAM when the stream ends before the first byte, so
    an empty last line is told apart from the end.
    */
    public static readAsciiLineChecked(is: InputStream, line: string[] | null): PersistenceStatus {
        if (line === null) {
            return PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT;
        }
        let text = "";
        const character = new Uint8Array(1);
        let anyByte = false;
        while (true) {
            const status = PersistenceElement.readBytesChecked(is, character, 1);
            if (status !== PersistenceStatus.PERSISTENCE_OK) {
                if (status === PersistenceStatus.PERSISTENCE_END_OF_STREAM && anyByte) {
                    break;
                }
                return status;
            }
            anyByte = true;
            if (character[0] === 0x0a) {
                break;
            }
            if (character[0] !== 0x0d && character[0] !== 0x00) {
                text += PersistenceElement.byteToJavaChar(character[0] as number);
            }
        }
        line[0] = text;
        return PersistenceStatus.PERSISTENCE_OK;
    }

    public static writeBytesChecked(
        os: OutputStream,
        bytesBuffer: Uint8Array | null,
        length: number,
    ): PersistenceStatus {
        if (bytesBuffer === null || length < 0 || length > bytesBuffer.length) {
            return PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT;
        }
        if (!isOpen(os)) {
            return PersistenceStatus.PERSISTENCE_IO_ERROR;
        }
        return attempt(() => os.writeBytes(bytesBuffer, 0, length));
    }

    // Flush and close an output stream, giving a failure (`IOException`)
    // as PERSISTENCE_IO_ERROR.

    public static flushChecked(os: OutputStream): PersistenceStatus {
        if (!isOpen(os)) {
            return PersistenceStatus.PERSISTENCE_IO_ERROR;
        }
        return attempt(() => os.flush());
    }

    public static closeChecked(os: OutputStream): PersistenceStatus {
        if (!isOpen(os)) {
            return PersistenceStatus.PERSISTENCE_IO_ERROR;
        }
        return attempt(() => os.close());
    }

    public static readInt8(is: InputStream, value: number[] | null): PersistenceStatus {
        const arr = new Uint8Array(1);
        if (value === null) {
            return PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT;
        }
        const status = PersistenceElement.readBytesChecked(is, arr, 1);
        if (status === PersistenceStatus.PERSISTENCE_OK) {
            value[0] = PersistenceElement.byteArray2signedByte(arr, 0);
        }
        return status;
    }

    public static readUnsignedInt8(is: InputStream, value: number[] | null): PersistenceStatus {
        const arr = new Uint8Array(1);
        if (value === null) {
            return PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT;
        }
        const status = PersistenceElement.readBytesChecked(is, arr, 1);
        if (status === PersistenceStatus.PERSISTENCE_OK) {
            value[0] = PersistenceElement.byteArray2unsignedByte(arr, 0);
        }
        return status;
    }

    public static readInt16LE(is: InputStream, value: number[] | null): PersistenceStatus {
        const arr = new Uint8Array(2);
        if (value === null) {
            return PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT;
        }
        const status = PersistenceElement.readBytesChecked(is, arr, 2);
        if (status === PersistenceStatus.PERSISTENCE_OK) {
            value[0] = (PersistenceElement.byteArray2unsignedShortLE(arr, 0) << 16) >> 16;
        }
        return status;
    }

    public static readInt16BE(is: InputStream, value: number[] | null): PersistenceStatus {
        const arr = new Uint8Array(2);
        if (value === null) {
            return PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT;
        }
        const status = PersistenceElement.readBytesChecked(is, arr, 2);
        if (status === PersistenceStatus.PERSISTENCE_OK) {
            value[0] = (PersistenceElement.byteArray2unsignedShortBE(arr, 0) << 16) >> 16;
        }
        return status;
    }

    public static readUnsignedInt16LE(is: InputStream, value: number[] | null): PersistenceStatus {
        const arr = new Uint8Array(2);
        if (value === null) {
            return PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT;
        }
        const status = PersistenceElement.readBytesChecked(is, arr, 2);
        if (status === PersistenceStatus.PERSISTENCE_OK) {
            value[0] = PersistenceElement.byteArray2unsignedShortLE(arr, 0);
        }
        return status;
    }

    public static readUnsignedInt16BE(is: InputStream, value: number[] | null): PersistenceStatus {
        const arr = new Uint8Array(2);
        if (value === null) {
            return PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT;
        }
        const status = PersistenceElement.readBytesChecked(is, arr, 2);
        if (status === PersistenceStatus.PERSISTENCE_OK) {
            value[0] = PersistenceElement.byteArray2unsignedShortBE(arr, 0);
        }
        return status;
    }

    public static readInt32LE(is: InputStream, value: number[] | null): PersistenceStatus {
        const arr = new Uint8Array(4);
        if (value === null) {
            return PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT;
        }
        const status = PersistenceElement.readBytesChecked(is, arr, 4);
        if (status === PersistenceStatus.PERSISTENCE_OK) {
            value[0] = PersistenceElement.byteArray2signedIntLE(arr, 0);
        }
        return status;
    }

    public static readInt32BE(is: InputStream, value: number[] | null): PersistenceStatus {
        const arr = new Uint8Array(4);
        if (value === null) {
            return PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT;
        }
        const status = PersistenceElement.readBytesChecked(is, arr, 4);
        if (status === PersistenceStatus.PERSISTENCE_OK) {
            value[0] = PersistenceElement.byteArray2signedIntBE(arr, 0);
        }
        return status;
    }

    public static readUnsignedInt32LE(is: InputStream, value: number[] | null): PersistenceStatus {
        const arr = new Uint8Array(4);
        if (value === null) {
            return PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT;
        }
        const status = PersistenceElement.readBytesChecked(is, arr, 4);
        if (status === PersistenceStatus.PERSISTENCE_OK) {
            value[0] = PersistenceElement.byteArray2unsignedIntLE(arr, 0);
        }
        return status;
    }

    public static readUnsignedInt32BE(is: InputStream, value: number[] | null): PersistenceStatus {
        const arr = new Uint8Array(4);
        if (value === null) {
            return PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT;
        }
        const status = PersistenceElement.readBytesChecked(is, arr, 4);
        if (status === PersistenceStatus.PERSISTENCE_OK) {
            value[0] = PersistenceElement.byteArray2unsignedIntBE(arr, 0);
        }
        return status;
    }

    // Positioning, on the streams that support it: `FileInputStream` and
    // `FileOutputStream` (through their `FileChannel`), `ByteArrayInputStream`
    // and `ByteArrayOutputStream` (`tellOutput` only). Other streams give
    // PERSISTENCE_NOT_SEEKABLE. `skipBytes` stops at the end of the data:
    // skipping past it gives PERSISTENCE_END_OF_STREAM.
    //
    // The protected fields `pos` and `count` that `java.io` gives to the
    // subclasses of `ByteArrayInputStream` are read with index access.

    public static seek(is: InputStream, position: number): PersistenceStatus {
        if (position < 0) {
            return PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT;
        }
        const channel = channelOf(is);
        if (channel !== null) {
            if (!channel.isOpen()) {
                return PersistenceStatus.PERSISTENCE_IO_ERROR;
            }
            return attempt(() => void channel.position(position));
        }
        if (is instanceof ByteArrayInputStream) {
            if (position > is["count"]) {
                return PersistenceStatus.PERSISTENCE_IO_ERROR;
            }
            is["pos"] = position;
            return PersistenceStatus.PERSISTENCE_OK;
        }
        return PersistenceStatus.PERSISTENCE_NOT_SEEKABLE;
    }

    public static tell(is: InputStream, position: number[] | null): PersistenceStatus {
        if (position === null) {
            return PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT;
        }
        const channel = channelOf(is);
        if (channel !== null) {
            if (!channel.isOpen()) {
                return PersistenceStatus.PERSISTENCE_IO_ERROR;
            }
            return attempt(() => void (position[0] = channel.position()));
        }
        if (is instanceof ByteArrayInputStream) {
            position[0] = is["pos"];
            return PersistenceStatus.PERSISTENCE_OK;
        }
        return PersistenceStatus.PERSISTENCE_NOT_SEEKABLE;
    }

    public static skipBytes(is: InputStream, count: number): PersistenceStatus {
        if (count < 0) {
            return PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT;
        }
        const here = [0];
        const total = [0];
        if (
            PersistenceElement.tell(is, here) === PersistenceStatus.PERSISTENCE_OK &&
            PersistenceElement.streamLength(is, total) === PersistenceStatus.PERSISTENCE_OK
        ) {
            // A seekable stream: stop at the end of the data
            const wanted = here[0]! + count;
            const target = wanted > total[0]! ? total[0]! : wanted;
            const status = PersistenceElement.seek(is, target);
            if (status !== PersistenceStatus.PERSISTENCE_OK) {
                return status;
            }
            return target < wanted ? PersistenceStatus.PERSISTENCE_END_OF_STREAM : PersistenceStatus.PERSISTENCE_OK;
        }
        if (!isOpen(is)) {
            return PersistenceStatus.PERSISTENCE_IO_ERROR;
        }
        let skipped = 0;
        const status = attempt(() => {
            while (skipped < count) {
                const n = is.skip(count - skipped);
                if (n <= 0) {
                    break;
                }
                skipped += n;
            }
        });
        if (status !== PersistenceStatus.PERSISTENCE_OK) {
            return status;
        }
        return skipped < count ? PersistenceStatus.PERSISTENCE_END_OF_STREAM : PersistenceStatus.PERSISTENCE_OK;
    }

    /**
    The C++ `length`, renamed: the own `length` property that every
    JavaScript class has (its number of constructor parameters) hides an
    inherited static method of that name in the subclasses.
    */
    public static streamLength(is: InputStream, length: number[] | null): PersistenceStatus {
        if (length === null) {
            return PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT;
        }
        const channel = channelOf(is);
        if (channel !== null) {
            if (!channel.isOpen()) {
                return PersistenceStatus.PERSISTENCE_IO_ERROR;
            }
            return attempt(() => void (length[0] = channel.size()));
        }
        if (is instanceof ByteArrayInputStream) {
            length[0] = is["count"];
            return PersistenceStatus.PERSISTENCE_OK;
        }
        return PersistenceStatus.PERSISTENCE_NOT_SEEKABLE;
    }

    public static seekOutput(os: OutputStream, position: number): PersistenceStatus {
        if (position < 0) {
            return PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT;
        }
        const channel = channelOf(os);
        if (channel === null) {
            return PersistenceStatus.PERSISTENCE_NOT_SEEKABLE;
        }
        if (!channel.isOpen()) {
            return PersistenceStatus.PERSISTENCE_IO_ERROR;
        }
        return attempt(() => void channel.position(position));
    }

    public static tellOutput(os: OutputStream, position: number[] | null): PersistenceStatus {
        if (position === null) {
            return PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT;
        }
        const channel = channelOf(os);
        if (channel !== null) {
            if (!channel.isOpen()) {
                return PersistenceStatus.PERSISTENCE_IO_ERROR;
            }
            return attempt(() => void (position[0] = channel.position()));
        }
        if (os instanceof ByteArrayOutputStream) {
            position[0] = os.size();
            return PersistenceStatus.PERSISTENCE_OK;
        }
        return PersistenceStatus.PERSISTENCE_NOT_SEEKABLE;
    }

    // Byte arrays: the cases missing above, independent of the byte order of
    // the machine.

    public static byteArray2signedByte(arr: Uint8Array, start: number): number {
        return ((arr[start] as number) << 24) >> 24;
    }

    public static byteArray2unsignedByte(arr: Uint8Array, start: number): number {
        return arr[start] as number;
    }

    public static byteArray2unsignedShortLE(arr: Uint8Array, start: number): number {
        return (arr[start] as number) | ((arr[start + 1] as number) << 8);
    }

    public static byteArray2unsignedShortBE(arr: Uint8Array, start: number): number {
        return ((arr[start] as number) << 8) | (arr[start + 1] as number);
    }

    public static byteArray2signedIntLE(arr: Uint8Array, start: number): number {
        return (
            (arr[start] as number) |
            ((arr[start + 1] as number) << 8) |
            ((arr[start + 2] as number) << 16) |
            ((arr[start + 3] as number) << 24)
        );
    }

    public static byteArray2signedIntBE(arr: Uint8Array, start: number): number {
        return (
            ((arr[start] as number) << 24) |
            ((arr[start + 1] as number) << 16) |
            ((arr[start + 2] as number) << 8) |
            (arr[start + 3] as number)
        );
    }

    public static byteArray2unsignedIntLE(arr: Uint8Array, start: number): number {
        return PersistenceElement.byteArray2signedIntLE(arr, start) >>> 0;
    }

    public static byteArray2unsignedIntBE(arr: Uint8Array, start: number): number {
        return PersistenceElement.byteArray2signedIntBE(arr, start) >>> 0;
    }

    public static signedInt2byteArrayLE(arr: Uint8Array, start: number, num: number): void {
        arr[start] = num & 0xff;
        arr[start + 1] = (num >> 8) & 0xff;
        arr[start + 2] = (num >> 16) & 0xff;
        arr[start + 3] = (num >> 24) & 0xff;
    }

    public static signedInt2byteArrayBE(arr: Uint8Array, start: number, num: number): void {
        arr[start] = (num >> 24) & 0xff;
        arr[start + 1] = (num >> 16) & 0xff;
        arr[start + 2] = (num >> 8) & 0xff;
        arr[start + 3] = num & 0xff;
    }

    public static writeUnsignedShortLE(os: OutputStream, num: number): void {
        const arr = new Uint8Array(2);
        arr[0] = num & 0xff;
        arr[1] = (num >> 8) & 0xff;
        PersistenceElement.writeBytes(os, arr, 2);
    }

    public static writeUnsignedShortBE(os: OutputStream, num: number): void {
        const arr = new Uint8Array(2);
        arr[0] = (num >> 8) & 0xff;
        arr[1] = num & 0xff;
        PersistenceElement.writeBytes(os, arr, 2);
    }

    public static writeInt32BE(os: OutputStream, num: number): void {
        const arr = new Uint8Array(4);
        PersistenceElement.signedInt2byteArrayBE(arr, 0, num);
        PersistenceElement.writeBytes(os, arr, 4);
    }

    public static writeUnsignedInt32LE(os: OutputStream, num: number): void {
        const arr = new Uint8Array(4);
        PersistenceElement.signedInt2byteArrayLE(arr, 0, num);
        PersistenceElement.writeBytes(os, arr, 4);
    }

    public static writeUnsignedInt32BE(os: OutputStream, num: number): void {
        const arr = new Uint8Array(4);
        PersistenceElement.signedInt2byteArrayBE(arr, 0, num);
        PersistenceElement.writeBytes(os, arr, 4);
    }
}
