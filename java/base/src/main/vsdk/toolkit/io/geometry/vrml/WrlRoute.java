package vsdk.toolkit.io.geometry.vrml;


/**
`ROUTE from.eventOut TO to.eventIn` (VRML 97, 4.10.2). Routes are kept so
that documents can be written back; they are never executed.
*/
public class WrlRoute {
    private WrlNode fromNode;

    private String fromEvent;

    private WrlNode toNode;

    private String toEvent;

    private int line;

    public WrlRoute(WrlNode inFromNode, String inFromEvent, WrlNode inToNode, String inToEvent, int inLine)
    {
        this.fromNode = inFromNode;
        this.fromEvent = inFromEvent;
        this.toNode = inToNode;
        this.toEvent = inToEvent;
        this.line = inLine;
        
    }

    public WrlNode getFromNode()
    {
        return fromNode;
    }

    public String getFromEvent()
    {
        return fromEvent;
    }

    public WrlNode getToNode()
    {
        return toNode;
    }

    public String getToEvent()
    {
        return toEvent;
    }

    public int getLine()
    {
        return line;
    }
}
