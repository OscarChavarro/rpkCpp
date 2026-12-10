/*
Deep module specifiers rather than the `@vitral/base` barrel: this module is on
the import path of the raytracing worker thread, and the barrel makes every
worker compile the whole library (measured: 19.7 s versus 1.3 s to boot 72
workers on a 72-core host).
*/
import * as fs from "node:fs";
import { OutputStream } from "@vitral/base/java/io/OutputStream";
import { IndexOutOfBoundsException } from "@vitral/base/java/lang/IndexOutOfBoundsException";
import type { FileDescriptor } from "@vitral/base/java/io/FileDescriptor";
import { FileNotFoundException } from "@vitral/base/java/io/FileNotFoundException";
import type { FileChannel } from "@vitral/base/java/nio/channels/FileChannel";
import { _FileChannelImpl } from "../nio/channels/_FileChannelImpl.js";
import { File } from "./File.js";
import { _FileDescriptorImpl } from "./_FileDescriptorImpl.js";

/**
Node-only synchronous local-file output stream. The bytes go to the system in
each write, so `flush` has nothing to do (as in Java).
*/
export class FileOutputStream extends OutputStream {
    private readonly fd = new _FileDescriptorImpl();
    private readonly channel = new _FileChannelImpl(this.fd);

    public constructor(file: string | File, append = false) {
        super();
        const path = typeof file === "string" ? file : file.getPath().toString();
        let descriptor: number;
        try {
            descriptor = fs.openSync(path, append ? "a" : "w");
        } catch (error) {
            throw FileNotFoundException.forNodeError(path, error);
        }
        this.fd.set(descriptor, append ? fs.fstatSync(descriptor).size : 0);
    }

    public override write(value: number): void {
        this.fd.write(Uint8Array.of(value & 0xff), 0, 1);
    }

    public override writeBytes(buffer: Uint8Array, offset = 0, length = buffer.length - offset): void {
        // Java's native FileInputStream/FileOutputStream range check has no message
        if (offset < 0 || length < 0 || offset > buffer.length - length) throw new IndexOutOfBoundsException();
        if (length > 0) this.fd.write(buffer, offset, length);
    }

    public override close(): void {
        this.fd.close();
    }

    public getFD(): FileDescriptor {
        return this.fd;
    }

    /**
    The channel of this stream (owned by it), to know or change the position
    and to know the size of the file.
    */
    public getChannel(): FileChannel {
        return this.channel;
    }
}
