package vsdk.toolkit.scene;

/**
Read-only description of one link (interaction) between two elements of the
hierarchy of a radiance method, as given by its RadianceHierarchyView: the
energy of the link flows from the source element to the receiver element.
The identifier tells two links apart (two links with the same identifier are
the same link); a link without elements is empty.
*/
public final class RadianceHierarchyLink {
    private final int id;
    private final int source; // Element number, -1 for none
    private final int receiver; // Element number, -1 for none

    public RadianceHierarchyLink() {
        this(-1, -1, -1);
    }

    public RadianceHierarchyLink(int inId, int inSource, int inReceiver) {
        id = inId;
        source = inSource;
        receiver = inReceiver;
    }

    public int getId() {
        return id;
    }

    public int getSource() {
        return source;
    }

    public int getReceiver() {
        return receiver;
    }

    public boolean isEmpty() {
        return source < 0 || receiver < 0;
    }
}
