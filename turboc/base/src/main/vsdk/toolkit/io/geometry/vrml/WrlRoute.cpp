#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/vrml/WrlRoute.h"

WrlRoute::WrlRoute(
    const WrlNode *inFromNode,
    const String &inFromEvent,
    const WrlNode *inToNode,
    const String &inToEvent,
    int inLine):
    fromNode(inFromNode),
    fromEvent(inFromEvent),
    toNode(inToNode),
    toEvent(inToEvent),
    line(inLine)
{
}

const WrlNode *
WrlRoute::getFromNode() const
{
    return fromNode;
}

const String &
WrlRoute::getFromEvent() const
{
    return fromEvent;
}

const WrlNode *
WrlRoute::getToNode() const
{
    return toNode;
}

const String &
WrlRoute::getToEvent() const
{
    return toEvent;
}

int
WrlRoute::getLine() const
{
    return line;
}
