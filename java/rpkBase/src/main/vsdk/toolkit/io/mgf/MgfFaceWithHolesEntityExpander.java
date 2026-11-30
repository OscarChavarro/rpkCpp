package vsdk.toolkit.io.mgf;

import java.util.ArrayList;
import vsdk.toolkit.io.context.EntityTypeContext;
import vsdk.toolkit.io.context.ParseErrorContext;
import vsdk.toolkit.io.context.ParseRuntimeContext;

public final class MgfFaceWithHolesEntityExpander {
    /**
    Replace face + holes with single contour
    */
    public static int handleEntity(ArrayList<String> argumentValues, ParseRuntimeContext context) {
        final int argumentCount = argumentValues.size();
        // The face arguments, filled in order: newArgumentValues[i] is set at step i
        ArrayList<String> newArgumentValues = new ArrayList<>(argumentCount + 1);
        int lastPerimeterIndex = 0;

        newArgumentValues.add(context.entityNames[EntityTypeContext.FACE]);
        int i;
        for (i = 1; i < argumentCount; i++) {
            if (argumentValues.get(i).charAt(0) == '-') {
                if (i < 4) {
                    return ParseErrorContext.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                if (i >= argumentCount - 1) {
                    break;
                }
                if (lastPerimeterIndex == 0) {
                    lastPerimeterIndex = i - 1;
                }
                int j;
                for (j = i + 1; j < argumentCount - 1 && argumentValues.get(j + 1).charAt(0) != '-'; j++) {
                }
                if (j - i < 3) {
                    return ParseErrorContext.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                newArgumentValues.add(argumentValues.get(j)); // Connect hole loop
            }
            else {
                // Hole or perimeter vertex
                newArgumentValues.add(argumentValues.get(i));
            }
        }
        if (lastPerimeterIndex != 0) {
            // Finish seam to outside
            newArgumentValues.add(argumentValues.get(lastPerimeterIndex));
        }
        return MgfEntityControl.mgfHandle(EntityTypeContext.FACE, newArgumentValues, context);
    }
}
