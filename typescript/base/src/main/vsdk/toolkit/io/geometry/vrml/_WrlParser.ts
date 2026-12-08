import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { Double } from "../../../../../java/lang/Double.js";
import type { PersistenceElement } from "../../PersistenceElement.js";
import { WrlBuiltInNodeTypes } from "./WrlBuiltInNodeTypes.js";
import { WrlDiagnostic } from "./WrlDiagnostic.js";
import { WrlDiagnosticSeverity } from "./WrlDiagnostic.js";
import { WrlDocument } from "./WrlDocument.js";
import { WrlFieldAccess } from "./WrlFieldDeclaration.js";
import { WrlFieldDeclaration } from "./WrlFieldDeclaration.js";
import { WrlFieldType } from "./WrlFieldType.js";
import { WrlFieldTypeId } from "./WrlFieldTypeId.js";
import { WrlFieldValue } from "./WrlFieldValue.js";
import { WrlNode } from "./WrlNode.js";
import { WrlNodeField } from "./WrlNodeField.js";
import { WrlNodeType } from "./WrlNodeType.js";
import { WrlPrototype } from "./WrlPrototype.js";
import { WrlRoute } from "./WrlRoute.js";
import { WrlStatement } from "./WrlStatement.js";
import { WrlStatementKind } from "./WrlStatement.js";
import { _WrlScope } from "./_WrlScope.js";
import type { _WrlToken } from "./_WrlToken.js";
import { _WrlTokenKind } from "./_WrlTokenKind.js";
import { _WrlTokenizer } from "./_WrlTokenizer.js";

//= _WrlScope ================================================================
//= Helpers ===================================================================
//= _WrlParser ================================================================
//= Statements ================================================================
//= Values ====================================================================

/**
Recursive descent parser of the VRML 97 grammar (Annex A), directed by the
declared types of the fields. Problems become diagnostics: unknown nodes and
fields, undefined names and wrong IS or ROUTE types are reported and
skipped; malformed values and structure stop the parse.
*/
export class _WrlParser {
    private tokenizer: _WrlTokenizer;

    private diagnostics: ArrayList<WrlDiagnostic>;

    private failed: boolean;

    private nodes: ArrayList<WrlNode>;

    private prototypes: ArrayList<WrlPrototype>;

    private routes: ArrayList<WrlRoute>;

    private scopes: ArrayList<_WrlScope>;

    private report(severity: WrlDiagnosticSeverity, line: number, message: string): void {
        if (this.diagnostics !== null) {
            this.diagnostics.add(new WrlDiagnostic(severity, line, message));
        }
    }

    private fail(line: number, message: string): void {
        if (!this.failed) {
            this.report(WrlDiagnosticSeverity.WRL_ERROR, line, message);
        }
        this.failed = true;
    }

    private failAt(token: _WrlToken, expected: string): void {
        if (token.getKind() === _WrlTokenKind.WRL_TOKEN_ERROR) {
            this.fail(token.getLine(), token.getText());
        } else {
            this.fail(token.getLine(), expected + ", found " + _WrlParser.describe(token));
        }
    }

    private expect(symbol: string, context: string): boolean {
        let token: _WrlToken = this.tokenizer.next();
        if (token.is(symbol)) {
            return true;
        }
        this.failAt(token, String('"') + symbol + '" expected ' + context);
        return false;
    }

    private expectWord(word: string[], what: string): boolean {
        let token: _WrlToken = this.tokenizer.next();
        if (token.getKind() === _WrlTokenKind.WRL_TOKEN_WORD) {
            word[0] = token.getText();
            return true;
        }
        this.failAt(token, String(what) + " expected");
        return false;
    }

    private findType(name: string): WrlNodeType | null {
        for (let i: number = this.scopes.size() - 1; i >= 0; i--) {
            let type: WrlNodeType | null = this.scopes.get(i).findType(name);
            if (type !== null) {
                return type;
            }
        }
        return WrlBuiltInNodeTypes.find(name);
    }

    private currentScope(): _WrlScope {
        return this.scopes.get(this.scopes.size() - 1);
    }

    private parseStatements(statements: ArrayList<WrlStatement>, inProtoBody: boolean): void {
        while (!this.failed) {
            let token: _WrlToken = this.tokenizer.peek();
            if (token.getKind() === _WrlTokenKind.WRL_TOKEN_END) {
                if (inProtoBody) {
                    this.fail(token.getLine(), String("end of file inside a PROTO body"));
                }
                return;
            }
            if (token.is("}")) {
                if (!inProtoBody) {
                    this.fail(token.getLine(), String('unexpected "}"'));
                }
                return;
            }
            this.parseStatement(statements);
        }
    }

    private parseStatement(statements: ArrayList<WrlStatement>): void {
        let token: _WrlToken = this.tokenizer.peek();
        if (token.is("PROTO")) {
            this.tokenizer.next();
            this.parseProto(token.getLine(), statements);
        } else if (token.is("EXTERNPROTO")) {
            this.tokenizer.next();
            this.parseExternProto(token.getLine(), statements);
        } else if (token.is("ROUTE")) {
            this.tokenizer.next();
            this.parseRoute(token.getLine(), statements);
        } else {
            let node: (WrlNode | null)[] = [null];
            if (this.parseNodeStatement(node) && node[0] !== null) {
                statements.add(WrlStatement.ofNode(node[0]!));
            }
        }
    }

    /**
    `node`, `DEF name node` or `USE name`. *node is nullptr (and true is
    returned) for a node that was reported and skipped
    */
    private parseNodeStatement(node: (WrlNode | null)[]): boolean {
        node[0] = null;
        let token: _WrlToken = this.tokenizer.next();
        if (token.is("DEF")) {
            let name: string[] = [""];
            if (!this.expectWord(name, "a name after DEF")) {
                return false;
            }
            let typeToken: _WrlToken = this.tokenizer.next();
            if (!this.parseNode(name[0]!, typeToken, node)) {
                return false;
            }
            if (node[0] !== null) {
                this.currentScope().define(name[0]!, node[0]!);
            }
            return true;
        }
        if (token.is("USE")) {
            let name: string[] = [""];
            if (!this.expectWord(name, "a name after USE")) {
                return false;
            }
            node[0] = this.currentScope().findName(name[0]!);
            if (node[0] === null) {
                this.report(
                    WrlDiagnosticSeverity.WRL_ERROR,
                    token.getLine(),
                    String("USE of the undefined name ") + name[0],
                );
            }
            return true;
        }
        return this.parseNode("", token, node);
    }

    private parseNode(defName: string, typeToken: _WrlToken, node: (WrlNode | null)[]): boolean {
        node[0] = null;
        if (typeToken.getKind() !== _WrlTokenKind.WRL_TOKEN_WORD || typeToken.is("NULL") || typeToken.is("IS")) {
            this.failAt(typeToken, String("a node expected"));
            return false;
        }
        let type: WrlNodeType | null = this.findType(typeToken.getText());
        if (!this.expect("{", "after the node type")) {
            return false;
        }
        if (type === null) {
            this.report(
                WrlDiagnosticSeverity.WRL_ERROR,
                typeToken.getLine(),
                String("unknown node type ") + typeToken.getText(),
            );
            this.skipBlock("{", "}");
            return !this.failed;
        }

        let fields: ArrayList<WrlNodeField> = new ArrayList<WrlNodeField>();
        let interfaceDeclarations: ArrayList<WrlFieldDeclaration> = new ArrayList<WrlFieldDeclaration>();
        let statements: ArrayList<WrlStatement> = new ArrayList<WrlStatement>();
        while (!this.failed) {
            let token: _WrlToken = this.tokenizer.peek();
            if (token.is("}")) {
                this.tokenizer.next();
                break;
            }
            if (token.getKind() === _WrlTokenKind.WRL_TOKEN_END) {
                this.fail(token.getLine(), String("end of file inside the node ") + type.getName());
                break;
            }
            this.parseNodeBodyElement(type, fields, interfaceDeclarations, statements);
        }
        if (this.failed) {
            return false;
        }
        let created: WrlNode = new WrlNode(
            type,
            defName,
            fields,
            interfaceDeclarations,
            statements,
            typeToken.getLine(),
        );
        this.nodes.add(created);
        node[0] = created;
        return true;
    }

    private parseNodeBodyElement(
        type: WrlNodeType,
        fields: ArrayList<WrlNodeField>,
        interfaceDeclarations: ArrayList<WrlFieldDeclaration>,
        statements: ArrayList<WrlStatement>,
    ): void {
        let token: _WrlToken = this.tokenizer.next();
        if (token.getKind() !== _WrlTokenKind.WRL_TOKEN_WORD) {
            this.failAt(token, String("a field of ") + type.getName() + " expected");
            return;
        }
        if (token.is("PROTO")) {
            this.parseProto(token.getLine(), statements);
            return;
        }
        if (token.is("EXTERNPROTO")) {
            this.parseExternProto(token.getLine(), statements);
            return;
        }
        if (token.is("ROUTE")) {
            this.parseRoute(token.getLine(), statements);
            return;
        }
        let access: (WrlFieldAccess | null)[] = [null];
        if (type.isScript() && _WrlParser.accessFromName(token.getText(), access)) {
            this.parseDeclaration(token, interfaceDeclarations, true, true, false);
            return;
        }

        let name: string = token.getText();
        let declaration: WrlFieldDeclaration | null = type.findDeclaration(name);
        if (declaration === null) {
            declaration = WrlNodeType.findIn(interfaceDeclarations, name);
        }
        if (this.tokenizer.peek().is("IS")) {
            this.tokenizer.next();
            let target: string[] = [""];
            if (!this.expectWord(target, "an interface name after IS")) {
                return;
            }
            if (declaration === null) {
                declaration = type.findEventIn(name);
            }
            if (declaration === null) {
                declaration = type.findEventOut(name);
            }
            if (declaration === null) {
                this.report(
                    WrlDiagnosticSeverity.WRL_ERROR,
                    token.getLine(),
                    type.getName() + " has no field or event " + name,
                );
            } else if (this.checkIsTarget(declaration, name, token.getLine(), target[0]!)) {
                fields.add(new WrlNodeField(name, target[0]!));
            }
            return;
        }
        if (declaration === null) {
            this.report(WrlDiagnosticSeverity.WRL_ERROR, token.getLine(), type.getName() + " has no field " + name);
            this.skipValue();
            return;
        }
        if (!declaration.holdsValue()) {
            this.fail(
                token.getLine(),
                String(WrlFieldDeclaration.getAccessName(declaration.getAccess())) +
                    " " +
                    name +
                    " of " +
                    type.getName() +
                    " can not have a value",
            );
            return;
        }
        let value: WrlFieldValue[] = [new WrlFieldValue()];
        if (!this.parseValue(declaration.getType(), value)) {
            return;
        }
        for (let i: number = 0; i < fields.size(); i++) {
            if (fields.get(i).getName() === name) {
                this.report(
                    WrlDiagnosticSeverity.WRL_WARNING,
                    token.getLine(),
                    String("field ") + name + " is written twice; the last value is used",
                );
                break;
            }
        }
        fields.add(new WrlNodeField(name, value[0]!));
    }

    /**
    One interface declaration, its access keyword already read: `field type
    name value`, `eventIn type name`, and in a Script inside a PROTO body
    `... IS name`
    */
    private parseDeclaration(
        accessToken: _WrlToken,
        declarations: ArrayList<WrlFieldDeclaration>,
        withValues: boolean,
        mayMap: boolean,
        exposedAllowed: boolean,
    ): boolean {
        let accessOut: (WrlFieldAccess | null)[] = [null];
        if (
            accessToken.getKind() !== _WrlTokenKind.WRL_TOKEN_WORD ||
            !_WrlParser.accessFromName(accessToken.getText(), accessOut)
        ) {
            this.failAt(accessToken, String("field, exposedField, eventIn or eventOut expected"));
            return false;
        }
        let access: WrlFieldAccess = accessOut[0]!;
        if (access === WrlFieldAccess.WRL_EXPOSED_FIELD && !exposedAllowed) {
            this.report(
                WrlDiagnosticSeverity.WRL_ERROR,
                accessToken.getLine(),
                String("a Script can not declare an exposedField"),
            );
        }
        let typeName: string[] = [""];
        let name: string[] = [""];
        if (!this.expectWord(typeName, "a field type")) {
            return false;
        }
        let type: WrlFieldTypeId = WrlFieldType.fromName(typeName[0]!);
        if (type === WrlFieldTypeId.WRL_UNKNOWN_FIELD_TYPE) {
            this.fail(accessToken.getLine(), String("unknown field type ") + typeName[0]);
            return false;
        }
        if (!this.expectWord(name, "a field name")) {
            return false;
        }
        if (WrlNodeType.findIn(declarations, name[0]!) !== null) {
            this.report(
                WrlDiagnosticSeverity.WRL_ERROR,
                accessToken.getLine(),
                String("the interface declares ") + name[0] + " twice",
            );
        }
        if (mayMap && this.tokenizer.peek().is("IS")) {
            this.tokenizer.next();
            let target: string[] = [""];
            if (!this.expectWord(target, "an interface name after IS")) {
                return false;
            }
            let inner: WrlFieldDeclaration = new WrlFieldDeclaration(
                access,
                type,
                name[0]!,
                false,
                new WrlFieldValue(),
                "",
            );
            if (this.checkIsTarget(inner, name[0]!, accessToken.getLine(), target[0]!)) {
                declarations.add(
                    new WrlFieldDeclaration(access, type, name[0]!, false, new WrlFieldValue(), target[0]!),
                );
            }
            return !this.failed;
        }
        let value: WrlFieldValue[] = [new WrlFieldValue()];
        let hasValue: boolean = false;
        if (withValues && (access === WrlFieldAccess.WRL_FIELD || access === WrlFieldAccess.WRL_EXPOSED_FIELD)) {
            if (!this.parseValue(type, value)) {
                return false;
            }
            hasValue = true;
        }
        declarations.add(new WrlFieldDeclaration(access, type, name[0]!, hasValue, value[0]!, ""));
        return true;
    }

    /**
    VRML 97, 4.8.3: the interface declares the target, with the same type and a compatible access
    */
    private checkIsTarget(inner: WrlFieldDeclaration, innerName: string, line: number, target: string): boolean {
        let interfaceDeclarations: ArrayList<WrlFieldDeclaration> | null =
            this.currentScope().getInterfaceDeclarations();
        if (interfaceDeclarations === null) {
            this.report(WrlDiagnosticSeverity.WRL_ERROR, line, String("IS outside a PROTO body"));
            return false;
        }
        let outer: WrlFieldDeclaration | null = WrlNodeType.findIn(interfaceDeclarations, target);
        if (outer === null) {
            this.report(
                WrlDiagnosticSeverity.WRL_ERROR,
                line,
                String("IS refers to ") + target + ", which the PROTO interface does not declare",
            );
            return false;
        }
        if (outer.getType() !== inner.getType()) {
            this.report(
                WrlDiagnosticSeverity.WRL_ERROR,
                line,
                String("IS maps ") +
                    WrlFieldType.getName(inner.getType()) +
                    " " +
                    innerName +
                    " to the " +
                    WrlFieldType.getName(outer.getType()) +
                    " " +
                    WrlFieldDeclaration.getAccessName(outer.getAccess()) +
                    " " +
                    target,
            );
            return false;
        }
        if (!_WrlParser.isMappable(inner.getAccess(), outer.getAccess())) {
            this.report(
                WrlDiagnosticSeverity.WRL_ERROR,
                line,
                String("IS can not map the ") +
                    WrlFieldDeclaration.getAccessName(inner.getAccess()) +
                    " " +
                    innerName +
                    " to the " +
                    WrlFieldDeclaration.getAccessName(outer.getAccess()) +
                    " " +
                    target,
            );
            return false;
        }
        return true;
    }

    private parseProto(line: number, statements: ArrayList<WrlStatement>): void {
        let name: string[] = [""];
        if (!this.expectWord(name, "a PROTO name") || !this.expect("[", "after the PROTO name")) {
            return;
        }
        let declarations: ArrayList<WrlFieldDeclaration> = new ArrayList<WrlFieldDeclaration>();
        while (!this.failed && !this.tokenizer.peek().is("]")) {
            let access: _WrlToken = this.tokenizer.next();
            this.parseDeclaration(access, declarations, true, false, true);
        }
        if (
            this.failed ||
            !this.expect("]", "at the end of the PROTO interface") ||
            !this.expect("{", "at the start of the PROTO body")
        ) {
            return;
        }
        let scope: _WrlScope = new _WrlScope(declarations);
        this.scopes.add(scope);
        let body: ArrayList<WrlStatement> = new ArrayList<WrlStatement>();
        this.parseStatements(body, true);
        this.scopes.remove(this.scopes.size() - 1);
        if (this.failed || !this.expect("}", "at the end of the PROTO body")) {
            return;
        }
        let hasNode: boolean = false;
        for (let i: number = 0; i < body.size(); i++) {
            if (body.get(i).getKind() === WrlStatementKind.WRL_NODE_STATEMENT) {
                hasNode = true;
            }
        }
        if (!hasNode) {
            this.report(
                WrlDiagnosticSeverity.WRL_ERROR,
                line,
                String("the PROTO ") + name[0] + " has no node in its body",
            );
        }
        let prototype: WrlPrototype = new WrlPrototype(name[0]!, declarations, body, line);
        this.prototypes.add(prototype);
        this.currentScope().declareType(prototype.getNodeType());
        statements.add(WrlStatement.ofPrototype(prototype));
    }

    private parseExternProto(line: number, statements: ArrayList<WrlStatement>): void {
        let name: string[] = [""];
        if (!this.expectWord(name, "an EXTERNPROTO name") || !this.expect("[", "after the EXTERNPROTO name")) {
            return;
        }
        let declarations: ArrayList<WrlFieldDeclaration> = new ArrayList<WrlFieldDeclaration>();
        while (!this.failed && !this.tokenizer.peek().is("]")) {
            let access: _WrlToken = this.tokenizer.next();
            this.parseDeclaration(access, declarations, false, false, true);
        }
        if (this.failed || !this.expect("]", "at the end of the EXTERNPROTO interface")) {
            return;
        }
        let urls: WrlFieldValue[] = [new WrlFieldValue()];
        if (!this.parseValue(WrlFieldTypeId.WRL_MFSTRING, urls)) {
            return;
        }
        let urlList: ArrayList<string> = new ArrayList<string>();
        for (let i: number = 0; i < urls[0]!.getStringCount(); i++) {
            urlList.add(urls[0]!.getString(i));
        }
        let prototype: WrlPrototype = WrlPrototype.ofExternal(name[0]!, declarations, urlList, line);
        this.prototypes.add(prototype);
        this.currentScope().declareType(prototype.getNodeType());
        statements.add(WrlStatement.ofPrototype(prototype));
    }

    private parseRoute(line: number, statements: ArrayList<WrlStatement>): void {
        let fromName: string[] = [""];
        let fromEvent: string[] = [""];
        let toName: string[] = [""];
        let toEvent: string[] = [""];
        if (
            !this.expectWord(fromName, "a node name after ROUTE") ||
            !this.expect(".", "after the node name") ||
            !this.expectWord(fromEvent, "an eventOut name") ||
            !this.expect("TO", "in the ROUTE") ||
            !this.expectWord(toName, "a node name after TO") ||
            !this.expect(".", "after the node name") ||
            !this.expectWord(toEvent, "an eventIn name")
        ) {
            return;
        }
        let from: WrlNode | null = this.currentScope().findName(fromName[0]!);
        let to: WrlNode | null = this.currentScope().findName(toName[0]!);
        if (from === null) {
            this.report(WrlDiagnosticSeverity.WRL_ERROR, line, String("ROUTE from the undefined node ") + fromName[0]);
        }
        if (to === null) {
            this.report(WrlDiagnosticSeverity.WRL_ERROR, line, String("ROUTE to the undefined node ") + toName[0]);
        }
        if (from === null || to === null) {
            return;
        }
        let out: WrlFieldDeclaration | null = from.findEventOut(fromEvent[0]!);
        let inValue: WrlFieldDeclaration | null = to.findEventIn(toEvent[0]!);
        if (out === null) {
            this.report(
                WrlDiagnosticSeverity.WRL_ERROR,
                line,
                String("ROUTE from ") +
                    fromName[0] +
                    "." +
                    fromEvent[0] +
                    ", which is not an eventOut of " +
                    from.getTypeName(),
            );
        }
        if (inValue === null) {
            this.report(
                WrlDiagnosticSeverity.WRL_ERROR,
                line,
                String("ROUTE to ") + toName[0] + "." + toEvent[0] + ", which is not an eventIn of " + to.getTypeName(),
            );
        }
        if (out === null || inValue === null) {
            return;
        }
        if (out.getType() !== inValue.getType()) {
            this.report(
                WrlDiagnosticSeverity.WRL_ERROR,
                line,
                String("ROUTE from ") +
                    WrlFieldType.getName(out.getType()) +
                    " to " +
                    WrlFieldType.getName(inValue.getType()),
            );
            return;
        }
        let route: WrlRoute = new WrlRoute(from, fromEvent[0]!, to, toEvent[0]!, line);
        this.routes.add(route);
        statements.add(WrlStatement.ofRoute(route));
    }

    private parseValue(type: WrlFieldTypeId, value: WrlFieldValue[]): boolean {
        let numbers: ArrayList<number> = new ArrayList<number>();
        let strings: ArrayList<string> = new ArrayList<string>();
        let nodeList: ArrayList<WrlNode> = new ArrayList<WrlNode>();
        if (WrlFieldType.isMultiple(type)) {
            let single: WrlFieldTypeId = WrlFieldType.getSingleType(type);
            if (this.tokenizer.peek().is("[")) {
                this.tokenizer.next();
                while (!this.failed && !this.tokenizer.peek().is("]")) {
                    if (this.tokenizer.peek().getKind() === _WrlTokenKind.WRL_TOKEN_END) {
                        this.fail(this.tokenizer.peek().getLine(), String("end of file inside a list of values"));
                        return false;
                    }
                    if (!this.parseSingle(single, numbers, strings, nodeList, true)) {
                        return false;
                    }
                }
                if (this.failed) {
                    return false;
                }
                this.tokenizer.next();
            } else if (!this.parseSingle(single, numbers, strings, nodeList, false)) {
                return false;
            }
        } else if (!this.parseSingle(type, numbers, strings, nodeList, false)) {
            return false;
        }
        value[0] = new WrlFieldValue(type, numbers, strings, nodeList);
        return !this.failed;
    }

    private parseSingle(
        single: WrlFieldTypeId,
        numbers: ArrayList<number>,
        strings: ArrayList<string>,
        nodeList: ArrayList<WrlNode>,
        inList: boolean,
    ): boolean {
        let typeName: string = WrlFieldType.getName(single);
        let number: Float64Array = new Float64Array([0.0]);
        switch (single) {
            case WrlFieldTypeId.WRL_SFBOOL: {
                let token: _WrlToken = this.tokenizer.next();
                if (token.is("TRUE") || token.is("FALSE")) {
                    numbers.add(token.is("TRUE") ? 1.0 : 0.0);
                    return true;
                }
                this.failAt(token, String("SFBool value expected (TRUE or FALSE)"));
                return false;
            }
            case WrlFieldTypeId.WRL_SFSTRING: {
                let token: _WrlToken = this.tokenizer.next();
                if (token.getKind() === _WrlTokenKind.WRL_TOKEN_STRING) {
                    strings.add(token.getText());
                    return true;
                }
                this.failAt(token, String("SFString value expected"));
                return false;
            }
            case WrlFieldTypeId.WRL_SFNODE: {
                if (this.tokenizer.peek().is("NULL")) {
                    let token: _WrlToken = this.tokenizer.next();
                    if (inList) {
                        this.report(
                            WrlDiagnosticSeverity.WRL_WARNING,
                            token.getLine(),
                            String("NULL in a list of nodes is ignored"),
                        );
                    }
                    return true;
                }
                let node: (WrlNode | null)[] = [null];
                if (!this.parseNodeStatement(node)) {
                    return false;
                }
                if (node[0] !== null) {
                    nodeList.add(node[0]!);
                }
                return true;
            }
            case WrlFieldTypeId.WRL_SFIMAGE: {
                let size: Float64Array = new Float64Array(3);
                let line: number = this.tokenizer.peek().getLine();
                for (let i: number = 0; i < 3; i++) {
                    if (!this.parseNumber(true, typeName, number)) {
                        return false;
                    }
                    size[i] = number[0]!;
                    numbers.add(size[i]!);
                }
                if (size[0]! < 0 || size[1]! < 0 || size[2]! < 0 || size[2]! > 4) {
                    this.fail(line, String("SFImage needs a width, a height and 0 to 4 components"));
                    return false;
                }
                let pixels: number = Math.trunc(size[0]!) * Math.trunc(size[1]!);
                for (let i: number = 0; i < pixels; i++) {
                    if (this.tokenizer.peek().getKind() !== _WrlTokenKind.WRL_TOKEN_NUMBER) {
                        this.fail(
                            line,
                            String("SFImage of ") +
                                String(Math.trunc(size[0]!)) +
                                " x " +
                                String(Math.trunc(size[1]!)) +
                                " pixels has " +
                                String(i) +
                                " pixel values",
                        );
                        return false;
                    }
                    if (!this.parseNumber(true, typeName, number)) {
                        return false;
                    }
                    numbers.add(number[0]!);
                }
                return true;
            }
            case WrlFieldTypeId.WRL_SFINT32:
                if (!this.parseNumber(true, typeName, number)) {
                    return false;
                }
                numbers.add(number[0]!);
                return true;
            default:
                for (let i: number = 0; i < WrlFieldType.getComponents(single); i++) {
                    if (!this.parseNumber(false, typeName, number)) {
                        return false;
                    }
                    numbers.add(number[0]!);
                }
                return true;
        }
    }

    private parseNumber(integer: boolean, typeName: string, value: Float64Array): boolean {
        let token: _WrlToken = this.tokenizer.next();
        if (
            token.getKind() === _WrlTokenKind.WRL_TOKEN_NUMBER &&
            _WrlParser.convertNumber(token.getText(), integer, value)
        ) {
            return true;
        }
        this.failAt(token, String(typeName) + " value expected");
        return false;
    }

    /**
    Skips the value of an unknown field: a list, a node, or a run of atoms
    */
    private skipValue(): void {
        let token: _WrlToken = this.tokenizer.peek();
        if (token.is("[")) {
            this.tokenizer.next();
            this.skipBlock("[", "]");
            return;
        }
        if (token.getKind() === _WrlTokenKind.WRL_TOKEN_WORD) {
            this.tokenizer.next();
            if (token.is("TRUE") || token.is("FALSE") || token.is("NULL")) {
                return;
            }
            if (token.is("USE")) {
                this.tokenizer.next();
                return;
            }
            if (token.is("DEF")) {
                this.tokenizer.next();
                this.tokenizer.next();
            }
            if (this.tokenizer.peek().is("{")) {
                this.tokenizer.next();
                this.skipBlock("{", "}");
            }
            return;
        }
        while (
            this.tokenizer.peek().getKind() === _WrlTokenKind.WRL_TOKEN_NUMBER ||
            this.tokenizer.peek().getKind() === _WrlTokenKind.WRL_TOKEN_STRING
        ) {
            this.tokenizer.next();
        }
    }

    /**
    Skips up to the close that matches an open already read
    */
    private skipBlock(open: string, close: string): void {
        let depth: number = 1;
        while (depth > 0 && !this.failed) {
            let token: _WrlToken = this.tokenizer.next();
            if (token.getKind() === _WrlTokenKind.WRL_TOKEN_END) {
                this.fail(token.getLine(), String('end of file inside a skipped "') + open + '" block');
            } else if (token.getKind() === _WrlTokenKind.WRL_TOKEN_ERROR) {
                this.fail(token.getLine(), token.getText());
            } else if (token.is(open)) {
                depth++;
            } else if (token.is(close)) {
                depth--;
            }
        }
    }

    private deleteOwned(): void {
        for (let i: number = 0; i < this.routes.size(); i++) {
            // C++ port note: there the element is deleted here
        }
        for (let i: number = 0; i < this.nodes.size(); i++) {
            // C++ port note: there the element is deleted here
        }
        for (let i: number = 0; i < this.prototypes.size(); i++) {
            // C++ port note: there the element is deleted here
        }
        this.routes.clear();
        this.nodes.clear();
        this.prototypes.clear();
    }

    public constructor(source: PersistenceElement, inDiagnostics: ArrayList<WrlDiagnostic>) {
        this.tokenizer = new _WrlTokenizer(source);
        this.diagnostics = inDiagnostics;
        this.failed = false;
        this.nodes = new ArrayList<WrlNode>();
        this.prototypes = new ArrayList<WrlPrototype>();
        this.routes = new ArrayList<WrlRoute>();
        this.scopes = new ArrayList<_WrlScope>();
    }

    /**
    A whole file; nullptr when an error stopped the parse
    */
    public parseDocument(): WrlDocument | null {
        let header: string = this.tokenizer.readFirstLine();
        if (!header.startsWith(WrlDocument.getDefaultHeader())) {
            if (header.startsWith("#VRML")) {
                this.fail(
                    1,
                    String("unsupported header ") +
                        _WrlParser.quoted(header) +
                        ": only VRML 97 (#VRML V2.0 utf8) is read",
                );
            } else {
                this.fail(1, String("missing #VRML V2.0 utf8 header"));
            }
            return null;
        }
        this.scopes.add(new _WrlScope(null));
        let statements: ArrayList<WrlStatement> = new ArrayList<WrlStatement>();
        this.parseStatements(statements, false);
        if (this.tokenizer.hasReadFailed()) {
            this.fail(0, String("the data could not be read"));
        }
        if (this.failed) {
            this.deleteOwned();
            return null;
        }
        let document: WrlDocument = new WrlDocument(header, statements, this.nodes, this.prototypes, this.routes);
        this.nodes.clear();
        this.prototypes.clear();
        this.routes.clear();
        return document;
    }

    /**
    A list of node interfaces, `Name [ declarations ]`, as the built-in
    table writes them. The types are new and belong to the caller.
    */
    public parseInterfaceTable(types: ArrayList<WrlNodeType>): boolean {
        this.scopes.add(new _WrlScope(null));
        while (!this.failed && this.tokenizer.peek().getKind() !== _WrlTokenKind.WRL_TOKEN_END) {
            let name: string[] = [""];
            if (!this.expectWord(name, "a node type name") || !this.expect("[", "after the node type name")) {
                break;
            }
            let declarations: ArrayList<WrlFieldDeclaration> = new ArrayList<WrlFieldDeclaration>();
            while (!this.failed && !this.tokenizer.peek().is("]")) {
                let access: _WrlToken = this.tokenizer.next();
                this.parseDeclaration(access, declarations, true, false, true);
            }
            if (!this.failed && this.expect("]", "at the end of the interface")) {
                types.add(new WrlNodeType(name[0]!, declarations, null, name[0]! === "Script"));
            }
        }
        this.deleteOwned();
        return !this.failed;
    }

    /**
    Text of a number as VRML writes it (Annex A.4): float, or int32 when `integer`
    */
    public static convertNumber(text: string, integer: boolean, value: Float64Array): boolean {
        let s: string = text;
        let n: number = s.length;
        let i: number = 0;
        let negative: boolean = false;
        if (i < n && (s.charAt(i) === "+" || s.charAt(i) === "-")) {
            negative = s.charAt(i) === "-";
            i++;
        }
        if (integer) {
            let accumulated: number = 0.0;
            let digits: number = 0;
            if (i + 1 < n && s.charAt(i) === "0" && (s.charAt(i + 1) === "x" || s.charAt(i + 1) === "X")) {
                for (i += 2; i < n && _WrlParser.hexDigit(s.charAt(i)) >= 0; i++, digits++) {
                    accumulated = accumulated * 16.0 + _WrlParser.hexDigit(s.charAt(i));
                }
            } else {
                for (; i < n && _WrlParser.isDigit(s.charAt(i)); i++, digits++) {
                    accumulated = accumulated * 10.0 + (s.charCodeAt(i) - 0x30);
                }
            }
            if (digits === 0 || i !== n) {
                return false;
            }
            value[0] = negative ? -accumulated : accumulated;
            return true;
        }
        let digits: number = 0;
        for (; i < n && _WrlParser.isDigit(s.charAt(i)); i++) {
            digits++;
        }
        if (i < n && s.charAt(i) === ".") {
            for (i++; i < n && _WrlParser.isDigit(s.charAt(i)); i++) {
                digits++;
            }
        }
        if (digits === 0) {
            return false;
        }
        if (i < n && (s.charAt(i) === "e" || s.charAt(i) === "E")) {
            i++;
            if (i < n && (s.charAt(i) === "+" || s.charAt(i) === "-")) {
                i++;
            }
            let exponentDigits: number = 0;
            for (; i < n && _WrlParser.isDigit(s.charAt(i)); i++) {
                exponentDigits++;
            }
            if (exponentDigits === 0) {
                return false;
            }
        }
        if (i !== n) {
            return false;
        }
        // The text is checked above: Double.parseDouble reads all of it, and
        // rounds correctly as strtod does
        value[0] = Double.parseDouble(s);
        return true;
    }

    private static quoted(text: string): string {
        return String('"') + text + '"';
    }

    /**
    What a token is, for messages
    */
    private static describe(token: _WrlToken): string {
        switch (token.getKind()) {
            case _WrlTokenKind.WRL_TOKEN_END:
                return String("the end of the file");
            case _WrlTokenKind.WRL_TOKEN_STRING:
                return String("the string ") + _WrlParser.quoted(token.getText());
            default:
                return _WrlParser.quoted(token.getText());
        }
    }

    /**
    VRML 97, 4.8.3: which inner access an interface access may be IS-mapped to
    */
    private static isMappable(inner: WrlFieldAccess, outer: WrlFieldAccess): boolean {
        if (outer === WrlFieldAccess.WRL_EXPOSED_FIELD) {
            return inner === WrlFieldAccess.WRL_EXPOSED_FIELD;
        }
        if (inner === WrlFieldAccess.WRL_EXPOSED_FIELD) {
            return true;
        }
        return inner === outer;
    }

    private static accessFromName(name: string, access: (WrlFieldAccess | null)[]): boolean {
        for (let i: number = WrlFieldAccess.WRL_FIELD; i <= WrlFieldAccess.WRL_EVENT_OUT; i++) {
            let candidate: WrlFieldAccess = i as WrlFieldAccess;
            if (name === WrlFieldDeclaration.getAccessName(candidate)) {
                access[0] = candidate;
                return true;
            }
        }
        return false;
    }

    private static isDigit(c: string): boolean {
        return c >= "0" && c <= "9";
    }

    private static hexDigit(c: string): number {
        if (c >= "0" && c <= "9") {
            return c.charCodeAt(0) - 0x30;
        }
        if (c >= "a" && c <= "f") {
            return c.charCodeAt(0) - 0x61 + 10;
        }
        if (c >= "A" && c <= "F") {
            return c.charCodeAt(0) - 0x41 + 10;
        }
        return -1;
    }
}
