//= References:                                                             =
//= [STRO1971] Stroud, Arthur H. "Approximate Calculation of Multiple       =
//=     Integrals". Prentice-Hall, 1971.                                    =
//= [COOL1993] Cools, Ronald and Rabinowitz, Philip. "Monomial cubature     =
//=     rules since Stroud: a compilation". Journal of Computational and    =
//=     Applied Mathematics 48(3), 1993, pp. 309-326.                       =
//= [BEKA1996] Bekaert, Philippe and Willems, Yves D. "Error Control for    =
//=     Radiosity". 7th Eurographics Workshop on Rendering, Porto, June     =
//=     1996.                                                               =
//=     PDF: doc/references/[BEKA1996]_*.pdf                                =

import { String as JavaString } from "../../../../java/lang/String.js";
import { Logger } from "../../common/logging/Logger.js";

/**
Nodes and weights of one tabulated rule, in the order of the public
constructor: the cpp protected nested struct `CubatureRule::RuleTable`.
Subclasses keep their tables as private static constants. Only the first
`numberOfNodes` entries of the arrays are used.
*/
export interface _CubatureRuleTable {
    readonly description: string;
    readonly degree: number;
    readonly numberOfNodes: number;
    readonly nodeU: ArrayLike<number>;
    readonly nodeV: ArrayLike<number>;
    readonly nodeT: ArrayLike<number>;
    readonly weights: ArrayLike<number>;
}

/**
An immutable cubature rule: a set of nodes and weights that approximates the
mean value of a function over a domain as sum over k of w_k f(node_k)
[STRO1971], [COOL1993]. Weights are normalized to sum 1 (mean value, not
integral), as [BEKA1996] uses them for the Galerkin coupling coefficients.
Nodes are (u, v) on 2D domains (t = 0) and (u, v, t) on 3D domains.

The degree is the degree of exactness: the rule integrates exactly every
polynomial of total degree up to it.

Port of cpp `CubatureRule`. cpp subclasses build an empty rule and call the
protected `setNodes(rule)` once; a TypeScript subclass selects its table
before calling `super` and passes it to this constructor, which makes the
same copy.
*/
export class CubatureRule {
    // Largest number of nodes of any rule
    private static readonly MAXIMUM_NODES = 20;

    private description: string;
    private degree: number;
    private numberOfNodes: number;
    private readonly nodeU: Float64Array = new Float64Array(CubatureRule.MAXIMUM_NODES);
    private readonly nodeV: Float64Array = new Float64Array(CubatureRule.MAXIMUM_NODES);
    private readonly nodeT: Float64Array = new Float64Array(CubatureRule.MAXIMUM_NODES);
    private readonly weights: Float64Array = new Float64Array(CubatureRule.MAXIMUM_NODES);

    /**
    Copies the first numberOfNodes nodes and weights; the rule keeps no
    reference to the given arrays
    */
    public constructor(
        description: string,
        degree: number,
        numberOfNodes: number,
        inNodeU: ArrayLike<number>,
        inNodeV: ArrayLike<number>,
        inNodeT: ArrayLike<number>,
        inWeights: ArrayLike<number>,
    ) {
        this.description = description;
        this.degree = degree;
        this.numberOfNodes = 0;
        this.copyNodes(description, degree, numberOfNodes, inNodeU, inNodeV, inNodeT, inWeights);
    }

    public getDescription(): string {
        return this.description;
    }

    public getDegree(): number {
        return this.degree;
    }

    public getNumberOfNodes(): number {
        return this.numberOfNodes;
    }

    public getU(k: number): number {
        return this.nodeU[k]!;
    }

    public getV(k: number): number {
        return this.nodeV[k]!;
    }

    public getT(k: number): number {
        return this.nodeT[k]!;
    }

    public getWeight(k: number): number {
        return this.weights[k]!;
    }

    /** Largest number of nodes a rule may have */
    public getMaximumNumberOfNodes(): number {
        return CubatureRule.MAXIMUM_NODES;
    }

    private copyNodes(
        inDescription: string,
        inDegree: number,
        inNumberOfNodes: number,
        inNodeU: ArrayLike<number>,
        inNodeV: ArrayLike<number>,
        inNodeT: ArrayLike<number>,
        inWeights: ArrayLike<number>,
    ): void {
        this.description = inDescription;
        this.degree = inDegree;
        this.numberOfNodes = 0;
        if (inNumberOfNodes < 1 || inNumberOfNodes > CubatureRule.MAXIMUM_NODES) {
            Logger.reportMessage(
                "CubatureRule",
                Logger.FATAL_ERROR,
                "CubatureRule",
                JavaString.format(
                    "Number of nodes %d outside [1, %d]",
                    inNumberOfNodes,
                    CubatureRule.MAXIMUM_NODES,
                ).toString(),
            );
            return;
        }
        this.numberOfNodes = inNumberOfNodes;
        for (let k = 0; k < this.numberOfNodes; k++) {
            this.nodeU[k] = inNodeU[k]!;
            this.nodeV[k] = inNodeV[k]!;
            this.nodeT[k] = inNodeT[k]!;
            this.weights[k] = inWeights[k]!;
        }
    }
}
