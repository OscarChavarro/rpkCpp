import type { Vector3Dd } from "../../../common/linealAlgebra/Vector3Dd.js";
import type { MgfMaterialDefinition } from "./MgfMaterialDefinition.js";
import type { MgfWarningReporter } from "./MgfWarningReporter.js";

/**
Receiver of the scene that the MGF reader parses. The reader keeps the MGF
syntax, its contexts and transforms, and decides every vertex, face, surface
and object; a builder turns those decisions into a scene model. The calls come
in the order of the MGF input, and a builder that numbers what it creates
must keep that order.
Vertices are named by the handle that addVertex returns: its position in
creation order, from 0, as for materials, so that the calls recorded for
one builder can be given to another. A vertex may be used by faces of later
surfaces. A face is given by the handles of its vertices,
already split by the reader into triangles and convex quadrilaterals.
*/
export interface MgfSceneBuilder {
    // Materials: the handle of a definition is its position in definition
    // order, from 0; handle -1 is the builder's initial material, used until
    // the first selection. The builder copies what it keeps of the definition,
    // and reports what it finds wrong in it to warnings (the reader's, at the
    // position of the face that uses the material)
    defineMaterial(definition: MgfMaterialDefinition, warnings: MgfWarningReporter): number;

    selectMaterial(materialHandle: number): void;

    // A surface is a run of faces with one material
    beginSurface(): void;

    // Returns true when the surface had faces and was kept; objectName is
    // empty when there is none
    endSurface(objectName: string): boolean;

    // Objects ('o' scopes) group the surfaces and objects they contain.
    // beginObject returns false when objects are nested too deep
    beginObject(): boolean;

    endObject(): number;

    // Start of the input: an empty top level
    beginScene(): void;

    // End of the input: what is open at the top level becomes the scene
    endScene(): void;

    // A vertex at a transformed point, with an optional transformed normal
    // (null when there is none)
    addVertex(point: Vector3Dd, normal: Vector3Dd | null): number;

    // The back face twin of a vertex, for two-sided materials: created once
    // per vertex, at the first call
    addBackVertex(vertexHandle: number): void;

    // A triangle or a quadrilateral; reversed when the current transform
    // mirrors. withBackFace adds the twin face over the back vertices
    addFace(numberOfVertices: number, vertexHandles: number[], reversed: boolean, withBackFace: boolean): void;
}

/**
The constants of the Java interface
*/
export namespace MgfSceneBuilder {
    // Results of endObject
    export const OBJECT_CLOSED_WITH_GEOMETRY = 0;
    export const OBJECT_CLOSED_EMPTY = 1;
    export const OBJECT_STACK_UNDERFLOW = 2;
}
