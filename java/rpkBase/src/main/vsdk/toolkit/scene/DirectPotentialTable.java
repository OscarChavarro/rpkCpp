package vsdk.toolkit.scene;

/**
Direct potential (importance received straight from the eye) of every face of
a scene, indexed by the dense face index (Patch::getFaceIndex()). All values
start at zero; Potential::updateDirectPotential rewrites them whenever the view
changes, and the importance-driven solvers read them. Owned by the scene.

With the table, Potential::updateDirectPotential records its maximum direct
potential and the maximum direct importance (potential times area) of a face,
which the Galerkin solver takes as reference values for its potential errors.
*/
public class DirectPotentialTable {
    private final double[] potentials;
    private final int numberOfFaces;
    private double maximumPotential;
    private double maximumImportance;

    public DirectPotentialTable(int inNumberOfFaces) {
        numberOfFaces = inNumberOfFaces;
        potentials = new double[numberOfFaces > 0 ? numberOfFaces : 1];
        maximumPotential = 0.0;
        maximumImportance = 0.0;
    }

    public int getNumberOfFaces() {
        return numberOfFaces;
    }

    public double get(int faceIndex) {
        return potentials[faceIndex];
    }

    public void set(int faceIndex, double potential) {
        potentials[faceIndex] = potential;
    }

    public double getMaximumPotential() {
        return maximumPotential;
    }

    public double getMaximumImportance() {
        return maximumImportance;
    }

    public void setMaximums(double inMaximumPotential, double inMaximumImportance) {
        maximumPotential = inMaximumPotential;
        maximumImportance = inMaximumImportance;
    }
}
