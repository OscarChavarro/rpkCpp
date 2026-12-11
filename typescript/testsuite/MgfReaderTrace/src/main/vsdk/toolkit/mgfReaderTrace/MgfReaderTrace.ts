import { VSDK } from "vitral/dist/vsdk/toolkit/common/VSDK";
import { MgfReader } from "vitral/dist/vsdk/toolkit/io/geometry/mgf/MgfReader";
import { MgfReaderConfiguration } from "vitral/dist/vsdk/toolkit/io/geometry/mgf/MgfReaderConfiguration";
import { MgfFileIncludeResolver } from "vitral-fs/dist/vsdk/toolkit/io/geometry/mgf/MgfFileIncludeResolver";
import { MgfRpkSceneBuilder } from "rpk-base/dist/vsdk/toolkit/scene/builder/MgfRpkSceneBuilder";
import { MgfTraceOutput, MgfTraceSceneBuilder } from "./MgfTraceSceneBuilder";

const fs = require("node:fs");

/**
Standard output in blocks of 64 KiB, written synchronously, the text as
ISO 8859-1 bytes
*/
class StandardOutputTrace implements MgfTraceOutput {
  private static readonly BLOCK_SIZE = 1 << 16;
  private readonly pending: string[] = [];
  private pendingLength = 0;

  public print(text: string): void {
    this.pending.push(text);
    this.pendingLength += text.length;
    if (this.pendingLength >= StandardOutputTrace.BLOCK_SIZE) {
      this.flush();
    }
  }

  public flush(): void {
    const bytes = Buffer.from(this.pending.join(""), "latin1");
    let offset = 0;
    while (offset < bytes.length) {
      offset += fs.writeSync(1, bytes, offset, bytes.length - offset);
    }
    this.pending.length = 0;
    this.pendingLength = 0;
  }
}

/**
Reads one MGF scene as RenderPark does and writes the trace of the scene
builder calls on standard output (doc/mgfPortsPlan.md, gate G-trace). The
diagnostics of the reader go to standard error, as in RenderPark.
Options, off by default, show what a change of results would do (M5, M6):
-strict (MgfReaderConfiguration.setStrict), -whiteEfficacy and
-notesPhongExponent (the MgfMaterialConverter options of D6 and D7: the
former default "ed" conversion and the MGF notes' Phong exponent).
*/
export class MgfReaderTrace {
  private constructor() {
  }

  public static main(argv: string[]): void {
    // The reader's defaults: two-sided surfaces allowed, 4 quarter circle
    // divisions, initial material "(default)"
    const configuration = new MgfReaderConfiguration();
    const rpkBuilder = new MgfRpkSceneBuilder(VSDK.EPSILON);
    const output = new StandardOutputTrace();
    const traceBuilder = new MgfTraceSceneBuilder(rpkBuilder, output);
    let whiteEfficacy = false;
    let notesPhongExponent = false;
    let i = 0;
    for (; i < argv.length - 1; i++) {
      const option = argv[i];
      if (option === "-strict") {
        configuration.setStrict(true);
      }
      else if (option === "-whiteEfficacy") {
        whiteEfficacy = true;
      }
      else if (option === "-notesPhongExponent") {
        notesPhongExponent = true;
      }
      else {
        break;
      }
    }
    if (argv.length < 1 || i !== argv.length - 1) {
      process.stderr.write("usage: MgfReaderTrace [-strict] [-whiteEfficacy] [-notesPhongExponent] <scene.mgf>\n");
      process.exit(2);
    }
    // Both builders convert: RenderPark's makes the model, the trace's writes it
    rpkBuilder.getMaterialConverter().setEmittanceByColorEfficacy(!whiteEfficacy);
    rpkBuilder.getMaterialConverter().setMgfNotesPhongExponent(notesPhongExponent);
    traceBuilder.getConverter().setEmittanceByColorEfficacy(!whiteEfficacy);
    traceBuilder.getConverter().setMgfNotesPhongExponent(notesPhongExponent);
    const sceneName = argv[argv.length - 1]!;
    const files = new MgfFileIncludeResolver();
    const scene = files.open(sceneName);
    MgfReader.read(scene, sceneName, files, configuration, traceBuilder);
    output.flush();
    if (scene !== null) {
      scene.close();
    }
    process.exit(0);
  }
}

MgfReaderTrace.main(process.argv.slice(2));
