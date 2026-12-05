import { CloneNotSupportedException } from "../../../java/lang/CloneNotSupportedException.js";
import { isCloneable } from "../../../java/lang/Cloneable.js";
import { ENTITY_ACCESSORS } from "./_EntityAccessors.js";
import { entityJavaClassName } from "./_EntityJavaClassNames.js";
import { EntityEvent, EntityEventType } from "./EntityEvent.js";
import type { EntityListener } from "./EntityListener.js";
import type { ModelElement } from "./ModelElement.js";

/** Base class for serializable elements of Vitral's model. */
export class Entity implements ModelElement {
    public static readonly BYTE_SIZE_IN_BYTES = 1;
    public static readonly INT_SIZE_IN_BYTES = 4;
    public static readonly LONG_SIZE_IN_BYTES = 8;
    public static readonly FLOAT_SIZE_IN_BYTES = 4;
    public static readonly DOUBLE_SIZE_IN_BYTES = 8;
    public static readonly VECTOR3D_SIZE_IN_BYTES = 24;
    public static readonly COLORRGB_SIZE_IN_BYTES = 24;
    public static readonly POINTER_SIZE_IN_BYTES = 8;

    /**
    Control specifications used by reflection-based generic editors to build
    GUI dialogs for this entity. Kept null until first used, so fine-grained
    entities (vertices, half-edges, ...) do not pay for an empty list.
    */
    private controlSpecifications: string[] | null = null;

    /**
    Subscribers notified by `update()` and `dispose()`; kept null until the
    first subscription. Not part of the model (Java marks it transient).
    */
    private entityListeners: EntityListener[] | null = null;

    public getSizeInBytes(): number {
        return 0;
    }

    /**
    Returns the control specifications used by reflection-based generic
    editors, creating an empty list on first access.
    @return the mutable list of control specifications for this entity
    */
    public getControlSpecifications(): string[] {
        if (this.controlSpecifications === null) {
            this.controlSpecifications = [];
        }
        return this.controlSpecifications;
    }

    /**
    Replaces the control specifications used by reflection-based generic
    editors.
    @param controlSpecifications new list of control specifications; may be
    null to release the current list
    */
    public setControlSpecifications(controlSpecifications: string[] | null): void {
        this.controlSpecifications = controlSpecifications;
    }

    /**
    Subscribes a listener to the events of this entity. Adding the same
    listener twice has no effect.
    @param listener object to notify; null is ignored
    */
    public addEntityListener(listener: EntityListener | null): void {
        if (listener === null) {
            return;
        }
        if (this.entityListeners === null) {
            this.entityListeners = [];
        }
        if (!this.entityListeners.includes(listener)) {
            this.entityListeners.push(listener);
        }
    }

    /**
    Unsubscribes a listener from the events of this entity.
    @param listener object to stop notifying
    */
    public removeEntityListener(listener: EntityListener): void {
        if (this.entityListeners === null) {
            return;
        }
        const index = this.entityListeners.indexOf(listener);
        if (index >= 0) {
            this.entityListeners.splice(index, 1);
        }
    }

    /**
    Notifies the subscribers that this entity changed. Code that modifies an
    entity (editors, tools) calls this method after the change, so the
    objects that depend on the entity can refresh.
    */
    public update(): void {
        this.fireEntityEvent(EntityEventType.UPDATED);
    }

    /**
    Notifies the subscribers that this entity was discarded (for example,
    deleted from a scene) and then drops all of them. This is the counterpart
    of emitting the event from a C++ destructor: the entity data is kept, so
    an undo operation can still insert it again.
    */
    public dispose(): void {
        this.fireEntityEvent(EntityEventType.DELETED);
        this.entityListeners = null;
    }

    private fireEntityEvent(type: EntityEventType): void {
        if (this.entityListeners === null || this.entityListeners.length === 0) {
            return;
        }
        const event = new EntityEvent(this, type);
        // Copy: listeners may unsubscribe while being notified
        const listeners = [...this.entityListeners];
        for (const listener of listeners) {
            listener.notifyEntityEvent(event);
        }
    }

    /**
    Java's method, stage 3: report get/set pairs with the same name and
    parameter type. Stages 1 and 2 (the getters with no argument and a
    supported return type, and the setters with a single argument and no
    return) come from `Class.getMethods()` in Java; here they come from the
    `_EntityAccessors` table generated from the Java core. The JDK leaves the
    order of `getMethods()` unspecified (it changes between runs), so the
    result is compared with Java as a set.

    A class without Java counterpart (a TypeScript-only subclass) falls back to
    `inferEncapsulatedVariables`.
    */
    public getEncapsulatedVariables(): string[] {
        const accessors = Object.prototype.hasOwnProperty.call(ENTITY_ACCESSORS, this.constructor.name)
            ? ENTITY_ACCESSORS[this.constructor.name]
            : undefined;
        if (accessors === undefined) {
            return this.inferEncapsulatedVariables();
        }
        let i: number;
        let j: number;
        const variableSpecs: string[] = [];
        for (i = 0; i < accessors.getters.length; i++) {
            const [gname, r] = accessors.getters[i]!.split(":") as [string, string];
            for (j = 0; j < accessors.setters.length; j++) {
                const [sname, t] = accessors.setters[j]!.split(":") as [string, string];
                if (gname === sname && t === r) {
                    const s = gname.toLowerCase();
                    const variableName = s.substring(0, 1) + gname.substring(1);
                    variableSpecs.push(r + ":" + variableName);
                    break;
                }
            }
        }
        return variableSpecs;
    }

    /**
    Pairs getX/setX methods of a class that has no Java reflection data.
    TypeScript erases method signatures, so control specifications provide
    declared types where available. Other pairs use the getter's value to
    identify a supported runtime type.
    */
    private inferEncapsulatedVariables(): string[] {
        const getters = new Map<string, () => unknown>();
        const setters = new Set<string>();
        let prototype: object | null = Object.getPrototypeOf(this);
        while (prototype !== null && prototype !== Entity.prototype) {
            for (const name of Object.getOwnPropertyNames(prototype)) {
                const descriptor = Object.getOwnPropertyDescriptor(prototype, name);
                if (typeof descriptor?.value !== "function") continue;
                if (name.startsWith("get") && name.length > 3 && descriptor.value.length === 0) {
                    const property = name.slice(3);
                    if (!getters.has(property)) getters.set(property, descriptor.value.bind(this) as () => unknown);
                }
                if (name.startsWith("set") && name.length > 3 && descriptor.value.length === 1)
                    setters.add(name.slice(3));
            }
            prototype = Object.getPrototypeOf(prototype);
        }
        const declaredTypes = new Map<string, string>();
        for (const specification of this.controlSpecifications ?? []) {
            const [type, name] = specification.split(";", 2);
            if (type !== undefined && name !== undefined) declaredTypes.set(name.trim(), type.trim());
        }

        const variables: string[] = [];
        for (const [name, getter] of getters) {
            if (!setters.has(name)) continue;
            const variable = name.charAt(0).toLowerCase() + name.slice(1);
            const declaredType = declaredTypes.get(variable);
            let type: string | undefined;
            if (declaredType !== undefined) {
                type = Entity.typeIsSupported(declaredType) ? declaredType : undefined;
            } else {
                try {
                    type = Entity.supportedTypeName(getter());
                } catch {
                    continue;
                }
            }
            if (type !== undefined) variables.push(`${type}:${variable}`);
        }
        return variables;
    }

    private static typeIsSupported(type: string): boolean {
        switch (type) {
            case "long":
            case "int":
            case "float":
            case "double":
            case "byte":
            case "boolean":
            case "char":
            case "short":
            case "java.lang.String":
            case "vsdk.toolkit.common.linealAlgebra.Vector2Dd":
            case "vsdk.toolkit.common.linealAlgebra.Vector3Dd":
            case "vsdk.toolkit.common.linealAlgebra.Vector4Dd":
            case "vsdk.toolkit.common.color.ColorRgb":
            case "vsdk.toolkit.common.linealAlgebra.Matrix4x4d":
                return true;
            default:
                return false;
        }
    }

    private static supportedTypeName(value: unknown): string | undefined {
        switch (typeof value) {
            case "number":
                return "double";
            case "bigint":
                return "long";
            case "boolean":
                return "boolean";
            case "string":
                return "java.lang.String";
            case "object": {
                const name = value?.constructor?.name;
                if (name === "ColorRgb") return "vsdk.toolkit.common.color.ColorRgb";
                const type = `vsdk.toolkit.common.linealAlgebra.${name}`;
                return Entity.typeIsSupported(type) ? type : undefined;
            }
            default:
                return undefined;
        }
    }

    /**
    Just to do not break the inheritance chain.
    Java's `super.clone()` is `Object.clone()`: it throws a
    `CloneNotSupportedException` naming the class when the class does not
    implement `Cloneable` (see `java/lang/Cloneable`), and it makes a shallow
    copy otherwise.
    @return a shallow copy, for the subclasses that implement `Cloneable`
    @throws CloneNotSupportedException
    */
    public clone(): unknown {
        if (!isCloneable(this)) {
            throw new CloneNotSupportedException(entityJavaClassName(this));
        }
        return Object.assign(Object.create(Object.getPrototypeOf(this) as object) as object, this);
    }
}
