package vsdk.toolkit.io.geometry.vrml;


public class _WrlToken {
    private _WrlTokenKind kind;

    private String text;

    private int line;

    public _WrlToken()
    {
        this.kind = _WrlTokenKind.WRL_TOKEN_END;
        this.text = new String();
        this.line = 0;
        
    }

    public _WrlToken(_WrlTokenKind inKind, String inText, int inLine)
    {
        this.kind = inKind;
        this.text = inText;
        this.line = inLine;
        
    }

    public _WrlTokenKind getKind()
    {
        return kind;
    }

    public String getText()
    {
        return text;
    }

    public int getLine()
    {
        return line;
    }

    /**
    A word or a symbol with exactly that text (never a string)
    */
    public boolean is(String wordOrSymbol)
    {
        return (kind == _WrlTokenKind.WRL_TOKEN_WORD || kind == _WrlTokenKind.WRL_TOKEN_SYMBOL) && text.equals(wordOrSymbol);
    }
}
