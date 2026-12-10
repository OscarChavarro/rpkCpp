import { _MgfTransformArrayDimension } from "./_MgfTransformArrayDimension.js";

/**
The arrays "-a n" of an "xf" entity, and where the array body starts: the
input (_MgfInput id) and the line number of its "xf" line
*/
export class _MgfTransformArray {
    public static readonly TRANSFORM_MAXIMUM_DIMENSIONS = 8;
    private readonly startingInputId: number;
    private readonly startingLineNumber: number;
    private numberOfDimensions: number;
    private readonly dimensions: _MgfTransformArrayDimension[];

    public constructor(inStartingInputId: number, inStartingLineNumber: number) {
        this.startingInputId = inStartingInputId;
        this.startingLineNumber = inStartingLineNumber;
        this.numberOfDimensions = 0;
        this.dimensions = [];
        for (let i = 0; i < _MgfTransformArray.TRANSFORM_MAXIMUM_DIMENSIONS; i++) {
            this.dimensions.push(new _MgfTransformArrayDimension());
        }
    }

    public getStartingInputId(): number {
        return this.startingInputId;
    }

    public getStartingLineNumber(): number {
        return this.startingLineNumber;
    }

    // Adds a dimension of the given size (a Java short), its counter at 0; at
    // most TRANSFORM_MAXIMUM_DIMENSIONS
    public addDimension(size: number): void {
        this.dimensions[this.numberOfDimensions++]!.start(size);
    }

    public getNumberOfDimensions(): number {
        return this.numberOfDimensions;
    }

    public getDimension(index: number): _MgfTransformArrayDimension {
        return this.dimensions[index]!;
    }
}
