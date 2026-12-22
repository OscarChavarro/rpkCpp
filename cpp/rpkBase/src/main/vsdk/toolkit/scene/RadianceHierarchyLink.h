#ifndef __RADIANCE_HIERARCHY_LINK__
#define __RADIANCE_HIERARCHY_LINK__

class RpkElement;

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
    const RpkElement *source;
    const RpkElement *receiver;

  public:
    RadianceHierarchyLink();

    RadianceHierarchyLink(int inId, const RpkElement *inSource, const RpkElement *inReceiver);

    int getId() const;
    const RpkElement *getSource() const;
    const RpkElement *getReceiver() const;
    bool isEmpty() const;
};

inline
RadianceHierarchyLink::RadianceHierarchyLink() : id(-1), source(nullptr), receiver(nullptr) {
}

inline
RadianceHierarchyLink::RadianceHierarchyLink(int inId, const RpkElement *inSource, const RpkElement *inReceiver) : id(inId), source(inSource), receiver(inReceiver) {
}

inline int
RadianceHierarchyLink::getId() const {
    return id;
}

inline const RpkElement *
RadianceHierarchyLink::getSource() const {
    return source;
}

inline const RpkElement *
RadianceHierarchyLink::getReceiver() const {
    return receiver;
}

inline bool
RadianceHierarchyLink::isEmpty() const {
    return source == nullptr || receiver == nullptr;
}

#endif
