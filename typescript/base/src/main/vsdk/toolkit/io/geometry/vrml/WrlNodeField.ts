import { WrlFieldValue } from "./WrlFieldValue.js";

/**
A field written in a node body: `radius 2`, or inside a PROTO body
`radius IS size` (then it has no value, but the name of the interface
field it is mapped to). It may also map an event (`set_x IS y`).
*/
export class WrlNodeField {
    private name!: string;

    private value!: WrlFieldValue;

    private isTarget!: string;

    public constructor();
    public constructor(inName: string, inValue: WrlFieldValue);
    public constructor(inName: string, inIsTarget: string);
    public constructor(...args: unknown[]) {
        if (args.length === 0) {
            this.construct0();
        } else if (args.length === 2 && args[1] instanceof WrlFieldValue) {
            this.construct1(args[0] as string, args[1] as WrlFieldValue);
        } else {
            this.construct2(args[0] as string, args[1] as string);
        }
    }

    private construct0(): void {
        this.name = "";
        this.value = new WrlFieldValue();
        this.isTarget = "";
    }

    private construct1(inName: string, inValue: WrlFieldValue): void {
        this.name = inName;
        this.value = inValue;
        this.isTarget = "";
    }

    private construct2(inName: string, inIsTarget: string): void {
        this.name = inName;
        this.value = new WrlFieldValue();
        this.isTarget = inIsTarget;
    }

    public getName(): string {
        return this.name;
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
}
