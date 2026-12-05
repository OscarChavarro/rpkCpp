import { String as JavaString } from "vitral/dist/java/lang/String";
import { InputStream } from "vitral/dist/java/io/InputStream";
import { ColorRgbMutable } from "../../../common/color/ColorRgbMutable";
import { Logger } from "vitral/dist/vsdk/toolkit/common/logging/Logger";
import { Vector3Dd } from "vitral/dist/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import { ParseSnapshotContext } from "../../context/ParseSnapshotContext";
import { AxisAlignedBoundingBox } from "vitral/dist/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox";
import { BinaryModelIndexListRef } from "./BinaryModelIndexListRef";
import { BinaryModelSnapshotRecordData } from "./BinaryModelSnapshotRecordData";

export class BinaryModelReadPrimitives {
  private static readonly BINARY_MODEL_MAGIC = new Uint8Array([
    0x52, 0x50, 0x4B, 0x5F, 0x4D, 0x47, 0x46, 0x5F,
    0x42, 0x49, 0x4E, 0x5F, 0x31, 0x00, 0x00, 0x00
  ]);

  private static readonly BINARY_MODEL_VERSION = 2;
  private static readonly BINARY_MODEL_POINTER_SIZE = 8;
  private static readonly BINARY_MODEL_LONG_SIZE = 8;
  private static readonly BINARY_MODEL_PARSE_SNAPSHOT_CONTEXT_SIZE = 120;

  private constructor() {
  }

  private static readFully(input: InputStream | null, buffer: Uint8Array, length: number): number {
    if (input === null || length <= 0) {
      return 0;
    }

    let offset = 0;
    let numRead = 0;
    do {
      try {
        numRead = input.readBytes(buffer, offset, length - offset);
      }
      catch (_error) {
        numRead = -1;
      }
      if (numRead <= 0) {
        break;
      }
      offset += numRead;
    } while (offset < length && numRead >= 0);

    return offset;
  }

  private static bytesAsDataView(bytes: Uint8Array): DataView {
    return new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  }

  private static int64BytesToNumberLE(bytes: Uint8Array): number {
    const view = BinaryModelReadPrimitives.bytesAsDataView(bytes);
    try {
      return Number(view.getBigInt64(0, true));
    }
    catch (_error) {
      const low = view.getUint32(0, true);
      const high = view.getInt32(4, true);
      return low + high * 4294967296.0;
    }
  }

  public static reportReadError(routine: string, message: string): boolean {
    Logger.reportMessage(null, Logger.ERROR, routine, JavaString.format("%s", message).toString());
    return false;
  }

  public static initializeArrayList<T>(list: T[] | null, count: number, initialValue: T, what: string): boolean {
    if (list === null) {
      return BinaryModelReadPrimitives.reportReadError(
        "BinaryModelReadPrimitives::initializeArrayList",
        "Null list pointer"
      );
    }
    if (count < 0) {
      Logger.reportMessage(null, Logger.ERROR, "BinaryModelReadPrimitives::initializeArrayList", JavaString.format("Negative count while reading binary model (%s)", what).toString());
      return false;
    }

    for (let i = 0; i < count; i++) {
      list.push(initialValue);
    }
    return true;
  }

  public static releaseIndexListRecord(record: BinaryModelIndexListRef | null): void {
    if (record === null) {
      return;
    }
    if (record.indices !== null) {
      record.indices.length = 0;
      record.indices = null;
    }
    record.isNull = true;
  }

  /**
  A text field of fixed width; the text ends at its first zero
  */
  public static readFixedText(input: InputStream | null, width: number): string {
    const field = new Uint8Array(width);
    BinaryModelReadPrimitives.readBytes(input, field, width);
    let length = 0;
    while (length < width && field[length] !== 0) {
      length++;
    }
    return Buffer.from(field.subarray(0, length)).toString("utf8");
  }

  public static readBytes(input: InputStream | null, buffer: Uint8Array | null, length: number): void {
    if (length <= 0 || buffer === null) {
      return;
    }

    if (length > buffer.length) {
      Logger.reportMessage(null, Logger.ERROR, "BinaryModelReadPrimitives::readBytes", "Requested length exceeds destination buffer");
      length = buffer.length;
    }

    const offset = BinaryModelReadPrimitives.readFully(input, buffer, length);
    if (offset < length) {
      for (let i = offset; i < length; i++) {
        buffer[i] = 0;
      }
      Logger.reportMessage(null, Logger.ERROR, "BinaryModelReadPrimitives::readBytes", JavaString.format("could not read requested length (%d/%d)", offset, length).toString());
    }
  }

  public static readBytesChunked(input: InputStream | null, buffer: Uint8Array | null, length: number): boolean {
    if (length <= 0) {
      return true;
    }
    if (buffer === null) {
      return BinaryModelReadPrimitives.reportReadError(
        "BinaryModelReadPrimitives::readBytesChunked",
        "Null input buffer"
      );
    }
    if (length > buffer.length) {
      return BinaryModelReadPrimitives.reportReadError(
        "BinaryModelReadPrimitives::readBytesChunked",
        "Requested length exceeds destination buffer"
      );
    }

    let offset = 0;
    const maxChunk = 2147483647;
    while (offset < length) {
      const remaining = length - offset;
      const chunk = remaining < maxChunk ? remaining : maxChunk;
      const chunkBuffer = new Uint8Array(chunk);
      BinaryModelReadPrimitives.readBytes(input, chunkBuffer, chunk);
      buffer.set(chunkBuffer, offset);
      offset += chunk;
    }

    return true;
  }

  public static readByte(input: InputStream | null): number {
    const value = new Uint8Array(1);
    BinaryModelReadPrimitives.readBytes(input, value, 1);
    return value[0]!;
  }

  public static readBool(input: InputStream | null): boolean {
    return BinaryModelReadPrimitives.readByte(input) !== 0;
  }

  public static readInt16LE(input: InputStream | null): number {
    const value = new Uint8Array(2);
    BinaryModelReadPrimitives.readBytes(input, value, 2);
    return BinaryModelReadPrimitives.bytesAsDataView(value).getInt16(0, true);
  }

  public static readInt32LE(input: InputStream | null): number {
    const value = new Uint8Array(4);
    BinaryModelReadPrimitives.readBytes(input, value, 4);
    return BinaryModelReadPrimitives.bytesAsDataView(value).getInt32(0, true);
  }

  public static readInt64LE(input: InputStream | null): number {
    const bytes = new Uint8Array(8);
    BinaryModelReadPrimitives.readBytes(input, bytes, 8);
    return BinaryModelReadPrimitives.int64BytesToNumberLE(bytes);
  }

  public static readFloatLE(input: InputStream | null): number {
    const value = new Uint8Array(4);
    BinaryModelReadPrimitives.readBytes(input, value, 4);
    return BinaryModelReadPrimitives.bytesAsDataView(value).getFloat32(0, true);
  }

  public static readDoubleLE(input: InputStream | null): number {
    const value = new Uint8Array(8);
    BinaryModelReadPrimitives.readBytes(input, value, 8);
    return BinaryModelReadPrimitives.bytesAsDataView(value).getFloat64(0, true);
  }

  public static expectTag(input: InputStream | null, expected: string | null): boolean {
    const tag = new Uint8Array(4);
    BinaryModelReadPrimitives.readBytes(input, tag, 4);

    if (expected === null || expected.length !== 4) {
      return BinaryModelReadPrimitives.reportReadError(
        "BinaryModelReadPrimitives::expectTag",
        "Unexpected section tag while reading binary model"
      );
    }

    if (
      tag[0] !== expected.charCodeAt(0)
      || tag[1] !== expected.charCodeAt(1)
      || tag[2] !== expected.charCodeAt(2)
      || tag[3] !== expected.charCodeAt(3)
    ) {
      return BinaryModelReadPrimitives.reportReadError(
        "BinaryModelReadPrimitives::expectTag",
        "Unexpected section tag while reading binary model"
      );
    }

    return true;
  }

  public static readNonNegativeCount(input: InputStream | null, what: string, count: number[] | null): boolean {
    if (count === null || count.length === 0) {
      return BinaryModelReadPrimitives.reportReadError(
        "BinaryModelReadPrimitives::readNonNegativeCount",
        "Null output count pointer"
      );
    }

    count[0] = BinaryModelReadPrimitives.readInt32LE(input);
    if (count[0] < 0) {
      Logger.reportMessage(null, Logger.ERROR, "BinaryModelReadPrimitives::readNonNegativeCount", JavaString.format("Negative count while reading binary model (%s)", what).toString());
      return false;
    }

    return true;
  }

  public static readNullableString(
    input: InputStream | null,
    value: Array<string | null> | null,
    hasValue: boolean[] | null
  ): boolean {
    if (value === null || value.length === 0 || hasValue === null || hasValue.length === 0) {
      return BinaryModelReadPrimitives.reportReadError(
        "BinaryModelReadPrimitives::readNullableString",
        "Null string output pointer"
      );
    }

    value[0] = null;
    hasValue[0] = false;

    const size = BinaryModelReadPrimitives.readInt32LE(input);
    if (size === -1) {
      return true;
    }
    if (size < -1) {
      return BinaryModelReadPrimitives.reportReadError(
        "BinaryModelReadPrimitives::readNullableString",
        "Invalid negative string size"
      );
    }

    const bytes = new Uint8Array(size);
    if (size > 0) {
      BinaryModelReadPrimitives.readBytes(input, bytes, size);
    }

    value[0] = Buffer.from(bytes).toString("utf8");
    hasValue[0] = true;
    return true;
  }

  public static duplicateNullableString(
    hasValue: boolean,
    value: string | null,
    text: Array<string | null> | null
  ): boolean {
    if (text === null || text.length === 0) {
      return BinaryModelReadPrimitives.reportReadError(
        "BinaryModelReadPrimitives::duplicateNullableString",
        "Null output string pointer"
      );
    }

    text[0] = null;
    if (!hasValue || value === null) {
      return true;
    }
    text[0] = `${value}`;
    return true;
  }

  public static readColor(input: InputStream | null, color: ColorRgbMutable | null): boolean {
    if (color === null) {
      return BinaryModelReadPrimitives.reportReadError(
        "BinaryModelReadPrimitives::readColor",
        "Null color output pointer"
      );
    }

    color.r = BinaryModelReadPrimitives.readFloatLE(input);
    color.g = BinaryModelReadPrimitives.readFloatLE(input);
    color.b = BinaryModelReadPrimitives.readFloatLE(input);
    return true;
  }

  /**
  @param vector one-element holder (C++ `Vector3Dd *`)
  */
  public static readVector(input: InputStream | null, vector: Vector3Dd[] | null): boolean {
    if (vector === null) {
      return BinaryModelReadPrimitives.reportReadError(
        "BinaryModelReadPrimitives::readVector",
        "Null vector output pointer"
      );
    }

    const x = BinaryModelReadPrimitives.readFloatLE(input);
    const y = BinaryModelReadPrimitives.readFloatLE(input);
    const z = BinaryModelReadPrimitives.readFloatLE(input);
    vector[0] = new Vector3Dd(x, y, z);
    return true;
  }

  public static readBoundingBoxCoordinates(input: InputStream | null, coordinates: number[] | null): boolean {
    if (coordinates === null || coordinates.length < 6) {
      return BinaryModelReadPrimitives.reportReadError(
        "BinaryModelReadPrimitives::readBoundingBoxCoordinates",
        "Null bounding box coordinate buffer"
      );
    }

    for (let i = 0; i < 6; i++) {
      coordinates[i] = BinaryModelReadPrimitives.readFloatLE(input);
    }

    return true;
  }

  /**
  Sets the box from the six coordinates BinaryModelSerializer.writeBoundingBox
  writes. C++ writes the box through its pointer; the immutable box of the
  TypeScript port goes back in the first element of the holder
  */
  public static setBoundingBoxFromCoordinates(boundingBox: AxisAlignedBoundingBox[] | null, coordinates: number[] | null): boolean {
    if (boundingBox === null || coordinates === null || coordinates.length < 6) {
      return BinaryModelReadPrimitives.reportReadError(
        "BinaryModelReadPrimitives::setBoundingBoxFromCoordinates",
        "Invalid bounding box assignment"
      );
    }

    // Layout written by BinaryModelSerializer.writeBoundingBox: the minimum
    // corner, then the maximum corner
    const minPoint = new Vector3Dd(coordinates[0]!, coordinates[1]!, coordinates[2]!);
    const maxPoint = new Vector3Dd(coordinates[3]!, coordinates[4]!, coordinates[5]!);
    boundingBox[0] = AxisAlignedBoundingBox.empty().expandedBy(minPoint).expandedBy(maxPoint);

    return true;
  }

  public static readIndexList(
    input: InputStream | null,
    what: string,
    record: BinaryModelIndexListRef | null
  ): boolean {
    if (record === null) {
      return BinaryModelReadPrimitives.reportReadError(
        "BinaryModelReadPrimitives::readIndexList",
        "Null output record"
      );
    }

    record.isNull = false;
    record.indices = null;

    const count = BinaryModelReadPrimitives.readInt32LE(input);
    if (count === -1) {
      record.isNull = true;
      return true;
    }
    if (count < -1) {
      Logger.reportMessage(null, Logger.ERROR, "BinaryModelReadPrimitives::readIndexList", JavaString.format("Negative index list count while reading binary model (%s)", what).toString());
      return false;
    }

    const indices: number[] = [];
    for (let i = 0; i < count; i++) {
      indices.push(BinaryModelReadPrimitives.readInt32LE(input));
    }
    record.indices = indices;

    return true;
  }

  public static pointerFromIndex<T>(
    values: Array<T | null> | null,
    index: number,
    what: string,
    result: BinaryModelReadPrimitives.Out<T | null> | null
  ): boolean {
    if (result === null) {
      return BinaryModelReadPrimitives.reportReadError(
        "BinaryModelReadPrimitives::pointerFromIndex",
        "Null output pointer"
      );
    }

    result.value = null;
    if (index === -1) {
      return true;
    }

    if (values === null || index < 0 || index >= values.length) {
      Logger.reportMessage(null, Logger.ERROR, "BinaryModelReadPrimitives::pointerFromIndex", JavaString.format("Out of range index while reading binary model (%s)", what).toString());
      return false;
    }

    result.value = values[index] ?? null;
    return true;
  }

  public static arrayListFromIndices<T>(
    record: BinaryModelIndexListRef | null,
    values: Array<T | null> | null,
    what: string,
    result: BinaryModelReadPrimitives.Out<Array<T | null> | null> | null
  ): boolean {
    if (result === null) {
      return BinaryModelReadPrimitives.reportReadError(
        "BinaryModelReadPrimitives::arrayListFromIndices",
        "Null output pointer"
      );
    }

    result.value = null;
    if (record === null || record.isNull) {
      return true;
    }
    if (record.indices === null) {
      return BinaryModelReadPrimitives.reportReadError(
        "BinaryModelReadPrimitives::arrayListFromIndices",
        "Missing index list while reading binary model"
      );
    }

    const list: Array<T | null> = [];
    const element = new BinaryModelReadPrimitives.Out<T | null>();
    for (let i = 0; i < record.indices.length; i++) {
      if (!BinaryModelReadPrimitives.pointerFromIndex(values, record.indices[i]!, what, element)) {
        return false;
      }
      list.push(element.value);
    }

    result.value = list;
    return true;
  }

  public static validateBinaryHeader(input: InputStream | null): boolean {
    const magic = new Uint8Array(16);
    BinaryModelReadPrimitives.readBytes(input, magic, 16);
    for (let i = 0; i < 16; i++) {
      if (magic[i] !== BinaryModelReadPrimitives.BINARY_MODEL_MAGIC[i]) {
        return BinaryModelReadPrimitives.reportReadError(
          "BinaryModelReadPrimitives::validateBinaryHeader",
          "Invalid binary model magic header"
        );
      }
    }

    const version = BinaryModelReadPrimitives.readInt32LE(input);
    if (version !== BinaryModelReadPrimitives.BINARY_MODEL_VERSION) {
      return BinaryModelReadPrimitives.reportReadError(
        "BinaryModelReadPrimitives::validateBinaryHeader",
        "Unsupported binary model version"
      );
    }

    const pointerSize = BinaryModelReadPrimitives.readInt32LE(input);
    const longSize = BinaryModelReadPrimitives.readInt32LE(input);
    const modelSize = BinaryModelReadPrimitives.readInt32LE(input);

    if (
      pointerSize !== BinaryModelReadPrimitives.BINARY_MODEL_POINTER_SIZE
      || longSize !== BinaryModelReadPrimitives.BINARY_MODEL_LONG_SIZE
      || modelSize !== BinaryModelReadPrimitives.BINARY_MODEL_PARSE_SNAPSHOT_CONTEXT_SIZE
    ) {
      return BinaryModelReadPrimitives.reportReadError(
        "BinaryModelReadPrimitives::validateBinaryHeader",
        "Incompatible binary model platform/type sizes"
      );
    }

    return true;
  }

  public static populateModelStrings(model: ParseSnapshotContext | null, record: BinaryModelSnapshotRecordData): boolean {
    if (model === null) {
      return BinaryModelReadPrimitives.reportReadError(
        "BinaryModelReadPrimitives::populateModelStrings",
        "Null model in string population"
      );
    }

    // An absent name is an empty one in the model
    model.currentMaterialName = record.hasCurrentMaterialName && record.currentMaterialName !== null ? record.currentMaterialName : "";
    model.currentObjectName = record.hasCurrentObjectName && record.currentObjectName !== null ? record.currentObjectName : "";
    model.currentVertexName = record.hasCurrentVertexName && record.currentVertexName !== null ? record.currentVertexName : "";

    return true;
  }
}

export namespace BinaryModelReadPrimitives {
  export class Out<T> {
    public value: T | null;

    public constructor() {
      this.value = null;
    }
  }
}
