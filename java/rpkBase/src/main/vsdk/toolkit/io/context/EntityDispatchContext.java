package vsdk.toolkit.io.context;

import java.util.ArrayList;

/**
Handler of one MGF entity. The arguments are the words of the entity, the
entity name first; they are only valid during the call.
*/
public abstract class EntityDispatchContext {
    public abstract int handle(ArrayList<String> arguments, ParseContext context);

    public abstract HandlerRoleContext type();
}
