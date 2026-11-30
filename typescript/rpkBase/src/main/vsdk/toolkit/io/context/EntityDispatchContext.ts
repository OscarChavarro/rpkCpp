import { HandlerRoleContext } from "./HandlerRoleContext";
import { ParseContext } from "./ParseContext";

export abstract class EntityDispatchContext {
  /**
  Handler of one MGF entity. The arguments are the words of the entity, the
  entity name first
  */
  public abstract handle(argumentList: string[], context: ParseContext): number;

  public abstract type(): HandlerRoleContext;
}
