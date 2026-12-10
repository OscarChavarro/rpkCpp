import { FileChannel } from "@vitral/base/java/nio/channels/FileChannel";
import { IllegalArgumentException } from "@vitral/base/java/lang/IllegalArgumentException";
import type { _FileDescriptorImpl } from "../../io/_FileDescriptorImpl.js";

/** The channel made by a file stream over its descriptor (internal to them). */
export class _FileChannelImpl extends FileChannel {
    private readonly fd: _FileDescriptorImpl;

    public constructor(fd: _FileDescriptorImpl) {
        super();
        this.fd = fd;
    }

    public isOpen(): boolean {
        return this.fd.valid();
    }

    public position(): number;
    public position(newPosition: number): FileChannel;
    public position(newPosition?: number): number | FileChannel {
        if (newPosition === undefined) {
            return this.fd.position();
        }
        if (newPosition < 0) {
            throw new IllegalArgumentException("Negative position");
        }
        this.fd.seek(newPosition);
        return this;
    }

    public size(): number {
        return this.fd.size();
    }
}
