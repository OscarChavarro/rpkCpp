#ifndef __WRL_NODE_TYPE__
#define __WRL_NODE_TYPE__

#include "vsdk/toolkit/common/VSDK.h"

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlFieldDeclaration.h"

class WrlPrototype;

/**
A node type: its name and the declarations of its interface. The 54
built-in types come from `WrlBuiltInNodeTypes`; each PROTO and EXTERNPROTO
defines one more, which knows its prototype. The Script type also accepts
interface declarations inside each node (VRML 97, 6.40).
*/
class WrlNodeType {
  private:
    String name;
    ArrayList<WrlFieldDeclaration> declarations;
    /// BORROW: the prototype that holds this type as an attribute; null for a built-in type.
    const WrlPrototype *prototypeRef;
    BOOLEAN script;

  public:
    /// BORROW: `inPrototypeRef`: the prototype that holds this type as an attribute; null for a
    /// built-in type.
    WrlNodeType(
        const String &inName,
        const ArrayList<WrlFieldDeclaration> &inDeclarations,
        const WrlPrototype *inPrototypeRef,
        BOOLEAN inScript);
  private:
    WrlNodeType(const WrlNodeType &);
    WrlNodeType &operator=(const WrlNodeType &);
  public:

    const String &getName() const;
    int getDeclarationCount() const;
    const WrlFieldDeclaration &getDeclaration(int index) const;

    /// The declaration of that exact name, or nullptr
    /// BORROW (return): declaration held by value in this type; valid while it lives; null when not
    /// found.
    const WrlFieldDeclaration *findDeclaration(const String &fieldName) const;

    /**
    The declaration that receives the event of that name: an eventIn, or
    an exposedField named `name` or `set_name`; nullptr if there is none
    */
    /// BORROW (return): declaration held by value in this type; valid while it lives; null when not
    /// found.
    const WrlFieldDeclaration *findEventIn(const String &eventName) const;

    /**
    The declaration that sends the event of that name: an eventOut, or an
    exposedField named `name` or `name_changed`; nullptr if there is none
    */
    /// BORROW (return): declaration held by value in this type; valid while it lives; null when not
    /// found.
    const WrlFieldDeclaration *findEventOut(const String &eventName) const;

    /// The PROTO or EXTERNPROTO of a user type; nullptr for a built-in type
    /// BORROW (return): the prototype that holds this type; null for a built-in type; never deleted
    /// by the caller.
    const WrlPrototype *getPrototype() const;
    BOOLEAN isBuiltIn() const;
    BOOLEAN isScript() const;

    /// The same lookups over any list of declarations
    /// BORROW (return): declaration held by value in the list; valid while it lives; null when not
    /// found.
    static const WrlFieldDeclaration *findIn(
        const ArrayList<WrlFieldDeclaration> &list,
        const String &fieldName);
    /// BORROW (return): declaration held by value in the list; valid while it lives; null when not
    /// found.
    static const WrlFieldDeclaration *findEventInIn(
        const ArrayList<WrlFieldDeclaration> &list,
        const String &eventName);
    /// BORROW (return): declaration held by value in the list; valid while it lives; null when not
    /// found.
    static const WrlFieldDeclaration *findEventOutIn(
        const ArrayList<WrlFieldDeclaration> &list,
        const String &eventName);
};

#endif
