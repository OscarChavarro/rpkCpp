#include "vsdk/toolkit/io/PersistenceLabel.h"
#include "vsdk/toolkit/io/PersistenceElement.h"

PersistenceLabel PersistenceLabel::NONE(NULL, -1, "", "");

PersistenceLabel::PersistenceLabel(PersistenceElement *ownerRef, int id, const char *typeNameRef, const char *nameRef):
    ownerRef(ownerRef), id(id), typeName(typeNameRef == NULL ? "" : typeNameRef), name(nameRef == NULL ? "" : nameRef)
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

const String &
PersistenceLabel::getText() const
{
    return text;
}

void
PersistenceLabel::setText(const String &value)
{
    if ( id >= 0 ) {
        text = value;
    }
}

void
PersistenceLabel::close()
{
    if ( ownerRef != NULL ) {
        ownerRef->endLabel(this);
    }
}
