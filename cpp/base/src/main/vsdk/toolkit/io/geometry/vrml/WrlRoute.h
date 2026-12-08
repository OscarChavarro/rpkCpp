#ifndef __WRL_ROUTE__
#define __WRL_ROUTE__

#include "java/lang/String.h"

class WrlNode;

/**
`ROUTE from.eventOut TO to.eventIn` (VRML 97, 4.10.2). Routes are kept so
that documents can be written back; they are never executed.
*/
class WrlRoute {
  private:
    const WrlNode *fromNode;
    java::String fromEvent;
    const WrlNode *toNode;
    java::String toEvent;
    int line;

  public:
    WrlRoute(const WrlNode *inFromNode, const java::String &inFromEvent, const WrlNode *inToNode,
        const java::String &inToEvent, int inLine);
    WrlRoute(const WrlRoute &) = delete;
    WrlRoute &operator=(const WrlRoute &) = delete;

    const WrlNode *getFromNode() const;
    const java::String &getFromEvent() const;
    const WrlNode *getToNode() const;
    const java::String &getToEvent() const;
    int getLine() const;
};

#endif
