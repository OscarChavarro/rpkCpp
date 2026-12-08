import { ArrayList } from "../../../../../java/util/ArrayList.js";
import type { WrlFieldDeclaration } from "./WrlFieldDeclaration.js";
import type { WrlNode } from "./WrlNode.js";
import { WrlNodeType } from "./WrlNodeType.js";
import type { WrlStatement } from "./WrlStatement.js";
import { WrlStatementKind } from "./WrlStatement.js";

/**
A PROTO (a node type defined by an interface and a body, VRML 97, 4.8) or
an EXTERNPROTO (an interface and the URLs where its PROTO is defined, 4.9).
It owns the node type it defines. The first node of a PROTO body gives the
type of the prototype and is the only one that is drawn.
*/
export class WrlPrototype {
    private nodeType!: WrlNodeType;

    private external!: boolean;

    private body!: ArrayList<WrlStatement>;

    private urls!: ArrayList<string>;

    private line!: number;

    public constructor(
        name: string,
        interfaceDeclarations: ArrayList<WrlFieldDeclaration>,
        inBody: ArrayList<WrlStatement>,
        inUrls: ArrayList<string>,
        inExternal: boolean,
        inLine: number,
    );
    public constructor(
        name: string,
        interfaceDeclarations: ArrayList<WrlFieldDeclaration>,
        inBody: ArrayList<WrlStatement>,
        inLine: number,
    );
    public constructor(...args: unknown[]) {
        if (args.length === 6) {
            this.construct0(
                args[0] as string,
                args[1] as ArrayList<WrlFieldDeclaration>,
                args[2] as ArrayList<WrlStatement>,
                args[3] as ArrayList<string>,
                args[4] as boolean,
                args[5] as number,
            );
        } else {
            this.construct1(
                args[0] as string,
                args[1] as ArrayList<WrlFieldDeclaration>,
                args[2] as ArrayList<WrlStatement>,
                args[3] as number,
            );
        }
    }

    private construct0(
        name: string,
        interfaceDeclarations: ArrayList<WrlFieldDeclaration>,
        inBody: ArrayList<WrlStatement>,
        inUrls: ArrayList<string>,
        inExternal: boolean,
        inLine: number,
    ): void {
        this.nodeType = new WrlNodeType(name, interfaceDeclarations, this, false);
        this.external = inExternal;
        this.body = new ArrayList<WrlStatement>(inBody);
        this.urls = new ArrayList<string>(inUrls);
        this.line = inLine;
    }

    /**
    A PROTO
    */
    private construct1(
        name: string,
        interfaceDeclarations: ArrayList<WrlFieldDeclaration>,
        inBody: ArrayList<WrlStatement>,
        inLine: number,
    ): void {
        this.construct0(name, interfaceDeclarations, inBody, new ArrayList<string>(), false, inLine);
    }

    /**
    An EXTERNPROTO.
    C++ port note: a constructor there; its parameters have the same erasure
    as the ones of the PROTO constructor here
    */
    public static ofExternal(
        name: string,
        interfaceDeclarations: ArrayList<WrlFieldDeclaration>,
        inUrls: ArrayList<string>,
        inLine: number,
    ): WrlPrototype {
        return new WrlPrototype(name, interfaceDeclarations, new ArrayList<WrlStatement>(), inUrls, true, inLine);
    }

    public getName(): string {
        return this.nodeType.getName();
    }

    public getNodeType(): WrlNodeType {
        return this.nodeType;
    }

    public isExternal(): boolean {
        return this.external;
    }

    public getLine(): number {
        return this.line;
    }

    public getBodyStatementCount(): number {
        return Math.trunc(this.body.size());
    }

    public getBodyStatement(index: number): WrlStatement {
        return this.body.get(index);
    }

    /**
    The first node of the body, or nullptr (always for an EXTERNPROTO)
    */
    public getFirstNode(): WrlNode | null {
        for (let i: number = 0; i < this.body.size(); i++) {
            if (this.body.get(i).getKind() === WrlStatementKind.WRL_NODE_STATEMENT) {
                return this.body.get(i).getNode();
            }
        }
        return null;
    }

    public getUrlCount(): number {
        return Math.trunc(this.urls.size());
    }

    public getUrl(index: number): string {
        return this.urls.get(index);
    }
}
