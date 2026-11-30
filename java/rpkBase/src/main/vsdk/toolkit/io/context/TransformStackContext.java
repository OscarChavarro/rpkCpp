package vsdk.toolkit.io.context;

import java.util.ArrayList;

public class TransformStackContext {
    public long xid; // Unique transform id
    public short xac; // Context argument count
    public short rev; // Boolean true if vertices reversed
    public TransformContext xf; // Cumulative transformation
    public TransformSequenceContext transformationArray;
    // The arguments of this "xf" entity (without the entity name), as written;
    // an array "-a n" is applied as the iteration "-i counter"
    public ArrayList<String> arguments;
    public TransformStackContext prev; // Previous transformation context

    public TransformStackContext() {
        xid = 0;
        xac = 0;
        rev = 0;
        xf = new TransformContext();
        transformationArray = null;
        arguments = new ArrayList<>();
        prev = null;
    }
}
