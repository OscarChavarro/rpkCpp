/**
How the MGF reader turns a scene into builder calls: the settings an
application chooses, not given by the MGF file.
*/
export class MgfReaderConfiguration {
    private static readonly DEFAULT_QUARTER_CIRCLE_DIVS = 4;
    private singleSided: boolean;
    private lightQuarterCircleDivs: number;
    private reflectorQuarterCircleDivs: number;
    private initialMaterialName: string;
    private initialMaterialSided: boolean;
    private strict: boolean;

    public constructor();
    public constructor(other: MgfReaderConfiguration);
    public constructor(other?: MgfReaderConfiguration) {
        if (other === undefined) {
            this.singleSided = false;
            this.lightQuarterCircleDivs = MgfReaderConfiguration.DEFAULT_QUARTER_CIRCLE_DIVS;
            this.reflectorQuarterCircleDivs = MgfReaderConfiguration.DEFAULT_QUARTER_CIRCLE_DIVS;
            this.initialMaterialName = "(default)";
            this.initialMaterialSided = false;
            this.strict = false;
        } else {
            this.singleSided = other.singleSided;
            this.lightQuarterCircleDivs = other.lightQuarterCircleDivs;
            this.reflectorQuarterCircleDivs = other.reflectorQuarterCircleDivs;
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

    /** Segments of a quarter circle in the tessellation of sph, cyl, cone,
    ring and torus of an emitting material (a light). When they differ
    from the reflectors' ones the light keeps the power it has with
    those: its emittance is scaled by the area of its faces with the
    reflectors' divisions over the area of its own faces */
    public getLightQuarterCircleDivs(): number {
        return this.lightQuarterCircleDivs;
    }

    public setLightQuarterCircleDivs(value: number): void {
        this.lightQuarterCircleDivs = value;
    }

    /** Segments of a quarter circle in the tessellation of sph, cyl, cone,
    ring and torus of a material that does not emit (a reflector) */
    public getReflectorQuarterCircleDivs(): number {
        return this.reflectorQuarterCircleDivs;
    }

    public setReflectorQuarterCircleDivs(value: number): void {
        this.reflectorQuarterCircleDivs = value;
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
