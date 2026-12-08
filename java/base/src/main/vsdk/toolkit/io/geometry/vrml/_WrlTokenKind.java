package vsdk.toolkit.io.geometry.vrml;

/**
Kinds of the tokens of `_WrlTokenizer`.
*/
public enum _WrlTokenKind {
    /// An Id or a keyword
    WRL_TOKEN_WORD,
    /// The text of something that starts like a number; checked by the parser
    WRL_TOKEN_NUMBER,
    /// A quoted string, without its quotes and escapes
    WRL_TOKEN_STRING,
    /// One of { } [ ] .
    WRL_TOKEN_SYMBOL,
    WRL_TOKEN_END,
    /// A byte that can not start a token, or a string without its end
    WRL_TOKEN_ERROR
}
