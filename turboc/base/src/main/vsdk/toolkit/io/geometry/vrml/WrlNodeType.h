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
    const WrlPrototype *prototype;
    BOOLEAN script;

  public:
    WrlNodeType(
        const String &inName,
        const ArrayList<WrlFieldDeclaration> &inDeclarations,
        const WrlPrototype *inPrototype,
        BOOLEAN inScript);
  private:
    WrlNodeType(const WrlNodeType &);
    WrlNodeType &operator=(const WrlNodeType &);
  public:

    const String &getName() const;
    int getDeclarationCount() const;
    const WrlFieldDeclaration &getDeclaration(int index) const;

    /// The declaration of that exact name, or nullptr
    const WrlFieldDeclaration *findDeclaration(const String &fieldName) const;

    /**
    The declaration that receives the event of that name: an eventIn, or
    an exposedField named `name` or `set_name`; nullptr if there is none
    */
    const WrlFieldDeclaration *findEventIn(const String &eventName) const;

    /**
    The declaration that sends the event of that name: an eventOut, or an
    exposedField named `name` or `name_changed`; nullptr if there is none
    */
    const WrlFieldDeclaration *findEventOut(const String &eventName) const;

    /// The PROTO or EXTERNPROTO of a user type; nullptr for a built-in type
    const WrlPrototype *getPrototype() const;
    BOOLEAN isBuiltIn() const;
    BOOLEAN isScript() const;

    /// The same lookups over any list of declarations
    static const WrlFieldDeclaration *findIn(
        const ArrayList<WrlFieldDeclaration> &list,
        const String &fieldName);
    static const WrlFieldDeclaration *findEventInIn(
        const ArrayList<WrlFieldDeclaration> &list,
        const String &eventName);
    static const WrlFieldDeclaration *findEventOutIn(
        const ArrayList<WrlFieldDeclaration> &list,
        const String &eventName);
};

#endif
