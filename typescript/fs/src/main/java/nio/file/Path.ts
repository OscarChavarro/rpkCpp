import type { String as JavaString } from "@vitral/base/java/lang/String";
import { File } from "../../io/File.js";

/**
Node-only TypeScript port of `java.nio.file.Path`: the name of a file, without
repeated or trailing separators. It is obtained with `of` or with
`File.toPath`.
*/
export class Path {
    private constructor(private readonly path: string) {}

    public static of(first: string | JavaString): Path {
        // `File` normalizes its name with the same rules
        return new Path(new File(first).getPath().toString());
    }

    public toString(): string {
        return this.path;
    }
}
