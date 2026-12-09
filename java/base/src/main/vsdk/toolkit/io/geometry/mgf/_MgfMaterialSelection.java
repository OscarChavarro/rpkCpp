package vsdk.toolkit.io.geometry.mgf;

import java.util.ArrayList;

/**
The materials given to the scene builder, and the one the faces being read
use. The definitions are kept in definition order: the index of one is
the builder's material handle.
*/
public class _MgfMaterialSelection {
    private final MgfMaterialDefinition initialMaterial;
    private MgfMaterialDefinition currentMaterial;
    private String currentMaterialName;
    private final ArrayList<MgfMaterialDefinition> definitions;

    // The material of the faces read before any material is used: the scene
    // builder's material with handle -1
    public _MgfMaterialSelection(String initialName, boolean initialSided)
    {
        initialMaterial = new MgfMaterialDefinition(initialName, new MgfMaterial(), initialSided);
        currentMaterial = initialMaterial;
        currentMaterialName = "";
        definitions = new ArrayList<MgfMaterialDefinition>();
    }

    // Material of the faces being read: the initial material or one of the definitions
    public MgfMaterialDefinition getCurrentMaterial()
    {
        return currentMaterial;
    }

    public void setCurrentMaterial(MgfMaterialDefinition material)
    {
        currentMaterial = material;
    }

    // Name of the current material context; empty when it is unnamed
    public String getCurrentMaterialName()
    {
        return currentMaterialName;
    }

    public void setCurrentMaterialName(String name)
    {
        currentMaterialName = name;
    }

    // Keeps a definition; returns its index
    public int addDefinition(MgfMaterialDefinition definition)
    {
        definitions.add(definition);
        return definitions.size() - 1;
    }

    public int getNumberOfDefinitions()
    {
        return definitions.size();
    }

    public MgfMaterialDefinition getDefinition(int index)
    {
        return definitions.get(index);
    }
}
