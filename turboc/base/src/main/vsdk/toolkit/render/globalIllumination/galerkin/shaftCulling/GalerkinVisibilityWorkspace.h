#ifndef __GALERKIN_VISIBILITY_WSPACE__
#define __GALERKIN_VISIBILITY_WSPACE__

/**
Per-thread scratch of a GalerkinVisibilityQuery. Its content is known only
to the query that created it (GalerkinVisibilityQuery::newWorkspace()); the
solver only owns it and passes it back on every query.

Workspace: mutable, owned by one thread at a time.
*/
class GalerkinVisibilityWorkspace {
  private:
    // Not copyable: declared, not defined
    GalerkinVisibilityWorkspace(const GalerkinVisibilityWorkspace &);
    GalerkinVisibilityWorkspace &operator=(const GalerkinVisibilityWorkspace &);

  protected:
    GalerkinVisibilityWorkspace();

  public:
    virtual ~GalerkinVisibilityWorkspace();
};

#endif
