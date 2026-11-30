package vsdk.toolkit.io.mgf;

import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.util.ArrayList;
import vsdk.toolkit.common.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.io.context.EntityTypeContext;
import vsdk.toolkit.io.context.ParseErrorContext;
import vsdk.toolkit.io.context.ParseRuntimeContext;
import vsdk.toolkit.io.context.TokenValidationContext;
import vsdk.toolkit.io.context.TransformArrayContext;
import vsdk.toolkit.io.context.TransformContext;
import vsdk.toolkit.io.context.TransformScopeContext;
import vsdk.toolkit.io.context.TransformSequenceContext;
import vsdk.toolkit.io.context.TransformStackContext;

/**
Routines for 4x4 homogeneous, rigid-body transformations
*/
public class MgfTransformationSupport {
    /**
    Compute unique ID from matrix
    */
    private static long computeUniqueId(Matrix4x4d xfm) {
        byte[] shiftTab = new byte[] {
            15, 5, 11, 5, 6, 3, 9, 15,
            13, 2, 13, 5, 2, 12, 14, 11,
            11, 12, 12, 3, 2, 11, 8, 12,
            1, 12, 5, 4, 15, 9, 14, 5,
            13, 14, 2, 10, 10, 14, 12, 3,
            5, 5, 14, 6, 12, 11, 13, 9,
            12, 8, 1, 6, 5, 12, 7, 13,
            15, 8, 9, 2, 6, 11, 9, 11
        };
        long xid = 0;

        // Compute unique transform id
        ByteBuffer buffer = ByteBuffer.allocate(16 * 8).order(ByteOrder.LITTLE_ENDIAN);
        for (int r = 0; r < 4; r++) {
            for (int c = 0; c < 4; c++) {
                buffer.putDouble(xfm.get(r, c));
            }
        }
        byte[] raw = buffer.array();
        for (int i = 0; i + 1 < raw.length; i += 2) {
            int value = (raw[i] & 0xff) | ((raw[i + 1] & 0xff) << 8);
            xid ^= ((long)value) << shiftTab[(i / 2) & 63];
        }
        return xid;
    }

    private static double d2r(double a) {
        return (Math.PI / 180.0) * a;
    }

    /**
    Check argument list against format string
    */
    private static int checkForBadArguments(ArrayList<String> av, int first, String fl) {
        // The arguments av[first], av[first + 1], ... against the format string
        final int ac = av.size() - first;
        if (fl == null) {
            // No arguments?
            fl = "";
        }
        for (int formatIndex = 0; formatIndex < fl.length(); formatIndex++) {
            final int argumentIndex = formatIndex + 1;
            if (argumentIndex > ac) {
                return -1;
            }
            final String argument = av.get(first + formatIndex);
            switch (fl.charAt(formatIndex)) {
                case 's': // String
                    if (argument.isEmpty() || Character.isWhitespace(argument.charAt(0))) {
                        return argumentIndex;
                    }
                    break;
                case 'i': // Integer
                    if (!TokenValidationContext.isIntDelimited(argument, " \t\r\n")) {
                        return argumentIndex;
                    }
                    break;
                case 'f': // Float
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

    private static boolean checkArgument(int a, String l, ArrayList<String> av, int i) {
        if (av.get(i).length() != a || checkForBadArguments(av, i + 1, l) != 0) {
            return false;
        }
        return true;
    }

    /**
    Put out name for this instance
    */
    private static int transformName(TransformSequenceContext ap, ParseRuntimeContext context) {
        // Entity "o" (end of the instance) or "o aI.J." (start of instance I, J)
        ArrayList<String> objectEntity = new ArrayList<>(2);
        objectEntity.add(context.entityNames[EntityTypeContext.OBJECT]);
        if (ap != null) {
            StringBuilder name = new StringBuilder(10 * TransformSequenceContext.TRANSFORM_MAXIMUM_DIMENSIONS);
            name.append('a');
            for (int i = 0; i < ap.numberOfDimensions; i++) {
                name.append(ap.transformArguments[i].arg);
                name.append('.');
            }
            objectEntity.add(name.toString());
        }
        return MgfEntityControl.mgfHandle(EntityTypeContext.OBJECT, objectEntity, context);
    }

    /**
    Number of arrays "-a n" in the arguments of an "xf" entity, or -1 when an
    array has no size
    */
    private static int arrayDimensions(ArrayList<String> av) {
        int nDim = 0;
        for (int i = 1; i < av.size(); i++) {
            if (av.get(i).equals("-a")) {
                if (i + 1 >= av.size()) {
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
    private static TransformStackContext newTransform(ArrayList<String> av, ParseRuntimeContext context) {
        final int nDim = arrayDimensions(av);
        if (nDim > TransformSequenceContext.TRANSFORM_MAXIMUM_DIMENSIONS) {
            return null;
        }

        TransformStackContext spec = new TransformStackContext();
        spec.arguments.ensureCapacity(av.size() - 1);
        for (int i = 1; i < av.size(); i++) {
            spec.arguments.add(av.get(i));
        }

        if (nDim != 0) {
            TransformSequenceContext array = new TransformSequenceContext();
            spec.transformationArray = array;
            MgfEntityControl.mgfGetFilePosition(array.startingPosition, context);
            array.numberOfDimensions = 0;
            for (int i = 0; i < spec.arguments.size(); i++) {
                if (spec.arguments.get(i).equals("-a")) {
                    i++;
                    TransformArrayContext dimension = array.transformArguments[array.numberOfDimensions++];
                    dimension.arg = "0";
                    dimension.i = 0;
                    dimension.n = (short)parseLongPrefix(spec.arguments.get(i));
                }
            }
        } else {
            spec.transformationArray = null;
        }
        spec.xac = (short)(spec.arguments.size() + context.transformStack.argumentCountFor(context.transformContext));
        return spec;
    }

    /**
    As strtol(text, nullptr, 10): the value of the leading decimal integer of
    text, 0 when there is none
    */
    private static long parseLongPrefix(String text) {
        int index = 0;
        final int length = text.length();
        while (index < length && Character.isWhitespace(text.charAt(index))) {
            index++;
        }
        boolean negative = false;
        if (index < length && (text.charAt(index) == '+' || text.charAt(index) == '-')) {
            negative = text.charAt(index) == '-';
            index++;
        }
        long value = 0;
        while (index < length && text.charAt(index) >= '0' && text.charAt(index) <= '9') {
            value = value * 10 + (text.charAt(index) - '0');
            index++;
        }
        return negative ? -value : value;
    }

    /**
    The arguments of an "xf" entity as they are applied: each array "-a n"
    becomes the iteration "-i counter", with the current counter of the array
    */
    private static ArrayList<String> appliedArguments(TransformStackContext spec) {
        ArrayList<String> applied = new ArrayList<>(spec.arguments.size());
        int dimension = 0;
        for (int i = 0; i < spec.arguments.size(); i++) {
            if (spec.arguments.get(i).equals("-a")) {
                applied.add("-i");
                applied.add(spec.transformationArray.transformArguments[dimension++].arg);
                i++;
            } else {
                applied.add(spec.arguments.get(i));
            }
        }
        return applied;
    }

    /**
    Transform a point by the current matrix
    */
    public static Vector3Dd mgfTransformPoint(Vector3Dd v2, ParseRuntimeContext context) {
        if (context.transformContext == null) {
            return v2;
        }
        return transformPoint(context.transformContext.xf.transformMatrix, v2);
    }

    /**
    Transform a vector using current matrix
    */
    public static Vector3Dd mgfTransformVector(Vector3Dd v2, ParseRuntimeContext context) {
        if (context.transformContext == null) {
            return v2;
        }
        return transformDirection(context.transformContext.xf.transformMatrix, v2);
    }

    /**
    Transforms a point as a row vector (translation in the last row)
    */
    private static Vector3Dd transformPoint(Matrix4x4d m, Vector3Dd v) {
        double vx = v.x();
        double vy = v.y();
        double vz = v.z();
        return new Vector3Dd(
            m.get(0, 0) * vx + m.get(1, 0) * vy + m.get(2, 0) * vz + m.get(3, 0),
            m.get(0, 1) * vx + m.get(1, 1) * vy + m.get(2, 1) * vz + m.get(3, 1),
            m.get(0, 2) * vx + m.get(1, 2) * vy + m.get(2, 2) * vz + m.get(3, 2));
    }

    /**
    Transforms a direction as a row vector (translation ignored)
    */
    private static Vector3Dd transformDirection(Matrix4x4d m, Vector3Dd v) {
        double vx = v.x();
        double vy = v.y();
        double vz = v.z();
        return new Vector3Dd(
            m.get(0, 0) * vx + m.get(1, 0) * vy + m.get(2, 0) * vz,
            m.get(0, 1) * vx + m.get(1, 1) * vy + m.get(2, 1) * vz,
            m.get(0, 2) * vx + m.get(1, 2) * vy + m.get(2, 2) * vz);
    }

    private static void finish(int count, TransformContext ret, Matrix4x4d transformMatrix, double scaTransform) {
        while (count-- > 0) {
            ret.transformMatrix = ret.transformMatrix.multiply(transformMatrix);
            ret.scaleFactor *= scaTransform;
        }
    }

    /**
    Get transform specification
    */
    private static int xf(TransformContext ret, ArrayList<String> av) {
        final int ac = av.size();
        ret.transformMatrix = Matrix4x4d.identityMatrix();
        ret.scaleFactor = 1.0;

        int counter = 1;
        Matrix4x4d transformMatrix = Matrix4x4d.identityMatrix();
        double scaTransform = 1.0;

        int i;
        double tmp;
        for (i = 0; i < ac && av.get(i) != null && av.get(i).length() > 0 && av.get(i).charAt(0) == '-'; i++) {
            double[][] m4 = Matrix4x4d.identityMatrix().toArrayCopy();

            if (av.get(i).length() < 2) {
                finish(counter, ret, transformMatrix, scaTransform);
                return i;
            }

            switch (av.get(i).charAt(1)) {

                case 't':
                    // Translate
                    if (!checkArgument(2, "fff", av, i)) {
                        finish(counter, ret, transformMatrix, scaTransform);
                        return i;
                    }
                    m4[3][0] = Double.parseDouble(av.get(++i));
                    m4[3][1] = Double.parseDouble(av.get(++i));
                    m4[3][2] = Double.parseDouble(av.get(++i));
                    break;

                case 'r':
                    // Rotate
                    {
                        char suffix = av.get(i).length() > 2 ? av.get(i).charAt(2) : '\0';
                        switch (suffix) {
                            case 'x':
                                if (!checkArgument(3, "f", av, i)) {
                                    finish(counter, ret, transformMatrix, scaTransform);
                                    return i;
                                }
                                tmp = d2r(Double.parseDouble(av.get(++i)));
                                m4[1][1] = m4[2][2] = Math.cos(tmp);
                                m4[2][1] = -(m4[1][2] = Math.sin(tmp));
                                break;
                            case 'y':
                                if (!checkArgument(3, "f", av, i)) {
                                    finish(counter, ret, transformMatrix, scaTransform);
                                    return i;
                                }
                                tmp = d2r(Double.parseDouble(av.get(++i)));
                                m4[0][0] = m4[2][2] = Math.cos(tmp);
                                m4[0][2] = -(m4[2][0] = Math.sin(tmp));
                                break;
                            case 'z':
                                if (!checkArgument(3, "f", av, i)) {
                                    finish(counter, ret, transformMatrix, scaTransform);
                                    return i;
                                }
                                tmp = d2r(Double.parseDouble(av.get(++i)));
                                m4[0][0] = m4[1][1] = Math.cos(tmp);
                                m4[1][0] = -(m4[0][1] = Math.sin(tmp));
                                break;
                            default: {
                                if (!checkArgument(2, "ffff", av, i)) {
                                    finish(counter, ret, transformMatrix, scaTransform);
                                    return i;
                                }
                                double x = Double.parseDouble(av.get(++i));
                                double y = Double.parseDouble(av.get(++i));
                                double z = Double.parseDouble(av.get(++i));
                                double a = (double)d2r(Double.parseDouble(av.get(++i)));
                                double s = (double)Math.sqrt(x * x + y * y + z * z);
                                x /= s;
                                y /= s;
                                z /= s;
                                double c = (double)Math.cos(a);
                                s = (double)Math.sin(a);
                                double t = 1 - c;
                                m4[0][0] = t * x * x + c;
                                m4[1][1] = t * y * y + c;
                                m4[2][2] = t * z * z + c;
                                double A = t * x * y;
                                double B = s * z;
                                m4[0][1] = A + B;
                                m4[1][0] = A - B;
                                A = t * x * z;
                                B = s * y;
                                m4[0][2] = A - B;
                                m4[2][0] = A + B;
                                A = t * y * z;
                                B = s * x;
                                m4[1][2] = A + B;
                                m4[2][1] = A - B;
                            }
                        }
                    }
                    break;

                case 's':
                    // Scale
                    {
                        char suffix = av.get(i).length() > 2 ? av.get(i).charAt(2) : '\0';
                        switch (suffix) {
                            case 'x':
                                if (!checkArgument(3, "f", av, i)) {
                                    finish(counter, ret, transformMatrix, scaTransform);
                                    return i;
                                }
                                tmp = Double.parseDouble(av.get(i + 1));
                                if (tmp == 0.0) {
                                    finish(counter, ret, transformMatrix, scaTransform);
                                    return i;
                                }
                                m4[0][0] = tmp;
                                break;
                            case 'y':
                                if (!checkArgument(3, "f", av, i)) {
                                    finish(counter, ret, transformMatrix, scaTransform);
                                    return i;
                                }
                                tmp = Double.parseDouble(av.get(i + 1));
                                if (tmp == 0.0) {
                                    finish(counter, ret, transformMatrix, scaTransform);
                                    return i;
                                }
                                m4[1][1] = tmp;
                                break;
                            case 'z':
                                if (!checkArgument(3, "f", av, i)) {
                                    finish(counter, ret, transformMatrix, scaTransform);
                                    return i;
                                }
                                tmp = Double.parseDouble(av.get(i + 1));
                                if (tmp == 0.0) {
                                    finish(counter, ret, transformMatrix, scaTransform);
                                    return i;
                                }
                                m4[2][2] = tmp;
                                break;
                            default:
                                if (!checkArgument(2, "f", av, i)) {
                                    finish(counter, ret, transformMatrix, scaTransform);
                                    return i;
                                }
                                tmp = Double.parseDouble(av.get(i + 1));
                                if (tmp == 0.0) {
                                    finish(counter, ret, transformMatrix, scaTransform);
                                    return i;
                                }
                                scaTransform *=
                                m4[0][0] =
                                m4[1][1] =
                                m4[2][2] = tmp;
                                break;
                        }
                        i++;
                    }
                    break;

                case 'm':
                    // Mirror
                    {
                        char suffix = av.get(i).length() > 2 ? av.get(i).charAt(2) : '\0';
                        switch (suffix) {
                            case 'x':
                                if (!checkArgument(3, "", av, i)) {
                                    finish(counter, ret, transformMatrix, scaTransform);
                                    return i;
                                }
                                scaTransform *=
                                m4[0][0] = -1.0;
                                break;
                            case 'y':
                                if (!checkArgument(3, "", av, i)) {
                                    finish(counter, ret, transformMatrix, scaTransform);
                                    return i;
                                }
                                scaTransform *=
                                m4[1][1] = -1.0;
                                break;
                            case 'z':
                                if (!checkArgument(3, "", av, i)) {
                                    finish(counter, ret, transformMatrix, scaTransform);
                                    return i;
                                }
                                scaTransform *=
                                m4[2][2] = -1.0;
                                break;
                            default:
                                finish(counter, ret, transformMatrix, scaTransform);
                                return i;
                        }
                    }
                    break;

                case 'i':
                    // Iterate
                    if (!checkArgument(2, "i", av, i)) {
                        finish(counter, ret, transformMatrix, scaTransform);
                        return i;
                    }
                    while (counter-- > 0) {
                        ret.transformMatrix = ret.transformMatrix.multiply(transformMatrix);
                        ret.scaleFactor *= scaTransform;
                    }
                    counter = Integer.parseInt(av.get(++i));
                    transformMatrix = Matrix4x4d.identityMatrix();
                    scaTransform = 1.0;
                    continue;

                default:
                    finish(counter, ret, transformMatrix, scaTransform);
                    return i;

            }
            transformMatrix = transformMatrix.multiply(new Matrix4x4d(m4));
        }

        finish(counter, ret, transformMatrix, scaTransform);
        return i;
    }

    /**
    Handle xf entity
    */
    public static int handleTransformationEntity(ArrayList<String> av, ParseRuntimeContext context) {
        final int ac = av.size();
        TransformScopeContext stack = context.transformStack;
        TransformStackContext spec;
        int n;

        if (ac == 1) {
            // Something with existing transform
            spec = context.transformContext;
            if (spec == null) {
                return ParseErrorContext.MGF_ERROR_UNMATCHED_CONTEXT_CLOSE;
            }
            n = -1;
            if (spec.transformationArray != null) {
                // check for iteration
                TransformSequenceContext ap = spec.transformationArray;

                transformName(null, context);
                n = ap.numberOfDimensions;
                while (n-- > 0) {
                    if (++ap.transformArguments[n].i < ap.transformArguments[n].n) {
                        break;
                    }
                    ap.transformArguments[n].arg = "0";
                    ap.transformArguments[n].i = 0;
                }
                if (n >= 0) {
                    int rv = MgfEntityControl.mgfGoToFilePosition(ap.startingPosition, context);
                    if (rv != ParseErrorContext.MGF_OK) {
                        return rv;
                    }
                    ap.transformArguments[n].arg = Integer.toString(ap.transformArguments[n].i);
                    transformName(ap, context);
                }
            }
            if (n < 0) {
                // Pop transform
                context.transformContext = spec.prev;
                context.transformStack.freeTransformContext(spec);
                return ParseErrorContext.MGF_OK;
            }
        } else {
            // Allocate transform
            if (arrayDimensions(av) < 0) {
                return ParseErrorContext.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
            }
            spec = newTransform(av, context);
            if (spec == null) {
                return ParseErrorContext.MGF_ERROR_OUT_OF_MEMORY;
            }
            if (spec.transformationArray != null) {
                transformName(spec.transformationArray, context);
            }
            spec.prev = context.transformContext; // Push onto stack
            context.transformContext = spec;
        }

        // Translate new specification
        n = stack.argumentCountFor(spec);
        n -= stack.argumentCountFor(spec.prev); // Incremental comp. is more eff.
        if (xf(spec.xf, appliedArguments(spec)) != n) {
            return ParseErrorContext.MGF_ERROR_ARGUMENT_TYPE;
        }

        // Check for vertex reversal
        spec.rev = (short)(spec.xf.scaleFactor < 0.0 ? 1 : 0);
        if (spec.rev != 0) {
            spec.xf.scaleFactor = -spec.xf.scaleFactor;
        }

        // Compute total transformation
        if (spec.prev != null) {
            spec.xf.transformMatrix = spec.xf.transformMatrix.multiply(spec.prev.xf.transformMatrix);
            spec.xf.scaleFactor *= spec.prev.xf.scaleFactor;
            spec.rev = (short)((spec.rev ^ spec.prev.rev) != 0 ? 1 : 0);
        }
        spec.xid = computeUniqueId(spec.xf.transformMatrix); // Compute unique ID
        return ParseErrorContext.MGF_OK;
    }

    public static void mgfTransformFreeMemory(ParseRuntimeContext context) {
        // Each transform context owns its arguments
    }
}
