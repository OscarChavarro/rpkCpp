import { platformGetProperty } from "./_PlatformProperties.js";

export class Boolean {
    public static readonly TRUE = true;
    public static readonly FALSE = false;
    public static parseBoolean(value: string): boolean {
        return value.toLowerCase() === "true";
    }
    public static valueOf(value: boolean | string): boolean {
        return typeof value === "boolean" ? value : Boolean.parseBoolean(value);
    }
    /**
    @param name name of a system property (see `System.setProperty`)
    @return true if the property is set to "true"; false for an empty name, as in Java
    */
    public static getBoolean(name: string): boolean {
        return name.length > 0 && Boolean.parseBoolean(platformGetProperty(name) ?? "false");
    }
    public static compare(a: boolean, b: boolean): number {
        return a === b ? 0 : a ? 1 : -1;
    }
    public static hashCode(value: boolean): number {
        return value ? 1231 : 1237;
    }
    public static toString(value: boolean): string {
        return value ? "true" : "false";
    }
}
