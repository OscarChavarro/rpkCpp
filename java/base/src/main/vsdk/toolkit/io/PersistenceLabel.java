package vsdk.toolkit.io;

/**
A label started by `PersistenceElement.startLabel`. Closing it ends it, so
it can be used in a try-with-resources statement as well as given to
`PersistenceElement.endLabel`.
*/
public final class PersistenceLabel implements AutoCloseable
{
    /** The label of the implementations that ignore labels. */
    public static final PersistenceLabel NONE =
        new PersistenceLabel(null, -1, "", "");

    private final PersistenceElement owner;
    private final int id;
    private final String typeName;
    private final String name;
    private String text;

    /**
    @param owner the element that started the label, or null for a label
    whose end is not reported
    @param id the identifier of the label in its element
    @param typeName the qualified name of the class of the labeled entity
    @param name the role of the labeled data in that entity
    */
    public PersistenceLabel(PersistenceElement owner, int id,
        String typeName, String name)
    {
        this.owner = owner;
        this.id = id;
        this.typeName = typeName;
        this.name = name;
        text = null;
    }

    public int getId()
    {
        return id;
    }

    public String getTypeName()
    {
        return typeName;
    }

    public String getName()
    {
        return name;
    }

    /** What the labeled data turned out to be, or null. */
    public String getText()
    {
        return text;
    }

    /**
    Says in words what the labeled data is, once it was read and before the
    label ends: the event of a music, the kind of a record... `NONE`, which
    every element that ignores labels shares, keeps no text.
    */
    public void setText(String value)
    {
        if ( id >= 0 ) {
            text = value;
        }
    }

    @Override
    public void close()
    {
        if ( owner != null ) {
            owner.endLabel(this);
        }
    }
}

//===========================================================================
//= EOF                                                                     =
//===========================================================================
