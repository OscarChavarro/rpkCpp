/**
Direct potential (importance received straight from the eye) of every face of
a scene, indexed by the dense face index (Patch.getFaceIndex()). All values
start at zero; Potential.updateDirectPotential rewrites them whenever the view
changes, and the importance-driven solvers read them. Owned by the scene.

With the table, Potential::updateDirectPotential records its maximum direct
potential and the maximum direct importance (potential times area) of a face,
which the Galerkin solver takes as reference values for its potential errors.
*/
export class DirectPotentialTable {
  private readonly potentials: Float64Array;
  private readonly numberOfFaces: number;
  private maximumPotential: number;
  private maximumImportance: number;

  public constructor(inNumberOfFaces: number) {
    this.numberOfFaces = inNumberOfFaces;
    this.potentials = new Float64Array(inNumberOfFaces > 0 ? inNumberOfFaces : 1);
    this.maximumPotential = 0.0;
    this.maximumImportance = 0.0;
  }

  public getNumberOfFaces(): number {
    return this.numberOfFaces;
  }

  public get(faceIndex: number): number {
    return this.potentials[faceIndex]!;
  }

  public set(faceIndex: number, potential: number): void {
    this.potentials[faceIndex] = potential;
  }

  public getMaximumPotential(): number {
    return this.maximumPotential;
  }

  public getMaximumImportance(): number {
    return this.maximumImportance;
  }

  public setMaximums(inMaximumPotential: number, inMaximumImportance: number): void {
    this.maximumPotential = inMaximumPotential;
    this.maximumImportance = inMaximumImportance;
  }
}
