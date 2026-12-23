#ifndef __RADIANCE_HIERARCHY_LINK__
#define __RADIANCE_HIERARCHY_LINK__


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
    int source; // Element number, -1 for none
    int receiver; // Element number, -1 for none

  public:
    RadianceHierarchyLink();

    RadianceHierarchyLink(int inId, int inSource, int inReceiver);

    int getId() const;
    int getSource() const;
    int getReceiver() const;
    bool isEmpty() const;
};

inline
RadianceHierarchyLink::RadianceHierarchyLink() : id(-1), source(-1), receiver(-1) {
}

inline
RadianceHierarchyLink::RadianceHierarchyLink(int inId, int inSource, int inReceiver) : id(inId), source(inSource), receiver(inReceiver) {
}

inline int
RadianceHierarchyLink::getId() const {
    return id;
}

inline int
RadianceHierarchyLink::getSource() const {
    return source;
}

inline int
RadianceHierarchyLink::getReceiver() const {
    return receiver;
}

inline bool
RadianceHierarchyLink::isEmpty() const {
    return source < 0 || receiver < 0;
}

#endif
