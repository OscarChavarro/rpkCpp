/**
TypeScript port of `java.io.FileDescriptor`: the handle of a file, owned by
the stream that opened it. `valid` is true while the file is open. The file
streams that open one live in `@vitral/fs`.
*/
export class FileDescriptor {
    protected open = false;

    public valid(): boolean {
        return this.open;
    }
}
