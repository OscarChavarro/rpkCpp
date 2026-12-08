import { ArrayList } from "../../../../../java/util/ArrayList.js";
import type { WrlFieldDeclaration } from "./WrlFieldDeclaration.js";
import { WrlFieldValue } from "./WrlFieldValue.js";
import type { WrlNodeField } from "./WrlNodeField.js";
import { WrlNodeType } from "./WrlNodeType.js";
import type { WrlStatement } from "./WrlStatement.js";

/**
A node of a VRML document: its type, the name `DEF` gave it (if any), and
the fields written in its body, in order. Fields not written take the
default of the declaration (`getValue`). A Script node also has its own
interface declarations; any node body may hold PROTO and ROUTE statements
(VRML 97, A.3), kept in order. A node can be the child of several parents
(`USE`): it belongs to the `WrlDocument`, which deletes it.
*/
export class WrlNode {
    private type: WrlNodeType;

    private defName: string;

    private fields: ArrayList<WrlNodeField>;

    private interfaceDeclarations: ArrayList<WrlFieldDeclaration>;

    private statements: ArrayList<WrlStatement>;

    private line: number;

    public constructor(
        inType: WrlNodeType,
        inDefName: string,
        inFields: ArrayList<WrlNodeField>,
        inInterfaceDeclarations: ArrayList<WrlFieldDeclaration>,
        inStatements: ArrayList<WrlStatement>,
        inLine: number,
    ) {
        this.type = inType;
        this.defName = inDefName;
        this.fields = new ArrayList<WrlNodeField>(inFields);
        this.interfaceDeclarations = new ArrayList<WrlFieldDeclaration>(inInterfaceDeclarations);
        this.statements = new ArrayList<WrlStatement>(inStatements);
        this.line = inLine;
    }

    public getType(): WrlNodeType {
        return this.type;
    }

    public getTypeName(): string {
        return this.type.getName();
    }

    public hasDefName(): boolean {
        return !(this.defName.length === 0);
    }

    public getDefName(): string {
        return this.defName;
    }

    /**
    Line of the type name in the file, 0 for a node not read from text
    */
    public getLine(): number {
        return this.line;
    }

    public getFieldCount(): number {
        return Math.trunc(this.fields.size());
    }

    public getField(index: number): WrlNodeField {
        return this.fields.get(index);
    }

    /**
    The field written with that name (the last one, if written twice), or nullptr
    */
    public findField(fieldName: string): WrlNodeField | null {
        for (let i: number = this.fields.size() - 1; i >= 0; i--) {
            if (this.fields.get(i).getName() === fieldName) {
                return this.fields.get(i);
            }
        }
        return null;
    }

    public getInterfaceDeclarationCount(): number {
        return Math.trunc(this.interfaceDeclarations.size());
    }

    public getInterfaceDeclaration(index: number): WrlFieldDeclaration {
        return this.interfaceDeclarations.get(index);
    }

    public getStatementCount(): number {
        return Math.trunc(this.statements.size());
    }

    public getStatement(index: number): WrlStatement {
        return this.statements.get(index);
    }

    /**
    The declaration of a field of the type or of the node's own interface
    */
    public findDeclaration(fieldName: string): WrlFieldDeclaration | null {
        let declaration: WrlFieldDeclaration | null = this.type.findDeclaration(fieldName);
        if (declaration === null) {
            declaration = WrlNodeType.findIn(this.interfaceDeclarations, fieldName);
        }
        return declaration;
    }

    public findEventIn(eventName: string): WrlFieldDeclaration | null {
        let declaration: WrlFieldDeclaration | null = this.type.findEventIn(eventName);
        if (declaration === null) {
            declaration = WrlNodeType.findEventInIn(this.interfaceDeclarations, eventName);
        }
        return declaration;
    }

    public findEventOut(eventName: string): WrlFieldDeclaration | null {
        let declaration: WrlFieldDeclaration | null = this.type.findEventOut(eventName);
        if (declaration === null) {
            declaration = WrlNodeType.findEventOutIn(this.interfaceDeclarations, eventName);
        }
        return declaration;
    }

    /**
    The value of a field: the one written, or the default of its
    declaration. An unknown value (`isKnown` false) when the field does not
    exist, is `IS`-mapped, or is declared without a value.
    */
    public getValue(fieldName: string): WrlFieldValue {
        let field: WrlNodeField | null = this.findField(fieldName);
        if (field !== null) {
            return field.getValue();
        }
        let declaration: WrlFieldDeclaration | null = this.findDeclaration(fieldName);
        if (declaration !== null && declaration.hasValue() && !declaration.isMapped()) {
            return declaration.getValue();
        }
        return new WrlFieldValue();
    }
}
