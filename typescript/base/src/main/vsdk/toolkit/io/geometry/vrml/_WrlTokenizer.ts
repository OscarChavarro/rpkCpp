import { ByteArrayOutputStream } from "../../../../../java/io/ByteArrayOutputStream.js";
import { EOFException } from "../../../../../java/io/EOFException.js";
import { IOException } from "../../../../../java/io/IOException.js";
import type { PersistenceElement } from "../../PersistenceElement.js";
import { _WrlToken } from "./_WrlToken.js";
import { _WrlTokenKind } from "./_WrlTokenKind.js";

/**
Lexical analysis of VRML 97 (Annex A.1): reads the bytes of a
`PersistenceElement` and gives tokens. Commas, blanks and comments are
white space; strings may span lines and take the escapes \" and \\. Ids
may hold any UTF-8 character but the ones the grammar excludes.

Java port note: the C++ port keeps the bytes of words and strings as they
are; here they are decoded as UTF-8 (VRML 97, 4.3) into Java strings, which
`WriterWrl` encodes back.
*/
export class _WrlTokenizer {
    private static readonly BUFFER_SIZE: number = 8192;

    private source: PersistenceElement;

    private buffer: Uint8Array;

    private bufferLength: number;

    private bufferPosition: number;

    private remaining: number;

    private lengthKnown: boolean;

    private exhausted: boolean;

    private readFailed: boolean;

    private line: number;

    private lookahead: _WrlToken;

    private hasLookahead: boolean;

    /**
    Reads the next bytes: whole blocks when the length of the data is known,
    else one byte at a time, since a short read does not tell how many bytes
    it got
    */
    private fill(): void {
        this.bufferPosition = 0;
        this.bufferLength = 0;
        if (this.exhausted) {
            return;
        }
        if (this.lengthKnown) {
            let count: number =
                this.remaining < _WrlTokenizer.BUFFER_SIZE ? Math.trunc(this.remaining) : _WrlTokenizer.BUFFER_SIZE;
            if (count <= 0) {
                this.exhausted = true;
                return;
            }
            try {
                this.source.readBytes(this.buffer, 0, count);
            } catch (caught) {
                if (caught instanceof IOException) {
                    this.readFailed = true;
                    this.exhausted = true;
                    return;
                } else {
                    throw caught;
                }
            }
            this.remaining -= count;
            this.bufferLength = count;
            return;
        }
        while (this.bufferLength < _WrlTokenizer.BUFFER_SIZE) {
            let value: number;
            try {
                value = this.source.readUInt8();
            } catch (caught) {
                if (caught instanceof EOFException) {
                    this.exhausted = true;
                    break;
                } else if (caught instanceof IOException) {
                    this.readFailed = true;
                    this.exhausted = true;
                    break;
                } else {
                    throw caught;
                }
            }
            this.buffer[this.bufferLength++] = (value << 24) >> 24;
        }
    }

    private peekByte(): number {
        if (this.bufferPosition >= this.bufferLength) {
            this.fill();
            if (this.bufferLength === 0) {
                return -1;
            }
        }
        return this.buffer[this.bufferPosition]! & 0xff;
    }

    private nextByte(): number {
        let c: number = this.peekByte();
        if (c >= 0) {
            this.bufferPosition++;
            if (c === 0x0a) {
                this.line++;
            }
        }
        return c;
    }

    private scan(): _WrlToken {
        let c: number = this.peekByte();
        while (c >= 0) {
            if (_WrlTokenizer.isWhiteSpace(c)) {
                this.nextByte();
            } else if (c === 0x23) {
                while (c >= 0 && c !== 0x0a) {
                    this.nextByte();
                    c = this.peekByte();
                }
            } else {
                break;
            }
            c = this.peekByte();
        }

        let start: number = this.line;
        if (c < 0) {
            return new _WrlToken(_WrlTokenKind.WRL_TOKEN_END, "", start);
        }

        let text: ByteArrayOutputStream = new ByteArrayOutputStream();
        if (c === 0x7b || c === 0x7d || c === 0x5b || c === 0x5d) {
            this.nextByte();
            return new _WrlToken(_WrlTokenKind.WRL_TOKEN_SYMBOL, String(String.fromCharCode(c)), start);
        }
        if (c === 0x22) {
            this.nextByte();
            c = this.nextByte();
            while (c >= 0 && c !== 0x22) {
                if (c === 0x5c) {
                    c = this.nextByte();
                    if (c < 0) {
                        break;
                    }
                }
                text.write(c);
                c = this.nextByte();
            }
            if (c < 0) {
                return new _WrlToken(
                    _WrlTokenKind.WRL_TOKEN_ERROR,
                    String("string not terminated before the end of the file"),
                    start,
                );
            }
            return new _WrlToken(_WrlTokenKind.WRL_TOKEN_STRING, _WrlTokenizer.utf8(text), start);
        }
        if (c === 0x2e) {
            this.nextByte();
            if (!_WrlTokenizer.isDigit(this.peekByte())) {
                return new _WrlToken(_WrlTokenKind.WRL_TOKEN_SYMBOL, String("."), start);
            }
            text.write(0x2e);
            c = this.peekByte();
        }
        if (text.size() > 0 || _WrlTokenizer.isDigit(c) || c === 0x2b || c === 0x2d) {
            while (c >= 0 && _WrlTokenizer.isNumberCharacter(c)) {
                text.write(c);
                this.nextByte();
                c = this.peekByte();
            }
            return new _WrlToken(_WrlTokenKind.WRL_TOKEN_NUMBER, _WrlTokenizer.utf8(text), start);
        }
        if (_WrlTokenizer.isIdCharacter(c)) {
            while (c >= 0 && _WrlTokenizer.isIdCharacter(c)) {
                text.write(c);
                this.nextByte();
                c = this.peekByte();
            }
            return new _WrlToken(_WrlTokenKind.WRL_TOKEN_WORD, _WrlTokenizer.utf8(text), start);
        }
        this.nextByte();
        return new _WrlToken(
            _WrlTokenKind.WRL_TOKEN_ERROR,
            "unexpected character '" + String.fromCharCode(c) + "'",
            start,
        );
    }

    private static utf8(bytes: ByteArrayOutputStream): string {
        return new TextDecoder().decode(bytes.toByteArray());
    }

    private static isWhiteSpace(c: number): boolean {
        return c === 0x20 || c === 0x09 || c === 0x0d || c === 0x0a || c === 0x2c;
    }

    /**
    IdRestChars of Annex A.3: any character but 0x00-0x20 " # ' , . [ \ ] { } and 0x7f
    */
    private static isIdCharacter(c: number): boolean {
        if (c <= 0x20 || c === 0x7f) {
            return false;
        }
        switch (c) {
            case 0x22:
            case 0x23:
            case 0x27:
            case 0x2c:
            case 0x2e:
            case 0x5b:
            case 0x5c:
            case 0x5d:
            case 0x7b:
            case 0x7d:
                return false;
            default:
                return true;
        }
    }

    private static isNumberCharacter(c: number): boolean {
        return (
            _WrlTokenizer.isDigit(c) ||
            c === 0x2e ||
            c === 0x2b ||
            c === 0x2d ||
            c === 0x78 ||
            c === 0x58 ||
            (c >= 0x61 && c <= 0x66) ||
            (c >= 0x41 && c <= 0x46)
        );
    }

    private static isDigit(c: number): boolean {
        return c >= 0x30 && c <= 0x39;
    }

    public constructor(inSource: PersistenceElement) {
        this.source = inSource;
        this.bufferLength = 0;
        this.bufferPosition = 0;
        this.remaining = 0;
        this.lengthKnown = false;
        this.exhausted = false;
        this.readFailed = false;
        this.line = 1;
        this.lookahead = new _WrlToken();
        this.hasLookahead = false;
        this.buffer = new Uint8Array(_WrlTokenizer.BUFFER_SIZE);
        if (this.source !== null && this.source.isSeekable()) {
            try {
                let size: number = this.source.length();
                let offset: number = this.source.position();
                if (size >= 0) {
                    this.lengthKnown = true;
                    this.remaining = size - offset;
                }
            } catch (caught) {
                if (caught instanceof IOException) {
                    this.lengthKnown = false;
                } else {
                    throw caught;
                }
            }
        }
        if (this.source === null) {
            this.exhausted = true;
        }
    }

    /**
    The first line, without its end; call it before any token
    */
    public readFirstLine(): string {
        let text: ByteArrayOutputStream = new ByteArrayOutputStream();
        let c: number = this.nextByte();
        while (c >= 0 && c !== 0x0a) {
            if (c !== 0x0d) {
                text.write(c);
            }
            c = this.nextByte();
        }
        return _WrlTokenizer.utf8(text);
    }

    public peek(): _WrlToken {
        if (!this.hasLookahead) {
            this.lookahead = this.scan();
            this.hasLookahead = true;
        }
        return this.lookahead;
    }

    public next(): _WrlToken {
        if (this.hasLookahead) {
            this.hasLookahead = false;
            return this.lookahead;
        }
        return this.scan();
    }

    /**
    True when the source reported a read error
    */
    public hasReadFailed(): boolean {
        return this.readFailed;
    }
}
