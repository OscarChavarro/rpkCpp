import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { WrlFieldAccess } from "./WrlFieldDeclaration.js";
import type { WrlFieldDeclaration } from "./WrlFieldDeclaration.js";
import type { WrlPrototype } from "./WrlPrototype.js";

/**
A node type: its name and the declarations of its interface. The 54
built-in types come from `WrlBuiltInNodeTypes`; each PROTO and EXTERNPROTO
defines one more, which knows its prototype. The Script type also accepts
interface declarations inside each node (VRML 97, 6.40).
*/
export class WrlNodeType {
    private name: string;

    private declarations: ArrayList<WrlFieldDeclaration>;

    private prototype: WrlPrototype | null;

    private script: boolean;

    public constructor(
        inName: string,
        inDeclarations: ArrayList<WrlFieldDeclaration>,
        inPrototype: WrlPrototype | null,
        inScript: boolean,
    ) {
        this.name = inName;
        this.declarations = new ArrayList<WrlFieldDeclaration>(inDeclarations);
        this.prototype = inPrototype;
        this.script = inScript;
    }

    public getName(): string {
        return this.name;
    }

    public getDeclarationCount(): number {
        return Math.trunc(this.declarations.size());
    }

    public getDeclaration(index: number): WrlFieldDeclaration {
        return this.declarations.get(index);
    }

    /**
    The declaration of that exact name, or nullptr
    */
    public findDeclaration(fieldName: string): WrlFieldDeclaration | null {
        return WrlNodeType.findIn(this.declarations, fieldName);
    }

    /**
    The declaration that receives the event of that name: an eventIn, or
    an exposedField named `name` or `set_name`; nullptr if there is none
    */
    public findEventIn(eventName: string): WrlFieldDeclaration | null {
        return WrlNodeType.findEventInIn(this.declarations, eventName);
    }

    /**
    The declaration that sends the event of that name: an eventOut, or an
    exposedField named `name` or `name_changed`; nullptr if there is none
    */
    public findEventOut(eventName: string): WrlFieldDeclaration | null {
        return WrlNodeType.findEventOutIn(this.declarations, eventName);
    }

    /**
    The PROTO or EXTERNPROTO of a user type; nullptr for a built-in type
    */
    public getPrototype(): WrlPrototype | null {
        return this.prototype;
    }

    public isBuiltIn(): boolean {
        return this.prototype === null;
    }

    public isScript(): boolean {
        return this.script;
    }

    /**
    The same lookups over any list of declarations
    */
    public static findIn(list: ArrayList<WrlFieldDeclaration>, fieldName: string): WrlFieldDeclaration | null {
        for (let i: number = 0; i < list.size(); i++) {
            if (list.get(i).getName() === fieldName) {
                return list.get(i);
            }
        }
        return null;
    }

    public static findEventInIn(list: ArrayList<WrlFieldDeclaration>, eventName: string): WrlFieldDeclaration | null {
        let declaration: WrlFieldDeclaration | null | null = WrlNodeType.findIn(list, eventName);
        if (declaration !== null && declaration.receivesEvents()) {
            return declaration;
        }
        if (eventName.startsWith("set_")) {
            declaration = WrlNodeType.findIn(list, eventName.substring(4));
            if (declaration !== null && declaration.getAccess() === WrlFieldAccess.WRL_EXPOSED_FIELD) {
                return declaration;
            }
        }
        return null;
    }

    public static findEventOutIn(list: ArrayList<WrlFieldDeclaration>, eventName: string): WrlFieldDeclaration | null {
        let declaration: WrlFieldDeclaration | null | null = WrlNodeType.findIn(list, eventName);
        if (declaration !== null && declaration.sendsEvents()) {
            return declaration;
        }
        let suffix: string = String("_changed");
        if (eventName.endsWith(suffix) && eventName.length > suffix.length) {
            declaration = WrlNodeType.findIn(list, eventName.substring(0, eventName.length - suffix.length));
            if (declaration !== null && declaration.getAccess() === WrlFieldAccess.WRL_EXPOSED_FIELD) {
                return declaration;
            }
        }
        return null;
    }
}
