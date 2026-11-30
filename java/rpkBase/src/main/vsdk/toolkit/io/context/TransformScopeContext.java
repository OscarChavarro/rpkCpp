package vsdk.toolkit.io.context;

/**
The stack of open "xf" transforms: transformContext is the innermost one,
each context owns its arguments and its array, and prev links the
enclosing ones.
*/
public class TransformScopeContext {
    public TransformStackContext transformContext;

    public TransformScopeContext() {
        transformContext = null;
    }

    /**
    Cumulative argument count of a context and the enclosing ones
    */
    public int argumentCountFor(TransformStackContext context) {
        return context == null ? 0 : context.xac;
    }

    public void freeTransformContext(TransformStackContext context) {
        if (context == null) {
            return;
        }
        if (context.transformationArray != null) {
            context.transformationArray = null;
        }
    }
}
