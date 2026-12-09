package vsdk.toolkit.io.geometry.mgf;

/**
The arrays "-a n" of an "xf" entity, and where the array body starts: the
input (_MgfInput id) and the line number of its "xf" line
*/
public class _MgfTransformArray {
    public static final int TRANSFORM_MAXIMUM_DIMENSIONS = 8;
    private final int startingInputId;
    private final int startingLineNumber;
    private int numberOfDimensions;
    private final _MgfTransformArrayDimension[] dimensions;

    public _MgfTransformArray(int inStartingInputId, int inStartingLineNumber)
    {
        startingInputId = inStartingInputId;
        startingLineNumber = inStartingLineNumber;
        numberOfDimensions = 0;
        dimensions = new _MgfTransformArrayDimension[TRANSFORM_MAXIMUM_DIMENSIONS];
        for ( int i = 0; i < TRANSFORM_MAXIMUM_DIMENSIONS; i++ ) {
            dimensions[i] = new _MgfTransformArrayDimension();
        }
    }

    public int getStartingInputId()
    {
        return startingInputId;
    }

    public int getStartingLineNumber()
    {
        return startingLineNumber;
    }

    // Adds a dimension of the given size, its counter at 0; at most
    // TRANSFORM_MAXIMUM_DIMENSIONS
    public void addDimension(short size)
    {
        dimensions[numberOfDimensions++].start(size);
    }

    public int getNumberOfDimensions()
    {
        return numberOfDimensions;
    }

    public _MgfTransformArrayDimension getDimension(int index)
    {
        return dimensions[index];
    }
}
