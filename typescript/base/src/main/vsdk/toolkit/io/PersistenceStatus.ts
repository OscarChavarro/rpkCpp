/**
Result of the checked operations of `FilePersistenceElement` (the methods that
return a status instead of throwing or logging the problem). They never throw.
*/
export enum PersistenceStatus {
    PERSISTENCE_OK = 0,
    /** the stream ended before the requested bytes */
    PERSISTENCE_END_OF_STREAM,
    /** the stream is closed or reported a read or write failure */
    PERSISTENCE_IO_ERROR,
    /** null buffer or value, negative length, count or position */
    PERSISTENCE_INVALID_ARGUMENT,
    /** the stream can not position (or does not know its position or length) */
    PERSISTENCE_NOT_SEEKABLE,
}
