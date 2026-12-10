import { VSDK } from "../../../common/VSDK.js";
import { Logger } from "../../../common/logging/Logger.js";
import type { ArrayList } from "../../../../../java/util/ArrayList.js";
import { MgfError } from "./MgfError.js";
import { MgfMaterialComponent } from "./MgfMaterialComponent.js";
import { MgfMaterialDefinition } from "./MgfMaterialDefinition.js";
import { _MgfEntity } from "./_MgfEntity.js";
import type { _MgfMaterialContext } from "./_MgfMaterialContext.js";
import type { _MgfReaderState } from "./_MgfReaderState.js";
import { _MgfTokenValidator } from "./_MgfTokenValidator.js";

export class _MgfMaterialEntitySupport {
    // Java's Double.MAX_VALUE: no upper bound
    private static readonly UNBOUNDED = Number.MAX_VALUE;

    private constructor() {}

    /**
    Looks up the first material defined with the given name. Returns its index
    in the definition list, which is its scene builder handle, or -1 if not found
    */
    private static materialLookup(name: string, state: _MgfReaderState): number {
        const selection = state.getMaterialSelection();
        for (let i = 0; i < selection.getNumberOfDefinitions(); i++) {
            const m = selection.getDefinition(i);
            if (m !== null && m.getName() === name) {
                return i;
            }
        }
        return -1;
    }

    private static selectMaterial(handle: number, state: _MgfReaderState): void {
        state.getMaterialSelection().setCurrentMaterial(state.getMaterialSelection().getDefinition(handle));
        state.getGeometry().getSceneBuilder().selectMaterial(handle);
    }

    /**
    Gives the scene builder the material of the current material context, unless
    it has it already, and selects it
    */
    public static mgfGetCurrentMaterial(allSurfacesSided: boolean, state: _MgfReaderState): void {
        const currentMaterialContext = state.getMaterials().getCurrentMaterialContext()!;
        const selection = state.getMaterialSelection();
        const materialName =
            selection.getCurrentMaterialName().length === 0 ? "unnamed" : selection.getCurrentMaterialName();
        // Is it another material than the one used for the previous face? If not, the
        // material remains the same
        if (materialName === selection.getCurrentMaterial().getName() && currentMaterialContext.getClock() === 0) {
            return;
        }
        const storedMaterial = _MgfMaterialEntitySupport.materialLookup(materialName, state);
        if (storedMaterial >= 0 && currentMaterialContext.getClock() === 0) {
            _MgfMaterialEntitySupport.selectMaterial(storedMaterial, state);
            return;
        }
        // New material, or a material that changed
        const definition = new MgfMaterialDefinition(
            materialName,
            currentMaterialContext.getMaterial(),
            allSurfacesSided || currentMaterialContext.getMaterial().isSided(),
        );
        const index = selection.addDefinition(definition);
        const handle = state.getGeometry().getSceneBuilder().defineMaterial(definition, state);
        if (handle !== index) {
            Logger.reportMessage(
                null,
                Logger.FATAL_ERROR,
                "mgfGetCurrentMaterial",
                "Scene builder material handles out of definition order",
            );
        }
        _MgfMaterialEntitySupport.selectMaterial(handle, state);
        // Reset the clock value to be aware of possible changes in future
        currentMaterialContext.markUsed();
    }

    public static initMaterialContextTables(state: _MgfReaderState): void {
        state.getMaterials().reset();
        state.getMaterialSelection().setCurrentMaterialName("");
    }

    /**
    This routine returns true if the current material has changed
    */
    public static mgfMaterialChanged(material: MgfMaterialDefinition, state: _MgfReaderState): boolean {
        const currentName = state.getMaterialSelection().getCurrentMaterialName();
        const materialName = currentName.length === 0 ? "unnamed" : currentName;
        // Is it another material than the one used for the previous face? If not, the
        // current material context remains the same
        if (materialName === material.getName() && state.getMaterials().getCurrentMaterialContext()!.getClock() === 0) {
            return false;
        }
        return true;
    }

    /**
    Reads the value of a material component into value[0]: MGF_OK, or an
    error when it is not a number or is out of [minimum, maximum]
    */
    private static readValue(argument: string, minimum: number, maximum: number, value: number[]): number {
        if (!_MgfTokenValidator.isFloat(argument)) {
            return MgfError.MGF_ERROR_ARGUMENT_TYPE;
        }
        value[0] = _MgfTokenValidator.parseFloat(argument);
        if (value[0] < minimum || value[0] > maximum) {
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        return MgfError.MGF_OK;
    }

    /**
    Handle material entity
    */
    public static handleMaterialEntity(av: ArrayList<string>, state: _MgfReaderState): number {
        const ac = av.size();
        const materials = state.getMaterials();
        let currentMaterialContext: _MgfMaterialContext | null = materials.getCurrentMaterialContext();
        const color = state.getColors().getCurrentColor()!;
        const unbounded = _MgfMaterialEntitySupport.UNBOUNDED;
        const value = [0.0];
        const roughness = [0.0];
        let status: number;
        switch (_MgfEntity.number(av.get(0))) {
            case _MgfEntity.MGF_MATERIAL: {
                // Get / set material context
                if (ac > 4) {
                    return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                if (ac === 1) {
                    // Set unnamed material context
                    materials.selectUnnamed();
                    state.getMaterialSelection().setCurrentMaterialName("");
                    return MgfError.MGF_OK;
                }
                if (!_MgfTokenValidator.isName(av.get(1))) {
                    return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
                }
                currentMaterialContext = materials.find(av.get(1)); // Lookup context
                materials.setCurrent(currentMaterialContext);
                state.getMaterialSelection().setCurrentMaterialName(currentMaterialContext !== null ? av.get(1) : "");
                if (ac === 2) {
                    // Re-establish previous context
                    if (currentMaterialContext === null) {
                        return MgfError.MGF_ERROR_UNDEFINED_REFERENCE;
                    }
                    return MgfError.MGF_OK;
                }
                if (av.get(2) !== "=") {
                    return MgfError.MGF_ERROR_ARGUMENT_TYPE;
                }
                if (currentMaterialContext === null) {
                    // Create new material
                    state.getMaterialSelection().setCurrentMaterialName(av.get(1));
                    currentMaterialContext = materials.create(av.get(1));
                    materials.setCurrent(currentMaterialContext);
                }
                if (ac === 3) {
                    // Use default template
                    currentMaterialContext.replaceMaterial(materials.getDefaultMaterialContext().getMaterial());
                    return MgfError.MGF_OK;
                }
                const templateMaterial = materials.find(av.get(3)); // Lookup template
                if (templateMaterial === null) {
                    return MgfError.MGF_ERROR_UNDEFINED_REFERENCE;
                }
                currentMaterialContext.replaceMaterial(templateMaterial.getMaterial());
                return MgfError.MGF_OK;
            }
            case _MgfEntity.IR: {
                // Set index of refraction
                if (ac !== 3) {
                    return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                if (!_MgfTokenValidator.isFloat(av.get(1)) || !_MgfTokenValidator.isFloat(av.get(2))) {
                    return MgfError.MGF_ERROR_ARGUMENT_TYPE;
                }
                const real = _MgfTokenValidator.parseFloat(av.get(1));
                if (real <= VSDK.EPSILON) {
                    return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
                }
                currentMaterialContext!
                    .getMaterial()
                    .setRefractionIndex(real, _MgfTokenValidator.parseFloat(av.get(2)));
                currentMaterialContext!.markChanged();
                return MgfError.MGF_OK;
            }
            case _MgfEntity.RD:
            case _MgfEntity.TD:
            case _MgfEntity.ED:
                // Set a diffuse component
                if (ac !== 2) {
                    return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                status = _MgfMaterialEntitySupport.readValue(
                    av.get(1),
                    0.0,
                    _MgfEntity.number(av.get(0)) === _MgfEntity.ED ? unbounded : 1.0,
                    value,
                );
                if (status !== MgfError.MGF_OK) {
                    return status;
                }
                if (_MgfEntity.number(av.get(0)) === _MgfEntity.RD) {
                    currentMaterialContext!
                        .getMaterial()
                        .setDiffuseReflection(new MgfMaterialComponent(value[0]!, color, 0.0));
                } else if (_MgfEntity.number(av.get(0)) === _MgfEntity.TD) {
                    currentMaterialContext!
                        .getMaterial()
                        .setDiffuseTransmission(new MgfMaterialComponent(value[0]!, color, 0.0));
                } else {
                    currentMaterialContext!
                        .getMaterial()
                        .setDiffuseEmission(new MgfMaterialComponent(value[0]!, color, 0.0));
                }
                currentMaterialContext!.markChanged();
                return MgfError.MGF_OK;
            case _MgfEntity.RS:
            case _MgfEntity.TS:
                // Set a specular component
                if (ac !== 3) {
                    return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                if (!_MgfTokenValidator.isFloat(av.get(1)) || !_MgfTokenValidator.isFloat(av.get(2))) {
                    return MgfError.MGF_ERROR_ARGUMENT_TYPE;
                }
                status = _MgfMaterialEntitySupport.readValue(av.get(1), 0.0, 1.0, value);
                if (status === MgfError.MGF_OK) {
                    status = _MgfMaterialEntitySupport.readValue(av.get(2), 0.0, unbounded, roughness);
                }
                if (status !== MgfError.MGF_OK) {
                    return status;
                }
                if (_MgfEntity.number(av.get(0)) === _MgfEntity.RS) {
                    currentMaterialContext!
                        .getMaterial()
                        .setSpecularReflection(new MgfMaterialComponent(value[0]!, color, roughness[0]!));
                } else {
                    currentMaterialContext!
                        .getMaterial()
                        .setSpecularTransmission(new MgfMaterialComponent(value[0]!, color, roughness[0]!));
                }
                currentMaterialContext!.markChanged();
                return MgfError.MGF_OK;
            case _MgfEntity.SIDES: {
                // Set number of sides
                if (ac !== 2) {
                    return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                if (!_MgfTokenValidator.isInt(av.get(1))) {
                    return MgfError.MGF_ERROR_ARGUMENT_TYPE;
                }
                const sides = _MgfTokenValidator.toInt(_MgfTokenValidator.parseInt(av.get(1)));
                if (sides !== 1 && sides !== 2) {
                    return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
                }
                currentMaterialContext!.getMaterial().setSided(sides === 1);
                currentMaterialContext!.markChanged();
                return MgfError.MGF_OK;
            }
            default:
                break;
        }
        return MgfError.MGF_ERROR_UNKNOWN_ENTITY;
    }
}
