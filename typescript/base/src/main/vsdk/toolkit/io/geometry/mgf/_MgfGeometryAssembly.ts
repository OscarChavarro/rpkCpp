import type { MgfSceneBuilder } from "./MgfSceneBuilder.js";

/**
Where the geometry read goes: the scene builder, and the surface and object
being built
*/
export class _MgfGeometryAssembly {
    private readonly sceneBuilder: MgfSceneBuilder;
    private currentObjectName: string;
    private inSurface: boolean;
    private inComplex: boolean;

    public constructor(inSceneBuilder: MgfSceneBuilder) {
        this.sceneBuilder = inSceneBuilder;
        this.currentObjectName = "";
        this.inSurface = false;
        this.inComplex = false;
    }

    // Receives the vertices, faces, surfaces and objects read (not owned)
    public getSceneBuilder(): MgfSceneBuilder {
        return this.sceneBuilder;
    }

    // The name given to the surface being built; empty when there is none
    public getCurrentObjectName(): string {
        return this.currentObjectName;
    }

    public setCurrentObjectName(name: string): void {
        this.currentObjectName = name;
    }

    // A surface is open in the scene builder
    public isInSurface(): boolean {
        return this.inSurface;
    }

    public setInSurface(value: boolean): void {
        this.inSurface = value;
    }

    // The faces of a primitive are being given
    public isInComplex(): boolean {
        return this.inComplex;
    }

    public setInComplex(value: boolean): void {
        this.inComplex = value;
    }
}
