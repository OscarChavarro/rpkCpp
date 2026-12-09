package vsdk.toolkit.io;

import java.io.EOFException;
import java.io.IOException;
import java.io.InputStream;
import java.util.zip.GZIPInputStream;
import java.util.zip.ZipException;

/**
A `PersistenceElement` that reads the inflated bytes of a gzip stream (RFC
1952), given by another element. It decorates a source, so a reader of a
file format reads plain bytes whether the file was compressed or not (as
Java's `java.util.zip.GZIPInputStream` over an `InputStream`). Streams of
several gzip members give their bytes one after the other.

It only reads, and can not seek. A corrupt or truncated stream ends the
bytes where the problem is found (as the end of the data would), and
`getProblem` tells it: a reader should check it when it finds the end.

Java port note: the C++ port inflates with zlib, when VITRAL is built with
it; here the inflation is the JDK's `GZIPInputStream`, always available.
*/
public class GzipPersistenceElement extends FilePersistenceElement {
    private final _InflatedInputStream inflater;

    private GzipPersistenceElement(_InflatedInputStream inflater)
        throws IOException
    {
        super(inflater);
        this.inflater = inflater;
    }

    /**
    @return empty while the stream is sound; else why the bytes ended
    before the end of the gzip stream (corrupt or truncated data)
    */
    public String getProblem()
    {
        return inflater.getProblem();
    }

    /**
    @return true when this build of VITRAL can inflate gzip streams
    */
    public static boolean isAvailable()
    {
        return true;
    }

    /**
    @param source a seekable element, at the start of the data to check
    @return true when the next bytes are the gzip magic number (0x1f 0x8b);
    the position of the source does not change
    */
    public static boolean startsWithGzipMagic(PersistenceElement source)
    {
        if ( source == null ) {
            return false;
        }
        long here;
        try {
            here = source.position();
        }
        catch ( IOException e ) {
            return false;
        }
        boolean magic;
        try {
            int first = source.readUInt8();
            int second = source.readUInt8();
            magic = first == 0x1f && second == 0x8b;
        }
        catch ( IOException e ) {
            magic = false;
        }
        try {
            source.seek(here);
        }
        catch ( IOException e ) {
            return false;
        }
        return magic;
    }

    /**
    @param compressed the element of the gzip stream, which the new element
    owns: closing the new element closes it
    @return an element reading the inflated bytes; null for a null source
    */
    public static GzipPersistenceElement of(PersistenceElement compressed)
    {
        if ( compressed == null ) {
            return null;
        }
        try {
            return new GzipPersistenceElement(
                new _InflatedInputStream(compressed));
        }
        catch ( IOException e ) {
            return null;
        }
    }

    /**
    The bytes of a `PersistenceElement` as an `InputStream`.
    */
    private static final class _ElementInputStream extends InputStream {
        private final PersistenceElement source;

        _ElementInputStream(PersistenceElement source)
        {
            this.source = source;
        }

        @Override
        public int read() throws IOException
        {
            try {
                return source.readUInt8();
            }
            catch ( EOFException e ) {
                return -1;
            }
        }

        @Override
        public void close() throws IOException
        {
            source.close();
        }
    }

    /**
    The inflated bytes: a problem of the stream ends them and is kept.
    The gzip header is read at the first read, so that a stream that is not
    gzip ends its bytes there and tells its problem, as a corrupt one does.
    */
    private static final class _InflatedInputStream extends InputStream {
        private final _ElementInputStream compressed;
        private GZIPInputStream inflater;
        private String problem;
        private boolean ended;

        _InflatedInputStream(PersistenceElement source)
        {
            this.compressed = new _ElementInputStream(source);
            this.inflater = null;
            this.problem = "";
            this.ended = false;
        }

        String getProblem()
        {
            return problem;
        }

        private boolean open()
        {
            if ( inflater != null ) {
                return true;
            }
            if ( ended ) {
                return false;
            }
            try {
                inflater = new GZIPInputStream(compressed);
                return true;
            }
            catch ( IOException e ) {
                fail(e);
                return false;
            }
        }

        /**
        Ends the bytes with the problem, in the words of the C++ port
        */
        private void fail(IOException e)
        {
            ended = true;
            String message = e.getMessage();
            if ( message == null || message.isEmpty() ) {
                message = e.getClass().getSimpleName();
            }
            if ( e instanceof EOFException ) {
                problem = "The gzip stream ends before its last block";
            }
            else if ( e instanceof ZipException ) {
                problem = "Corrupt gzip stream (" + message + ")";
            }
            else {
                problem = message;
            }
        }

        @Override
        public int read() throws IOException
        {
            byte[] one = new byte[1];
            int count = read(one, 0, 1);
            return count <= 0 ? -1 : one[0] & 0xFF;
        }

        @Override
        public int read(byte[] buffer, int offset, int length)
        {
            if ( length == 0 ) {
                return 0;
            }
            if ( ended || !open() ) {
                return -1;
            }
            try {
                int count = inflater.read(buffer, offset, length);
                if ( count < 0 ) {
                    ended = true;
                }
                return count;
            }
            catch ( IOException e ) {
                fail(e);
                return -1;
            }
        }

        @Override
        public void close() throws IOException
        {
            if ( inflater != null ) {
                inflater.close();
            } else {
                compressed.close();
            }
        }
    }
}
