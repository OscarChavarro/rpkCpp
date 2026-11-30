#ifndef __RADIANCE_HIERARCHY_LINK__
#define __RADIANCE_HIERARCHY_LINK__

class Element;

/**
Read-only description of one link (interaction) between two elements of the
hierarchy of a radiance method, as given by its RadianceHierarchyView: the
energy of the link flows from the source element to the receiver element.
The identifier tells two links apart (two links with the same identifier are
the same link); a link without elements is empty.
*/
class RadianceHierarchyLink final {
  private:
    int id;
    const Element *source;
    const Element *receiver;

  public:
    RadianceHierarchyLink(): id(-1), source(nullptr), receiver(nullptr) {}

    RadianceHierarchyLink(int inId, const Element *inSource, const Element *inReceiver):
        id(inId), source(inSource), receiver(inReceiver) {}

    int getId() const { return id; }
    const Element *getSource() const { return source; }
    const Element *getReceiver() const { return receiver; }
    bool isEmpty() const { return source == nullptr || receiver == nullptr; }
};

#endif
