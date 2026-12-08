import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { WrlFieldType } from "./WrlFieldType.js";
import { WrlFieldTypeId } from "./WrlFieldTypeId.js";
import type { WrlNode } from "./WrlNode.js";

/**
The value of a VRML field: its type and its contents. Numeric types keep
their numbers in order (an SFBool is 0 or 1; an SFImage is its width,
height, number of components and then one integer per pixel); string types
keep their strings, and node types their nodes (an SFNode that is NULL has
no node). The nodes belong to the `WrlDocument`, not to the value.
*/
export class WrlFieldValue {
    private type!: WrlFieldTypeId;

    private numbers!: ArrayList<number>;

    private strings!: ArrayList<string>;

    private nodes!: ArrayList<WrlNode>;

    /**
    An empty value of unknown type
    */
    public constructor();
    public constructor(
        inType: WrlFieldTypeId,
        inNumbers: ArrayList<number>,
        inStrings: ArrayList<string>,
        inNodes: ArrayList<WrlNode>,
    );
    public constructor(...args: unknown[]) {
        if (args.length === 0) {
            this.construct0();
        } else {
            this.construct1(
                args[0] as WrlFieldTypeId,
                args[1] as ArrayList<number>,
                args[2] as ArrayList<string>,
                args[3] as ArrayList<WrlNode>,
            );
        }
    }

    private construct0(): void {
        this.type = WrlFieldTypeId.WRL_UNKNOWN_FIELD_TYPE;
        this.numbers = new ArrayList<number>();
        this.strings = new ArrayList<string>();
        this.nodes = new ArrayList<WrlNode>();
    }

    private construct1(
        inType: WrlFieldTypeId,
        inNumbers: ArrayList<number>,
        inStrings: ArrayList<string>,
        inNodes: ArrayList<WrlNode>,
    ): void {
        this.type = inType;
        this.numbers = new ArrayList<number>(inNumbers);
        this.strings = new ArrayList<string>(inStrings);
        this.nodes = new ArrayList<WrlNode>(inNodes);
    }

    public static ofNumbers(type: WrlFieldTypeId, numbers: ArrayList<number>): WrlFieldValue {
        return new WrlFieldValue(type, numbers, new ArrayList<string>(), new ArrayList<WrlNode>());
    }

    public static ofStrings(type: WrlFieldTypeId, strings: ArrayList<string>): WrlFieldValue {
        return new WrlFieldValue(type, new ArrayList<number>(), strings, new ArrayList<WrlNode>());
    }

    public static ofNodes(type: WrlFieldTypeId, nodes: ArrayList<WrlNode>): WrlFieldValue {
        return new WrlFieldValue(type, new ArrayList<number>(), new ArrayList<string>(), nodes);
    }

    public static ofBoolean(value: boolean): WrlFieldValue {
        return WrlFieldValue.ofNumber(WrlFieldTypeId.WRL_SFBOOL, value ? 1.0 : 0.0);
    }

    public static ofNumber(type: WrlFieldTypeId, value: number): WrlFieldValue {
        let list: ArrayList<number> = new ArrayList<number>();
        list.add(value);
        return WrlFieldValue.ofNumbers(type, list);
    }

    public static ofString(value: string): WrlFieldValue {
        let list: ArrayList<string> = new ArrayList<string>();
        list.add(value);
        return WrlFieldValue.ofStrings(WrlFieldTypeId.WRL_SFSTRING, list);
    }

    public getType(): WrlFieldTypeId {
        return this.type;
    }

    public isKnown(): boolean {
        return this.type !== WrlFieldTypeId.WRL_UNKNOWN_FIELD_TYPE;
    }

    public getNumberCount(): number {
        return Math.trunc(this.numbers.size());
    }

    public getNumber(index: number): number {
        return this.numbers.get(index);
    }

    public getStringCount(): number {
        return Math.trunc(this.strings.size());
    }

    public getString(index: number): string {
        return this.strings.get(index);
    }

    public getNodeCount(): number {
        return Math.trunc(this.nodes.size());
    }

    public getNode(index: number): WrlNode {
        return this.nodes.get(index);
    }

    /**
    The first number as a boolean (an SFBool), false when there is none
    */
    public getBoolean(): boolean {
        return this.numbers.size() > 0 && this.numbers.get(0) !== 0.0;
    }

    /**
    Number of single values: 1 for a single-valued type (0 for a NULL
    SFNode), the count of values for a multiple-valued one
    */
    public getValueCount(): number {
        if (!WrlFieldType.isMultiple(this.type)) {
            if (this.type === WrlFieldTypeId.WRL_SFNODE) {
                return this.getNodeCount();
            }
            return 1;
        }
        if (this.type === WrlFieldTypeId.WRL_MFNODE) {
            return this.getNodeCount();
        }
        if (this.type === WrlFieldTypeId.WRL_MFSTRING) {
            return this.getStringCount();
        }
        return Math.trunc(this.getNumberCount() / WrlFieldType.getComponents(this.type));
    }

    /**
    Same type and contents (nodes compared by identity)
    */
    public equals(other: WrlFieldValue): boolean {
        if (
            this.type !== other.type ||
            this.numbers.size() !== other.numbers.size() ||
            this.strings.size() !== other.strings.size() ||
            this.nodes.size() !== other.nodes.size()
        ) {
            return false;
        }
        for (let i: number = 0; i < this.numbers.size(); i++) {
            if (this.numbers.get(i) !== other.numbers.get(i)) {
                return false;
            }
        }
        for (let i: number = 0; i < this.strings.size(); i++) {
            if (!(this.strings.get(i) === other.strings.get(i))) {
                return false;
            }
        }
        for (let i: number = 0; i < this.nodes.size(); i++) {
            if (this.nodes.get(i) !== other.nodes.get(i)) {
                return false;
            }
        }
        return true;
    }
}
