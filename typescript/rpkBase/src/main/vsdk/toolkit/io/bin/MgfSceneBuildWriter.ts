import { ByteArrayOutputStream } from "vitral/dist/java/io/ByteArrayOutputStream";
import { String as JavaString } from "vitral/dist/java/lang/String";
import { Logger } from "vitral/dist/vsdk/toolkit/common/logging/Logger";
import type { Vector3Dd } from "vitral/dist/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import { FilePersistenceElement } from "vitral/dist/vsdk/toolkit/io/FilePersistenceElement";
import { FileOutputStream } from "../../../../java/io/FileOutputStream";
import type { MgfMaterialDefinition } from "../mgfBuilder/MgfMaterialDefinition";
import type { MgfMaterialLobe } from "../mgfBuilder/MgfMaterialLobe";
import { MgfSceneBuilder } from "../mgfBuilder/MgfSceneBuilder";
import { MgfSceneBuildFormat } from "./MgfSceneBuildFormat";

/**
A scene builder that builds the scene build file (MgfSceneBuildFormat) of
the calls it receives, in memory; save writes it. Its results follow the
MgfSceneBuilder contract for a builder without a nesting limit, so it can
also be the only builder of a reader.
*/
export class MgfSceneBuildWriter extends MgfSceneBuilder {
  private readonly bytes: ByteArrayOutputStream;
  private numberOfMaterials: number;
  private numberOfVertices: number;

  // For the results: faces of the open surface, and geometries kept at each
  // open object level (the top level first)
  private facesInSurface: number;
  private readonly geometriesPerLevel: number[];

  public constructor() {
    super();
    this.bytes = new ByteArrayOutputStream();
    this.numberOfMaterials = 0;
    this.numberOfVertices = 0;
    this.facesInSurface = 0;
    this.geometriesPerLevel = [];
    FilePersistenceElement.writeBytes(
      this.bytes,
      MgfSceneBuildFormat.MAGIC,
      16,
    );
    FilePersistenceElement.writeInt32LE(
      this.bytes,
      MgfSceneBuildFormat.VERSION,
    );
  }

  /**
  Writes the file; false, with a message, when it can not
  */
  public save(fileName: string): boolean {
    const output = new FileOutputStream(fileName);
    if (!output.getFD().valid()) {
      Logger.reportMessage(
        null,
        Logger.ERROR,
        "MgfSceneBuildWriter::save",
        JavaString.format(
          "Could not open output file '%s'",
          fileName,
        ).toString(),
      );
      return false;
    }
    try {
      output.write(this.bytes.toByteArray(), 0, this.bytes.size());
      output.close();
    } catch (_error) {
      Logger.reportMessage(
        null,
        Logger.ERROR,
        "MgfSceneBuildWriter::save",
        JavaString.format(
          "Could not write output file '%s'",
          fileName,
        ).toString(),
      );
      return false;
    }
    return true;
  }

  private writeCall(call: number): void {
    FilePersistenceElement.writeByte(this.bytes, call & 0xff);
  }

  private writeFlag(value: boolean): void {
    FilePersistenceElement.writeByte(this.bytes, value ? 1 : 0);
  }

  private writeDouble(value: number): void {
    FilePersistenceElement.writeDoubleLE(this.bytes, value);
  }

  /**
  One byte per character: the MGF reader of this port reads its file as
  ISO-8859-1, so these are the bytes of the MGF file, as C++ writes them
  */
  private writeString(text: string): void {
    const characters = Buffer.from(text, "latin1");
    const length = characters.length;
    FilePersistenceElement.writeInt32LE(this.bytes, length);
    FilePersistenceElement.writeBytes(this.bytes, characters, length);
  }

  /**
  The specular color of the lobe is the non-diffuse color of the format
  */
  private writeLobe(lobe: MgfMaterialLobe | null): void {
    this.writeFlag(lobe !== null);
    if (lobe === null) {
      return;
    }
    const diffuse = lobe.getDiffuse();
    const nonDiffuse = lobe.getSpecular();
    this.writeDouble(diffuse.getR());
    this.writeDouble(diffuse.getG());
    this.writeDouble(diffuse.getB());
    this.writeDouble(nonDiffuse.getR());
    this.writeDouble(nonDiffuse.getG());
    this.writeDouble(nonDiffuse.getB());
    this.writeDouble(lobe.getExponent());
  }

  public defineMaterial(definition: MgfMaterialDefinition): number {
    this.writeCall(MgfSceneBuildFormat.CALL_DEFINE_MATERIAL);
    this.writeString(definition.getName());
    this.writeFlag(definition.isSided());
    this.writeLobe(definition.getEmission());
    this.writeLobe(definition.getReflection());
    this.writeLobe(definition.getTransmission());
    this.writeDouble(definition.getRefractionIndexReal());
    this.writeDouble(definition.getRefractionIndexImaginary());
    this.numberOfMaterials++;
    return this.numberOfMaterials - 1;
  }

  public selectMaterial(materialHandle: number): void {
    this.writeCall(MgfSceneBuildFormat.CALL_SELECT_MATERIAL);
    FilePersistenceElement.writeInt32LE(this.bytes, materialHandle | 0);
  }

  public beginSurface(): void {
    this.writeCall(MgfSceneBuildFormat.CALL_BEGIN_SURFACE);
    this.facesInSurface = 0;
  }

  public endSurface(objectName: string): boolean {
    this.writeCall(MgfSceneBuildFormat.CALL_END_SURFACE);
    this.writeString(objectName);
    const kept = this.facesInSurface > 0;
    this.facesInSurface = 0;
    if (kept && this.geometriesPerLevel.length > 0) {
      const top = this.geometriesPerLevel.length - 1;
      this.geometriesPerLevel[top] = this.geometriesPerLevel[top]! + 1;
    }
    return kept;
  }

  public beginObject(): boolean {
    this.writeCall(MgfSceneBuildFormat.CALL_BEGIN_OBJECT);
    this.geometriesPerLevel.push(0);
    return true;
  }

  public endObject(): number {
    this.writeCall(MgfSceneBuildFormat.CALL_END_OBJECT);
    if (this.geometriesPerLevel.length <= 1) {
      if (this.geometriesPerLevel.length === 1) {
        this.geometriesPerLevel[0] = 0;
      }
      return MgfSceneBuilder.OBJECT_STACK_UNDERFLOW;
    }
    const top = this.geometriesPerLevel.length - 1;
    const hadGeometry = this.geometriesPerLevel[top]! > 0;
    this.geometriesPerLevel.splice(top, 1);
    if (!hadGeometry) {
      return MgfSceneBuilder.OBJECT_CLOSED_EMPTY;
    }
    this.geometriesPerLevel[top - 1] = this.geometriesPerLevel[top - 1]! + 1;
    return MgfSceneBuilder.OBJECT_CLOSED_WITH_GEOMETRY;
  }

  public beginScene(): void {
    this.writeCall(MgfSceneBuildFormat.CALL_BEGIN_SCENE);
    this.geometriesPerLevel.length = 0;
    this.geometriesPerLevel.push(0);
  }

  public endScene(): void {
    this.writeCall(MgfSceneBuildFormat.CALL_END_SCENE);
  }

  public addVertex(point: Vector3Dd, normal: Vector3Dd | null): number {
    this.writeCall(MgfSceneBuildFormat.CALL_ADD_VERTEX);
    this.writeDouble(point.x());
    this.writeDouble(point.y());
    this.writeDouble(point.z());
    this.writeFlag(normal !== null);
    if (normal !== null) {
      this.writeDouble(normal.x());
      this.writeDouble(normal.y());
      this.writeDouble(normal.z());
    }
    this.numberOfVertices++;
    return this.numberOfVertices - 1;
  }

  public addBackVertex(vertexHandle: number): void {
    this.writeCall(MgfSceneBuildFormat.CALL_ADD_BACK_VERTEX);
    FilePersistenceElement.writeInt32LE(this.bytes, vertexHandle | 0);
  }

  public addFace(
    numberOfFaceVertices: number,
    vertexHandles: number[],
    reversed: boolean,
    withBackFace: boolean,
  ): void {
    this.writeCall(MgfSceneBuildFormat.CALL_ADD_FACE);
    FilePersistenceElement.writeByte(this.bytes, numberOfFaceVertices & 0xff);
    for (let i = 0; i < numberOfFaceVertices; i++) {
      FilePersistenceElement.writeInt32LE(this.bytes, vertexHandles[i]! | 0);
    }
    this.writeFlag(reversed);
    this.writeFlag(withBackFace);
    this.facesInSurface++;
  }
}
