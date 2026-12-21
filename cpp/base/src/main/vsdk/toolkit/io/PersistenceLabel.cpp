#include "vsdk/toolkit/io/PersistenceLabel.h"
#include "vsdk/toolkit/io/PersistenceElement.h"

PersistenceLabel PersistenceLabel::NONE(nullptr, -1, "", "");

PersistenceLabel::PersistenceLabel(PersistenceElement *owner, int id, const char *typeName, const char *name):
    owner(owner), id(id), typeName(typeName == nullptr ? "" : typeName), name(name == nullptr ? "" : name)
{
}

int
PersistenceLabel::getId() const
{
    return id;
}

const char *
PersistenceLabel::getTypeName() const
{
    return typeName.c_str();
}

const char *
PersistenceLabel::getName() const
{
    return name.c_str();
}

const java::String &
PersistenceLabel::getText() const
{
    return text;
}

void
PersistenceLabel::setText(const java::String &value)
{
    if ( id >= 0 ) {
        text = value;
    }
}

void
PersistenceLabel::close()
{
    if ( owner != nullptr ) {
        owner->endLabel(this);
    }
}
