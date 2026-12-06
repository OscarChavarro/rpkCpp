package vsdk.toolkit.io.context;

import vsdk.toolkit.common.color.Cie;

public class ParseOptionsContext {
    public boolean singleSided;
    public int numberOfQuarterCircleDivisions;
    public boolean monochrome;
    private Cie colorSpace;

    public ParseOptionsContext() {
        singleSided = false;
        numberOfQuarterCircleDivisions = 0;
        monochrome = false;
        colorSpace = new Cie();
    }

    public Cie getColorSpace() {
        return colorSpace;
    }

    public void setColorSpace(Cie inColorSpace) {
        colorSpace = inColorSpace;
    }
}
