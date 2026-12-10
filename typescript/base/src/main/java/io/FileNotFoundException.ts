import { IOException } from "./IOException.js";

/** `java.io.FileNotFoundException`: a file could not be opened. */
export class FileNotFoundException extends IOException {
    public constructor(message?: string) {
        super(message);
        this.name = "FileNotFoundException";
    }

    /**
    The message of the JDK's native open: the path followed by the operating
    system reason, as `FileInputStream` and `FileOutputStream` report it.
    */
    public static forNodeError(path: string, error: unknown): FileNotFoundException {
        const code = (error as { code?: string }).code;
        let reason: string;
        switch (code) {
            case "ENOENT":
                reason = "No such file or directory";
                break;
            case "EACCES":
            case "EPERM":
                reason = "Permission denied";
                break;
            case "EISDIR":
                reason = "Is a directory";
                break;
            case "ENOTDIR":
                reason = "Not a directory";
                break;
            default:
                reason = error instanceof Error ? error.message : String(error);
        }
        return new FileNotFoundException(path + " (" + reason + ")");
    }
}
