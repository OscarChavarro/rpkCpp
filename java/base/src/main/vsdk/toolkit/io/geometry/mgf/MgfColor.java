package vsdk.toolkit.io.geometry.mgf;

import java.util.ArrayList;

/**
An MGF color: the color context of the "c", "cxy", "cspec", "cct" and
"cmix" entities. It is given either as a CIE 1931 (x, y) chromaticity or as
a spectrum, sampled every 10 nm from 380 to 780 nm in fixed point (the
largest sample is NOMINAL_MAXIMUM_SAMPLE_VALUE), and it keeps the other
representations and its luminous efficacy once they are computed.
*/
public class MgfColor {
    public static final int NUMBER_OF_SPECTRAL_SAMPLES = 41;
    public static final int MINIMUM_WAVE_LENGTH_NANOMETERS = 380;
    public static final int MAXIMUM_WAVE_LENGTH_NANOMETERS = 780;
    public static final int NOMINAL_MAXIMUM_SAMPLE_VALUE = 10000;

    // Representations set, and the one the color was given in
    public static final int SPECTRUM_IS_SET = 01;
    public static final int DEFINED_WITH_SPECTRUM = 02;
    public static final int XY_IS_SET = 04;
    public static final int DEFINED_WITH_XY = 010;
    public static final int EFFICACY_IS_SET = 020;

    // W-m^2
    private static final double C1_IN_WATT_SQUARE_METERS = 3.741832e-16;
    // m-K
    private static final double C2_IN_METER_KELVINS = 1.4388e-2;

    // CIE 1931 2 degree spectral locus, 360 to 699 nm every 1 nm (from
    // 699 nm on it stays at the last point); the line of purples closes it.
    // Source: CIE 018:2019, table 6, dataset CIE_cc_1931_2deg.csv,
    // DOI 10.25039/CIE.DS.mifmy4x4
    private static final int NUMBER_OF_LOCUS_POINTS = 340;
    // The table's rounding and the chords between its points (0.00003)
    private static final double LOCUS_TOLERANCE = 1.0e-4;

    private static final short[] DEFAULT_SAMPLES = {
        10000, 10000, 10000, 10000, 10000, 10000, 10000, 10000, 10000, 10000, 10000,
        10000, 10000, 10000, 10000, 10000, 10000, 10000, 10000, 10000, 10000, 10000,
        10000, 10000, 10000, 10000, 10000, 10000, 10000, 10000, 10000, 10000, 10000,
        10000, 10000, 10000, 10000, 10000, 10000, 10000, 10000
    };

    private static final short[] CIE_X_PRIMARY_SAMPLES = {
        -174, -198, -195, -197, -202, -213, -235, -272, -333,
        -444, -688, -1232, -2393, -4497, -6876, -6758, -5256,
        -3100, -815, 1320, 3200, 4782, 5998, 6861, 7408, 7754,
        7980, 8120, 8199, 8240, 8271, 8292, 8309, 8283, 8469,
        8336, 8336, 8336, 8336, 8336, 8336
    };

    private static final short[] CIE_Y_PRIMARY_SAMPLES = {
        -451, -431, -431, -430, -427, -417, -399, -366, -312,
        -204, 57, 691, 2142, 4990, 8810, 9871, 9122, 7321, 5145,
        3023, 1123, -473, -1704, -2572, -3127, -3474, -3704,
        -3846, -3927, -3968, -3999, -4021, -4038, -4012, -4201,
        -4066, -4066, -4066, -4066, -4066, -4066
    };

    private static final short[] CIE_Z_PRIMARY_SAMPLES = {
        4051, 4054, 4052, 4053, 4054, 4056, 4059, 4064, 4071,
        4074, 4056, 3967, 3677, 2933, 1492, 313, -440, -795,
        -904, -918, -898, -884, -869, -863, -855, -855, -851,
        -848, -847, -846, -846, -846, -845, -846, -843, -845,
        -845, -845, -845, -845, -845
    };

    private static final short[] CIE_X_OBSERVER_SAMPLES = {
        14, 42, 143, 435, 1344, 2839, 3483, 3362, 2908, 1954, 956,
        320, 49, 93, 633, 1655, 2904, 4334, 5945, 7621, 9163, 10263,
        10622, 10026, 8544, 6424, 4479, 2835, 1649, 874, 468, 227,
        114, 58, 29, 14, 7, 3, 2, 1, 0
    };

    private static final short[] CIE_Y_OBSERVER_SAMPLES = {
        0, 1, 4, 12, 40, 116, 230, 380, 600, 910, 1390, 2080, 3230,
        5030, 7100, 8620, 9540, 9950, 9950, 9520, 8700, 7570, 6310,
        5030, 3810, 2650, 1750, 1070, 610, 320, 170, 82, 41, 21, 10,
        5, 2, 1, 1, 0, 0
    };

    private static final short[] CIE_Z_OBSERVER_SAMPLES = {
        65, 201, 679, 2074, 6456, 13856, 17471, 17721, 16692,
        12876, 8130, 4652, 2720, 1582, 782, 422, 203, 87, 39, 21, 17,
        11, 8, 3, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
    };

    private static final double[] SPECTRAL_LOCUS_X = {
        0.17556, 0.17548, 0.17540, 0.17532, 0.17524, 0.17516, 0.17509, 0.17501, 0.17494, 0.17488,
        0.17482, 0.17477, 0.17472, 0.17466, 0.17459, 0.17451, 0.17441, 0.17431, 0.17422, 0.17416,
        0.17411, 0.17409, 0.17407, 0.17406, 0.17404, 0.17401, 0.17397, 0.17393, 0.17389, 0.17384,
        0.17380, 0.17376, 0.17370, 0.17366, 0.17361, 0.17356, 0.17351, 0.17347, 0.17342, 0.17338,
        0.17334, 0.17329, 0.17324, 0.17317, 0.17310, 0.17302, 0.17293, 0.17284, 0.17275, 0.17266,
        0.17258, 0.17249, 0.17239, 0.17230, 0.17219, 0.17209, 0.17198, 0.17187, 0.17174, 0.17159,
        0.17141, 0.17121, 0.17099, 0.17077, 0.17054, 0.17030, 0.17005, 0.16978, 0.16950, 0.16920,
        0.16888, 0.16853, 0.16815, 0.16775, 0.16733, 0.16690, 0.16645, 0.16598, 0.16548, 0.16496,
        0.16441, 0.16383, 0.16321, 0.16255, 0.16185, 0.16111, 0.16031, 0.15947, 0.15857, 0.15763,
        0.15664, 0.15560, 0.15452, 0.15340, 0.15222, 0.15099, 0.14969, 0.14834, 0.14693, 0.14547,
        0.14396, 0.14241, 0.14080, 0.13912, 0.13737, 0.13550, 0.13351, 0.13137, 0.12909, 0.12666,
        0.12412, 0.12147, 0.11870, 0.11581, 0.11278, 0.10960, 0.10626, 0.10278, 0.09913, 0.09531,
        0.09129, 0.08708, 0.08268, 0.07812, 0.07344, 0.06871, 0.06399, 0.05932, 0.05467, 0.05003,
        0.04539, 0.04076, 0.03620, 0.03176, 0.02749, 0.02346, 0.01970, 0.01627, 0.01318, 0.01048,
        0.00817, 0.00628, 0.00487, 0.00398, 0.00364, 0.00386, 0.00464, 0.00601, 0.00799, 0.01060,
        0.01387, 0.01777, 0.02224, 0.02727, 0.03282, 0.03885, 0.04533, 0.05218, 0.05932, 0.06672,
        0.07430, 0.08205, 0.08994, 0.09794, 0.10602, 0.11416, 0.12235, 0.13055, 0.13870, 0.14677,
        0.15472, 0.16253, 0.17024, 0.17785, 0.18539, 0.19288, 0.20031, 0.20769, 0.21503, 0.22234,
        0.22962, 0.23689, 0.24413, 0.25136, 0.25858, 0.26578, 0.27296, 0.28013, 0.28729, 0.29445,
        0.30160, 0.30876, 0.31592, 0.32306, 0.33021, 0.33736, 0.34451, 0.35167, 0.35881, 0.36596,
        0.37310, 0.38024, 0.38738, 0.39451, 0.40163, 0.40873, 0.41583, 0.42292, 0.42999, 0.43704,
        0.44406, 0.45106, 0.45804, 0.46499, 0.47190, 0.47878, 0.48561, 0.49241, 0.49915, 0.50585,
        0.51249, 0.51907, 0.52560, 0.53207, 0.53846, 0.54479, 0.55103, 0.55719, 0.56327, 0.56926,
        0.57515, 0.58094, 0.58665, 0.59222, 0.59766, 0.60293, 0.60803, 0.61298, 0.61778, 0.62246,
        0.62704, 0.63152, 0.63590, 0.64016, 0.64427, 0.64823, 0.65203, 0.65567, 0.65917, 0.66253,
        0.66576, 0.66887, 0.67186, 0.67472, 0.67746, 0.68008, 0.68258, 0.68497, 0.68725, 0.68943,
        0.69151, 0.69349, 0.69539, 0.69721, 0.69894, 0.70061, 0.70219, 0.70371, 0.70516, 0.70656,
        0.70792, 0.70923, 0.71050, 0.71173, 0.71290, 0.71403, 0.71512, 0.71616, 0.71716, 0.71812,
        0.71903, 0.71991, 0.72075, 0.72155, 0.72232, 0.72303, 0.72370, 0.72433, 0.72491, 0.72547,
        0.72599, 0.72649, 0.72698, 0.72743, 0.72786, 0.72827, 0.72866, 0.72902, 0.72936, 0.72968,
        0.72997, 0.73023, 0.73047, 0.73069, 0.73090, 0.73109, 0.73128, 0.73147, 0.73165, 0.73183,
        0.73199, 0.73215, 0.73230, 0.73244, 0.73258, 0.73272, 0.73286, 0.73300, 0.73314, 0.73328,
        0.73342, 0.73355, 0.73368, 0.73381, 0.73394, 0.73405, 0.73414, 0.73422, 0.73429, 0.73434,
        0.73439, 0.73444, 0.73448, 0.73452, 0.73456, 0.73459, 0.73462, 0.73465, 0.73467, 0.73469
    };

    private static final double[] SPECTRAL_LOCUS_Y = {
        0.00529, 0.00529, 0.00528, 0.00527, 0.00526, 0.00526, 0.00525, 0.00524, 0.00523, 0.00522,
        0.00522, 0.00523, 0.00524, 0.00524, 0.00522, 0.00518, 0.00513, 0.00507, 0.00502, 0.00498,
        0.00496, 0.00496, 0.00497, 0.00498, 0.00498, 0.00498, 0.00497, 0.00494, 0.00493, 0.00492,
        0.00492, 0.00492, 0.00494, 0.00494, 0.00494, 0.00492, 0.00490, 0.00486, 0.00484, 0.00481,
        0.00480, 0.00479, 0.00478, 0.00478, 0.00477, 0.00478, 0.00478, 0.00479, 0.00480, 0.00480,
        0.00480, 0.00480, 0.00480, 0.00480, 0.00482, 0.00483, 0.00486, 0.00489, 0.00494, 0.00501,
        0.00510, 0.00521, 0.00533, 0.00547, 0.00562, 0.00579, 0.00597, 0.00618, 0.00640, 0.00664,
        0.00690, 0.00718, 0.00749, 0.00782, 0.00817, 0.00855, 0.00896, 0.00940, 0.00987, 0.01035,
        0.01086, 0.01138, 0.01194, 0.01252, 0.01314, 0.01379, 0.01449, 0.01523, 0.01602, 0.01684,
        0.01771, 0.01861, 0.01956, 0.02055, 0.02161, 0.02274, 0.02395, 0.02525, 0.02663, 0.02812,
        0.02970, 0.03139, 0.03321, 0.03520, 0.03740, 0.03988, 0.04269, 0.04588, 0.04945, 0.05343,
        0.05780, 0.06259, 0.06783, 0.07358, 0.07989, 0.08684, 0.09449, 0.10286, 0.11201, 0.12194,
        0.13270, 0.14432, 0.15687, 0.17042, 0.18503, 0.20072, 0.21747, 0.23525, 0.25409, 0.27400,
        0.29498, 0.31698, 0.33990, 0.36360, 0.38792, 0.41270, 0.43776, 0.46295, 0.48821, 0.51340,
        0.53842, 0.56307, 0.58712, 0.61045, 0.63301, 0.65482, 0.67590, 0.69612, 0.71534, 0.73341,
        0.75019, 0.76561, 0.77963, 0.79211, 0.80293, 0.81202, 0.81939, 0.82516, 0.82943, 0.83227,
        0.83380, 0.83409, 0.83329, 0.83159, 0.82918, 0.82621, 0.82277, 0.81893, 0.81478, 0.81040,
        0.80586, 0.80124, 0.79652, 0.79169, 0.78673, 0.78163, 0.77640, 0.77105, 0.76559, 0.76002,
        0.75433, 0.74852, 0.74262, 0.73661, 0.73051, 0.72432, 0.71806, 0.71172, 0.70532, 0.69884,
        0.69231, 0.68571, 0.67906, 0.67237, 0.66563, 0.65885, 0.65203, 0.64517, 0.63829, 0.63138,
        0.62445, 0.61750, 0.61054, 0.60357, 0.59659, 0.58961, 0.58262, 0.57563, 0.56865, 0.56167,
        0.55472, 0.54777, 0.54084, 0.53393, 0.52705, 0.52020, 0.51339, 0.50661, 0.49989, 0.49321,
        0.48659, 0.48003, 0.47353, 0.46709, 0.46073, 0.45443, 0.44823, 0.44210, 0.43606, 0.43010,
        0.42423, 0.41846, 0.41276, 0.40719, 0.40176, 0.39650, 0.39141, 0.38648, 0.38171, 0.37705,
        0.37249, 0.36803, 0.36367, 0.35943, 0.35533, 0.35140, 0.34763, 0.34402, 0.34055, 0.33722,
        0.33401, 0.33092, 0.32795, 0.32509, 0.32236, 0.31975, 0.31725, 0.31486, 0.31259, 0.31041,
        0.30834, 0.30637, 0.30448, 0.30267, 0.30095, 0.29930, 0.29773, 0.29622, 0.29477, 0.29338,
        0.29203, 0.29072, 0.28945, 0.28823, 0.28706, 0.28593, 0.28484, 0.28380, 0.28281, 0.28185,
        0.28094, 0.28006, 0.27922, 0.27842, 0.27766, 0.27695, 0.27628, 0.27566, 0.27508, 0.27453,
        0.27401, 0.27351, 0.27302, 0.27257, 0.27214, 0.27173, 0.27134, 0.27098, 0.27064, 0.27032,
        0.27003, 0.26977, 0.26953, 0.26931, 0.26910, 0.26891, 0.26872, 0.26853, 0.26835, 0.26817,
        0.26801, 0.26785, 0.26770, 0.26756, 0.26742, 0.26728, 0.26714, 0.26700, 0.26686, 0.26672,
        0.26658, 0.26645, 0.26632, 0.26619, 0.26606, 0.26595, 0.26586, 0.26578, 0.26571, 0.26566,
        0.26561, 0.26556, 0.26552, 0.26548, 0.26544, 0.26541, 0.26538, 0.26535, 0.26533, 0.26531
    };

    private static final MgfColor DEFAULT_COLOR = new MgfColor(
        DEFINED_WITH_XY | XY_IS_SET | SPECTRUM_IS_SET | EFFICACY_IS_SET,
        DEFAULT_SAMPLES,
        (long)NUMBER_OF_SPECTRAL_SAMPLES * NOMINAL_MAXIMUM_SAMPLE_VALUE,
        1.0 / 3.0,
        1.0 / 3.0,
        178.006);

    // Derived CIE 1931 primaries (imaginary)
    private static final MgfColor CIE_X_PRIMARY = new MgfColor(DEFINED_WITH_SPECTRUM | SPECTRUM_IS_SET | XY_IS_SET, CIE_X_PRIMARY_SAMPLES, 127424L, 1.0, 0.0, 0.0);
    private static final MgfColor CIE_Y_PRIMARY = new MgfColor(DEFINED_WITH_SPECTRUM | SPECTRUM_IS_SET | XY_IS_SET, CIE_Y_PRIMARY_SAMPLES, -23035L, 0.0, 1.0, 0.0);
    private static final MgfColor CIE_Z_PRIMARY = new MgfColor(DEFINED_WITH_SPECTRUM | SPECTRUM_IS_SET | XY_IS_SET, CIE_Z_PRIMARY_SAMPLES, 36057L, 0.0, 0.0, 0.0);
    // CIE 1931 standard observer curves
    private static final MgfColor CIE_X_OBSERVER = new MgfColor(DEFINED_WITH_SPECTRUM | SPECTRUM_IS_SET | XY_IS_SET | EFFICACY_IS_SET, CIE_X_OBSERVER_SAMPLES, 106836L, 0.467, 0.368, 362.230);
    private static final MgfColor CIE_Y_OBSERVER = new MgfColor(DEFINED_WITH_SPECTRUM | SPECTRUM_IS_SET | XY_IS_SET | EFFICACY_IS_SET, CIE_Y_OBSERVER_SAMPLES, 106856L, 0.398, 0.542, 493.525);
    private static final MgfColor CIE_Z_OBSERVER = new MgfColor(DEFINED_WITH_SPECTRUM | SPECTRUM_IS_SET | XY_IS_SET | EFFICACY_IS_SET, CIE_Z_OBSERVER_SAMPLES, 106770L, 0.147, 0.077, 54.363);

    private short flags;
    private final short[] samples;
    private long sampleSum; // Straight sum of the samples
    private double chromaticityX;
    private double chromaticityY;
    private double efficacyInLumensPerWatt; // Lumens / watt

    // Nothing set: fixColorRepresentation turns it into the default color
    public MgfColor()
    {
        flags = 0;
        samples = new short[NUMBER_OF_SPECTRAL_SAMPLES];
        sampleSum = 0;
        chromaticityX = 0.0;
        chromaticityY = 0.0;
        efficacyInLumensPerWatt = 0.0;
    }

    private MgfColor(int inFlags, short[] inSamples, long inSampleSum, double inX, double inY, double inEfficacyInLumensPerWatt)
    {
        flags = (short)inFlags;
        samples = new short[NUMBER_OF_SPECTRAL_SAMPLES];
        sampleSum = inSampleSum;
        chromaticityX = inX;
        chromaticityY = inY;
        efficacyInLumensPerWatt = inEfficacyInLumensPerWatt;
        for ( int i = 0; i < NUMBER_OF_SPECTRAL_SAMPLES; i++ ) {
            samples[i] = inSamples[i];
        }
    }

    public MgfColor(MgfColor other)
    {
        samples = new short[NUMBER_OF_SPECTRAL_SAMPLES];
        assign(other);
    }

    // This color takes the values of another, as the C++ assignment does
    public void assign(MgfColor other)
    {
        flags = other.flags;
        for ( int i = 0; i < NUMBER_OF_SPECTRAL_SAMPLES; i++ ) {
            samples[i] = other.samples[i];
        }
        sampleSum = other.sampleSum;
        chromaticityX = other.chromaticityX;
        chromaticityY = other.chromaticityY;
        efficacyInLumensPerWatt = other.efficacyInLumensPerWatt;
    }

    private static double waveLengthStepInNanometers()
    {
        return (double)(MAXIMUM_WAVE_LENGTH_NANOMETERS - MINIMUM_WAVE_LENGTH_NANOMETERS) /
               (double)(NUMBER_OF_SPECTRAL_SAMPLES - 1);
    }

    private static double peakLumensPerWatt()
    {
        return 683.0 / NOMINAL_MAXIMUM_SAMPLE_VALUE;
    }

    private static double blackBodyPeakWaveLengthInMeters(double temperatureInKelvin)
    {
        return C2_IN_METER_KELVINS / 5.0 / temperatureInKelvin;
    }

    private static double blackBodySpectralRadiance(double waveLengthInMeters, double temperatureInKelvin)
    {
        return C1_IN_WATT_SQUARE_METERS / (waveLengthInMeters * waveLengthInMeters * waveLengthInMeters * waveLengthInMeters * waveLengthInMeters * (Math.exp(C2_IN_METER_KELVINS / (temperatureInKelvin * waveLengthInMeters)) - 1.0));
    }

    // The color of a new MGF color context: white, (1/3, 1/3), a flat
    // spectrum. Not to be changed
    public static MgfColor getDefault()
    {
        return DEFAULT_COLOR;
    }

    public int getFlags()
    {
        return flags;
    }

    public double getChromaticityX()
    {
        return chromaticityX;
    }

    public double getChromaticityY()
    {
        return chromaticityY;
    }

    public double getEfficacyInLumensPerWatt()
    {
        return efficacyInLumensPerWatt;
    }

    public int getSample(int index)
    {
        return samples[index];
    }

    public long getSampleSum()
    {
        return sampleSum;
    }

    /**
    "cxy": MGF_OK, or an error and the color unchanged. It only checks
    the triangle x, y >= 0, x + y <= 1: see isInsideSpectralLocus
    */
    public int setChromaticity(double x, double y)
    {
        if ( x < 0.0 || y < 0.0 || x + y > 1.0 ) {
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        chromaticityX = x;
        chromaticityY = y;
        flags = DEFINED_WITH_XY | XY_IS_SET;
        return MgfError.MGF_OK;
    }

    /**
    (x, y) is inside the curve of the visible spectrum, as "cxy" requires,
    or within LOCUS_TOLERANCE of it. Even-odd test against the locus
    polygon, then the distance to its nearest edge for the points outside
    */
    public static boolean isInsideSpectralLocus(double x, double y)
    {
        boolean inside = false;
        double nearest = -1.0;
        for ( int i = 0; i < NUMBER_OF_LOCUS_POINTS; i++ ) {
            int j = (i + 1) % NUMBER_OF_LOCUS_POINTS;
            double ax = SPECTRAL_LOCUS_X[i];
            double ay = SPECTRAL_LOCUS_Y[i];
            double ex = SPECTRAL_LOCUS_X[j] - ax;
            double ey = SPECTRAL_LOCUS_Y[j] - ay;
            if ( (ay > y) != (ay + ey > y) && x < ax + (y - ay) * ex / ey ) {
                inside = !inside;
            }
            double lengthSquared = ex * ex + ey * ey;
            double t = 0.0;
            if ( lengthSquared > 0.0 ) {
                t = ((x - ax) * ex + (y - ay) * ey) / lengthSquared;
                t = t < 0.0 ? 0.0 : (t > 1.0 ? 1.0 : t);
            }
            double dx = x - ax - t * ex;
            double dy = y - ay - t * ey;
            double distance = Math.sqrt(dx * dx + dy * dy);
            if ( nearest < 0.0 || distance < nearest ) {
                nearest = distance;
            }
        }
        return inside || nearest <= LOCUS_TOLERANCE;
    }

    /**
    "cspec": the samples are arguments[firstSample] to the last argument
    */
    public int setSpectrum(double minimumInNanometers, double maximumInNanometers, ArrayList<String> arguments, int firstSample, double epsilon)
    {
        int ac = arguments.size() - firstSample;
        double scale;
        double[] va = new double[NUMBER_OF_SPECTRAL_SAMPLES];
        int i;
        int pos;
        int n;
        int imax;
        int waveLengthInNanometers;
        double inputWaveLengthInNanometers;
        double stepInNanometers;
        double boxPos;
        double boxStep;
        int argumentStartIndex = firstSample;

        // Check the range
        if ( maximumInNanometers <= MINIMUM_WAVE_LENGTH_NANOMETERS || maximumInNanometers <= minimumInNanometers || minimumInNanometers >= MAXIMUM_WAVE_LENGTH_NANOMETERS ) {
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        stepInNanometers = (maximumInNanometers - minimumInNanometers) / (ac - 1);
        while ( minimumInNanometers < MINIMUM_WAVE_LENGTH_NANOMETERS ) {
            minimumInNanometers += stepInNanometers;
            ac--;
            argumentStartIndex++;
        }
        while ( maximumInNanometers > MAXIMUM_WAVE_LENGTH_NANOMETERS ) {
            maximumInNanometers -= stepInNanometers;
            ac--;
        }
        imax = ac; // Box filter if necessary
        boxPos = 0;
        boxStep = 1;
        if ( stepInNanometers < waveLengthStepInNanometers() ) {
            imax = (int)Math.round((maximumInNanometers - minimumInNanometers) / waveLengthStepInNanometers() + (1 - epsilon));
            boxPos = (minimumInNanometers - MINIMUM_WAVE_LENGTH_NANOMETERS) / waveLengthStepInNanometers();
            boxStep = stepInNanometers / waveLengthStepInNanometers();
            stepInNanometers = waveLengthStepInNanometers();
        }
        scale = 0.0; // Get values and maximum
        pos = 0;
        for ( i = 0; i < imax; i++ ) {
            va[i] = 0.0;
            n = 0;
            while ( boxPos < i + 0.5 && pos < ac ) {
                String value = arguments.get(argumentStartIndex + pos);
                if ( !_MgfTokenValidator.isFloat(value) ) {
                    return MgfError.MGF_ERROR_ARGUMENT_TYPE;
                }
                va[i] += _MgfTokenValidator.parseFloat(value);
                pos++;
                n++;
                boxPos += boxStep;
            }
            if ( n > 1 ) {
                va[i] /= (double)n;
            }
            if ( va[i] > scale ) {
                scale = va[i];
            }
            else if ( va[i] < -scale ) {
                scale = -va[i];
            }
        }
        if ( scale <= epsilon ) {
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        scale = NOMINAL_MAXIMUM_SAMPLE_VALUE / scale;
        sampleSum = 0; // Convert to our spacing
        inputWaveLengthInNanometers = minimumInNanometers;
        pos = 0;
        for ( i = 0, waveLengthInNanometers = MINIMUM_WAVE_LENGTH_NANOMETERS; i < NUMBER_OF_SPECTRAL_SAMPLES; i++, waveLengthInNanometers += (int)waveLengthStepInNanometers() ) {
            if ( waveLengthInNanometers < minimumInNanometers || waveLengthInNanometers > maximumInNanometers ) {
                samples[i] = 0;
            }
            else {
                while ( inputWaveLengthInNanometers + stepInNanometers < waveLengthInNanometers + epsilon ) {
                    inputWaveLengthInNanometers += stepInNanometers;
                    pos++;
                }
                if ( waveLengthInNanometers + epsilon >= inputWaveLengthInNanometers && waveLengthInNanometers - epsilon <= inputWaveLengthInNanometers ) {
                    samples[i] = (short)Math.round(scale * va[pos] + 0.5);
                }
                else {
                    // Interpolate if necessary
                    samples[i] = (short)Math.round(0.5 + scale / stepInNanometers *
                                                   (va[pos] * (inputWaveLengthInNanometers + stepInNanometers - waveLengthInNanometers) +
                                                    va[pos + 1] * (waveLengthInNanometers - inputWaveLengthInNanometers)));
                }
                sampleSum += samples[i];
            }
        }
        flags = DEFINED_WITH_SPECTRUM | SPECTRUM_IS_SET;
        return MgfError.MGF_OK;
    }

    /**
    "cct": set black body spectrum
    */
    public int setBlackBodyTemperatureInKelvin(double temperatureInKelvin)
    {
        if ( temperatureInKelvin < 1000 ) {
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        double waveLengthInMeters = blackBodyPeakWaveLengthInMeters(temperatureInKelvin);
        // Scale factor based on peak
        if ( waveLengthInMeters < MINIMUM_WAVE_LENGTH_NANOMETERS * 1e-9 ) {
            waveLengthInMeters = MINIMUM_WAVE_LENGTH_NANOMETERS * 1e-9;
        }
        else if ( waveLengthInMeters > MAXIMUM_WAVE_LENGTH_NANOMETERS * 1e-9 ) {
            waveLengthInMeters = MAXIMUM_WAVE_LENGTH_NANOMETERS * 1e-9;
        }
        double sf = NOMINAL_MAXIMUM_SAMPLE_VALUE / blackBodySpectralRadiance(waveLengthInMeters, temperatureInKelvin);
        sampleSum = 0;
        for ( int i = 0; i < NUMBER_OF_SPECTRAL_SAMPLES; i++ ) {
            waveLengthInMeters = (MINIMUM_WAVE_LENGTH_NANOMETERS + (double)i * waveLengthStepInNanometers()) * 1e-9;
            sampleSum += samples[i] = (short)Math.round(sf * blackBodySpectralRadiance(waveLengthInMeters, temperatureInKelvin) + 0.5);
        }
        flags = DEFINED_WITH_SPECTRUM | SPECTRUM_IS_SET;
        return MgfError.MGF_OK;
    }

    /**
    Computes the representations in fl that are not set
    */
    public void fixColorRepresentation(int fl)
    {
        double x;
        double y;
        double z;
        int i;

        fl &= ~flags; // Ignore what's done
        if ( fl == 0 ) {
            // Everything's done!
            return;
        }
        if ( (flags & (XY_IS_SET | SPECTRUM_IS_SET)) == 0 ) {
            // Nothing set!
            assign(DEFAULT_COLOR);
        }
        if ( (fl & XY_IS_SET) != 0 ) {
            // spec -> cxy
            x = 0.0;
            y = 0.0;
            z = 0.0;
            for ( i = 0; i < NUMBER_OF_SPECTRAL_SAMPLES; i++ ) {
                x += CIE_X_OBSERVER.samples[i] * samples[i];
                y += CIE_Y_OBSERVER.samples[i] * samples[i];
                z += CIE_Z_OBSERVER.samples[i] * samples[i];
            }
            x /= (double)CIE_X_OBSERVER.sampleSum;
            y /= (double)CIE_Y_OBSERVER.sampleSum;
            z /= (double)CIE_Z_OBSERVER.sampleSum;
            z += x + y;
            chromaticityX = x / z;
            chromaticityY = y / z;
            flags |= XY_IS_SET;
        }
        else if ( (fl & SPECTRUM_IS_SET) != 0 ) {
            // cxy -> spec
            x = chromaticityX;
            y = chromaticityY;
            z = 1.0 - x - y;
            sampleSum = 0;
            for ( i = 0; i < NUMBER_OF_SPECTRAL_SAMPLES; i++ ) {
                samples[i] = (short)Math.round(x * CIE_X_PRIMARY.samples[i] + y * CIE_Y_PRIMARY.samples[i]
                                               + z * CIE_Z_PRIMARY.samples[i] + 0.5);
                if ( samples[i] < 0 ) {
                    // Out of gamut!
                    samples[i] = 0;
                }
                else {
                    sampleSum += samples[i];
                }
            }
            flags |= SPECTRUM_IS_SET;
        }
        if ( (fl & EFFICACY_IS_SET) != 0 ) {
            // Compute efficacy
            if ( (flags & SPECTRUM_IS_SET) != 0 ) {
                // From spectrum
                y = 0.0;
                for ( i = 0; i < NUMBER_OF_SPECTRAL_SAMPLES; i++ ) {
                    y += CIE_Y_OBSERVER.samples[i] * samples[i];
                }
                efficacyInLumensPerWatt = peakLumensPerWatt() * y / (double)sampleSum;
            }
            else {
                // From (x, y)
                efficacyInLumensPerWatt = chromaticityX * CIE_X_OBSERVER.efficacyInLumensPerWatt + chromaticityY * CIE_Y_OBSERVER.efficacyInLumensPerWatt +
                           (1.0 - chromaticityX - chromaticityY) * CIE_Z_OBSERVER.efficacyInLumensPerWatt;
            }
            flags |= EFFICACY_IS_SET;
        }
    }

    // A copy with the representations in fl computed
    public MgfColor withRepresentation(int fl)
    {
        MgfColor copy = new MgfColor(this);
        copy.fixColorRepresentation(fl);
        return copy;
    }

    /**
    "cmix" step: this color becomes w1 of c1 and w2 of c2, computing the
    representations they need (c1 may be this color)
    */
    public void mix(double w1, MgfColor c1, double w2, MgfColor c2)
    {
        double scale;
        double[] cMix = new double[NUMBER_OF_SPECTRAL_SAMPLES];

        if ( ((c1.flags | c2.flags) & DEFINED_WITH_SPECTRUM) != 0 ) {
            int i;
            // Spectral mixing
            c1.fixColorRepresentation(SPECTRUM_IS_SET | EFFICACY_IS_SET);
            c2.fixColorRepresentation(SPECTRUM_IS_SET | EFFICACY_IS_SET);
            w1 /= c1.efficacyInLumensPerWatt * (double)c1.sampleSum;
            w2 /= c2.efficacyInLumensPerWatt * (double)c2.sampleSum;
            scale = 0.0;
            for ( i = 0; i < NUMBER_OF_SPECTRAL_SAMPLES; i++ ) {
                cMix[i] = w1 * c1.samples[i] + w2 * c2.samples[i];
                if ( cMix[i] > scale ) {
                    scale = cMix[i];
                }
            }
            scale = NOMINAL_MAXIMUM_SAMPLE_VALUE / scale;
            sampleSum = 0;
            for ( i = 0; i < NUMBER_OF_SPECTRAL_SAMPLES; i++ ) {
                sampleSum += samples[i] = (short)Math.round(scale * cMix[i] + 0.5);
            }
            flags = DEFINED_WITH_SPECTRUM | SPECTRUM_IS_SET;
        }
        else {
            // CIE xy mixing
            c1.fixColorRepresentation(XY_IS_SET);
            c2.fixColorRepresentation(XY_IS_SET);
            scale = w1 / c1.chromaticityY + w2 / c2.chromaticityY;
            if ( scale == 0.0 ) {
                return;
            }
            scale = 1.0 / scale;
            chromaticityX = (c1.chromaticityX * w1 / c1.chromaticityY + c2.chromaticityX * w2 / c2.chromaticityY) * scale;
            chromaticityY = (w1 + w2) * scale;
            flags = DEFINED_WITH_XY | XY_IS_SET;
        }
    }
}
