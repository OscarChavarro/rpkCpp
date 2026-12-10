/*
Deep module specifiers rather than the `@vitral/base` barrel: this module is on
the import path of the raytracing worker thread, and the barrel makes every
worker compile the whole library (measured: 19.7 s versus 1.3 s to boot 72
workers on a 72-core host).
*/
import * as fs from "node:fs";
import * as pathModule from "node:path";
import { String as JavaString } from "@vitral/base/java/lang/String";
import { Path } from "../nio/file/Path.js";

/** Node-only implementation of the local-filesystem subset of java.io.File. */
export class File {
    /** Java's `File.separator`: the local name-separator character. */
    public static readonly separator: string = pathModule.sep;
    /** Java's `File.pathSeparator`: the local path-list separator character. */
    public static readonly pathSeparator: string = pathModule.delimiter;

    private readonly path: JavaString;

    public constructor(path: string | JavaString) {
        this.path = new JavaString(File.normalize(path.toString()));
    }

    /**
    Java's `FileSystem.normalize`, applied by the constructor. On Unix
    (`UnixFileSystem`): duplicate separators collapse and a trailing separator
    is removed, except for the root. On Windows (`WinNTFileSystem`, simplified):
    '/' becomes '\\', duplicate separators collapse except a leading UNC pair,
    and a trailing separator is removed except after a drive root.
    */
    private static normalize(text: string): string {
        if (File.separator === "/") {
            let normalized = text.replace(/\/{2,}/g, "/");
            if (normalized.length > 1 && normalized.endsWith("/")) normalized = normalized.slice(0, -1);
            return normalized;
        }
        const unc = /^[\\/]{2}[^\\/]/.test(text);
        let normalized = text.replace(/\//g, "\\").replace(/\\{2,}/g, "\\");
        if (unc) normalized = "\\" + normalized;
        if (normalized.length > 1 && normalized.endsWith("\\") && !/^[A-Za-z]:\\$/.test(normalized)) {
            normalized = normalized.slice(0, -1);
        }
        return normalized;
    }

    /** Java's `getName`: the text after the last separator. */
    public getName(): JavaString {
        const text = this.path.toString();
        const index = text.lastIndexOf(File.separator);
        const prefixLength = File.prefixLength(text);
        return new JavaString(index < prefixLength ? text.substring(prefixLength) : text.substring(index + 1));
    }
    public getPath(): JavaString {
        return new JavaString(this.path);
    }
    /**
    Java's `getAbsolutePath`: a relative path is appended to `user.dir`
    (the current directory) without resolving `.` and `..` segments.
    */
    public getAbsolutePath(): JavaString {
        const text = this.path.toString();
        if (pathModule.isAbsolute(text)) return new JavaString(text);
        const base = process.cwd();
        if (text.length === 0) return new JavaString(base);
        return new JavaString(base.endsWith(File.separator) ? base + text : base + File.separator + text);
    }
    public getAbsoluteFile(): File {
        return new File(this.getAbsolutePath());
    }
    /**
    Java's `getParentFile`: the text before the last separator, the root for
    a single absolute segment, and null when the pathname names no parent.
    */
    public getParentFile(): File | null {
        const text = this.path.toString();
        const prefixLength = File.prefixLength(text);
        const index = text.lastIndexOf(File.separator);
        if (index < prefixLength) {
            if (prefixLength > 0 && text.length > prefixLength) return new File(text.substring(0, prefixLength));
            return null;
        }
        return new File(text.substring(0, index));
    }
    /** Java's `FileSystem.prefixLength` for a normalized pathname. */
    private static prefixLength(text: string): number {
        if (File.separator === "/") return text.startsWith("/") ? 1 : 0;
        if (text.startsWith("\\\\")) return 2;
        if (/^[A-Za-z]:\\/.test(text)) return 3;
        if (/^[A-Za-z]:/.test(text)) return 2;
        return text.startsWith("\\") ? 1 : 0;
    }
    public toString(): string {
        return this.path.toString();
    }
    public exists(): boolean {
        return this.path.toString().length > 0 && fs.existsSync(this.path.toString());
    }
    public isDirectory(): boolean {
        return this.statOrUndefined()?.isDirectory() ?? false;
    }
    public isFile(): boolean {
        return this.statOrUndefined()?.isFile() ?? false;
    }
    public canRead(): boolean {
        return this.canAccess(fs.constants.R_OK);
    }
    public canWrite(): boolean {
        return this.canAccess(fs.constants.W_OK);
    }

    /**
    Java's `mkdir`: creates the directory. Its parent must exist.
    @return true if the directory was created: it is false when it already exists
    */
    public mkdir(): boolean {
        try {
            fs.mkdirSync(this.path.toString());
            return true;
        } catch {
            return false;
        }
    }

    /**
    Java's `mkdirs`: creates the directory, and its parents when they do not
    exist. The `recursive` option of Node is not used, because it never ends in
    the file systems that do not accept directories (i.e. `/proc`).
    @return true if the directory was created: it is false when it already exists
    */
    public mkdirs(): boolean {
        if (this.exists()) {
            return false;
        }
        if (this.mkdir()) {
            return true;
        }
        const parent = this.getAbsoluteFile().getParentFile();
        return parent !== null && (parent.mkdirs() || parent.exists()) && this.mkdir();
    }

    /**
    Java's `renameTo`: an existing file `dest` is replaced, as Java does in
    Unix.
    @return true if the file was renamed
    */
    public renameTo(dest: File): boolean {
        try {
            fs.renameSync(this.path.toString(), dest.path.toString());
            return true;
        } catch {
            return false;
        }
    }
    public toPath(): Path {
        return Path.of(this.path);
    }

    private statOrUndefined(): fs.Stats | undefined {
        try {
            return fs.statSync(this.path.toString());
        } catch {
            return undefined;
        }
    }

    private canAccess(mode: number): boolean {
        try {
            fs.accessSync(this.path.toString(), mode);
            return true;
        } catch {
            return false;
        }
    }
}
