package vsdk.toolkit.io.geometry.mgf;

/**
One dimension "-a n" of an "xf" array: its size and the counter that runs
from 0 to n - 1, with the text the counter is given to the transform and to
the instance name
*/
public class _MgfTransformArrayDimension {
    private short counter;
    private short size;
    private String counterText;

    public _MgfTransformArrayDimension()
    {
        counter = 0;
        size = 0;
        counterText = "0";
    }

    // Starts the counter at 0
    public void start(short inSize)
    {
        counterText = "0";
        counter = 0;
        size = inSize;
    }

    // Increments the counter; false when it reached the size
    public boolean advance()
    {
        return ++counter < size;
    }

    // Back to 0, text included
    public void restart()
    {
        counterText = "0";
        counter = 0;
    }

    // Writes the counter into its text
    public void updateCounterText()
    {
        counterText = Integer.toString(counter);
    }

    public String getCounterText()
    {
        return counterText;
    }
}
