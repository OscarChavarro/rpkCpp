import type { WrlNode } from "./WrlNode.js";
import type { WrlPrototype } from "./WrlPrototype.js";
import type { WrlRoute } from "./WrlRoute.js";

/* ENUM WrlStatementKind: move to WrlStatementKind.java */

export enum WrlStatementKind {
    WRL_NODE_STATEMENT,
    WRL_PROTO_STATEMENT,
    WRL_ROUTE_STATEMENT,
}

/**
One statement of a VRML file, of a PROTO body or of a node body, in the
order it was written: a node (a root node, or a `USE` of one), a PROTO or
EXTERNPROTO declaration, or a ROUTE. The objects belong to the
`WrlDocument`.
*/
export class WrlStatement {
    private kind!: WrlStatementKind;

    private node!: WrlNode | null;

    private prototype!: WrlPrototype | null;

    private route!: WrlRoute | null;

    public constructor(
        inKind: WrlStatementKind,
        inNode: WrlNode | null,
        inPrototype: WrlPrototype | null,
        inRoute: WrlRoute | null,
    );
    public constructor();
    public constructor(...args: unknown[]) {
        if (args.length === 4) {
            this.construct0(
                args[0] as WrlStatementKind,
                args[1] as WrlNode | null,
                args[2] as WrlPrototype | null,
                args[3] as WrlRoute | null,
            );
        } else {
            this.construct1();
        }
    }

    private construct0(
        inKind: WrlStatementKind,
        inNode: WrlNode | null,
        inPrototype: WrlPrototype | null,
        inRoute: WrlRoute | null,
    ): void {
        this.kind = inKind;
        this.node = inNode;
        this.prototype = inPrototype;
        this.route = inRoute;
    }

    private construct1(): void {
        this.kind = WrlStatementKind.WRL_NODE_STATEMENT;
        this.node = null;
        this.prototype = null;
        this.route = null;
    }

    public static ofNode(node: WrlNode): WrlStatement {
        return new WrlStatement(WrlStatementKind.WRL_NODE_STATEMENT, node, null, null);
    }

    public static ofPrototype(prototype: WrlPrototype): WrlStatement {
        return new WrlStatement(WrlStatementKind.WRL_PROTO_STATEMENT, null, prototype, null);
    }

    public static ofRoute(route: WrlRoute): WrlStatement {
        return new WrlStatement(WrlStatementKind.WRL_ROUTE_STATEMENT, null, null, route);
    }

    public getKind(): WrlStatementKind {
        return this.kind;
    }

    public getNode(): WrlNode | null {
        return this.node;
    }

    public getPrototype(): WrlPrototype | null {
        return this.prototype;
    }

    public getRoute(): WrlRoute | null {
        return this.route;
    }
}
