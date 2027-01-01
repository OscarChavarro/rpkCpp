import type { Vector3Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd";
import type { PhongLobe } from "@vitral/base/vsdk/toolkit/environment/material/PhongLobe";
import { MgfColor } from "@vitral/base/vsdk/toolkit/io/geometry/mgf/MgfColor";
import type { MgfMaterialComponent } from "@vitral/base/vsdk/toolkit/io/geometry/mgf/MgfMaterialComponent";
import { MgfMaterialConverter } from "@vitral/base/vsdk/toolkit/io/geometry/mgf/MgfMaterialConverter";
import type { MgfMaterialDefinition } from "@vitral/base/vsdk/toolkit/io/geometry/mgf/MgfMaterialDefinition";
import type { MgfSceneBuilder } from "@vitral/base/vsdk/toolkit/io/geometry/mgf/MgfSceneBuilder";
import type { MgfWarningReporter } from "@vitral/base/vsdk/toolkit/io/geometry/mgf/MgfWarningReporter";

/**
Where the trace goes: text written as ISO 8859-1 bytes, as the C++ trace
writes the names it reads
*/
export interface MgfTraceOutput {
  print(text: string): void;
}

/**
Scene builder that writes every call the MGF reader makes, with its arguments
and result, one line per call, and passes the call on to another builder,
whose results it returns. Doubles are written in hexadecimal, as C's %a, so
two traces are equal only when every value is equal to the bit, and this
trace can be compared with the C++ one. It is the gate of
doc/mgfPortsPlan.md. A material is written twice: the MGF record the reader
gives ("materialRecord") and its lobes by an MgfMaterialConverter, the
default one unless changed through getConverter ("defineMaterial").
*/
export class MgfTraceSceneBuilder implements MgfSceneBuilder {
  private static readonly BITS = new DataView(new ArrayBuffer(8));
  private readonly target: MgfSceneBuilder;
  private readonly output: MgfTraceOutput;
  private readonly converter: MgfMaterialConverter;

  public constructor(inTarget: MgfSceneBuilder, inOutput: MgfTraceOutput) {
    this.target = inTarget;
    this.output = inOutput;
    this.converter = new MgfMaterialConverter();
  }

  /**
  A double as glibc's printf("%a"): "0x1.8p+1", "-0x0p+0",
  "0x0.0000000000001p-1022" for subnormals, "inf" and "nan"
  */
  public static hex(value: number): string {
    MgfTraceSceneBuilder.BITS.setFloat64(0, value);
    const bits = MgfTraceSceneBuilder.BITS.getBigUint64(0);
    const sign = (bits >> 63n) !== 0n ? "-" : "";
    const exponent = Number((bits >> 52n) & 0x7ffn);
    const mantissa = bits & 0xfffffffffffffn;
    if (exponent === 0x7ff) {
      return mantissa === 0n ? sign + "inf" : sign + "nan";
    }
    const digits = mantissa.toString(16).padStart(13, "0").replace(/0+$/, "");
    const fraction = digits.length === 0 ? "" : "." + digits;
    if (exponent === 0) {
      if (mantissa === 0n) {
        return sign + "0x0p+0";
      }
      return sign + "0x0" + fraction + "p-1022";
    }
    const e = exponent - 1023;
    return sign + "0x1" + fraction + "p" + (e < 0 ? "-" : "+") + Math.abs(e);
  }

  private writeLobe(label: string, lobe: PhongLobe | null): void {
    const hex = MgfTraceSceneBuilder.hex;
    if (lobe === null) {
      this.output.print(" " + label + "=none");
      return;
    }
    const d = lobe.getDiffuse();
    const s = lobe.getNonDiffuse();
    this.output.print(" " + label + "=(" + hex(d.getR()) + " " + hex(d.getG()) + " " + hex(d.getB()) +
      " | " + hex(s.getR()) + " " + hex(s.getG()) + " " + hex(s.getB()) + " | " + hex(lobe.getExponent()) + ")");
  }

  /**
  A component: value, roughness, the representations the color was given in,
  and its (x, y), efficacy and spectrum, all computed
  */
  private writeComponent(label: string, component: MgfMaterialComponent): void {
    const hex = MgfTraceSceneBuilder.hex;
    const given = component.getColor();
    const color = given.withRepresentation(MgfColor.XY_IS_SET | MgfColor.SPECTRUM_IS_SET | MgfColor.EFFICACY_IS_SET);
    let line = " " + label + "=(" + hex(component.getValue()) + " " + hex(component.getRoughness()) +
      " | flags=" + given.getFlags().toString(8) +
      " xy=(" + hex(color.getChromaticityX()) + " " + hex(color.getChromaticityY()) +
      ") eff=" + hex(color.getEfficacyInLumensPerWatt()) + " spectrum=";
    for (let i = 0; i < MgfColor.NUMBER_OF_SPECTRAL_SAMPLES; i++) {
      line += (i === 0 ? "" : ",") + color.getSample(i);
    }
    line += ")";
    this.output.print(line);
  }

  private writeRecord(definition: MgfMaterialDefinition): void {
    const hex = MgfTraceSceneBuilder.hex;
    const material = definition.getMaterial();
    this.output.print("materialRecord '" + definition.getName() + "' sides=" + (material.isSided() ? 1 : 2) +
      " ir=(" + hex(material.getRefractionIndexReal()) + " " + hex(material.getRefractionIndexImaginary()) + ")");
    this.writeComponent("rd", material.getDiffuseReflection());
    this.writeComponent("td", material.getDiffuseTransmission());
    this.writeComponent("ed", material.getDiffuseEmission());
    this.writeComponent("rs", material.getSpecularReflection());
    this.writeComponent("ts", material.getSpecularTransmission());
    this.output.print("\n");
  }

  public getConverter(): MgfMaterialConverter {
    return this.converter;
  }

  public defineMaterial(definition: MgfMaterialDefinition, warnings: MgfWarningReporter): number {
    const hex = MgfTraceSceneBuilder.hex;
    const handle = this.target.defineMaterial(definition, warnings);
    this.writeRecord(definition);
    const material = this.converter.convert(definition, null);
    this.output.print("defineMaterial '" + definition.getName() + "'");
    this.writeLobe("emission", material.getEmission());
    this.writeLobe("reflection", material.getReflection());
    this.writeLobe("transmission", material.getTransmission());
    this.output.print(" ir=(" + hex(material.getStoredRefractionIndexReal()) + " " + hex(material.getStoredRefractionIndexImaginary()) +
      ") sided=" + (definition.isSided() ? 1 : 0) + " -> " + handle + "\n");
    return handle;
  }

  public selectMaterial(materialHandle: number): void {
    this.output.print("selectMaterial " + materialHandle + "\n");
    this.target.selectMaterial(materialHandle);
  }

  public beginSurface(): void {
    this.output.print("beginSurface\n");
    this.target.beginSurface();
  }

  public endSurface(objectName: string): boolean {
    const kept = this.target.endSurface(objectName);
    this.output.print("endSurface '" + objectName + "' -> " + (kept ? 1 : 0) + "\n");
    return kept;
  }

  public beginObject(): boolean {
    const opened = this.target.beginObject();
    this.output.print("beginObject -> " + (opened ? 1 : 0) + "\n");
    return opened;
  }

  public endObject(): number {
    const result = this.target.endObject();
    this.output.print("endObject -> " + result + "\n");
    return result;
  }

  public beginScene(): void {
    this.output.print("beginScene\n");
    this.target.beginScene();
  }

  public endScene(): void {
    this.output.print("endScene\n");
    this.target.endScene();
  }

  public addVertex(point: Vector3Dd, normal: Vector3Dd | null): number {
    const hex = MgfTraceSceneBuilder.hex;
    const handle = this.target.addVertex(point, normal);
    let line = "addVertex (" + hex(point.x()) + " " + hex(point.y()) + " " + hex(point.z()) + ")";
    if (normal !== null) {
      line += " n=(" + hex(normal.x()) + " " + hex(normal.y()) + " " + hex(normal.z()) + ")";
    }
    line += " -> " + handle + "\n";
    this.output.print(line);
    return handle;
  }

  public addBackVertex(vertexHandle: number): void {
    this.output.print("addBackVertex " + vertexHandle + "\n");
    this.target.addBackVertex(vertexHandle);
  }

  public addFace(numberOfVertices: number, vertexHandles: number[], reversed: boolean, withBackFace: boolean): void {
    let line = "addFace";
    for (let i = 0; i < numberOfVertices; i++) {
      line += " " + vertexHandles[i];
    }
    line += " reversed=" + (reversed ? 1 : 0) + " back=" + (withBackFace ? 1 : 0) + "\n";
    this.output.print(line);
    this.target.addFace(numberOfVertices, vertexHandles, reversed, withBackFace);
  }
}
