import { Math as JavaMath } from "../../../../../java/lang/Math.js";
import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { IOException } from "../../../../../java/io/IOException.js";
import type { PersistenceElement } from "../../PersistenceElement.js";
import { StringBuilder } from "../../../../../java/lang/StringBuilder.js";
import type { WrlDocument } from "./WrlDocument.js";
import { WrlFieldDeclaration } from "./WrlFieldDeclaration.js";
import { WrlFieldType } from "./WrlFieldType.js";
import { WrlFieldTypeId } from "./WrlFieldTypeId.js";
import { WrlFieldValue } from "./WrlFieldValue.js";
import type { WrlNode } from "./WrlNode.js";
import type { WrlNodeField } from "./WrlNodeField.js";
import type { WrlNodeType } from "./WrlNodeType.js";
import type { WrlPrototype } from "./WrlPrototype.js";
import type { WrlRoute } from "./WrlRoute.js";
import type { WrlStatement } from "./WrlStatement.js";
import { WrlStatementKind } from "./WrlStatement.js";

/**
Writer of a `WrlDocument` as the text of a VRML 97 file, through a
`PersistenceElement` only. The output is canonical: two spaces of
indentation, one field per line, only the fields that were written in the
document, numbers in their shortest text that reads back the same (or with
a fixed count of significant digits), SFImage pixels in hexadecimal. A node
is written whole the first time and with USE afterwards. Each written name
belongs to one node: a node used more than once without a DEF name gets
one (`_1`, ...), and a DEF name already taken by another node gets a
suffix (`name_2`, ...), as the copies of an expanded PROTO body need.
Reading the output gives the same document.

Java port note: the text is written as UTF-8, the encoding the C++ port
keeps its strings in; numbers are formatted as the C++ port formats them
(`formatNumber`), not with the JDK's own formatting.
*/
export class WriterWrl {
    private static readonly FLUSH_SIZE: number = 8192;

    private static readonly VALUES_PER_LINE: number = 8;

    private target: PersistenceElement;

    private significantDigits: number;

    private text: StringBuilder;

    private indentation: number;

    private failed: boolean;

    private references: Map<WrlNode, number>;

    private assignedNames: Map<WrlNode, string>;

    private usedNames: Map<string, WrlNode>;

    private written: Map<WrlNode, boolean>;

    private generatedCount: number;

    private constructor(inTarget: PersistenceElement, inSignificantDigits: number) {
        this.target = inTarget;
        this.significantDigits = inSignificantDigits;
        this.text = new StringBuilder();
        this.indentation = 0;
        this.failed = inTarget === null;
        this.references = new Map<WrlNode, number>();
        this.assignedNames = new Map<WrlNode, string>();
        this.usedNames = new Map<string, WrlNode>();
        this.written = new Map<WrlNode, boolean>();
        this.generatedCount = 0;
    }

    private flush(always: boolean): void {
        if (this.failed || this.text.length() === 0 || (!always && this.text.length() < WriterWrl.FLUSH_SIZE)) {
            return;
        }
        let chunk: Uint8Array = new TextEncoder().encode(this.text.toString());
        try {
            this.target.writeBytes(chunk, 0, chunk.length);
        } catch (caught) {
            if (caught instanceof IOException) {
                this.failed = true;
            } else {
                throw caught;
            }
        }
        this.text = new StringBuilder();
    }

    private newLine(): void {
        for (let i: number = 0; i < this.indentation; i++) {
            this.text.append("  ");
        }
    }

    private countReferences(node: WrlNode): void {
        let count: number | null = this.references.get(node) ?? null;
        if (count !== null) {
            this.references.set(node, count + 1);
            return;
        }
        this.references.set(node, 1);
        for (let i: number = 0; i < node.getFieldCount(); i++) {
            let value: WrlFieldValue = node.getField(i).getValue();
            for (let j: number = 0; j < value.getNodeCount(); j++) {
                this.countReferences(value.getNode(j));
            }
        }
        for (let i: number = 0; i < node.getInterfaceDeclarationCount(); i++) {
            let value: WrlFieldValue = node.getInterfaceDeclaration(i).getValue();
            for (let j: number = 0; j < value.getNodeCount(); j++) {
                this.countReferences(value.getNode(j));
            }
        }
        for (let i: number = 0; i < node.getStatementCount(); i++) {
            this.countStatementReferences(node.getStatement(i));
        }
    }

    private countStatementReferences(statement: WrlStatement): void {
        if (statement.getKind() === WrlStatementKind.WRL_NODE_STATEMENT) {
            this.countReferences(statement.getNode()!);
        } else if (statement.getKind() === WrlStatementKind.WRL_PROTO_STATEMENT) {
            let prototype: WrlPrototype | null = statement.getPrototype();
            let type: WrlNodeType = prototype!.getNodeType();
            for (let i: number = 0; i < type.getDeclarationCount(); i++) {
                let value: WrlFieldValue = type.getDeclaration(i).getValue();
                for (let j: number = 0; j < value.getNodeCount(); j++) {
                    this.countReferences(value.getNode(j));
                }
            }
            for (let i: number = 0; i < prototype!.getBodyStatementCount(); i++) {
                this.countStatementReferences(prototype!.getBodyStatement(i));
            }
        } else {
            // A route names its nodes, which need a DEF name
            this.countReferences(statement.getRoute()!.getFromNode());
            this.countReferences(statement.getRoute()!.getToNode());
        }
    }

    /**
    The name a node is written with: its DEF name, made unique, or a generated
    one when it is used more than once; empty if it needs none. It is fixed
    when the node is first written, before any USE or ROUTE names it
    */
    private nameOf(node: WrlNode): string {
        let assigned: string | null = this.assignedNames.get(node) ?? null;
        if (assigned !== null) {
            return assigned;
        }
        let name: string = "";
        if (node.hasDefName()) {
            name = node.getDefName();
            for (let suffix: number = 2; this.usedNames.has(name); suffix++) {
                name = node.getDefName() + "_" + String(suffix);
            }
        } else {
            let count: number | null = this.references.get(node) ?? null;
            if (count === null || count < 2) {
                return "";
            }
            do {
                this.generatedCount++;
                name = String("_") + String(this.generatedCount);
            } while (this.usedNames.has(name));
        }
        this.assignedNames.set(node, name);
        this.usedNames.set(name, node);
        return name;
    }

    private writeStatement(statement: WrlStatement): void {
        switch (statement.getKind()) {
            case WrlStatementKind.WRL_NODE_STATEMENT:
                this.writeNode(statement.getNode()!);
                break;
            case WrlStatementKind.WRL_PROTO_STATEMENT:
                this.writePrototype(statement.getPrototype()!);
                break;
            default:
                this.writeRoute(statement.getRoute()!);
                break;
        }
    }

    private writeNode(node: WrlNode): void {
        let name: string = this.nameOf(node);
        if (this.written.has(node)) {
            this.text.append("USE ");
            this.text.append(name);
            return;
        }
        this.written.set(node, true);
        if (!(name.length === 0)) {
            this.text.append("DEF ");
            this.text.append(name);
            this.text.append(" ");
        }
        this.text.append(node.getTypeName());
        if (node.getFieldCount() === 0 && node.getInterfaceDeclarationCount() === 0 && node.getStatementCount() === 0) {
            this.text.append(" { }");
            return;
        }
        this.text.append(" {\n");
        this.indentation++;
        for (let i: number = 0; i < node.getInterfaceDeclarationCount(); i++) {
            this.newLine();
            this.writeDeclaration(node.getInterfaceDeclaration(i));
            this.text.append("\n");
        }
        for (let i: number = 0; i < node.getFieldCount(); i++) {
            let field: WrlNodeField = node.getField(i);
            this.newLine();
            this.text.append(field.getName());
            if (field.isMapped()) {
                this.text.append(" IS ");
                this.text.append(field.getIsTarget());
            } else {
                this.text.append(" ");
                this.writeValue(field.getValue());
            }
            this.text.append("\n");
        }
        for (let i: number = 0; i < node.getStatementCount(); i++) {
            this.newLine();
            this.writeStatement(node.getStatement(i));
            this.text.append("\n");
        }
        this.indentation--;
        this.newLine();
        this.text.append("}");
    }

    private writePrototype(prototype: WrlPrototype): void {
        let type: WrlNodeType = prototype.getNodeType();
        this.text.append(prototype.isExternal() ? "EXTERNPROTO " : "PROTO ");
        this.text.append(prototype.getName());
        this.text.append(" [\n");
        this.indentation++;
        for (let i: number = 0; i < type.getDeclarationCount(); i++) {
            this.newLine();
            this.writeDeclaration(type.getDeclaration(i));
            this.text.append("\n");
        }
        this.indentation--;
        this.newLine();
        this.text.append("]");
        if (prototype.isExternal()) {
            let urls: ArrayList<string> = new ArrayList<string>();
            for (let i: number = 0; i < prototype.getUrlCount(); i++) {
                urls.add(prototype.getUrl(i));
            }
            this.text.append(" ");
            this.writeValue(WrlFieldValue.ofStrings(WrlFieldTypeId.WRL_MFSTRING, urls));
            return;
        }
        this.text.append(" {\n");
        this.indentation++;
        for (let i: number = 0; i < prototype.getBodyStatementCount(); i++) {
            this.newLine();
            this.writeStatement(prototype.getBodyStatement(i));
            this.text.append("\n");
        }
        this.indentation--;
        this.newLine();
        this.text.append("}");
    }

    private writeRoute(route: WrlRoute): void {
        this.text.append("ROUTE ");
        this.text.append(this.nameOf(route.getFromNode()));
        this.text.append(".");
        this.text.append(route.getFromEvent());
        this.text.append(" TO ");
        this.text.append(this.nameOf(route.getToNode()));
        this.text.append(".");
        this.text.append(route.getToEvent());
    }

    private writeDeclaration(declaration: WrlFieldDeclaration): void {
        this.text.append(WrlFieldDeclaration.getAccessName(declaration.getAccess()));
        this.text.append(" ");
        this.text.append(WrlFieldType.getName(declaration.getType()));
        this.text.append(" ");
        this.text.append(declaration.getName());
        if (declaration.isMapped()) {
            this.text.append(" IS ");
            this.text.append(declaration.getIsTarget());
        } else if (declaration.hasValue()) {
            this.text.append(" ");
            this.writeValue(declaration.getValue());
        }
    }

    private writeValue(value: WrlFieldValue): void {
        let type: WrlFieldTypeId = value.getType();
        if (!WrlFieldType.isMultiple(type)) {
            this.writeSingle(value, 0);
            return;
        }
        let count: number = value.getValueCount();
        if (count === 0) {
            this.text.append("[ ]");
            return;
        }
        let nodes: boolean = type === WrlFieldTypeId.WRL_MFNODE;
        if (count === 1 && !nodes) {
            this.writeSingle(value, 0);
            return;
        }
        if (!nodes && count <= WriterWrl.VALUES_PER_LINE) {
            this.text.append("[ ");
            for (let i: number = 0; i < count; i++) {
                if (i > 0) {
                    this.text.append(", ");
                }
                this.writeSingle(value, i);
            }
            this.text.append(" ]");
            return;
        }
        this.text.append("[\n");
        this.indentation++;
        for (let i: number = 0; i < count; i++) {
            if (nodes || i % WriterWrl.VALUES_PER_LINE === 0) {
                if (i > 0) {
                    this.text.append("\n");
                }
                this.newLine();
            } else {
                this.text.append(" ");
            }
            this.writeSingle(value, i);
            if (!nodes && i + 1 < count) {
                this.text.append(",");
            }
        }
        this.text.append("\n");
        this.indentation--;
        this.newLine();
        this.text.append("]");
    }

    /**
    The index-th single value of a value
    */
    private writeSingle(value: WrlFieldValue, index: number): void {
        let single: WrlFieldTypeId = WrlFieldType.getSingleType(value.getType());
        switch (single) {
            case WrlFieldTypeId.WRL_SFBOOL:
                this.text.append(value.getNumber(index) !== 0.0 ? "TRUE" : "FALSE");
                return;
            case WrlFieldTypeId.WRL_SFSTRING:
                this.writeString(value.getString(index));
                return;
            case WrlFieldTypeId.WRL_SFNODE:
                if (value.getNodeCount() === 0) {
                    this.text.append("NULL");
                } else {
                    this.writeNode(value.getNode(index));
                }
                return;
            case WrlFieldTypeId.WRL_SFIMAGE: {
                let width: number = Math.trunc(value.getNumber(0));
                let height: number = Math.trunc(value.getNumber(1));
                let components: number = Math.trunc(value.getNumber(2));
                this.text.append(String(width));
                this.text.append(" ");
                this.text.append(String(height));
                this.text.append(" ");
                this.text.append(String(components));
                this.indentation++;
                for (let i: number = 3; i < value.getNumberCount(); i++) {
                    if ((i - 3) % width === 0) {
                        this.text.append("\n");
                        this.newLine();
                    } else {
                        this.text.append(" ");
                    }
                    this.text.append(WriterWrl.hexadecimal(value.getNumber(i), 2 * components));
                }
                this.indentation--;
                return;
            }
            default: {
                let components: number = WrlFieldType.getComponents(single);
                for (let i: number = 0; i < components; i++) {
                    if (i > 0) {
                        this.text.append(" ");
                    }
                    this.writeNumber(value.getNumber(index * components + i), single === WrlFieldTypeId.WRL_SFINT32);
                }
                return;
            }
        }
    }

    private writeNumber(value: number, integer: boolean): void {
        if (integer) {
            this.text.append(String(Math.trunc(value)));
        } else {
            this.text.append(WriterWrl.formatNumber(value, this.significantDigits));
        }
    }

    private writeString(value: string): void {
        this.text.append('"');
        for (let i: number = 0; i < value.length; i++) {
            let c: string = value.charAt(i);
            if (c === '"' || c === "\\") {
                this.text.append("\\");
            }
            this.text.append(c);
        }
        this.text.append('"');
    }

    /**
    @param significantDigits 0 (the default) for the shortest text that reads
    back as the same number, else 1 to 17 digits
    @return true when every byte was written
    */
    public static writeDocument(
        document: WrlDocument,
        target: PersistenceElement,
        significantDigits: number = 0,
    ): boolean {
        let writer: WriterWrl = new WriterWrl(target, significantDigits);
        for (let i: number = 0; i < document.getStatementCount(); i++) {
            writer.countStatementReferences(document.getStatement(i));
        }
        writer.text.append(document.getHeader());
        writer.text.append("\n");
        for (let i: number = 0; i < document.getStatementCount() && !writer.failed; i++) {
            writer.newLine();
            writer.writeStatement(document.getStatement(i));
            writer.text.append("\n");
            writer.flush(false);
        }
        writer.flush(true);
        return !writer.failed;
    }

    /**
    Text of a number as `writeDocument` writes it
    */
    public static formatNumber(value: number, significantDigits: number): string {
        let number: string = "";
        if (significantDigits > 0 && Number.isFinite(value)) {
            number = WriterWrl.formatSignificant(value, significantDigits > 17 ? 17 : significantDigits);
        } else {
            number = WriterWrl.shortestText(value);
        }
        // "10.0" . "10", "1.0E7" . "1E7": VRML reads both
        let point: number = number.indexOf(".0");
        if (point >= 0 && (point + 2 === number.length || number.charAt(point + 2) === "E")) {
            number = number.substring(0, point) + number.substring(point + 2);
        }
        return number;
    }

    /**
    "0x" and the hexadecimal digits of the value, at least `width` of them,
    as C's "0x%0*lX".
    Java port note: printf in the C++ port.
    TypeScript port note: the Java `(long)` cast and `Long.toHexString` are
    the truncation and the 64-bit two's complement of a `bigint`
    */
    private static hexadecimal(value: number, width: number): string {
        let integer: bigint = Number.isFinite(value) ? BigInt(Math.trunc(value)) : 0n;
        let digits: string = BigInt.asUintN(64, integer).toString(16).toUpperCase();
        while (digits.length < width) {
            digits = "0" + digits;
        }
        return "0x" + digits;
    }

    /**
    The value rounded to `precision` significant digits, as C's "%.*g":
    the exact binary value is rounded half to even, as glibc does.
    Java port note: printf in the C++ port; Java's "%g" differs.
    TypeScript port note: Java's `BigDecimal` is the `_WrlDecimal` below
    */
    private static formatSignificant(value: number, precision: number): string {
        let negative: boolean = value < 0.0 || (value === 0.0 && 1.0 / value < 0.0);
        let sign: string = negative ? "-" : "";
        if (value === 0.0) {
            return sign + "0";
        }
        let rounded: _WrlDecimal = _WrlDecimal.ofDouble(JavaMath.abs(value)).round(precision);
        let exponent: number = rounded.precision() - rounded.getScale() - 1;
        let text: string;
        if (exponent < precision && exponent >= -4) {
            text = WriterWrl.withoutTrailingZeros(rounded.toPlainString(precision - 1 - exponent));
        } else {
            let digits: string = rounded.getUnscaled().toString();
            while (digits.length < precision) {
                digits = digits + "0";
            }
            let mantissa: string = WriterWrl.withoutTrailingZeros(
                digits.substring(0, 1) + "." + digits.substring(1, precision),
            );
            let magnitude: number = JavaMath.abs(exponent);
            text = mantissa + (exponent < 0 ? "e-" : "e+") + (magnitude < 10 ? "0" : "") + String(magnitude);
        }
        return sign + text;
    }

    private static withoutTrailingZeros(text: string): string {
        if (text.indexOf(".") < 0) {
            return text;
        }
        let end: number = text.length;
        while (text.charAt(end - 1) === "0") {
            end--;
        }
        if (text.charAt(end - 1) === ".") {
            end--;
        }
        return text.substring(0, end);
    }

    /**
    The shortest decimal that reads back as the value, in the form of
    Java's Double.toString, as the C++ port's java::Double::toString writes
    it: the fewest significant digits (1 to 17, each count rounded half to
    even from the exact value) that read back the same.
    Java port note: the Double.toString of JDK 17 does not always give the
    shortest digits, so it is not used
    */
    private static shortestText(value: number): string {
        if (Number.isNaN(value)) {
            return "NaN";
        }
        if (!Number.isFinite(value)) {
            return value > 0 ? "Infinity" : "-Infinity";
        }
        if (value === 0.0) {
            return 1.0 / value < 0.0 ? "-0.0" : "0.0";
        }
        let exact: _WrlDecimal = _WrlDecimal.ofDouble(JavaMath.abs(value));
        let rounded: _WrlDecimal = exact;
        for (let precision: number = 1; precision <= 17; precision++) {
            rounded = exact.round(precision);
            if (rounded.toDouble() === JavaMath.abs(value)) {
                break;
            }
        }
        let exponent: number = rounded.precision() - rounded.getScale() - 1;
        let digits: string = rounded.getUnscaled().toString();
        let digitCount: number = digits.length;
        while (digitCount > 1 && digits.charAt(digitCount - 1) === "0") {
            digitCount--;
        }
        digits = digits.substring(0, digitCount);
        let out: StringBuilder = new StringBuilder(value < 0.0 ? "-" : "");
        let magnitude: number = JavaMath.abs(value);
        if (magnitude >= 1e-3 && magnitude < 1e7) {
            if (exponent >= 0) {
                for (let i: number = 0; i <= exponent; i++) {
                    out.append(i < digitCount ? digits.charAt(i) : "0");
                }
                out.append(".");
                if (exponent + 1 >= digitCount) {
                    out.append("0");
                } else {
                    out.append(digits.substring(exponent + 1));
                }
            } else {
                out.append("0.");
                for (let i: number = 0; i < -exponent - 1; i++) {
                    out.append("0");
                }
                out.append(digits);
            }
            return out.toString();
        }
        out.append(digits.charAt(0));
        out.append(".");
        out.append(digitCount > 1 ? digits.substring(1) : "0");
        out.append("E");
        out.append(String(exponent));
        return out.toString();
    }
}

/**
An exact decimal `unscaled * 10^-scale`: the part of Java's `BigDecimal`
that `WriterWrl` uses.
TypeScript port note: the base has no `java.math`; only here
*/
class _WrlDecimal {
    private readonly unscaled: bigint;
    private readonly scale: number;

    public constructor(unscaled: bigint, scale: number) {
        this.unscaled = unscaled;
        this.scale = scale;
    }

    /** The exact value of a positive finite double, as `new BigDecimal(double)` */
    public static ofDouble(value: number): _WrlDecimal {
        let view: DataView = new DataView(new ArrayBuffer(8));
        view.setFloat64(0, value);
        let bits: bigint = view.getBigUint64(0);
        let biased: number = Number((bits >> 52n) & 0x7ffn);
        let significand: bigint = bits & 0xfffffffffffffn;
        let exponent: number;
        if (biased === 0) {
            exponent = -1074;
        } else {
            significand = significand | 0x10000000000000n;
            exponent = biased - 1075;
        }
        while (exponent < 0 && significand !== 0n && (significand & 1n) === 0n) {
            significand = significand >> 1n;
            exponent++;
        }
        if (exponent >= 0) {
            return new _WrlDecimal(significand << BigInt(exponent), 0);
        }
        return new _WrlDecimal(significand * 5n ** BigInt(-exponent), -exponent);
    }

    public getUnscaled(): bigint {
        return this.unscaled;
    }

    public getScale(): number {
        return this.scale;
    }

    /** Count of digits of the unscaled value */
    public precision(): number {
        return this.unscaled.toString().length;
    }

    /**
    Rounded half to even to `digits` significant digits, as
    `round(new MathContext(digits, RoundingMode.HALF_EVEN))`
    */
    public round(digits: number): _WrlDecimal {
        let drop: number = this.precision() - digits;
        if (drop <= 0) {
            return this;
        }
        let divisor: bigint = 10n ** BigInt(drop);
        let quotient: bigint = this.unscaled / divisor;
        let twice: bigint = 2n * (this.unscaled % divisor);
        if (twice > divisor || (twice === divisor && (quotient & 1n) === 1n)) {
            quotient++;
        }
        let scale: number = this.scale - drop;
        if (quotient.toString().length > digits) {
            // 99..9 carried into 10..0: exact
            quotient = quotient / 10n;
            scale--;
        }
        return new _WrlDecimal(quotient, scale);
    }

    /**
    Plain text with `newScale` decimals, as `setScale(newScale).toPlainString()`
    when `newScale` is not below the scale (only zeros are appended)
    */
    public toPlainString(newScale: number): string {
        let digits: string = (this.unscaled * 10n ** BigInt(newScale - this.scale)).toString();
        if (newScale <= 0) {
            return digits;
        }
        while (digits.length <= newScale) {
            digits = "0" + digits;
        }
        return digits.substring(0, digits.length - newScale) + "." + digits.substring(digits.length - newScale);
    }

    /** The double nearest to the value, as `Double.parseDouble(toString())` */
    public toDouble(): number {
        return Number(this.unscaled.toString() + "e" + String(-this.scale));
    }
}
