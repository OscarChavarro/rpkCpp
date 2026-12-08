import { ArrayList } from "../../../../../java/util/ArrayList.js";
import type { WrlNode } from "./WrlNode.js";
import type { WrlPrototype } from "./WrlPrototype.js";
import type { WrlRoute } from "./WrlRoute.js";
import type { WrlStatement } from "./WrlStatement.js";
import { WrlStatementKind } from "./WrlStatement.js";

/**
A VRML 97 document: its header line and its statements in order (root
nodes, PROTO and EXTERNPROTO declarations, ROUTEs). It owns every node,
prototype and route of the file, including the ones inside PROTO bodies and
field values, and deletes them. It is built whole, by `ReaderWrl` or by an
exporter, and does not change afterwards.
*/
export class WrlDocument {
    private static readonly DEFAULT_HEADER: string = "#VRML V2.0 utf8";

    private header: string;

    private statements: ArrayList<WrlStatement>;

    private nodes: ArrayList<WrlNode>;

    private prototypes: ArrayList<WrlPrototype>;

    private routes: ArrayList<WrlRoute>;

    /**
    Takes the ownership of every node, prototype and route of the lists.
    @param inHeader the first line; empty for "#VRML V2.0 utf8"
    */
    public constructor(
        inHeader: string,
        inStatements: ArrayList<WrlStatement>,
        inNodes: ArrayList<WrlNode>,
        inPrototypes: ArrayList<WrlPrototype>,
        inRoutes: ArrayList<WrlRoute>,
    ) {
        this.header = inHeader.length === 0 ? String(WrlDocument.DEFAULT_HEADER) : inHeader;
        this.statements = new ArrayList<WrlStatement>(inStatements);
        this.nodes = new ArrayList<WrlNode>(inNodes);
        this.prototypes = new ArrayList<WrlPrototype>(inPrototypes);
        this.routes = new ArrayList<WrlRoute>(inRoutes);
    }

    public getHeader(): string {
        return this.header;
    }

    public getStatementCount(): number {
        return Math.trunc(this.statements.size());
    }

    public getStatement(index: number): WrlStatement {
        return this.statements.get(index);
    }

    /**
    Every node of the document, in the order they were completed
    */
    public getNodeCount(): number {
        return Math.trunc(this.nodes.size());
    }

    public getNode(index: number): WrlNode {
        return this.nodes.get(index);
    }

    public getPrototypeCount(): number {
        return Math.trunc(this.prototypes.size());
    }

    public getPrototype(index: number): WrlPrototype {
        return this.prototypes.get(index);
    }

    public getRouteCount(): number {
        return Math.trunc(this.routes.size());
    }

    public getRoute(index: number): WrlRoute {
        return this.routes.get(index);
    }

    /**
    The root nodes: the node statements of the file, in order
    */
    public getRootNodes(): ArrayList<WrlNode> {
        let roots: ArrayList<WrlNode> = new ArrayList<WrlNode>();
        for (let i: number = 0; i < this.statements.size(); i++) {
            if (this.statements.get(i).getKind() === WrlStatementKind.WRL_NODE_STATEMENT) {
                roots.add(this.statements.get(i).getNode()!);
            }
        }
        return roots;
    }

    public static getDefaultHeader(): string {
        return WrlDocument.DEFAULT_HEADER;
    }
}
