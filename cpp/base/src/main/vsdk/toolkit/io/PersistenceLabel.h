#ifndef __PERSISTENCE_LABEL__
#define __PERSISTENCE_LABEL__

#include "java/lang/String.h"

class PersistenceElement;

/**
C++ port of `vsdk.toolkit.io.PersistenceLabel`: a label started by
`PersistenceElement::startLabel`. Closing it ends it, as giving it to
`PersistenceElement::endLabel` does.
C++ port note: an empty text is no text, Java's null.
*/
class PersistenceLabel {
  private:
    PersistenceElement *owner;
    int id;
    java::String typeName;
    java::String name;
    java::String text;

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
    /// What the labeled data turned out to be, or an empty text
    const java::String &getText() const;
    /**
    Says in words what the labeled data is, once it was read and before the
    label ends: the event of a music, the kind of a record... `NONE`, which
    every element that ignores labels shares, keeps no text.
    */
    void setText(const java::String &value);
    void close();
};

#endif
