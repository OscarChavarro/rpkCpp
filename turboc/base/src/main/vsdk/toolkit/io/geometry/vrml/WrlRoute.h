#ifndef __WRL_ROUTE__
#define __WRL_ROUTE__

#include "vsdk/toolkit/common/VSDK.h"

#include "java/lang/String.h"

class WrlNode;

/**
`ROUTE from.eventOut TO to.eventIn` (VRML 97, 4.10.2). Routes are kept so
that documents can be written back; they are never executed.
*/
class WrlRoute {
  private:
    /// ARENA: node of the document tables; deleted with its `WrlDocument`.
    const WrlNode *fromNodeRef;
    String fromEvent;
    /// ARENA: node of the document tables; deleted with its `WrlDocument`.
    const WrlNode *toNodeRef;
    String toEvent;
    int line;

  public:
    /// ARENA: `inFromNodeRef`, `inToNodeRef`: node of the document tables; deleted with its
    /// `WrlDocument`.
    WrlRoute(const WrlNode *inFromNodeRef, const String &inFromEvent, const WrlNode *inToNodeRef,
        const String &inToEvent, int inLine);
  private:
    WrlRoute(const WrlRoute &);
    WrlRoute &operator=(const WrlRoute &);
  public:

    /// ARENA (return): node of the document tables; deleted with its `WrlDocument`.
    const WrlNode *getFromNode() const;
    const String &getFromEvent() const;
    /// ARENA (return): node of the document tables; deleted with its `WrlDocument`.
    const WrlNode *getToNode() const;
    const String &getToEvent() const;
    int getLine() const;
};

#endif
