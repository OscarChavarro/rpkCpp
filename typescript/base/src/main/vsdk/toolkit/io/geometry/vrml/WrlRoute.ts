import type { WrlNode } from "./WrlNode.js";

/**
`ROUTE from.eventOut TO to.eventIn` (VRML 97, 4.10.2). Routes are kept so
that documents can be written back; they are never executed.
*/
export class WrlRoute {
    private fromNode: WrlNode;

    private fromEvent: string;

    private toNode: WrlNode;

    private toEvent: string;

    private line: number;

    public constructor(inFromNode: WrlNode, inFromEvent: string, inToNode: WrlNode, inToEvent: string, inLine: number) {
        this.fromNode = inFromNode;
        this.fromEvent = inFromEvent;
        this.toNode = inToNode;
        this.toEvent = inToEvent;
        this.line = inLine;
    }

    public getFromNode(): WrlNode {
        return this.fromNode;
    }

    public getFromEvent(): string {
        return this.fromEvent;
    }

    public getToNode(): WrlNode {
        return this.toNode;
    }

    public getToEvent(): string {
        return this.toEvent;
    }

    public getLine(): number {
        return this.line;
    }
}
