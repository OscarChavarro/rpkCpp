#ifndef __WRL_NODE_TYPE__
#define __WRL_NODE_TYPE__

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
    java::String name;
    java::ArrayList<WrlFieldDeclaration> declarations;
    const WrlPrototype *prototype;
    bool script;

  public:
    WrlNodeType(
        const java::String &inName,
        const java::ArrayList<WrlFieldDeclaration> &inDeclarations,
        const WrlPrototype *inPrototype,
        bool inScript);
    WrlNodeType(const WrlNodeType &) = delete;
    WrlNodeType &operator=(const WrlNodeType &) = delete;

    const java::String &getName() const;
    int getDeclarationCount() const;
    const WrlFieldDeclaration &getDeclaration(int index) const;

    /// The declaration of that exact name, or nullptr
    const WrlFieldDeclaration *findDeclaration(const java::String &fieldName) const;

    /**
    The declaration that receives the event of that name: an eventIn, or
    an exposedField named `name` or `set_name`; nullptr if there is none
    */
    const WrlFieldDeclaration *findEventIn(const java::String &eventName) const;

    /**
    The declaration that sends the event of that name: an eventOut, or an
    exposedField named `name` or `name_changed`; nullptr if there is none
    */
    const WrlFieldDeclaration *findEventOut(const java::String &eventName) const;

    /// The PROTO or EXTERNPROTO of a user type; nullptr for a built-in type
    const WrlPrototype *getPrototype() const;
    bool isBuiltIn() const;
    bool isScript() const;

    /// The same lookups over any list of declarations
    static const WrlFieldDeclaration *findIn(
        const java::ArrayList<WrlFieldDeclaration> &list,
        const java::String &fieldName);
    static const WrlFieldDeclaration *findEventInIn(
        const java::ArrayList<WrlFieldDeclaration> &list,
        const java::String &eventName);
    static const WrlFieldDeclaration *findEventOutIn(
        const java::ArrayList<WrlFieldDeclaration> &list,
        const java::String &eventName);
};

#endif
