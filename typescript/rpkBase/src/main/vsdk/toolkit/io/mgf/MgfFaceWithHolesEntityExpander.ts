import { EntityTypeContext } from "../context/EntityTypeContext";
import { ParseErrorContext } from "../context/ParseErrorContext";
import { ParseRuntimeContext } from "../context/ParseRuntimeContext";
import { ReaderContext } from "../context/ReaderContext";
import { MgfEntityControl } from "./MgfEntityControl";

export class MgfFaceWithHolesEntityExpander {
  private constructor() {
  }

  /**
  Replace face + holes with single contour
  */
  public static handleEntity(argumentValues: string[], context: ParseRuntimeContext): number {
    const argumentCount = argumentValues.length;
    // The face arguments, filled in order: newArgumentValues[i] is set at step i
    const newArgumentValues: string[] = [];
    let lastPerimeterIndex = 0;

    newArgumentValues.push(context.entityNames[EntityTypeContext.FACE]!);
    let i = 1;
    for (; i < argumentCount; i++) {
      if (argumentValues[i]!.charAt(0) === "-") {
        if (i < 4) {
          return ParseErrorContext.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
        }
        if (i >= argumentCount - 1) {
          break;
        }
        if (lastPerimeterIndex === 0) {
          lastPerimeterIndex = i - 1;
        }
        let j = i + 1;
        for (; j < argumentCount - 1 && argumentValues[j + 1]!.charAt(0) !== "-"; j++) {
        }
        if (j - i < 3) {
          return ParseErrorContext.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
        }
        // Connect hole loop
        newArgumentValues.push(argumentValues[j]!);
      }
      else {
        // Hole or perimeter vertex
        newArgumentValues.push(argumentValues[i]!);
      }
    }
    if (lastPerimeterIndex !== 0) {
      // Finish seam to outside
      newArgumentValues.push(argumentValues[lastPerimeterIndex]!);
    }
    return MgfEntityControl.mgfHandle(EntityTypeContext.FACE, newArgumentValues, context);
  }
}
