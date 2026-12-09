package vsdk.toolkit.io.geometry.mgf;

import java.math.BigDecimal;
import java.math.MathContext;
import java.math.RoundingMode;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;

public class _MgfTessellationMath {
    public static final int MGF_PV_SIZE = 24;
    private static final int FORMAT_PRECISION = 12;

    /**
    The value as C's printf "%.12g" writes it: the exact value of the double
    rounded half to even to 12 significant digits, without trailing zeros
    */
    public static String formatFloat(double value)
    {
        if ( Double.isNaN(value) ) {
            return "nan";
        }
        boolean negative = value < 0.0 || (value == 0.0 && 1.0 / value < 0.0);
        String sign = negative ? "-" : "";
        if ( Double.isInfinite(value) ) {
            return sign + "inf";
        }
        if ( value == 0.0 ) {
            return sign + "0";
        }
        BigDecimal rounded = new BigDecimal(Math.abs(value)).round(new MathContext(FORMAT_PRECISION, RoundingMode.HALF_EVEN));
        int exponent = rounded.precision() - rounded.scale() - 1;
        String digits = rounded.unscaledValue().toString();
        // Significant digits without trailing zeros
        int end = digits.length();
        while ( end > 1 && digits.charAt(end - 1) == '0' ) {
            end--;
        }
        digits = digits.substring(0, end);
        StringBuilder text = new StringBuilder(sign);
        if ( exponent < -4 || exponent >= FORMAT_PRECISION ) {
            text.append(digits.charAt(0));
            if ( digits.length() > 1 ) {
                text.append('.').append(digits, 1, digits.length());
            }
            text.append(exponent < 0 ? "e-" : "e+");
            int magnitude = Math.abs(exponent);
            if ( magnitude < 10 ) {
                text.append('0');
            }
            text.append(magnitude);
        }
        else if ( exponent < 0 ) {
            text.append("0.");
            for ( int i = -1; i > exponent; i-- ) {
                text.append('0');
            }
            text.append(digits);
        }
        else if ( digits.length() > exponent + 1 ) {
            text.append(digits, 0, exponent + 1).append('.').append(digits, exponent + 1, digits.length());
        }
        else {
            text.append(digits);
            for ( int i = digits.length(); i < exponent + 1; i++ ) {
                text.append('0');
            }
        }
        return text.toString();
    }

    /**
    Compute u and v given w (normalized)
    @return {u, v}
    */
    public static Vector3Dd[] mgfMakeAxes(Vector3Dd w, double epsilon)
    {
        double[] vArr = {0.0, 0.0, 0.0};
        double[] wArr = {w.x(), w.y(), w.z()};
        int i;
        for ( i = 0; i < 3; i++ ) {
            if ( wArr[i] > -0.6 && wArr[i] < 0.6 ) {
                break;
            }
        }
        if ( i < 3 ) {
            vArr[i] = 1.0;
        }
        Vector3Dd v = new Vector3Dd(vArr[0], vArr[1], vArr[2]);
        Vector3Dd[] u = {v.crossProduct(w)};
        normalizeAndGivePreviousNorm(u, epsilon);
        v = w.crossProduct(u[0]);
        return new Vector3Dd[] {u[0], v};
    }

    /**
    Normalize a vector, return old magnitude
    @param vector vector[0] is normalized in place
    */
    public static double normalizeAndGivePreviousNorm(Vector3Dd[] vector, double epsilon)
    {
        double len = vector[0].dotProduct(vector[0]); // Note: this starts being length ^ 2
        if ( len <= 0.0 ) {
            return 0.0;
        }
        if ( len <= 1.0 + epsilon && len >= 1.0 - epsilon ) {
            // First order approximation
            len = 0.5 + 0.5 * len;
        }
        else {
            len = Math.sqrt(len);
        }
        vector[0] = new Vector3Dd(vector[0].x() / len, vector[0].y() / len, vector[0].z() / len);
        return len;
    }

    public static boolean isNull(Vector3Dd vector, double epsilon)
    {
        return vector.dotProduct(vector) <= epsilon * epsilon;
    }

    /**
    Tests whether two floating point numbers are equal within the given tolerance
    */
    public static boolean doubleEqual(double a, double b, double tolerance)
    {
        return (a - b) > -tolerance && (a - b) < tolerance;
    }

    // x, or 0 when it is within epsilon of 0
    public static double roundDeltaToZero(double x, double epsilon)
    {
        if ( x <= epsilon && x >= -epsilon ) {
            return 0;
        }
        return x;
    }
}
