package vsdk.toolkit.scene;

import vsdk.toolkit.environment.geometry.elements.RpkElement;

/**
Read-only description of one link (interaction) between two elements of the
hierarchy of a radiance method, as given by its RadianceHierarchyView: the
energy of the link flows from the source element to the receiver element.
The identifier tells two links apart (two links with the same identifier are
the same link); a link without elements is empty.
*/
public final class RadianceHierarchyLink {
    private final int id;
    private final RpkElement source;
    private final RpkElement receiver;

    public RadianceHierarchyLink() {
        this(-1, null, null);
    }

    public RadianceHierarchyLink(int inId, RpkElement inSource, RpkElement inReceiver) {
        id = inId;
        source = inSource;
        receiver = inReceiver;
    }

    public int getId() {
        return id;
    }

    public RpkElement getSource() {
        return source;
    }

    public RpkElement getReceiver() {
        return receiver;
    }

    public boolean isEmpty() {
        return source == null || receiver == null;
    }
}
