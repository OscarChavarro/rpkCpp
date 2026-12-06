import { BufferedInputStream } from "vitral/dist/java/io/BufferedInputStream";
import type { InputStream } from "vitral/dist/java/io/InputStream";
import { String as JavaString } from "vitral/dist/java/lang/String";
import { Logger } from "vitral/dist/vsdk/toolkit/common/logging/Logger";
import { Vector3Dd } from "vitral/dist/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import { FilePersistenceElement } from "vitral/dist/vsdk/toolkit/io/FilePersistenceElement";
import { PersistenceStatus } from "vitral/dist/vsdk/toolkit/io/PersistenceStatus";
import { File } from "../../../../java/io/File";
import { FileInputStream } from "../../../../java/io/FileInputStream";
import { ColorRgbMutable } from "../../common/color/ColorRgbMutable";
import { MgfMaterialDefinition } from "../mgfBuilder/MgfMaterialDefinition";
import { MgfMaterialLobe } from "../mgfBuilder/MgfMaterialLobe";
import type { MgfSceneBuilder } from "../mgfBuilder/MgfSceneBuilder";
import { MgfSceneBuildFormat } from "./MgfSceneBuildFormat";

/**
Reads a scene build file (MgfSceneBuildFormat) and makes its calls, in
order, on a scene builder: the builder builds the same scene as from the MGF
file the build file was written from. The calls are checked before they are
made (known codes, vertex and material handles already created, 3 or 4
vertices per face), so a damaged file stops the reading with a message
instead of reaching the builder.

The values read are given back through one-element arrays.
*/
export class MgfSceneBuildReader {
  private readonly input: InputStream;
  private readonly fileName: string;
  private readonly builder: MgfSceneBuilder;
  private numberOfMaterials: number;
  private numberOfVertices: number;
  private numberOfCalls: number;

  private constructor(
    inInput: InputStream,
    inFileName: string,
    inBuilder: MgfSceneBuilder,
  ) {
    this.input = inInput;
    this.fileName = inFileName;
    this.builder = inBuilder;
    this.numberOfMaterials = 0;
    this.numberOfVertices = 0;
    this.numberOfCalls = 0;
  }

  private static sameBytes(a: Uint8Array, b: Uint8Array): boolean {
    if (a.length !== b.length) {
      return false;
    }
    for (let i = 0; i < a.length; i++) {
      if (a[i] !== b[i]) {
        return false;
      }
    }
    return true;
  }

  private static readHeader(
    input: InputStream,
    fileName: string,
    reportProblems: boolean,
  ): boolean {
    const magic = new Uint8Array(16);
    if (
      FilePersistenceElement.readBytesChecked(input, magic, 16) !==
      PersistenceStatus.PERSISTENCE_OK
    ) {
      if (reportProblems) {
        Logger.reportMessage(
          null,
          Logger.ERROR,
          "MgfSceneBuildReader::read",
          JavaString.format(
            "'%s' is too short for a scene build file",
            fileName,
          ).toString(),
        );
      }
      return false;
    }
    if (!MgfSceneBuildReader.sameBytes(magic, MgfSceneBuildFormat.MAGIC)) {
      if (reportProblems) {
        if (
          MgfSceneBuildReader.sameBytes(
            magic,
            MgfSceneBuildFormat.MODEL_SNAPSHOT_MAGIC,
          )
        ) {
          Logger.reportMessage(
            null,
            Logger.ERROR,
            "MgfSceneBuildReader::read",
            JavaString.format(
              "'%s' is a binary model of the former format (RPK_MGF_BIN_1), which is not read any more: write it again with -obf from its MGF file",
              fileName,
            ).toString(),
          );
        } else {
          Logger.reportMessage(
            null,
            Logger.ERROR,
            "MgfSceneBuildReader::read",
            JavaString.format(
              "'%s' is not a scene build file",
              fileName,
            ).toString(),
          );
        }
      }
      return false;
    }
    const version = [0];
    if (
      FilePersistenceElement.readInt32LE(input, version) !==
        PersistenceStatus.PERSISTENCE_OK ||
      version[0] !== MgfSceneBuildFormat.VERSION
    ) {
      if (reportProblems) {
        Logger.reportMessage(
          null,
          Logger.ERROR,
          "MgfSceneBuildReader::read",
          JavaString.format(
            "'%s': unsupported scene build file version %d (this program reads version %d)",
            fileName,
            version[0]!,
            MgfSceneBuildFormat.VERSION,
          ).toString(),
        );
      }
      return false;
    }
    return true;
  }

  private static isReadableFile(fileName: string): boolean {
    const file = new File(fileName);
    const readable = file.exists() && file.canRead() && file.isFile();
    file.dispose();
    return readable;
  }

  /**
  True when the file starts with the header of a build file
  */
  public static isBuildFile(fileName: string | null): boolean {
    if (fileName === null || fileName.length === 0) {
      return false;
    }
    if (!MgfSceneBuildReader.isReadableFile(fileName)) {
      return false;
    }
    const fileInput = new FileInputStream(fileName);
    try {
      return MgfSceneBuildReader.readHeader(fileInput, fileName, false);
    } finally {
      fileInput.close();
    }
  }

  /**
  False, with a message, when the file can not be read or is not a valid
  build file; the builder may then hold part of the scene
  */
  public static read(
    fileName: string | null,
    builder: MgfSceneBuilder | null,
  ): boolean {
    if (fileName === null || fileName.length === 0 || builder === null) {
      return false;
    }
    if (!MgfSceneBuildReader.isReadableFile(fileName)) {
      Logger.reportMessage(
        null,
        Logger.ERROR,
        "MgfSceneBuildReader::read",
        JavaString.format("Can not read '%s'", fileName).toString(),
      );
      return false;
    }
    const fileInput = new FileInputStream(fileName);
    try {
      const input = new BufferedInputStream(fileInput);
      if (!MgfSceneBuildReader.readHeader(input, fileName, true)) {
        return false;
      }
      const reader = new MgfSceneBuildReader(input, fileName, builder);
      return reader.readCalls();
    } finally {
      fileInput.close();
    }
  }

  private fail(problem: string): boolean {
    Logger.reportMessage(
      null,
      Logger.ERROR,
      "MgfSceneBuildReader::read",
      JavaString.format(
        "'%s', call %d: %s",
        this.fileName,
        this.numberOfCalls,
        problem,
      ).toString(),
    );
    return false;
  }

  private readByte(value: number[]): boolean {
    if (
      FilePersistenceElement.readUnsignedInt8(this.input, value) !==
      PersistenceStatus.PERSISTENCE_OK
    ) {
      return this.fail("the file ends inside a call");
    }
    return true;
  }

  private readFlag(value: boolean[]): boolean {
    const byte = [0];
    if (!this.readByte(byte)) {
      return false;
    }
    if (byte[0] !== 0 && byte[0] !== 1) {
      return this.fail("a flag is neither 0 nor 1");
    }
    value[0] = byte[0] === 1;
    return true;
  }

  private readInt(value: number[]): boolean {
    if (
      FilePersistenceElement.readInt32LE(this.input, value) !==
      PersistenceStatus.PERSISTENCE_OK
    ) {
      return this.fail("the file ends inside a call");
    }
    return true;
  }

  private readDouble(value: number[]): boolean {
    const bytes = new Uint8Array(8);
    if (
      FilePersistenceElement.readBytesChecked(this.input, bytes, 8) !==
      PersistenceStatus.PERSISTENCE_OK
    ) {
      return this.fail("the file ends inside a call");
    }
    value[0] = FilePersistenceElement.byteArray2doubleLE(bytes, 0);
    return true;
  }

  /**
  One character per byte (ISO-8859-1), as the MGF reader of this port reads
  its file
  */
  private readString(text: string[]): boolean {
    const length = [0];
    if (!this.readInt(length)) {
      return false;
    }
    if (
      length[0]! < 0 ||
      length[0]! > MgfSceneBuildFormat.MAXIMUM_STRING_BYTES
    ) {
      return this.fail("string length out of range");
    }
    const characters = new Uint8Array(length[0]!);
    if (
      FilePersistenceElement.readBytesChecked(
        this.input,
        characters,
        length[0]!,
      ) !== PersistenceStatus.PERSISTENCE_OK
    ) {
      return this.fail("the file ends inside a string");
    }
    // As the C string of C++, the text ends at its first zero byte
    let end = 0;
    while (end < characters.length && characters[end] !== 0) {
      end++;
    }
    text[0] = Buffer.from(characters.subarray(0, end)).toString("latin1");
    return true;
  }

  /**
  The non-diffuse color of the format is the specular color of the lobe
  */
  private readLobe(lobe: Array<MgfMaterialLobe | null>): boolean {
    lobe[0] = null;
    const present = [false];
    if (!this.readFlag(present)) {
      return false;
    }
    if (!present[0]) {
      return true;
    }
    const values: number[] = [0, 0, 0, 0, 0, 0, 0];
    const value = [0];
    for (let i = 0; i < 7; i++) {
      if (!this.readDouble(value)) {
        return false;
      }
      values[i] = value[0]!;
    }
    lobe[0] = new MgfMaterialLobe(
      new ColorRgbMutable(values[0]!, values[1]!, values[2]!),
      new ColorRgbMutable(values[3]!, values[4]!, values[5]!),
      values[6]!,
    );
    return true;
  }

  private readMaterial(): boolean {
    const name = [""];
    const sided = [false];
    const emission: Array<MgfMaterialLobe | null> = [null];
    const reflection: Array<MgfMaterialLobe | null> = [null];
    const transmission: Array<MgfMaterialLobe | null> = [null];
    const refractionIndexReal = [0.0];
    const refractionIndexImaginary = [0.0];
    const ok =
      this.readString(name) &&
      this.readFlag(sided) &&
      this.readLobe(emission) &&
      this.readLobe(reflection) &&
      this.readLobe(transmission) &&
      this.readDouble(refractionIndexReal) &&
      this.readDouble(refractionIndexImaginary);
    if (!ok) {
      return false;
    }
    // The definition adopts the lobes
    const definition = new MgfMaterialDefinition(
      name[0]!,
      emission[0] ?? null,
      reflection[0] ?? null,
      transmission[0] ?? null,
      refractionIndexReal[0]!,
      refractionIndexImaginary[0]!,
      sided[0]!,
    );
    this.builder.defineMaterial(definition);
    this.numberOfMaterials++;
    return true;
  }

  private readVertexIndex(vertexIndex: number[]): boolean {
    if (!this.readInt(vertexIndex)) {
      return false;
    }
    if (vertexIndex[0]! < 0 || vertexIndex[0]! >= this.numberOfVertices) {
      return this.fail("vertex index out of range");
    }
    return true;
  }

  private readVertex(): boolean {
    const values: number[] = [0, 0, 0, 0, 0, 0];
    const value = [0];
    const hasNormal = [false];
    for (let i = 0; i < 3; i++) {
      if (!this.readDouble(value)) {
        return false;
      }
      values[i] = value[0]!;
    }
    if (!this.readFlag(hasNormal)) {
      return false;
    }
    if (hasNormal[0]) {
      for (let i = 3; i < 6; i++) {
        if (!this.readDouble(value)) {
          return false;
        }
        values[i] = value[0]!;
      }
    }
    const point = new Vector3Dd(values[0]!, values[1]!, values[2]!);
    if (hasNormal[0]) {
      const normal = new Vector3Dd(values[3]!, values[4]!, values[5]!);
      this.builder.addVertex(point, normal);
    } else {
      this.builder.addVertex(point, null);
    }
    this.numberOfVertices++;
    return true;
  }

  private readFace(): boolean {
    const numberOfFaceVertices = [0];
    if (!this.readByte(numberOfFaceVertices)) {
      return false;
    }
    if (numberOfFaceVertices[0] !== 3 && numberOfFaceVertices[0] !== 4) {
      return this.fail("a face has neither 3 nor 4 vertices");
    }
    const vertexHandles: number[] = [-1, -1, -1, -1];
    const vertexHandle = [0];
    for (let i = 0; i < numberOfFaceVertices[0]; i++) {
      if (!this.readVertexIndex(vertexHandle)) {
        return false;
      }
      vertexHandles[i] = vertexHandle[0]!;
    }
    const reversed = [false];
    const withBackFace = [false];
    if (!this.readFlag(reversed) || !this.readFlag(withBackFace)) {
      return false;
    }
    this.builder.addFace(
      numberOfFaceVertices[0],
      vertexHandles,
      reversed[0]!,
      withBackFace[0]!,
    );
    return true;
  }

  private readCall(call: number): boolean {
    switch (call) {
      case MgfSceneBuildFormat.CALL_BEGIN_SCENE:
        this.builder.beginScene();
        return true;
      case MgfSceneBuildFormat.CALL_DEFINE_MATERIAL:
        return this.readMaterial();
      case MgfSceneBuildFormat.CALL_SELECT_MATERIAL: {
        const materialHandle = [0];
        if (!this.readInt(materialHandle)) {
          return false;
        }
        if (
          materialHandle[0]! < -1 ||
          materialHandle[0]! >= this.numberOfMaterials
        ) {
          return this.fail("material handle out of range");
        }
        this.builder.selectMaterial(materialHandle[0]!);
        return true;
      }
      case MgfSceneBuildFormat.CALL_BEGIN_SURFACE:
        this.builder.beginSurface();
        return true;
      case MgfSceneBuildFormat.CALL_END_SURFACE: {
        const objectName = [""];
        if (!this.readString(objectName)) {
          return false;
        }
        this.builder.endSurface(objectName[0]!);
        return true;
      }
      case MgfSceneBuildFormat.CALL_BEGIN_OBJECT:
        this.builder.beginObject();
        return true;
      case MgfSceneBuildFormat.CALL_END_OBJECT:
        this.builder.endObject();
        return true;
      case MgfSceneBuildFormat.CALL_ADD_VERTEX:
        return this.readVertex();
      case MgfSceneBuildFormat.CALL_ADD_BACK_VERTEX: {
        const vertexIndex = [0];
        if (!this.readVertexIndex(vertexIndex)) {
          return false;
        }
        this.builder.addBackVertex(vertexIndex[0]!);
        return true;
      }
      case MgfSceneBuildFormat.CALL_ADD_FACE:
        return this.readFace();
      default:
        return this.fail("unknown call code");
    }
  }

  private readCalls(): boolean {
    while (true) {
      const call = [0];
      if (
        FilePersistenceElement.readUnsignedInt8(this.input, call) !==
        PersistenceStatus.PERSISTENCE_OK
      ) {
        return this.fail("the file ends before the end of the scene");
      }
      this.numberOfCalls++;
      if (call[0] === MgfSceneBuildFormat.CALL_END_SCENE) {
        this.builder.endScene();
        return true;
      }
      if (!this.readCall(call[0]!)) {
        return false;
      }
    }
  }
}
