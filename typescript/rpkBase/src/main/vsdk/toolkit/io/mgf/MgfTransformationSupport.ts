import { Matrix4x4d } from "vitral/dist/vsdk/toolkit/common/linealAlgebra/Matrix4x4d";
import { Vector3Dd } from "vitral/dist/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import { EntityTypeContext } from "../context/EntityTypeContext";
import { ParseErrorContext } from "../context/ParseErrorContext";
import { ParseRuntimeContext } from "../context/ParseRuntimeContext";
import { TokenValidationContext } from "../context/TokenValidationContext";
import { TransformArrayContext } from "../context/TransformArrayContext";
import { TransformContext } from "../context/TransformContext";
import { TransformScopeContext } from "../context/TransformScopeContext";
import { TransformSequenceContext } from "../context/TransformSequenceContext";
import { TransformStackContext } from "../context/TransformStackContext";
import { MgfEntityControl } from "./MgfEntityControl";

/**
Routines for 4x4 homogeneous, rigid-body transformations.
*/
export class MgfTransformationSupport {
  private constructor() {
  }

  /**
  Compute unique ID from matrix.
  */
  private static computeUniqueId(xfm: Matrix4x4d): number {
    const shiftTab = [
      15, 5, 11, 5, 6, 3, 9, 15,
      13, 2, 13, 5, 2, 12, 14, 11,
      11, 12, 12, 3, 2, 11, 8, 12,
      1, 12, 5, 4, 15, 9, 14, 5,
      13, 14, 2, 10, 10, 14, 12, 3,
      5, 5, 14, 6, 12, 11, 13, 9,
      12, 8, 1, 6, 5, 12, 7, 13,
      15, 8, 9, 2, 6, 11, 9, 11,
    ];
    let xid = 0;

    // Compute unique transform id
    const buffer = new ArrayBuffer(16 * 8);
    const view = new DataView(buffer);
    let offset = 0;
    for (let r = 0; r < 4; r++) {
      for (let c = 0; c < 4; c++) {
        view.setFloat64(offset, xfm.get(r, c), true);
        offset += 8;
      }
    }
    const raw = new Uint8Array(buffer);
    for (let i = 0; i + 1 < raw.length; i += 2) {
      const value = (raw[i]! & 0xff) | ((raw[i + 1]! & 0xff) << 8);
      xid ^= (value << shiftTab[(i / 2) & 63]!);
    }
    return xid;
  }

  private static d2r(a: number): number {
    return (globalThis.Math.PI / 180.0) * a;
  }

  /**
  Check argument list against format string: the arguments av[first],
  av[first + 1], ...
  */
  private static checkForBadArguments(av: string[], first: number, fl: string | null): number {
    const ac = av.length - first;
    const format = fl ?? ""; // No arguments?
    for (let formatIndex = 0; formatIndex < format.length; formatIndex++) {
      const argumentIndex = formatIndex + 1;
      if (argumentIndex > ac) {
        return -1;
      }
      const argument = av[first + formatIndex]!;
      switch (format.charAt(formatIndex)) {
        case "s": // String
          if (argument.length <= 0 || /\s/.test(argument.charAt(0))) {
            return argumentIndex;
          }
          break;
        case "i": // Integer
          if (!TokenValidationContext.isIntDelimited(argument, " \t\r\n")) {
            return argumentIndex;
          }
          break;
        case "f": // Float
          if (!TokenValidationContext.isFloatDelimited(argument, " \t\r\n")) {
            return argumentIndex;
          }
          break;
        default: // Bad call!
          return -1;
      }
    }
    return 0; // All's well
  }

  private static checkArgument(a: number, l: string, av: string[], i: number): boolean {
    if (av[i]!.length !== a || MgfTransformationSupport.checkForBadArguments(av, i + 1, l) !== 0) {
      return false;
    }
    return true;
  }

  /**
  Put out name for this instance
  */
  private static transformName(ap: TransformSequenceContext | null, context: ParseRuntimeContext): number {
    // Entity "o" (end of the instance) or "o aI.J." (start of instance I, J)
    const objectEntity: string[] = [];
    objectEntity.push(context.entityNames[EntityTypeContext.OBJECT]!);
    if (ap !== null) {
      let name = "a";
      for (let i = 0; i < ap.numberOfDimensions; i++) {
        name += ap.transformArguments[i]!.arg;
        name += ".";
      }
      objectEntity.push(name);
    }
    return MgfEntityControl.mgfHandle(EntityTypeContext.OBJECT, objectEntity, context);
  }

  /**
  Number of arrays "-a n" in the arguments of an "xf" entity, or -1 when an
  array has no size
  */
  private static arrayDimensions(av: string[]): number {
    let nDim = 0;
    for (let i = 1; i < av.length; i++) {
      if (av[i] === "-a") {
        if (i + 1 >= av.length) {
          return -1;
        }
        nDim++;
        i++;
      }
    }
    return nDim;
  }

  /**
  Allocate new transform structure for the "xf" entity av
  */
  private static newTransform(av: string[], context: ParseRuntimeContext): TransformStackContext | null {
    const nDim = MgfTransformationSupport.arrayDimensions(av);
    if (nDim > TransformSequenceContext.TRANSFORM_MAXIMUM_DIMENSIONS) {
      return null;
    }

    const spec = new TransformStackContext();
    for (let i = 1; i < av.length; i++) {
      spec.arguments.push(av[i]!);
    }

    if (nDim !== 0) {
      const array = new TransformSequenceContext();
      spec.transformationArray = array;
      MgfEntityControl.mgfGetFilePosition(array.startingPosition, context);
      array.numberOfDimensions = 0;
      for (let i = 0; i < spec.arguments.length; i++) {
        if (spec.arguments[i] === "-a") {
          i++;
          const dimension = array.transformArguments[array.numberOfDimensions++] as TransformArrayContext;
          dimension.arg = "0";
          dimension.i = 0;
          dimension.n = Number.parseInt(spec.arguments[i]!, 10);
        }
      }
    }
    else {
      spec.transformationArray = null;
    }
    spec.xac = spec.arguments.length + context.transformStack.argumentCountFor(context.transformContext);
    return spec;
  }

  /**
  The arguments of an "xf" entity as they are applied: each array "-a n"
  becomes the iteration "-i counter", with the current counter of the array
  */
  private static appliedArguments(spec: TransformStackContext): string[] {
    const applied: string[] = [];
    let dimension = 0;
    for (let i = 0; i < spec.arguments.length; i++) {
      if (spec.arguments[i] === "-a") {
        applied.push("-i");
        applied.push(spec.transformationArray!.transformArguments[dimension++]!.arg);
        i++;
      }
      else {
        applied.push(spec.arguments[i]!);
      }
    }
    return applied;
  }

  /**
  Transform a point by the current matrix.
  */
  public static mgfTransformPoint(v2: Vector3Dd, context: ParseRuntimeContext): Vector3Dd {
    if (context.transformContext === null) {
      return v2;
    }
    return MgfTransformationSupport.transformPoint(context.transformContext.xf.transformMatrix, v2);
  }

  /**
  Transform a vector using current matrix.
  */
  public static mgfTransformVector(v2: Vector3Dd, context: ParseRuntimeContext): Vector3Dd {
    if (context.transformContext === null) {
      return v2;
    }
    return MgfTransformationSupport.transformDirection(context.transformContext.xf.transformMatrix, v2);
  }

  /**
  Transforms a point as a row vector (translation in the last row).
  */
  private static transformPoint(m: Matrix4x4d, v: Vector3Dd): Vector3Dd {
    const vx = v.x();
    const vy = v.y();
    const vz = v.z();
    return new Vector3Dd(
      m.get(0, 0) * vx + m.get(1, 0) * vy + m.get(2, 0) * vz + m.get(3, 0),
      m.get(0, 1) * vx + m.get(1, 1) * vy + m.get(2, 1) * vz + m.get(3, 1),
      m.get(0, 2) * vx + m.get(1, 2) * vy + m.get(2, 2) * vz + m.get(3, 2));
  }

  /**
  Transforms a direction as a row vector (translation ignored).
  */
  private static transformDirection(m: Matrix4x4d, v: Vector3Dd): Vector3Dd {
    const vx = v.x();
    const vy = v.y();
    const vz = v.z();
    return new Vector3Dd(
      m.get(0, 0) * vx + m.get(1, 0) * vy + m.get(2, 0) * vz,
      m.get(0, 1) * vx + m.get(1, 1) * vy + m.get(2, 1) * vz,
      m.get(0, 2) * vx + m.get(1, 2) * vy + m.get(2, 2) * vz);
  }

  private static finish(count: number, ret: TransformContext, transformMatrix: Matrix4x4d, scaTransform: number): void {
    while (count-- > 0) {
      ret.transformMatrix = ret.transformMatrix.multiply(transformMatrix);
      ret.scaleFactor *= scaTransform;
    }
  }

  /**
  Get transform specification.
  */
  private static xf(ret: TransformContext, av: string[]): number {
    const ac = av.length;
    ret.transformMatrix = Matrix4x4d.identityMatrix();
    ret.scaleFactor = 1.0;

    let counter = 1;
    let transformMatrix = Matrix4x4d.identityMatrix();
    let scaTransform = 1.0;

    let i: number;
    let tmp: number;
    for (i = 0; i < ac; i++) {
      const cmd = av[i];
      if (cmd === undefined || cmd === null || cmd.length <= 0 || cmd.charAt(0) !== "-") {
        break;
      }
      const m4: number[][] = Matrix4x4d.identityMatrix().toArrayCopy();

      if (cmd.length < 2) {
        MgfTransformationSupport.finish(counter, ret, transformMatrix, scaTransform);
        return i;
      }

      switch (cmd.charAt(1)) {
        case "t":
          // Translate
          if (!MgfTransformationSupport.checkArgument(2, "fff", av, i)) {
            MgfTransformationSupport.finish(counter, ret, transformMatrix, scaTransform);
            return i;
          }
          m4[3]![0] = Number.parseFloat(av[++i]!);
          m4[3]![1] = Number.parseFloat(av[++i]!);
          m4[3]![2] = Number.parseFloat(av[++i]!);
          break;

        case "r": {
          // Rotate
          const suffix = cmd.length > 2 ? cmd.charAt(2) : "\0";
          switch (suffix) {
            case "x":
              if (!MgfTransformationSupport.checkArgument(3, "f", av, i)) {
                MgfTransformationSupport.finish(counter, ret, transformMatrix, scaTransform);
                return i;
              }
              tmp = MgfTransformationSupport.d2r(Number.parseFloat(av[++i]!));
              m4[1]![1] = m4[2]![2] = globalThis.Math.cos(tmp);
              m4[2]![1] = -(m4[1]![2] = globalThis.Math.sin(tmp));
              break;
            case "y":
              if (!MgfTransformationSupport.checkArgument(3, "f", av, i)) {
                MgfTransformationSupport.finish(counter, ret, transformMatrix, scaTransform);
                return i;
              }
              tmp = MgfTransformationSupport.d2r(Number.parseFloat(av[++i]!));
              m4[0]![0] = m4[2]![2] = globalThis.Math.cos(tmp);
              m4[0]![2] = -(m4[2]![0] = globalThis.Math.sin(tmp));
              break;
            case "z":
              if (!MgfTransformationSupport.checkArgument(3, "f", av, i)) {
                MgfTransformationSupport.finish(counter, ret, transformMatrix, scaTransform);
                return i;
              }
              tmp = MgfTransformationSupport.d2r(Number.parseFloat(av[++i]!));
              m4[0]![0] = m4[1]![1] = globalThis.Math.cos(tmp);
              m4[1]![0] = -(m4[0]![1] = globalThis.Math.sin(tmp));
              break;
            default: {
              if (!MgfTransformationSupport.checkArgument(2, "ffff", av, i)) {
                MgfTransformationSupport.finish(counter, ret, transformMatrix, scaTransform);
                return i;
              }
              let x = Number.parseFloat(av[++i]!);
              let y = Number.parseFloat(av[++i]!);
              let z = Number.parseFloat(av[++i]!);
              const a = MgfTransformationSupport.d2r(Number.parseFloat(av[++i]!));
              let s = globalThis.Math.sqrt(x * x + y * y + z * z);
              x /= s;
              y /= s;
              z /= s;
              const c = globalThis.Math.cos(a);
              s = globalThis.Math.sin(a);
              const t = 1 - c;
              m4[0]![0] = t * x * x + c;
              m4[1]![1] = t * y * y + c;
              m4[2]![2] = t * z * z + c;
              let A = t * x * y;
              let B = s * z;
              m4[0]![1] = A + B;
              m4[1]![0] = A - B;
              A = t * x * z;
              B = s * y;
              m4[0]![2] = A - B;
              m4[2]![0] = A + B;
              A = t * y * z;
              B = s * x;
              m4[1]![2] = A + B;
              m4[2]![1] = A - B;
            }
          }
          break;
        }

        case "s": {
          // Scale
          const suffix = cmd.length > 2 ? cmd.charAt(2) : "\0";
          switch (suffix) {
            case "x":
              if (!MgfTransformationSupport.checkArgument(3, "f", av, i)) {
                MgfTransformationSupport.finish(counter, ret, transformMatrix, scaTransform);
                return i;
              }
              tmp = Number.parseFloat(av[i + 1]!);
              if (tmp === 0.0) {
                MgfTransformationSupport.finish(counter, ret, transformMatrix, scaTransform);
                return i;
              }
              m4[0]![0] = tmp;
              break;
            case "y":
              if (!MgfTransformationSupport.checkArgument(3, "f", av, i)) {
                MgfTransformationSupport.finish(counter, ret, transformMatrix, scaTransform);
                return i;
              }
              tmp = Number.parseFloat(av[i + 1]!);
              if (tmp === 0.0) {
                MgfTransformationSupport.finish(counter, ret, transformMatrix, scaTransform);
                return i;
              }
              m4[1]![1] = tmp;
              break;
            case "z":
              if (!MgfTransformationSupport.checkArgument(3, "f", av, i)) {
                MgfTransformationSupport.finish(counter, ret, transformMatrix, scaTransform);
                return i;
              }
              tmp = Number.parseFloat(av[i + 1]!);
              if (tmp === 0.0) {
                MgfTransformationSupport.finish(counter, ret, transformMatrix, scaTransform);
                return i;
              }
              m4[2]![2] = tmp;
              break;
            default:
              if (!MgfTransformationSupport.checkArgument(2, "f", av, i)) {
                MgfTransformationSupport.finish(counter, ret, transformMatrix, scaTransform);
                return i;
              }
              tmp = Number.parseFloat(av[i + 1]!);
              if (tmp === 0.0) {
                MgfTransformationSupport.finish(counter, ret, transformMatrix, scaTransform);
                return i;
              }
              scaTransform *= (m4[0]![0] = m4[1]![1] = m4[2]![2] = tmp);
              break;
          }
          i++;
          break;
        }

        case "m": {
          // Mirror
          const suffix = cmd.length > 2 ? cmd.charAt(2) : "\0";
          switch (suffix) {
            case "x":
              if (!MgfTransformationSupport.checkArgument(3, "", av, i)) {
                MgfTransformationSupport.finish(counter, ret, transformMatrix, scaTransform);
                return i;
              }
              scaTransform *= (m4[0]![0] = -1.0);
              break;
            case "y":
              if (!MgfTransformationSupport.checkArgument(3, "", av, i)) {
                MgfTransformationSupport.finish(counter, ret, transformMatrix, scaTransform);
                return i;
              }
              scaTransform *= (m4[1]![1] = -1.0);
              break;
            case "z":
              if (!MgfTransformationSupport.checkArgument(3, "", av, i)) {
                MgfTransformationSupport.finish(counter, ret, transformMatrix, scaTransform);
                return i;
              }
              scaTransform *= (m4[2]![2] = -1.0);
              break;
            default:
              MgfTransformationSupport.finish(counter, ret, transformMatrix, scaTransform);
              return i;
          }
          break;
        }

        case "i":
          // Iterate
          if (!MgfTransformationSupport.checkArgument(2, "i", av, i)) {
            MgfTransformationSupport.finish(counter, ret, transformMatrix, scaTransform);
            return i;
          }
          while (counter-- > 0) {
            ret.transformMatrix = ret.transformMatrix.multiply(transformMatrix);
            ret.scaleFactor *= scaTransform;
          }
          counter = Number.parseInt(av[++i]!, 10);
          transformMatrix = Matrix4x4d.identityMatrix();
          scaTransform = 1.0;
          continue;

        default:
          MgfTransformationSupport.finish(counter, ret, transformMatrix, scaTransform);
          return i;
      }
      transformMatrix = transformMatrix.multiply(new Matrix4x4d(m4));
    }

    MgfTransformationSupport.finish(counter, ret, transformMatrix, scaTransform);
    return i;
  }

  /**
  Handle xf entity.
  */
  public static handleTransformationEntity(av: string[], context: ParseRuntimeContext): number {
    const ac = av.length;
    const stack = context.transformStack;
    let spec: TransformStackContext | null;
    let n: number;

    if (ac === 1) {
      // Something with existing transform
      spec = context.transformContext;
      if (spec === null) {
        return ParseErrorContext.MGF_ERROR_UNMATCHED_CONTEXT_CLOSE;
      }
      n = -1;
      if (spec.transformationArray !== null) {
        // Check for iteration
        const ap = spec.transformationArray;

        MgfTransformationSupport.transformName(null, context);
        n = ap.numberOfDimensions;
        while (n-- > 0) {
          const transformArgument = ap.transformArguments[n]!;
          if (++transformArgument.i < transformArgument.n) {
            break;
          }
          transformArgument.arg = "0";
          transformArgument.i = 0;
        }
        if (n >= 0) {
          const rv = MgfEntityControl.mgfGoToFilePosition(ap.startingPosition, context);
          if (rv !== ParseErrorContext.MGF_OK) {
            return rv;
          }
          const transformArgument = ap.transformArguments[n]!;
          transformArgument.arg = `${transformArgument.i}`;
          MgfTransformationSupport.transformName(ap, context);
        }
      }
      if (n < 0) {
        // Pop transform
        context.transformContext = spec.prev;
        context.transformStack.transformContext = context.transformContext;
        context.transformStack.freeTransformContext(spec);
        return ParseErrorContext.MGF_OK;
      }
    }
    else {
      // Allocate transform
      if (MgfTransformationSupport.arrayDimensions(av) < 0) {
        return ParseErrorContext.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
      }
      spec = MgfTransformationSupport.newTransform(av, context);
      if (spec === null) {
        return ParseErrorContext.MGF_ERROR_OUT_OF_MEMORY;
      }
      if (spec.transformationArray !== null) {
        MgfTransformationSupport.transformName(spec.transformationArray, context);
      }
      spec.prev = context.transformContext; // Push onto stack
      context.transformContext = spec;
      context.transformStack.transformContext = context.transformContext;
    }

    // Translate new specification
    n = stack.argumentCountFor(spec);
    n -= stack.argumentCountFor(spec.prev); // Incremental comp is more efficient
    if (MgfTransformationSupport.xf(spec.xf, MgfTransformationSupport.appliedArguments(spec)) !== n) {
      return ParseErrorContext.MGF_ERROR_ARGUMENT_TYPE;
    }

    // Check for vertex reversal
    spec.rev = spec.xf.scaleFactor < 0.0 ? 1 : 0;
    if (spec.rev !== 0) {
      spec.xf.scaleFactor = -spec.xf.scaleFactor;
    }

    // Compute total transformation
    if (spec.prev !== null) {
      spec.xf.transformMatrix = spec.xf.transformMatrix.multiply(spec.prev.xf.transformMatrix);
      spec.xf.scaleFactor *= spec.prev.xf.scaleFactor;
      spec.rev = ((spec.rev ^ spec.prev.rev) !== 0) ? 1 : 0;
    }
    spec.xid = MgfTransformationSupport.computeUniqueId(spec.xf.transformMatrix);
    return ParseErrorContext.MGF_OK;
  }

  public static mgfTransformFreeMemory(_context: ParseRuntimeContext): void {
    // Each transform context owns its arguments
  }
}
