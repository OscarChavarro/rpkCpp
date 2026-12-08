#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/vrml/WrlRoute.h"

WrlRoute::WrlRoute(
    const WrlNode *inFromNode,
    const java::String &inFromEvent,
    const WrlNode *inToNode,
    const java::String &inToEvent,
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

const java::String &
WrlRoute::getFromEvent() const
{
    return fromEvent;
}

const WrlNode *
WrlRoute::getToNode() const
{
    return toNode;
}

const java::String &
WrlRoute::getToEvent() const
{
    return toEvent;
}

int
WrlRoute::getLine() const
{
    return line;
}
