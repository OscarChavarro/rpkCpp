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
    const WrlNode *fromNode;
    String fromEvent;
    const WrlNode *toNode;
    String toEvent;
    int line;

  public:
    WrlRoute(const WrlNode *inFromNode, const String &inFromEvent, const WrlNode *inToNode,
        const String &inToEvent, int inLine);
  private:
    WrlRoute(const WrlRoute &);
    WrlRoute &operator=(const WrlRoute &);
  public:

    const WrlNode *getFromNode() const;
    const String &getFromEvent() const;
    const WrlNode *getToNode() const;
    const String &getToEvent() const;
    int getLine() const;
};

#endif
