import { InputStream } from "vitral/dist/java/io/InputStream";

/**
State of one MGF input file while it is read; an included file pushes its own
context, whose prev is the enclosing one.
*/
export class ReaderContext {
  public static readonly MGF_MAXIMUM_INPUT_LINE_LENGTH = 4096;
  public static readonly MGF_MAXIMUM_ARGUMENT_COUNT = (ReaderContext.MGF_MAXIMUM_INPUT_LINE_LENGTH / 4);

  // Width of the file name field of the binary model format
  public static readonly BINARY_FILE_NAME_FIELD_LENGTH = 96;

  public fileName: string;
  public inputStream: InputStream | null;
  public fileContextId: number;
  public inputLine: string; // Current line, with its end of line character
  public lineNumber: number;
  public isPipe: number;
  public prev: ReaderContext | null;

  public constructor() {
    this.fileName = "";
    this.inputStream = null;
    this.fileContextId = 0;
    this.inputLine = "";
    this.lineNumber = 0;
    this.isPipe = 0;
    this.prev = null;
  }
}
