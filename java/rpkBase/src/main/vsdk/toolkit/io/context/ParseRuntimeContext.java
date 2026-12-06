package vsdk.toolkit.io.context;

import java.util.ArrayList;
import vsdk.toolkit.io.mgfBuilder.MgfMaterialDefinition;

public final class ParseRuntimeContext extends ParseContext {
    public ParseOptionsContext parserConfig;
    public ReaderDispatchContext readerStackState;
    public GeometryAssemblyContext geometryBuildState;
    public MaterialSelectionContext materialState;
    public ColorRegistryContext colorRepository;
    public MaterialRegistryContext materialRepository;
    public VertexRegistryContext vertexRepository;
    public ObjectScopeContext objectHierarchyState;
    public TransformScopeContext transformStack;

    // Transitional aliases to keep current code building while the call sites
    // migrate to explicit sub-state access.
    public boolean singleSided;
    public String currentVertexName;
    public int numberOfQuarterCircleDivisions;
    public boolean monochrome;
    public MgfMaterialDefinition currentMaterial;
    public String[] entityNames;
    public String[] errorCodeMessages;
    public int nextFileContextId;
    public ReaderContext readerContext;
    public String currentMaterialName;
    public String currentObjectName;
    public TransformStackContext transformContext;
    public ColorContext unNamedColorContext;
    public ColorContext currentColor;
    public boolean inSurface;
    public boolean inComplex;
    public ArrayList<MgfMaterialDefinition> materials;

    public ParseRuntimeContext() {
        parserConfig = new ParseOptionsContext();
        readerStackState = new ReaderDispatchContext();
        geometryBuildState = new GeometryAssemblyContext();
        materialState = new MaterialSelectionContext();
        colorRepository = new ColorRegistryContext();
        materialRepository = new MaterialRegistryContext();
        vertexRepository = new VertexRegistryContext();
        objectHierarchyState = new ObjectScopeContext();
        transformStack = new TransformScopeContext();
        singleSided = parserConfig.singleSided;
        currentVertexName = geometryBuildState.currentVertexName;
        numberOfQuarterCircleDivisions = parserConfig.numberOfQuarterCircleDivisions;
        monochrome = parserConfig.monochrome;
        currentMaterial = materialState.currentMaterial;
        entityNames = readerStackState.entityNames;
        errorCodeMessages = readerStackState.errorCodeMessages;
        nextFileContextId = readerStackState.nextFileContextId;
        readerContext = readerStackState.readerContext;
        currentMaterialName = materialState.currentMaterialName;
        currentObjectName = geometryBuildState.currentObjectName;
        transformContext = transformStack.transformContext;
        unNamedColorContext = colorRepository.unNamedColorContext;
        currentColor = colorRepository.currentColor;
        inSurface = geometryBuildState.inSurface;
        inComplex = geometryBuildState.inComplex;
        materials = materialState.materials;
    }
}
