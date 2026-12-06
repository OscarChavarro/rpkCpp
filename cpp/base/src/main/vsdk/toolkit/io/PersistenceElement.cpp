#include "vsdk/toolkit/io/PersistenceElement.h"

PersistenceElement::~PersistenceElement()
{
}

PersistenceLabel *
PersistenceElement::startLabel(const char * /*typeName*/, const char * /*name*/)
{
    return &PersistenceLabel::NONE;
}

void
PersistenceElement::endLabel(PersistenceLabel * /*label*/)
{
}
