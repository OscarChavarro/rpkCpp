/**
How the MGF reader turns a scene into builder calls: the settings an
application chooses, not given by the MGF file.
*/
export class MgfReaderConfiguration {
    private static readonly DEFAULT_QUARTER_CIRCLE_DIVISIONS = 4;
    private singleSided: boolean;
    private quarterCircleDivisions: number;
    private initialMaterialName: string;
    private initialMaterialSided: boolean;
    private strict: boolean;

    public constructor();
    public constructor(other: MgfReaderConfiguration);
    public constructor(other?: MgfReaderConfiguration) {
        if (other === undefined) {
            this.singleSided = false;
            this.quarterCircleDivisions = MgfReaderConfiguration.DEFAULT_QUARTER_CIRCLE_DIVISIONS;
            this.initialMaterialName = "(default)";
            this.initialMaterialSided = false;
            this.strict = false;
        } else {
            this.singleSided = other.singleSided;
            this.quarterCircleDivisions = other.quarterCircleDivisions;
            this.initialMaterialName = other.initialMaterialName;
            this.initialMaterialSided = other.initialMaterialSided;
            this.strict = other.strict;
        }
    }

    /** Every material is one-sided, whatever its "sides" says */
    public isSingleSided(): boolean {
        return this.singleSided;
    }

    public setSingleSided(value: boolean): void {
        this.singleSided = value;
    }

    /** Segments of a quarter circle in the tessellation of sph, cyl, cone, ring and torus */
    public getQuarterCircleDivisions(): number {
        return this.quarterCircleDivisions;
    }

    public setQuarterCircleDivisions(value: number): void {
        this.quarterCircleDivisions = value;
    }

    /** The material of the faces read before any "m" entity */
    public getInitialMaterialName(): string {
        return this.initialMaterialName;
    }

    public isInitialMaterialSided(): boolean {
        return this.initialMaterialSided;
    }

    public setInitialMaterial(name: string, sided: boolean): void {
        this.initialMaterialName = name;
        this.initialMaterialSided = sided;
    }

    /** What the specification forbids and other readers accept is an error,
    not a warning: a "cxy" outside the spectral locus. Off by default */
    public isStrict(): boolean {
        return this.strict;
    }

    public setStrict(value: boolean): void {
        this.strict = value;
    }
}
