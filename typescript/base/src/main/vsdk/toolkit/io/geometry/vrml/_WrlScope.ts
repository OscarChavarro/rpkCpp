import type { ArrayList } from "../../../../../java/util/ArrayList.js";
import type { WrlFieldDeclaration } from "./WrlFieldDeclaration.js";
import type { WrlNode } from "./WrlNode.js";
import type { WrlNodeType } from "./WrlNodeType.js";

//= _WrlScope ================================================================
//= Helpers ===================================================================
//= _WrlParser ================================================================
//= Statements ================================================================
//= Values ====================================================================

/**
A name scope of VRML 97 (4.4.3): the file, or one PROTO body. It holds the
DEF names and the PROTO types declared in it, and inside a PROTO body the
interface that IS refers to.
*/
export class _WrlScope {
    private names: Map<string, WrlNode>;

    private types: Map<string, WrlNodeType>;

    private interfaceDeclarations: ArrayList<WrlFieldDeclaration> | null;

    public constructor(inInterfaceDeclarations: ArrayList<WrlFieldDeclaration> | null) {
        this.names = new Map<string, WrlNode>();
        this.types = new Map<string, WrlNodeType>();
        this.interfaceDeclarations = inInterfaceDeclarations;
    }

    public define(name: string, node: WrlNode): void {
        this.names.set(name, node);
    }

    public findName(name: string): WrlNode | null {
        let node: WrlNode | null = this.names.get(name) ?? null;
        return node === null ? null : node;
    }

    public declareType(type: WrlNodeType): void {
        this.types.set(type.getName(), type);
    }

    public findType(name: string): WrlNodeType | null {
        let type: WrlNodeType | null = this.types.get(name) ?? null;
        return type === null ? null : type;
    }

    public getInterfaceDeclarations(): ArrayList<WrlFieldDeclaration> | null {
        return this.interfaceDeclarations;
    }
}
