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
    /// BORROW: element that started the label and outlives it, or null; never deleted here.
    PersistenceElement *ownerRef;
    int id;
    String typeName;
    String name;
    String text;

  public:
    /// The label of the implementations that ignore labels: a public constant, whose address is
    /// compared
    static PersistenceLabel NONE;

    /**
    @param ownerRef the element that started the label, or NULL for a label
    whose end is not reported
    @param id the identifier of the label in its element
    @param typeNameRef the qualified name of the class of the labeled entity
    @param nameRef the role of the labeled data in that entity
    */
    /// BORROW: `ownerRef`: element that starts the label and outlives it, or null; never deleted
    /// here.
    /// BORROW: `typeNameRef`, `nameRef`: valid during the call; never deleted here.
    PersistenceLabel(PersistenceElement *ownerRef, int id, const char *typeNameRef, const char *nameRef);

    int getId() const;
    /// BORROW (return): text of this label; valid while it lives; never deleted by the caller.
    const char *getTypeName() const;
    /// BORROW (return): text of this label; valid while it lives; never deleted by the caller.
    const char *getName() const;
    /// What the labeled data turned out to be, or an empty text
    const String &getText() const;
    /**
    Says in words what the labeled data is, once it was read and before the
    label ends: the event of a music, the kind of a record... `NONE`, which
    every element that ignores labels shares, keeps no text.
    */
    void setText(const String &value);
    void close();
};

#endif
