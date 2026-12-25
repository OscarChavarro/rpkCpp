#ifndef __ENTITY_EVENT__
#define __ENTITY_EVENT__

class Entity;

/**
Event emitted by an `Entity` to its subscribers (see
`Entity::addEntityListener`) when the entity changes or is discarded.
*/
class EntityEvent {
public:
    /**
    Kinds of events an entity can emit.
    */
    enum Type {
        /** Some attribute of the entity changed, see `Entity::update()` */
        UPDATED,
        /** The entity was discarded, see `Entity::dispose()` */
        DELETED
    };

private:
    /// BORROW: entity that emits the event; valid during the notification; never deleted here.
    Entity *sourceRef;
    Type type;

public:
    /**
    @param sourceRef entity that emits the event
    @param type kind of event
    */
    /// BORROW: `sourceRef`: kept in attribute `sourceRef` (see its owner); never deleted here.
    EntityEvent(Entity *sourceRef, Type type) : sourceRef(sourceRef), type(type) {}

    /**
    @return the entity that emitted the event
    */
    /// BORROW (return): attribute `sourceRef`; never deleted by the caller.
    Entity *getSource() const { return sourceRef; }

    /**
    @return the kind of event
    */
    Type getType() const { return type; }
};

#endif
