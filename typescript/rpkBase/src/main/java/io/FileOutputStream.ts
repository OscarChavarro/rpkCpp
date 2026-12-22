import { FileDescriptor } from "@vitral/base/java/io/FileDescriptor";
import { OutputStream } from "@vitral/base/java/io/OutputStream";

const fs = require("node:fs");

/**
The descriptor of a FileOutputStream: valid while its file is open
*/
class FileOutputStreamDescriptor extends FileDescriptor {
  public setOpen(isOpen: boolean): void {
    this.open = isOpen;
  }
}

export class FileOutputStream extends OutputStream {
  private fileDescriptor: number | null;
  private readonly descriptor: FileOutputStreamDescriptor;

  public constructor(fileName: string) {
    super();
    this.fileDescriptor = null;
    this.descriptor = new FileOutputStreamDescriptor();
    if (fileName && fileName.length > 0) {
      try {
        this.fileDescriptor = fs.openSync(fileName, "w");
      }
      catch (_error) {
        this.fileDescriptor = null;
      }
    }
    this.descriptor.setOpen(this.fileDescriptor !== null);
  }

  /**
  As java.io.FileOutputStream.getFD: its valid() is false when the file could
  not be opened, or after close
  */
  public getFD(): FileDescriptor {
    return this.descriptor;
  }

  public write(value: number): void;
  public write(buffer: Uint8Array, offset: number, length: number): void;
  public write(valueOrBuffer: number | Uint8Array, offset?: number, length?: number): void {
    if (this.fileDescriptor === null) {
      return;
    }

    if (typeof valueOrBuffer === "number") {
      const oneByte = new Uint8Array([valueOrBuffer & 0xFF]);
      fs.writeSync(this.fileDescriptor, oneByte, 0, 1);
      return;
    }

    const safeOffset = offset ?? 0;
    const safeLength = length ?? 0;
    if (safeOffset < 0 || safeLength < 0 || safeOffset + safeLength > valueOrBuffer.length) {
      return;
    }
    if (safeLength === 0) {
      return;
    }
    fs.writeSync(this.fileDescriptor, valueOrBuffer, safeOffset, safeLength);
  }

  public override flush(): void {
    if (this.fileDescriptor === null) {
      return;
    }
    fs.fsyncSync(this.fileDescriptor);
  }

  public override writeBytes(buffer: Uint8Array, offset = 0, length = buffer.length - offset): void {
    this.write(buffer, offset, length);
  }

  public override close(): void {
    if (this.fileDescriptor === null) {
      return;
    }
    fs.closeSync(this.fileDescriptor);
    this.fileDescriptor = null;
    this.descriptor.setOpen(false);
  }

  public override dispose(): void {
    this.close();
  }
}
