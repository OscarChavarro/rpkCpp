#ifndef __RADIANCE_ELEMENT_TABLE__
#define __RADIANCE_ELEMENT_TABLE__

class RpkElement;
class RadianceHierarchyView;

/**
Top-level radiance element of every face of a scene, indexed by the dense face
index (Patch::getFaceIndex()). The current radiance method creates one element
per face when it is selected (Radiance::setRadianceMethod) and destroys them
when it is replaced; the slots are null otherwise. The table only binds faces
to elements: the elements' contents are the solver's state, which displays and
tools read through the hierarchy view the method publishes with its elements
(nullptr when the method gives none). Owned by the scene; the elements and the
view are owned by the radiance method that created them.
*/
class RadianceElementTable {
  private:
    RpkElement **elements;
    const int numberOfFaces;
    const RadianceHierarchyView *hierarchyView;

    // Not copyable: declared, not defined
    RadianceElementTable(const RadianceElementTable &);
    RadianceElementTable &operator=(const RadianceElementTable &);

  public:
    explicit RadianceElementTable(int inNumberOfFaces);
    ~RadianceElementTable();

    int getNumberOfFaces() const;
    RpkElement *get(int faceIndex) const;
    void set(int faceIndex, RpkElement *element);
    const RadianceHierarchyView *getHierarchyView() const;
    void setHierarchyView(const RadianceHierarchyView *view);
};

inline int
RadianceElementTable::getNumberOfFaces() const {
    return numberOfFaces;
}

inline RpkElement *
RadianceElementTable::get(const int faceIndex) const {
    return elements[faceIndex];
}

inline void
RadianceElementTable::set(const int faceIndex, RpkElement *element) {
    elements[faceIndex] = element;
}

inline const RadianceHierarchyView *
RadianceElementTable::getHierarchyView() const {
    return hierarchyView;
}

inline void
RadianceElementTable::setHierarchyView(const RadianceHierarchyView *view) {
    hierarchyView = view;
}

#endif
