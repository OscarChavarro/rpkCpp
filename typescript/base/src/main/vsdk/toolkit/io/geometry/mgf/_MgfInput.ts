import { IOException } from "../../../../../java/io/IOException.js";
import { ArrayList } from "../../../../../java/util/ArrayList.js";
import type { PersistenceElement } from "../../PersistenceElement.js";
import { MgfError } from "./MgfError.js";

/**
State of one MGF input while it is read; an included file pushes its own,
whose previous is the enclosing one.
While an "xf -a" array is open, the physical lines read after its start are
kept, so that the array body is read again from memory: any input works,
including one that can not seek.
*/
export class _MgfInput {
    private readonly fileName: string;
    private readonly source: PersistenceElement | null;
    private readonly ownsSource: boolean;
    private readonly id: number;
    private inputLine: string;
    private lineNumber: number;
    private readonly keptLines: ArrayList<string>;
    private firstKeptLineNumber: number; // Line number before the first kept line was read
    private nextKeptLine: number; // Kept line read next; the size of keptLines when reading the input
    private openArrays: number;
    private readonly previous: _MgfInput | null;

    /**
    @param inSource the input, positioned at its start; closed with this
    context when inOwnsSource
    */
    public constructor(
        inFileName: string,
        inSource: PersistenceElement | null,
        inOwnsSource: boolean,
        inId: number,
        inPrevious: _MgfInput | null,
    ) {
        this.fileName = inFileName;
        this.source = inSource;
        this.ownsSource = inOwnsSource;
        this.id = inId;
        this.inputLine = "";
        this.lineNumber = 0;
        this.keptLines = new ArrayList<string>();
        this.firstKeptLineNumber = 0;
        this.nextKeptLine = 0;
        this.openArrays = 0;
        this.previous = inPrevious;
    }

    // Closes the source when it is owned
    public close(): void {
        if (this.ownsSource && this.source !== null) {
            try {
                this.source.close();
            } catch (e) {
                if (!(e instanceof IOException)) {
                    throw e;
                }
                // Nothing more is read from it
            }
        }
    }

    public getFileName(): string {
        return this.fileName;
    }

    // Distinguishes the inputs read, also those read one after the other
    public getId(): number {
        return this.id;
    }

    // Physical lines read so far
    public getLineNumber(): number {
        return this.lineNumber;
    }

    // The current line: its physical lines, joined by '\n' when continued
    // with '\\', without the last end of line
    public getInputLine(): string {
        return this.inputLine;
    }

    public getPrevious(): _MgfInput | null {
        return this.previous;
    }

    // The next physical line, or null at the end of the input
    private readPhysicalLine(): string | null {
        let line: string;
        if (this.nextKeptLine < this.keptLines.size()) {
            line = this.keptLines.get(this.nextKeptLine++);
        } else {
            if (this.source === null) {
                return null;
            }
            try {
                line = this.source.readAsciiLine();
            } catch (e) {
                if (!(e instanceof IOException)) {
                    throw e;
                }
                return null;
            }
            if (this.openArrays > 0) {
                this.keptLines.add(line);
                this.nextKeptLine = this.keptLines.size();
            }
        }
        this.lineNumber++;
        return line;
    }

    /**
    Reads the next line, of any length. A physical line that ends with '\\'
    continues on the next one. The end of a line is LF or CRLF: the source drops
    the CR, so a '\\' before CRLF continues the line too.
    @return false at the end of the input
    */
    public readNextLine(): boolean {
        let physicalLine = this.readPhysicalLine();
        if (physicalLine === null) {
            this.inputLine = "";
            return false;
        }
        let line = physicalLine;
        while (physicalLine.length > 0 && physicalLine.charAt(physicalLine.length - 1) === "\\") {
            physicalLine = this.readPhysicalLine();
            if (physicalLine === null) {
                break;
            }
            line = line + "\n" + physicalLine;
        }
        this.inputLine = line;
        return true;
    }

    // An array starts after the current line: its lines are kept from here
    public beginArray(): void {
        if (this.openArrays === 0 && this.nextKeptLine === this.keptLines.size()) {
            this.keptLines.clear();
            this.nextKeptLine = 0;
            this.firstKeptLineNumber = this.lineNumber;
        }
        this.openArrays++;
    }

    // Reads again from the line after the given one; MGF_OK or MGF_ERROR_FILE_SEEK_ERROR
    public rewindTo(inLineNumber: number): number {
        const index = inLineNumber - this.firstKeptLineNumber;
        if (this.openArrays <= 0 || index < 0 || index > this.keptLines.size()) {
            return MgfError.MGF_ERROR_FILE_SEEK_ERROR;
        }
        this.nextKeptLine = index;
        this.lineNumber = inLineNumber;
        return MgfError.MGF_OK;
    }

    // An array started by beginArray has ended
    public endArray(): void {
        if (this.openArrays > 0) {
            this.openArrays--;
        }
        if (this.openArrays === 0 && this.nextKeptLine === this.keptLines.size()) {
            this.keptLines.clear();
            this.nextKeptLine = 0;
        }
    }
}
