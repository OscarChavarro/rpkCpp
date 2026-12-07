package vsdk.toolkit.scene;

import vsdk.toolkit.environment.camera.CameraRaySampler;
import java.util.ArrayList;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.elements.Element;
import vsdk.toolkit.environment.geometry.elements.Patch;
import vsdk.toolkit.common.color.toneMapping.ToneMappingContext;

public abstract class RadianceMethod {
    public RadianceMethodAlgorithm className;

    public RadianceMethod() {
    }

    public abstract String getRadianceMethodName();

    // A function to parse command line arguments for the method
    public abstract void parseOptions(int[] argc, String[] argv);

    // Initializes the current scene for radiance computations. Called when a new
    // scene is loaded or when selecting a particular radiance algorithm
    public abstract void initialize(Scene scene, ToneMappingContext toneMapOptions);

    // Does one step or iteration of the radiance computation, typically a unit
    // of computations after which the scene is to be redrawn. Returns TRUE when
    // done. backfaceCulling tells the methods that compute view importance
    // whether the patches seen from behind are visible
    public abstract boolean doStep(Scene scene, boolean backfaceCulling, double epsilon);

    // Terminates radiance computations on the current scene
    public abstract void terminate(ArrayList<Patch> scenePatches);

    // Returns the radiance being emitted from the specified patch, at
    // the point with given (u,v) parameters and into the given direction.
    // smoothShading asks for the radiance interpolated over the element
    // (Gouraud) instead of the element's constant value, in the methods
    // that make that distinction
    public abstract ColorRgb getRadiance(
        CameraRaySampler camera,
        Patch patch,
        double u,
        double v,
        Vector3Dd dir,
        boolean smoothShading,
        double epsilon);

    // Allocates memory for the radiance data for the given patch. Fills in the pointer in patch->radianceData
    public abstract Element createPatchData(Patch patch);

    // Destroys the radiance data for the patch. Clears the patch->radianceData pointer
    public abstract void destroyPatchData(Patch patch);

    // Returns a string with statistics information about the current run so far
    public abstract String getStats();

    // Read-only view of the element hierarchy of the method, published with its
    // elements in the scene's RadianceElementTable, or null (the default) when
    // the method gives none. Owned by the method
    public RadianceHierarchyView getHierarchyView() {
        return null;
    }
}
