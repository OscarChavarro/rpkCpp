#include <cstdio>
#include <cstdlib>
#include <dlfcn.h>

// Optional Linux-only measurement shim, loaded only by dm13Run.sh.
// It observes the solver's own timer and does not change the rendered image.
extern "C" void _ZN20ParallelJacobiSolver14buildLocalPassEv(void *solver) {
    typedef void (*Call)(void *);
    typedef double (*Seconds)(const void *);
    typedef long long (*Count)(const void *);
    Call next = reinterpret_cast<Call>(dlsym(RTLD_NEXT, "_ZN20ParallelJacobiSolver14buildLocalPassEv"));
    Seconds seconds = reinterpret_cast<Seconds>(dlsym(RTLD_NEXT, "_ZNK20ParallelJacobiSolver15getLocalSecondsEv"));
    Count triangles = reinterpret_cast<Count>(dlsym(RTLD_NEXT, "_ZNK20ParallelJacobiSolver17getLocalTrianglesEv"));
    if ( next == nullptr || seconds == nullptr || triangles == nullptr ) {
        std::fputs("DM13 local-pass timer: missing solver symbol\n", stderr);
        std::abort();
    }
    next(solver);
    std::fprintf(stderr, "DM13 local pass: %.9f s, %lld triangles\n", seconds(solver), triangles(solver));
}
