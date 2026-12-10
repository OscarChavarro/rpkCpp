import { Logger } from "../../../common/logging/Logger.js";
import type { MgfIncludeResolver } from "./MgfIncludeResolver.js";
import { MgfReaderConfiguration } from "./MgfReaderConfiguration.js";
import type { MgfSceneBuilder } from "./MgfSceneBuilder.js";
import type { MgfWarningReporter } from "./MgfWarningReporter.js";
import { _MgfColorRegistry } from "./_MgfColorRegistry.js";
import { _MgfGeometryAssembly } from "./_MgfGeometryAssembly.js";
import { _MgfInputStack } from "./_MgfInputStack.js";
import { _MgfMaterialRegistry } from "./_MgfMaterialRegistry.js";
import { _MgfMaterialSelection } from "./_MgfMaterialSelection.js";
import { _MgfObjectContexts } from "./_MgfObjectContexts.js";
import { _MgfTransformStack } from "./_MgfTransformStack.js";
import { _MgfVertexRegistry } from "./_MgfVertexRegistry.js";

/**
Everything the MGF reader keeps while it reads one scene: the inputs, the
MGF contexts (colors, materials, vertices, transforms, objects) and where
the geometry goes. It reports warnings at the position of the input being
read.
*/
export class _MgfReaderState implements MgfWarningReporter {
    private readonly configuration: MgfReaderConfiguration;
    private readonly inputs: _MgfInputStack;
    private readonly geometry: _MgfGeometryAssembly;
    private readonly materialSelection: _MgfMaterialSelection;
    private readonly colors: _MgfColorRegistry;
    private readonly materials: _MgfMaterialRegistry;
    private readonly vertices: _MgfVertexRegistry;
    private readonly objects: _MgfObjectContexts;
    private readonly transforms: _MgfTransformStack;

    public constructor(
        inConfiguration: MgfReaderConfiguration,
        includes: MgfIncludeResolver | null,
        builder: MgfSceneBuilder,
    ) {
        this.configuration = new MgfReaderConfiguration(inConfiguration);
        this.inputs = new _MgfInputStack(includes);
        this.geometry = new _MgfGeometryAssembly(builder);
        this.materialSelection = new _MgfMaterialSelection(
            inConfiguration.getInitialMaterialName(),
            inConfiguration.isInitialMaterialSided(),
        );
        this.colors = new _MgfColorRegistry();
        this.materials = new _MgfMaterialRegistry();
        this.vertices = new _MgfVertexRegistry();
        this.objects = new _MgfObjectContexts();
        this.transforms = new _MgfTransformStack();
    }

    public getConfiguration(): MgfReaderConfiguration {
        return this.configuration;
    }

    public getInputs(): _MgfInputStack {
        return this.inputs;
    }

    public getGeometry(): _MgfGeometryAssembly {
        return this.geometry;
    }

    public getMaterialSelection(): _MgfMaterialSelection {
        return this.materialSelection;
    }

    public getColors(): _MgfColorRegistry {
        return this.colors;
    }

    public getMaterials(): _MgfMaterialRegistry {
        return this.materials;
    }

    public getVertices(): _MgfVertexRegistry {
        return this.vertices;
    }

    public getObjects(): _MgfObjectContexts {
        return this.objects;
    }

    public getTransforms(): _MgfTransformStack {
        return this.transforms;
    }

    public warning(message: string): void {
        const input = this.inputs.getCurrent()!;
        Logger.reportMessage(
            null,
            Logger.WARNING,
            "",
            `${input.getFileName()} line ${input.getLineNumber()}: ${message}`,
        );
    }
}
