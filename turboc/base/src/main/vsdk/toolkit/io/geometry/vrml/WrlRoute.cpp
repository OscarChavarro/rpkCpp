#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/vrml/WrlRoute.h"

WrlRoute::WrlRoute(
    const WrlNode *inFromNodeRef,
    const String &inFromEvent,
    const WrlNode *inToNodeRef,
    const String &inToEvent,
    int inLine):
    fromNodeRef(inFromNodeRef),
    fromEvent(inFromEvent),
    toNodeRef(inToNodeRef),
    toEvent(inToEvent),
    line(inLine)
{
}

const WrlNode *
WrlRoute::getFromNode() const
{
    return fromNodeRef;
}

const String &
WrlRoute::getFromEvent() const
{
    return fromEvent;
}

const WrlNode *
WrlRoute::getToNode() const
{
    return toNodeRef;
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
