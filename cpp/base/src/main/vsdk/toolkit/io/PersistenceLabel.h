#ifndef __PERSISTENCE_LABEL__
#define __PERSISTENCE_LABEL__

#include "java/lang/String.h"

class PersistenceElement;

/**
C++ port of `vsdk.toolkit.io.PersistenceLabel`: a label started by
`PersistenceElement::startLabel`. Closing it ends it, as giving it to
`PersistenceElement::endLabel` does.
*/
class PersistenceLabel {
  private:
    PersistenceElement *owner;
    int id;
    java::String typeName;
    java::String name;

  public:
    /// The label of the implementations that ignore labels
    static PersistenceLabel NONE;

    /**
    @param owner the element that started the label, or nullptr for a label
    whose end is not reported
    @param id the identifier of the label in its element
    @param typeName the qualified name of the class of the labeled entity
    @param name the role of the labeled data in that entity
    */
    PersistenceLabel(PersistenceElement *owner, int id, const char *typeName, const char *name);

    int getId() const;
    const char *getTypeName() const;
    const char *getName() const;
    void close();
};

#endif
