import { WrlFieldTypeId } from "./WrlFieldTypeId.js";
import { WrlFieldValue } from "./WrlFieldValue.js";

/* ENUM WrlFieldAccess: move to WrlFieldAccess.java */

export enum WrlFieldAccess {
    WRL_FIELD,
    WRL_EXPOSED_FIELD,
    WRL_EVENT_IN,
    WRL_EVENT_OUT,
}

/**
One declaration of a node interface: `field SFFloat radius 1`, `eventIn
SFBool set_bind`... Built-in and PROTO declarations of fields carry their
default value; EXTERNPROTO declarations carry none. The interface
declarations of a Script inside a PROTO body may be `IS`-mapped instead
(`eventIn SFBool clicked IS click`).
*/
export class WrlFieldDeclaration {
    private static readonly ACCESS_NAMES: string[] = ["field", "exposedField", "eventIn", "eventOut"];

    private access!: WrlFieldAccess;

    private type!: WrlFieldTypeId;

    private name!: string;

    private withValue!: boolean;

    private value!: WrlFieldValue;

    private isTarget!: string;

    public constructor();
    public constructor(
        inAccess: WrlFieldAccess,
        inType: WrlFieldTypeId,
        inName: string,
        inWithValue: boolean,
        inValue: WrlFieldValue,
        inIsTarget: string,
    );
    public constructor(...args: unknown[]) {
        if (args.length === 0) {
            this.construct0();
        } else {
            this.construct1(
                args[0] as WrlFieldAccess,
                args[1] as WrlFieldTypeId,
                args[2] as string,
                args[3] as boolean,
                args[4] as WrlFieldValue,
                args[5] as string,
            );
        }
    }

    private construct0(): void {
        this.access = WrlFieldAccess.WRL_FIELD;
        this.type = WrlFieldTypeId.WRL_UNKNOWN_FIELD_TYPE;
        this.name = "";
        this.withValue = false;
        this.value = new WrlFieldValue();
        this.isTarget = "";
    }

    private construct1(
        inAccess: WrlFieldAccess,
        inType: WrlFieldTypeId,
        inName: string,
        inWithValue: boolean,
        inValue: WrlFieldValue,
        inIsTarget: string,
    ): void {
        this.access = inAccess;
        this.type = inType;
        this.name = inName;
        this.withValue = inWithValue;
        this.value = inValue;
        this.isTarget = inIsTarget;
    }

    public getAccess(): WrlFieldAccess {
        return this.access;
    }

    public getType(): WrlFieldTypeId {
        return this.type;
    }

    public getName(): string {
        return this.name;
    }

    public hasValue(): boolean {
        return this.withValue;
    }

    public getValue(): WrlFieldValue {
        return this.value;
    }

    public isMapped(): boolean {
        return !(this.isTarget.length === 0);
    }

    public getIsTarget(): string {
        return this.isTarget;
    }

    /**
    Fields and exposedFields hold a value
    */
    public holdsValue(): boolean {
        return this.access === WrlFieldAccess.WRL_FIELD || this.access === WrlFieldAccess.WRL_EXPOSED_FIELD;
    }

    /**
    eventIns and exposedFields receive events
    */
    public receivesEvents(): boolean {
        return this.access === WrlFieldAccess.WRL_EVENT_IN || this.access === WrlFieldAccess.WRL_EXPOSED_FIELD;
    }

    /**
    eventOuts and exposedFields send events
    */
    public sendsEvents(): boolean {
        return this.access === WrlFieldAccess.WRL_EVENT_OUT || this.access === WrlFieldAccess.WRL_EXPOSED_FIELD;
    }

    /**
    "field", "exposedField", "eventIn" or "eventOut"
    */
    public static getAccessName(access: WrlFieldAccess): string {
        return WrlFieldDeclaration.ACCESS_NAMES[access]!;
    }
}
