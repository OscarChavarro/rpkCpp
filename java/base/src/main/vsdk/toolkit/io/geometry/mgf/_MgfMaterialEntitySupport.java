package vsdk.toolkit.io.geometry.mgf;

import java.util.ArrayList;
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.logging.Logger;

public class _MgfMaterialEntitySupport {
    /**
    Looks up the first material defined with the given name. Returns its index
    in the definition list, which is its scene builder handle, or -1 if not found
    */
    private static int materialLookup(String name, _MgfReaderState state)
    {
        _MgfMaterialSelection selection = state.getMaterialSelection();
        for ( int i = 0; i < selection.getNumberOfDefinitions(); i++ ) {
            MgfMaterialDefinition m = selection.getDefinition(i);
            if ( m != null && m.getName().equals(name) ) {
                return i;
            }
        }
        return -1;
    }

    private static void selectMaterial(int handle, _MgfReaderState state)
    {
        state.getMaterialSelection().setCurrentMaterial(state.getMaterialSelection().getDefinition(handle));
        state.getGeometry().getSceneBuilder().selectMaterial(handle);
    }

    /**
    Gives the scene builder the material of the current material context, unless
    it has it already, and selects it
    */
    public static void mgfGetCurrentMaterial(boolean allSurfacesSided, _MgfReaderState state)
    {
        _MgfMaterialContext currentMaterialContext = state.getMaterials().getCurrentMaterialContext();
        _MgfMaterialSelection selection = state.getMaterialSelection();
        String materialName = selection.getCurrentMaterialName().isEmpty() ? "unnamed" : selection.getCurrentMaterialName();
        // Is it another material than the one used for the previous face? If not, the
        // material remains the same
        if ( materialName.equals(selection.getCurrentMaterial().getName()) && currentMaterialContext.getClock() == 0 ) {
            return;
        }
        int storedMaterial = _MgfMaterialEntitySupport.materialLookup(materialName, state);
        if ( storedMaterial >= 0 && currentMaterialContext.getClock() == 0 ) {
            _MgfMaterialEntitySupport.selectMaterial(storedMaterial, state);
            return;
        }
        // New material, or a material that changed
        MgfMaterialDefinition definition = new MgfMaterialDefinition(
            materialName,
            currentMaterialContext.getMaterial(),
            allSurfacesSided || currentMaterialContext.getMaterial().isSided());
        int index = selection.addDefinition(definition);
        int handle = state.getGeometry().getSceneBuilder().defineMaterial(definition, state);
        if ( handle != index ) {
            Logger.reportMessage(null, Logger.FATAL_ERROR, "mgfGetCurrentMaterial", "Scene builder material handles out of definition order");
        }
        _MgfMaterialEntitySupport.selectMaterial(handle, state);
        // Reset the clock value to be aware of possible changes in future
        currentMaterialContext.markUsed();
    }

    public static void initMaterialContextTables(_MgfReaderState state)
    {
        state.getMaterials().reset();
        state.getMaterialSelection().setCurrentMaterialName("");
    }

    /**
    This routine returns true if the current material has changed
    */
    public static boolean mgfMaterialChanged(MgfMaterialDefinition material, _MgfReaderState state)
    {
        String currentName = state.getMaterialSelection().getCurrentMaterialName();
        String materialName = currentName.isEmpty() ? "unnamed" : currentName;
        // Is it another material than the one used for the previous face? If not, the
        // current material context remains the same
        if ( materialName.equals(material.getName()) &&
             state.getMaterials().getCurrentMaterialContext().getClock() == 0 ) {
            return false;
        }
        return true;
    }

    /**
    Reads the value of a material component into value[0]: MGF_OK, or an
    error when it is not a number or is out of [minimum, maximum]
    */
    private static int readValue(String argument, double minimum, double maximum, double[] value)
    {
        if ( !_MgfTokenValidator.isFloat(argument) ) {
            return MgfError.MGF_ERROR_ARGUMENT_TYPE;
        }
        value[0] = _MgfTokenValidator.parseFloat(argument);
        if ( value[0] < minimum || value[0] > maximum ) {
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        return MgfError.MGF_OK;
    }

    /**
    Handle material entity
    */
    public static int handleMaterialEntity(ArrayList<String> av, _MgfReaderState state)
    {
        int ac = av.size();
        _MgfMaterialRegistry materials = state.getMaterials();
        _MgfMaterialContext currentMaterialContext = materials.getCurrentMaterialContext();
        MgfColor color = state.getColors().getCurrentColor();
        double unbounded = Double.MAX_VALUE;
        double[] value = new double[1];
        double[] roughness = new double[1];
        int status;
        switch ( _MgfEntity.number(av.get(0)) ) {
            case _MgfEntity.MGF_MATERIAL: {
                // Get / set material context
                if ( ac > 4 ) {
                    return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                if ( ac == 1 ) {
                    // Set unnamed material context
                    materials.selectUnnamed();
                    state.getMaterialSelection().setCurrentMaterialName("");
                    return MgfError.MGF_OK;
                }
                if ( !_MgfTokenValidator.isName(av.get(1)) ) {
                    return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
                }
                currentMaterialContext = materials.find(av.get(1)); // Lookup context
                materials.setCurrent(currentMaterialContext);
                state.getMaterialSelection().setCurrentMaterialName(currentMaterialContext != null ? av.get(1) : "");
                if ( ac == 2 ) {
                    // Re-establish previous context
                    if ( currentMaterialContext == null ) {
                        return MgfError.MGF_ERROR_UNDEFINED_REFERENCE;
                    }
                    return MgfError.MGF_OK;
                }
                if ( !av.get(2).equals("=") ) {
                    return MgfError.MGF_ERROR_ARGUMENT_TYPE;
                }
                if ( currentMaterialContext == null ) {
                    // Create new material
                    state.getMaterialSelection().setCurrentMaterialName(av.get(1));
                    currentMaterialContext = materials.create(av.get(1));
                    materials.setCurrent(currentMaterialContext);
                }
                if ( ac == 3 ) {
                    // Use default template
                    currentMaterialContext.replaceMaterial(materials.getDefaultMaterialContext().getMaterial());
                    return MgfError.MGF_OK;
                }
                _MgfMaterialContext templateMaterial = materials.find(av.get(3)); // Lookup template
                if ( templateMaterial == null ) {
                    return MgfError.MGF_ERROR_UNDEFINED_REFERENCE;
                }
                currentMaterialContext.replaceMaterial(templateMaterial.getMaterial());
                return MgfError.MGF_OK;
            }
            case _MgfEntity.IR: {
                // Set index of refraction
                if ( ac != 3 ) {
                    return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                if ( !_MgfTokenValidator.isFloat(av.get(1)) || !_MgfTokenValidator.isFloat(av.get(2)) ) {
                    return MgfError.MGF_ERROR_ARGUMENT_TYPE;
                }
                double real = _MgfTokenValidator.parseFloat(av.get(1));
                if ( real <= VSDK.EPSILON ) {
                    return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
                }
                currentMaterialContext.getMaterial().setRefractionIndex(real, _MgfTokenValidator.parseFloat(av.get(2)));
                currentMaterialContext.markChanged();
                return MgfError.MGF_OK;
            }
            case _MgfEntity.RD:
            case _MgfEntity.TD:
            case _MgfEntity.ED:
                // Set a diffuse component
                if ( ac != 2 ) {
                    return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                status = readValue(av.get(1), 0.0, _MgfEntity.number(av.get(0)) == _MgfEntity.ED ? unbounded : 1.0, value);
                if ( status != MgfError.MGF_OK ) {
                    return status;
                }
                if ( _MgfEntity.number(av.get(0)) == _MgfEntity.RD ) {
                    currentMaterialContext.getMaterial().setDiffuseReflection(new MgfMaterialComponent(value[0], color, 0.0));
                }
                else if ( _MgfEntity.number(av.get(0)) == _MgfEntity.TD ) {
                    currentMaterialContext.getMaterial().setDiffuseTransmission(new MgfMaterialComponent(value[0], color, 0.0));
                }
                else {
                    currentMaterialContext.getMaterial().setDiffuseEmission(new MgfMaterialComponent(value[0], color, 0.0));
                }
                currentMaterialContext.markChanged();
                return MgfError.MGF_OK;
            case _MgfEntity.RS:
            case _MgfEntity.TS:
                // Set a specular component
                if ( ac != 3 ) {
                    return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                if ( !_MgfTokenValidator.isFloat(av.get(1)) || !_MgfTokenValidator.isFloat(av.get(2)) ) {
                    return MgfError.MGF_ERROR_ARGUMENT_TYPE;
                }
                status = readValue(av.get(1), 0.0, 1.0, value);
                if ( status == MgfError.MGF_OK ) {
                    status = readValue(av.get(2), 0.0, unbounded, roughness);
                }
                if ( status != MgfError.MGF_OK ) {
                    return status;
                }
                if ( _MgfEntity.number(av.get(0)) == _MgfEntity.RS ) {
                    currentMaterialContext.getMaterial().setSpecularReflection(new MgfMaterialComponent(value[0], color, roughness[0]));
                }
                else {
                    currentMaterialContext.getMaterial().setSpecularTransmission(new MgfMaterialComponent(value[0], color, roughness[0]));
                }
                currentMaterialContext.markChanged();
                return MgfError.MGF_OK;
            case _MgfEntity.SIDES: {
                // Set number of sides
                if ( ac != 2 ) {
                    return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                if ( !_MgfTokenValidator.isInt(av.get(1)) ) {
                    return MgfError.MGF_ERROR_ARGUMENT_TYPE;
                }
                int sides = (int)_MgfTokenValidator.parseInt(av.get(1));
                if ( sides != 1 && sides != 2 ) {
                    return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
                }
                currentMaterialContext.getMaterial().setSided(sides == 1);
                currentMaterialContext.markChanged();
                return MgfError.MGF_OK;
            }
            default:
                break;
        }
        return MgfError.MGF_ERROR_UNKNOWN_ENTITY;
    }
}
