package vsdk.toolkit.io.context;

import java.util.ArrayList;
import vsdk.toolkit.io.mgfBuilder.MgfMaterialDefinition;

public class MaterialSelectionContext {
    // Material of the faces being read: the initial material or one of the
    // definitions
    public MgfMaterialDefinition currentMaterial;
    public String currentMaterialName; // Empty when the current material is unnamed
    // Materials given to the scene builder, in definition order: the index is
    // the builder's material handle
    public ArrayList<MgfMaterialDefinition> materials;

    private MgfMaterialDefinition initialMaterial;

    public MaterialSelectionContext() {
        currentMaterial = null;
        currentMaterialName = "";
        materials = null;
        initialMaterial = null;
    }

    /**
    The material of the faces read before any material is used: the scene
    builder's material with handle -1
    */
    public void setInitialMaterial(String name, boolean sided) {
        initialMaterial = new MgfMaterialDefinition(name, null, null, null, 1.0, 0.0, sided);
        currentMaterial = initialMaterial;
    }
}
