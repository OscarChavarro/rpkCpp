import { Vector3Dd } from "../../../common/linealAlgebra/Vector3Dd.js";

/**
An MGF vertex context ("v"): a point and a normal (zero when it has none).
It also remembers the scene builder vertex last made from it, which is used
again while the vertex and the transform do not change.
*/
export class _MgfVertexContext {
    private point: Vector3Dd;
    private normal: Vector3Dd;
    private clock: number; // Changes since the vertex was last used
    private transformId: number; // Transform of the builder vertex
    private builderVertex: number; // Scene builder vertex last made from this one, -1 when none
    private builderPoint: Vector3Dd; // Transformed point of that vertex

    // The origin with no normal, never used
    public constructor() {
        this.point = new Vector3Dd();
        this.normal = new Vector3Dd();
        this.clock = 0;
        this.transformId = 0;
        this.builderVertex = -1;
        this.builderPoint = new Vector3Dd();
    }

    // The default vertex of the "v" entity: the origin with no normal, counted as changed
    public static defaultVertex(): _MgfVertexContext {
        const vertex = new _MgfVertexContext();
        vertex.point = new Vector3Dd(0.0, 0.0, 0.0);
        vertex.normal = new Vector3Dd(0.0, 0.0, 0.0);
        vertex.clock = 1;
        return vertex;
    }

    // This context takes the values of another, as the C++ assignment does
    public assign(other: _MgfVertexContext): void {
        this.point = other.point;
        this.normal = other.normal;
        this.clock = other.clock;
        this.transformId = other.transformId;
        this.builderVertex = other.builderVertex;
        this.builderPoint = other.builderPoint;
    }

    public getPoint(): Vector3Dd {
        return this.point;
    }

    public setPoint(value: Vector3Dd): void {
        this.point = value;
        this.clock++;
    }

    public getNormal(): Vector3Dd {
        return this.normal;
    }

    public setNormal(value: Vector3Dd): void {
        this.normal = value;
        this.clock++;
    }

    // Counts a change made by giving the context another value
    public markChanged(): void {
        this.clock++;
    }

    public getClock(): number {
        return this.clock;
    }

    public getTransformId(): number {
        return this.transformId;
    }

    public getBuilderVertex(): number {
        return this.builderVertex;
    }

    public getBuilderPoint(): Vector3Dd {
        return this.builderPoint;
    }

    public setBuilderVertex(handle: number, transformedPoint: Vector3Dd, inTransformId: number): void {
        this.builderVertex = handle;
        this.builderPoint = transformedPoint;
        this.transformId = inTransformId;
    }

    // The vertex has been used: it is unchanged from now on
    public markUsed(): void {
        this.clock = 0;
    }
}
