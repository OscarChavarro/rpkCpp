# Discontinuity meshing radiosity

## Decisions

Owner, 2026-12-12:

1. **The existing Galerkin engine is kept as it is**, for historical reasons
   (`galerkin/` and its eight sub-packages). The new algorithm is a
   separate, generalized one, in `galerkin/discontinuityMeshing`. Outside
   that package only the application wiring changes (section "Touch
   points").
2. **Elements are triangles.**
3. **Parallel Jacobi is the solver**, and it is the reason for the work.
4. **VITRAL's polygon triangulators are assumed generic enough**: interior
   constraint segments and points, with edge provenance, in all seven
   methods (VITRAL `doc/polygonTriangulationConstraintsPlan.md`, executed
   separately by another agent). This plan has no step for it; step DM0b
   waits for the owner's confirmation that VITRAL is ready.
5. **Simplicity first**: where the paper and simplicity differ, simplicity
   wins, and the plan says so.
6. **Discontinuity source levels are a command line option**,
   `--discontinuity-meshing-source-levels N`, so that the user decides
   whether discontinuities come from the primary sources only (level 1, the
   default) or also from the sources of the following levels, up to the
   i-th (section "Source levels").
7. **First version without clustering, without importance and without
   shooting**: gathering with Jacobi iterations and initial links between
   patches. Its efficiency is measured on the scenes of the corpus from
   `01` (cube) to `08` (soda). Only after that first version is closed and
   committed, a second phase activates each of those features in turn and
   measures whether it brings a gain; then the owner decides which
   implementation stays (section "Steps"). Amended by decisions 10 to 13.

Confirmed by the owner on 2026-12-12 (following [LISC1993]):

8. **One radiance value per element in the global pass (constant basis).**
   The existing Galerkin engine can represent the radiance over an element
   with 1, 3, 6 or 10 coefficients (constant, linear, quadratic, cubic
   polynomials). [LISC1993] keeps one value per element in the hierarchical
   solution, because the smooth image is produced afterwards by the local
   pass (quadratic triangles over the discontinuity mesh). The proposal is
   the same: one value per element, which keeps push-pull and the error
   bound simple. Higher order can be studied in phase 3.
9. **Only the shadow boundaries made by an edge and a vertex (EV and VE
   events).** The boundaries of umbra and penumbra are lines where a vertex
   of the source and an edge of an occluder (or an edge of the source and a
   vertex of an occluder) line up: they lie on planes, and their trace on a
   receiver is a straight segment. A third kind, made by three edges of
   different occluders lining up (EEE), lies on curved surfaces and traces
   curves inside the penumbra; it never bounds the outer edge of a shadow.
   [LISC1993] leaves it out, and so does this plan. D0 discontinuities
   (contact lines, [BAUM1991]) are computed in general; in `cube.mgf` they
   already are patch edges (the floor is meshed with the footprints of the
   boxes).

Owner, 2026-12-12, after the phase 1 measurements (step DM8):

10. **Phase 1 is approved for very small experimental scenes**, such as
    `cube.mgf`, **and is not viable for everyday use**: without clustering
    the initial linking grows with the square of the number of patches, and
    the corpus scenes with thousands of patches do not finish.
11. **Clustering comes next, as phase 2, and is always on**: the method
    has no option to run without clustering. The former phase 2 (importance,
    shooting) becomes phase 3.
12. **The triangulator problems get study and analysis steps.** First,
    VITRAL's clipper and edge marking are fixed by another agent
    (`/tmp/clipperAndMarkEdgesOptimizationPlan.md`, step DM9, before any
    clustering work); then phase 2 measures how far the clustered method
    goes; only then a study decides whether VITRAL's triangulators need
    more changes (step DM14).
13. **No golden images yet**: script 25 and its golden image wait until
    clustering is implemented (step DM15).

Owner, 2026-12-15, after the DM13 memory investigation (two system freezes):

14. **Cluster links follow classic clustered hierarchical radiosity
    ([SILL1995a]).** A sampled cluster transport of zero gives a zero error
    estimate and the link is kept; it no longer forces a subdivision (the
    former "unobserved light" rules of DM10, which expanded mutually hidden
    clusters down to triangles once every surface radiates). The
    discontinuity-driven split is applied only after the error estimate
    exceeds the threshold, and only for discontinuities relevant to the
    source (its own VE and EV segments, and contact lines), as the DM10 text
    already required. Work in the cluster phases is handed out in blocks,
    and every large run is made under a cgroup memory limit
    (`cpp/scripts/dm13Run.sh`). The owner has no technical preference beyond
    a successful, parallel and robust implementation of [LISC1993].
15. **Bounded location, worker pool and memory guard** (owner order
    2026-12-15, steps 1 to 4 of "DM13 crash investigation 2"; only the cube
    and a few corridor iterations may run until further notice). The
    location takes its candidate occluders and contact patches from an
    `OccluderIndex` (a box tree over the patches, queried with the box of
    the source and the receiver, in patch order) instead of every patch,
    and keeps only the occluders that meet the shaft, the convex hull of
    the source and the receiver. A
    (receiver, source) pair with more than 128 occluders or more than 2048
    VE and EV segments is left unclassified, without segments (shadow
    rays). The emitters of one material that touch each other form a
    luminaire; one with more than 12 source polygons (a tessellated sphere
    or cylinder) gets no source polygons. The phases run on a `WorkerPool`
    created once per solver. A `MemoryGuard` stops the solve, exit status
    3, when the resident memory passes
    `--discontinuity-meshing-memory-limit` (default half of the physical
    memory). Step 4, the isotropic cluster transport (cosine 1/4 at the
    cluster endpoints), was tried and rejected: it made the cube worse
    (see "Steps 1 to 4 results").

Status: phase 1 done 2026-12-12 (DM0b to DM6, DM8 measurements; DM7
deferred), approved for very small experimental scenes only (decision 10);
phase 2 has completed DM9 to DM11 and measured DM12; DM13 runs were interrupted,
and visible classroom artifacts need further analysis during DM13/DM14. C++ only until phase 3
closes (step DM18); the ports follow afterwards by owner decision.

A new radiance method, `--radiance-method discontinuity-meshing`, that
combines hierarchical radiosity with discontinuity meshing as [LISC1993]
does, over triangle elements, solved with parallel Jacobi iterations. It
lives in its own package, next to the existing Galerkin engine, which it does
not change. Since phase 6 of `rpkGalerkinSimplificationPlan.md` the solver is
in VITRAL, `vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing`,
and RenderPark keeps the adapter
`cpp/rpkBase/src/main/vsdk/toolkit/galerkin/DiscontinuityMeshingRadianceMethod`. The first
target scene is `etc/cube.mgf`.

## References

In `doc/references` (the ones marked * copied on 2026-12-12 from
`/download/doc`):

- [LISC1993]* Lischinski, D., Tampieri, F., Greenberg, D. P. "Combining
  Hierarchical Radiosity and Discontinuity Meshing". SIGGRAPH 93,
  pp. 199-208. The algorithm of this plan: global pass (section 5, figure 2),
  local pass (section 6, figure 5, methods A to D).
- [LISC1992]* Lischinski, D., Tampieri, F., Greenberg, D. P. "Discontinuity
  Meshing for Accurate Radiosity". IEEE CG&A 12(6), 1992. The discontinuity
  location algorithm that [LISC1993] uses (its reference [18]).
- [BAUM1991]* Baum, D. R. et al. "Making Radiosity Usable: Automatic
  Preprocessing and Meshing Techniques for the Generation of Accurate
  Radiosity Solutions". SIGGRAPH 91. D0 discontinuities, meshing.
- [CAMP1990]* Campbell, A. T., Fussell, D. S. "Adaptive Mesh Generation for
  Global Diffuse Illumination". SIGGRAPH 90. Shadow boundaries of area
  sources as mesh edges, BSP of shadow volumes.
- [NISH1985a]* Nishita, T., Nakamae, E. "Continuous Tone Representation of
  Three-Dimensional Objects Taking Account of Shadows and Interreflection".
  SIGGRAPH 85. Umbra and penumbra of polygonal area sources by projection.
- [ATHE1978]* Atherton, P., Weiler, K., Greenberg, D. "Polygon Shadow
  Generation". SIGGRAPH 78. Shadows as polygons projected from the source
  and clipped with the Weiler-Atherton algorithm: the basis of the location
  step of this plan.
- [WEIL1977]* Weiler, K., Atherton, P. "Hidden Surface Removal Using Polygon
  Area Sorting". SIGGRAPH 77. The clipper of VITRAL's `genericPolygonClipper`.
- [WEIL1980]* Weiler, K. "Polygon Comparison Using a Graph Representation".
  SIGGRAPH 80. Union, intersection and difference of polygons.
- [TELL1992]* Teller, S. "Computing the Antipenumbra of an Area Light
  Source". SIGGRAPH 92. EEE events (left out, decision 9).
- [TELL1993]* Teller, S., Hanrahan, P. "Global Visibility Algorithms for
  Illumination Computations". SIGGRAPH 93. Exact visibility between
  polygons ([LISC1993] section 8).
- [DRET1994]* Drettakis, G., Fiume, E. "A Fast Shadow Algorithm for Area
  Light Sources Using Backprojection". SIGGRAPH 94. Exact visible part of a
  source from a point (step DM7).
- [STEW1994]* Stewart, A. J., Ghali, S. "Fast Computation of Shadow
  Boundaries Using Spatial Coherence and Backprojections". SIGGRAPH 94.
- [HANR1991] hierarchical radiosity, [HAIN1991] shaft culling, [SMIT1992]
  importance, [SILL1995a] and [SILL1995b] clustering, [COHE1993] meshing,
  [ZAT1993] Galerkin radiosity: already in `doc/references`.

Cited by [LISC1993] but not found in `/download/doc`: Heckbert's
discontinuity meshing papers (1991, 1992), Tampieri's thesis (1993),
Salesin et al. (1992), Chin and Feiner (1992), Bern and Eppstein (1992).

## What stays unchanged

Gate of every step: `git diff --stat` shows no change in
`cpp/rpkBase/src/main/vsdk/toolkit/galerkin/` outside `discontinuityMeshing/`,
and every corpus image equals its golden image (AE = 0). The new package may
call existing classes whose interface is not Galerkin-typed, without
changing them (`Patch`, `Scene`, `SceneQuery`, `ShadowCache`, the VITRAL
geometry and cubature rules, `java::Thread`). It does not use
`GalerkinElement`, `Interaction`, `GalerkinState`, the Galerkin strategies,
or `RefinementScheduler`: those are tied to the regular quadtree and to the
serial replay of the existing parallel Jacobi.

### Touch points (application wiring only)

- `scene/RadianceMethodAlgorithm.h`: one new constant, `DISCONTINUITY_MESHING`.
- `RenderparkApplication/src/options/GeneralOptions`: the radiance method
  choice `discontinuity-meshing`.
- `RenderparkApplication/src/Radiance.cpp`: one case in
  `createRadianceMethod`.
- `RenderparkApplication/src/RpkApplication.cpp`: apply the new option group
  and `--threads` to the method instance (no static state, unlike
  `GalerkinRadianceMethod::galerkinState`).
- `RenderparkApplication/src/options/DiscontinuityMeshingOptions`: the new
  option group, declared with VITRAL's `commandLineOptions`.
- `doc/man.txt`, checked with `scripts/usageDocs.sh --check`.
- VITRAL's `genericPolygonClipper` and `polygonTriangulation` packages, from
  the checkout of `VITRAL_HOME` (the C++ port no longer keeps a VITRAL
  subset, 2026-12-21).
- `rpkBase/CMakeLists.txt` takes the sources by `GLOB_RECURSE`: no change.

The radiance image needs no change: `RadianceImageExporter` asks the method
for `getRadiance(patch, u, v, ...)` at every pixel. The VRML model export of
`Batch` is Galerkin-only and stays so; `getHierarchyView` returns `nullptr`
(the default) until a view is wanted for the OpenGL viewer (out of scope).

## Package layout

`render/globalIllumination/galerkin/discontinuityMeshing/` (VITRAL) and
sub-packages, every class with private
attributes, getters, no `friend`, no mutable statics, private static
constants (ground rules of `vitralAlignmentPlan.md`). Names are indicative.

| Sub-package | Classes | Role |
|---|---|---|
| (root) | `DiscontinuityMeshingRadianceMethod`, `DiscontinuityMeshingConfiguration` | The `RadianceMethod`; option values, immutable during a solve |
| `geometry` | `PatchFrame`, `SourcePolygon`, `CentralProjection` | Orthonormal 2D frame of a patch; source polygons (merged coplanar patches) and their levels; projection of a polygon from a point onto a plane |
| `discontinuities` | `DiscontinuitySegment`, `DiscontinuityTable`, `DiscontinuityLocator`, `ShadowRegions`, `OccluderIndex` | Segments per patch (immutable, built before the solve); umbra and penumbra regions per (receiver patch, source); box tree of the patches for the location (decision 15) |
| `hierarchy` | `TriangleElement`, `TriangleSplitter` | The element tree of each patch; splitting along a line or by bisection |
| `linking` | `TriangleLink`, `InitialLinker` | Links stored with their receiver; initial patch-to-patch links |
| `transport` | `PointFormFactor`, `TriangleFormFactor`, `VisibilityClassifier` | Analytic point-to-polygon form factor; element-to-element form factor and error bounds; exact visibility class from the shadow regions |
| `solver` | `ParallelJacobiSolver`, `WorkerScratch`, `WorkerPool`, `MemoryGuard` | The phases of an iteration; per-worker buffers (one Weiler-Atherton clipper, ray hit store, shadow cache, cubature buffers); the threads of the phases, created once; the resident memory budget (decision 15) |
| `reconstruction` | `LocalMesh`, `QuadraticTriangle`, `LinkShader` | Local pass: constrained triangulation per patch, quadratic interpolation, shading methods A, B, D |
| `clustering` (phase 2) | Indicative: `ClusterNode`, `ClusterBuilder`, `ClusterTransport` | Cluster hierarchy over the patch roots, cluster error bounds and transport (step DM10) |

## Algorithm

### Geometry in the patch plane

Every computation on a patch is done in a 2D orthonormal frame of its plane
(`PatchFrame`: origin at vertex 0, x along edge 0, y = n × x), not in its
(u, v) parameters. Delaunay quality is metric, the frame keeps lengths, and
quadrilateral patches have a non-affine uniform parametrization in which
straight lines bend. `getRadiance(patch, u, v)` goes through
`Patch::uniformPoint` and the frame.

The root of a triangle patch is a triangle element. The root of a
quadrilateral patch is split at creation along its shorter diagonal into two
triangles; from there on every element is a triangle.

### Sources

Patches are merged into source polygons with
`WeilerAthertonPolygonClipper::unionPolygons`: adjacent, coplanar patches
of the same material form one polygon (possibly non-convex). In `cube.mgf`
the two triangles of `bovenlicht` become one square, and at level 2 the 31
triangles of the floor become one floor polygon: without the merge their
shared edges would create false events.

### Source levels

Decision 6. `--discontinuity-meshing-source-levels N` (default 1, minimum
1) says which source polygons cast discontinuities:

- Level 1: the primary sources, the emitting patches (`Ed > 0`).
- Level k ≥ 2: the reflecting patches (`Rd > 0`) that receive light directly
  from a source of level k - 1 (they face it and some point of it is not
  occluded), and are not sources of a lower level.

The levels are geometric: they are computed before the solve, without
radiance values, in a fixed order, so they do not depend on the iteration
or on the threads. Every segment records the level of its source. The
location below runs for every source polygon of level ≤ N, and the
visibility classes and shading method D apply to the links whose source
lies on a source polygon of level ≤ N.

The default is level 1 because the cost grows fast: in `cube.mgf` level 2
already makes sources of all the walls, the floor and the faces of the
boxes, large sources with wide penumbrae and many segments. A threshold
that keeps only the dominant secondary sources ([LISC1993] section 8,
"choice of sources") is not in the first version.

### Discontinuity location (before the solve)

For each receiver patch r and each source polygon s of level ≤ N that face
each other (r not part of s):

1. Occluders: the patches with a part strictly between s and r (each
   occluder polygon clipped by the plane of r and the plane of s; a first
   version tests all patches, `cube.mgf` has 66; shaft culling may come
   later).
2. VE events: for each vertex v of s, project the occluders from v onto the
   plane of r (`CentralProjection`, after clipping each occluder to the side
   of v's plane parallel to r that faces r) and merge the projections with
   `unionPolygons`: the shadow S_v. The union also removes the diagonals of
   triangulated occluders (the boxes of `cube.mgf` are triangles). The
   boundary edges of S_v are VE segments.
3. Shadow regions: umbra = intersection of all S_v (`clipPolygons`),
   penumbra = union of all S_v minus the umbra, both clipped to r. Kept in
   `ShadowRegions` as `Polygon2D` in the frame of r.
4. EV events: for each occluder vertex w between s and r, the projection of
   s through w onto r; its edges, clipped to the closed penumbra, are EV
   segments. Clipping to the penumbra drops the events that are not real
   discontinuities on r (simplification of the exact visibility of each
   critical line).
5. D0: the edges of other patches that lie on the plane of r, clipped to r,
   and the intersection segments of patches that cross r ([BAUM1991]).
6. Every segment is clipped to the patch polygon; segments lying on the
   patch boundary are dropped, overlapping collinear ones merged. Segments
   are sorted in a canonical order (type, level, source, occluder,
   coordinates), so that the table does not depend on the thread that
   computed it.

The receivers are independent: the location runs in parallel over receiver
patches, one Weiler-Atherton clipper per worker (the clipper has mutable
state). If a clip is abandoned (`isLastClipAbandoned()`, degenerate
contacts), the pair (r, s) is marked unclassified: its elements are always
treated as partially visible (sampled with rays) and a warning is counted.

### Global pass: hierarchical radiosity over triangles

- Initial links: between every pair of root elements that face each other,
  stored with the receiver. [LISC1993]'s culling of small non-primary links
  is an option, off by default.
- Link oracle: the constant-basis error bound
  ρ_r (B_s^max F^max V^max - B_s^min F^min V^min) of [LISC1993] equation 2,
  with the form factors at the cubature nodes of the receiver triangle
  (VITRAL triangle cubature rules) and the visibility class:
  - receiver element inside the umbra of s: V = 0, the link carries nothing
    and is dropped;
  - outside the penumbra: V = 1, no shadow ray;
  - otherwise partial: point visibility by rays through `SceneQuery`, as
    Galerkin does.
  A leaf with no segment left inside it lies in one region, so its class is
  the class of its centroid (point in polygon); a leaf still crossed by a
  segment is partial. No polygon clip is needed during the solve. The
  regions are those of the whole source polygon s, and they are valid for
  a link whose source element is only a part of s: inside the umbra of all
  of s means seeing none of the part, outside the penumbra of all of s
  means seeing all of the part. Links whose source is not on a source
  polygon of level ≤ N are always sampled with rays.
- Refinement: when the error is above the threshold, a partial receiver that
  still holds segments of s is split along one of them; otherwise the larger
  of receiver and source is split, while above the minimum area; otherwise
  the link is kept.
- Splitting (`TriangleSplitter`, [LISC1993] figure 2 with triangles): the
  segment is chosen D0 first, then by ascending source level, then the one
  that splits the area most evenly, ties by segment index. The line cuts the triangle into a triangle and a
  quadrilateral (or two triangles); the quadrilateral is split along its
  shorter diagonal, so an element has 2 or 3 children. An element without
  segments is bisected from the midpoint of its longest edge (2 children).
  The segments of the parent are clipped to each child. The split depends
  only on the element and its segments, never on the link that asked for
  it, so it is idempotent and deterministic.
- Sliver guard: a cut that would leave a child below the minimum area or
  with a degenerate angle falls back to bisection.

### Parallel Jacobi, deterministic by construction

The existing `parallel-jacobi` replays the serial order because refinement
and light transport are interleaved in one recursion. Here the iteration is
split into phases in which every value is written by one task in a fixed
order, so the result is the same for any number of threads without replay:

| Phase | Work | Parallel over | Writes |
|---|---|---|---|
| A. Evaluate | Error and decision of every link (keep, split receiver, split source) | Receiver root patches | The link's decision; the split requests, per worker |
| B. Split | The requested splits, in ascending element id; new ids in that order | Serial (cheap) | Element trees |
| C. Relink | Replace each refined link by the links of the children, with their form factors (the expensive part) | Receiver root patches | The link lists of the receiver's own tree |
| (repeat A–C) | Until no link is refined, or the depth limit | | |
| D. Gather | Received radiance = sum over the links, in list order | Receiver root patches | The receiver tree |
| E. Push-pull | Constant basis: push the received radiance down, pull the area average up | Root patches | Each tree |
| F. Swap | Radiance of the next iteration; convergence measure in patch order | Serial | |

A link always stays with a receiver of the same root patch (splitting the
receiver moves its links to children of the same tree; splitting the source
adds links to the same receiver), so the owner of a root patch is the only
writer of its links in phases A, C and D. Items are handed out through an
atomic counter; who computes an item does not change its value. Workers are
`java::Thread`s, as `HierarchicalRefinementStrategy::runWorkers` does, with
a `WorkerScratch` each. With `--threads 1` the same phases run serially:
there is one code path.

### Local pass: reconstruction (after the last iteration)

For each patch, in parallel:

1. Triangulate the patch polygon in its frame with VITRAL
   `PolygonTriangulator::triangulate(polygon, constraints)`: the
   discontinuity segments as constraint segments, the corners of the leaf
   elements as constraint points ([LISC1993] section 6). `delaunay` by
   default; any VITRAL method by option (the API is generic).
2. Quadratic triangles: values at the 3 vertices and the 3 edge midpoints,
   shared between neighbor triangles except across D0 segment edges (known
   from the edge provenance of the triangulation).
3. Node values (`LinkShader`, [LISC1993] figure 5): method A (value of the
   leaf containing the node, averaged on leaf boundaries), method B
   (point form factor to each link source × the link's visibility), method
   D (method B, with the visibility recomputed at the node, by rays to
   stratified points of the source, for the links whose source lies on a
   source polygon of level ≤ N; [LISC1993] does it for the primary
   sources, the default level). Each node is computed once, from read-only
   data.
4. `getRadiance(patch, u, v)`: frame point, triangle lookup (uniform grid
   over the local mesh of the patch), quadratic interpolation; without
   smooth shading, the value of the leaf (method A, flat).

An exact method C/D for the sources of level ≤ N (visible part of the
source from the node = source polygon minus the union of the occluders
projected from the node, with Weiler-Atherton, then the analytic form
factor of the visible pieces, [DRET1994]) is step DM7, optional.

## Options

`--radiance-method discontinuity-meshing`, with `--iterations` and
`--threads` as for Galerkin, and the group `--discontinuity-meshing-*`
(defaults to be fixed in DM1):

- `--discontinuity-meshing-link-error-threshold F`
- `--discontinuity-meshing-min-element-area F`
- `--discontinuity-meshing-discontinuities none|d0|events` (`none`:
  triangle hierarchical radiosity with bisection only, the "regular"
  reference of [LISC1993] figure 3; `d0`: contact lines only; `events`, the
  default: contact lines and the EV and VE events of the sources of the
  selected levels)
- `--discontinuity-meshing-source-levels N` (default 1: primary sources
  only; N: sources up to the N-th level, section "Source levels")
- `--discontinuity-meshing-local-pass none|delaunay|conforming|refined`
- `--discontinuity-meshing-shading a|b|d`
- `--discontinuity-meshing-segments-output FILE` (the segments of every
  patch, as text, for inspection and tests)
- `--discontinuity-meshing-memory-limit GIB` (resident memory beyond which
  the solve stops with exit status 3; 0, the default: half of the physical
  memory; decision 15)

## Test scenes and scripts

- `etc/cube.mgf`: `cpp/scripts/25_cubeDiscontinuityMeshing.sh`, parallel,
  with the camera of `01_runCubeJacobi.sh`, and its golden image: only after
  clustering is implemented (decision 13, step DM15).
- `etc/discontinuityMeshing/squareOccluder.mgf` (new): a square source, a
  parallel square occluder and a floor, whose umbra and penumbra boundaries
  are known in closed form. The segments output is compared with the
  expected lines by a script (RenderPark has no unit test tree).
- Convergence, as [LISC1993] figure 3: RMS and maximum error of the direct
  illumination on the floor of `squareOccluder.mgf` against the closed-form
  value, versus element count, for `none` and `events`.
- Efficiency (end of phase 1, and again in phase 2, step DM13): the scenes
  of the corpus scripts `01` to `08` (`cube`, `corridor`, `hospital`,
  `office1`, `office2`, `office3`, `classroom`, `soda`) with the new
  method, at source levels 1 and 2.

## Steps

### Phase 1: first version (decision 7)

| Step | Content | Gate |
|---|---|---|
| DM0a | References into `doc/references` | Done 2026-12-12 (12 PDFs, marked * above) |
| DM0b | VITRAL subset extended with `genericPolygonClipper` and `polygonTriangulation`, from the VITRAL revision that completes its plan | Done 2026-12-12: VITRAL d7b515866 plus an unused-parameter fix in `_MarkDomainInTriangulation.h`; 135 files added (739 in the subset); `--check` identical; T0 without warnings; corpus TEST PASS |
| DM1 | Method skeleton and wiring: options, root elements, initial links, constant-basis Jacobi without refinement, serial | Done 2026-12-12: T0 without warnings; `usageDocs.sh --check`; `galerkin/` unchanged; corpus TEST PASS; flat cube image (66 patches, 67 root triangles, 1434 links) |
| DM2 | Phased solver with bisection only (`--discontinuity-meshing-discontinuities none`), one thread | Done 2026-12-12: options `-link-error-threshold` (power norm, default 1e-5) and `-min-element-area` (default 1e-6), as Galerkin; cube, 11 iterations: 13161 elements, 105516 links, RMSE 0.0133 against the `01_cubeJacobi` golden (flat against smooth shading) |
| DM3 | Phases in parallel | Done 2026-12-12: cube images at `--threads 1`, 2 and 72 identical (`cmp`); ThreadSanitizer build (scratch tree), cube at 8 threads: no report; corpus |
| DM4 | Source polygons and levels, discontinuity location, shadow regions, segments output | Done 2026-12-12: `squareOccluder.mgf` gives exactly its 8 closed-form lines (`scripts/discontinuityMeshingSegments.sh`, against `etc/discontinuityMeshing/squareOccluder.segments`, at 1 and N threads); cube level 1: 1 source polygon, 125 segments (95 VE, 30 EV, D0 none); level 2: 10 source polygons, 691 segments, 2 unclassified pairs; segments and image identical at 1 and 72 threads |
| DM5 | Discontinuity-driven splitting and visibility classes | Done 2026-12-12: convergence table below; cube, 11 iterations: 12398 elements, 105606 links, 7.28 M shadow rays (bisection: 13161, 105516, 8.83 M), RMSE 0.0130 against the `01_cubeJacobi` golden; identical at 1, 2 and 72 threads |
| DM6 | Local pass: constrained triangulation, quadratic triangles, methods A, B, D | Done 2026-12-12: cube RMSE against the `01_cubeJacobi` golden A 0.0122, B 0.0111, D 0.0109 (flat leaves 0.0130); images identical at 1, 2 and 72 threads, per method; 7910 local triangles; local pass 1.1 s at 1 thread, 0.17 s at 72 (global pass 3.6 s and 2.1 s); `squareOccluder.mgf` with events and D: clean penumbra |
| DM7 | (Optional) exact visibility for the sources of level ≤ N with Weiler-Atherton | Deferred (decision 12: the clipper is fixed first, DM9; reconsidered after DM14) |
| DM8 | Efficiency on scenes `01` to `08`: CPU time, wall time, peak RSS, links, elements and segments, for source levels 1 and 2, against Galerkin `parallel-jacobi` on the same scenes; `doc/man.txt` | Done 2026-12-12: section "DM8 measurements"; `usageDocs.sh --check`; corpus TEST PASS (DM6 build). Owner: approved for very small experimental scenes, not viable for everyday use (decision 10). No golden image (decision 13); commit by the owner |

### Phase 1 notes

- **Deviations from the text above.** Source polygons are merged by
  cancelling the edges two members share and chaining the rest (exact on
  conforming meshes), not with `unionPolygons`; a non-conforming group
  falls back to one polygon per patch. D0 does not take the edges of
  coplanar patches (they continue the surface). The option
  `--discontinuity-meshing-elements-output FILE` (leaf elements and their
  radiance, for inspection and tests) was added.
- **VITRAL clipper robustness (to report to VITRAL).** The cube at level 2
  stopped the program with "Circ double linked list error: index out of
  bounds for remove operation" (fatal `Logger` message, `exit(1)`):
  `_Polygon2DWA(const Polygon2D &, bool copyClean)` merges vertices closer
  than an absolute 1e-4 and then removes a vertex that does not exist when a
  loop is degenerate (spikes, collinear vertices, loops thinner than that).
  The location works around it without touching VITRAL: every polygon given
  to the clipper is cleaned first (`PlanarClipping::sanitizePolygon`:
  vertices closer than 2e-4 merged, collinear vertices removed, loops
  thinner than 1e-3 dropped), and shadow pieces thinner than 1e-3 are
  dropped. A fix in VITRAL (a guard on the removal, and a tolerance relative
  to the polygon size) is for the owner to decide.
- **Convergence on `squareOccluder.mgf`** (one iteration, direct light;
  `scripts/discontinuityMeshingConvergence.py`; RMS (area weighted) and
  maximum error of the floor elements against the closed form, relative to
  the largest exact value; 72 threads):

  | Discontinuities | Threshold | Floor elements | RMS, \|x\|,\|y\| ≤ 3 | Max | RMS, shadow square \|x\|,\|y\| ≤ 1.6 | Max | Shadow rays |
  |---|---|---|---|---|---|---|---|
  | none | 1e-3 | 128 | 0.0336 | 0.069 | 0.0430 | 0.051 | 23 184 |
  | none | 1e-4 | 400 | 0.0165 | 0.069 | 0.0309 | 0.069 | 132 048 |
  | none | 1e-5 | 1136 | 0.0146 | 0.061 | 0.0253 | 0.061 | 817 824 |
  | none | 1e-6 | 2728 | 0.0074 | 0.041 | 0.0089 | 0.041 | 5 164 320 |
  | events | 1e-3 | 126 | 0.0079 | 0.036 | 0.0142 | 0.036 | 4 872 |
  | events | 1e-4 | 412 | 0.0104 | 0.057 | 0.0165 | 0.057 | 39 648 |
  | events | 1e-5 | 1153 | 0.0089 | 0.042 | 0.0152 | 0.040 | 250 824 |
  | events | 1e-6 | 2928 | 0.0085 | 0.052 | 0.0129 | 0.052 | 1 505 532 |

  In the shadow the discontinuities divide the error by 2 to 3 at the same
  element count down to 1e-5, with 3 to 6 times fewer shadow rays. They
  level off near 1.3 %: the visibility of the elements still crossed by a
  segment (partial) is sampled by the 6 source nodes of the cubature, a
  sixth of the source each; the exact visibility of step DM7 targets that.
  The maximum errors come from the lit region: the power error norm
  (Galerkin's default) lets small elements keep a link of a coarser level.

- **Local pass on request.** The local meshes are built by the first
  smooth radiance query after an iteration (`getRadiance` with smooth
  shading; the solver's workers build them, the other queries wait on a
  lock), not after every iteration: a batch run with 11 iterations pays one
  local pass, not 11. Flat shading never builds them. Options
  `--discontinuity-meshing-local-pass none|delaunay|conforming|refined`
  (default `delaunay`) and `--discontinuity-meshing-shading a|b|d` (default
  `d`, as [LISC1993]).
- **Link visibility for methods B and D.** A link keeps its unoccluded form
  factor too; method B multiplies the point form factor by the visible
  fraction of the link (form factor over unoccluded form factor); method D
  replaces it, for a link whose source is on a source polygon, by the
  fraction of 16 stratified points of the source element (centroids of a
  4 × 4 subdivision) seen from the node. The point form factor is Lambert's
  contour integral of the source triangle clipped to the tangent half
  space of the node (`PointFormFactor`).

### DM8 measurements (in progress)

72 threads, the cameras and iterations of the corpus scripts, smooth
shading (local pass `delaunay`, method D), image written; `/usr/bin/time`.

| Scene | Patches | Method | Wall (s) | CPU (s) | Peak RSS (MB) | Elements | Links | Segments |
|---|---|---|---|---|---|---|---|---|
| 01 cube | 66 | Galerkin `parallel-jacobi` | 1.18 | 5.9 | 147 | 5364 | 41 105 | |
| 01 cube | 66 | DM level 1 | 3.08 | 13.5 | 139 | 12 398 | 105 606 | 125 |
| 01 cube | 66 | DM level 2 | 3.86 | 18.1 | 145 | 12 964 | 119 876 | 691 |
| 05 office2 | 422 | Galerkin `parallel-jacobi` | 2.13 | 19.3 | 175 | 12 472 | 166 082 | |
| 05 office2 | 422 | DM level 1 | 6.94 | 54.0 | 176 | 23 754 | 385 980 | 1567 |
| 05 office2 | 422 | DM level 2 | stopped after 10 min in the local pass (global pass 8.8 s, 3.7 GB) | | | 36 663 | 406 201 | 164 806 |
| 07 classroom | 5250 | Galerkin `parallel-jacobi` | 27.0 | 452 | 1294 | 115 822 | 4 227 737 | |
| 07 classroom | 5250 | DM level 1, flat (no local pass) | 68.0 | 3059 | 1803 | 314 089 | 18 197 759 | 278 395 |
| 07 classroom | 5250 | DM level 1, smooth | stopped after 9 min in the local pass (global pass 52 s) | | | | | |
| 07 classroom | 5250 | DM level 2, flat | stopped after 10 min in the location (13.5 GB) | | | | | |
| 02 corridor | 15 984 | DM, events or none | no first iteration in 10 min | | | | | |
| 03 hospital | 24 980 | DM, none | no first iteration in 5 min | | | | | |

Findings:

- **Without clustering the initial linking is quadratic in the patches**
  (every facing pair of roots gets a link with 42 kernel samples): scenes
  02, 03, 04 (27 896 patches), 06 (12 609) and 08 (53 134) are out of
  reach in phase 1. Decided: clustering is the new phase 2, always on
  (decision 11).
- **The VITRAL triangulator marks the edge provenance in O(edges ×
  constraint pieces)** (`_TriangulationBuilder::markEdges`, loop over every
  piece for every candidate edge, with `isOnPiece`): with the thousands of
  segments per patch of level 2 the local pass does not end. Decided: the
  VITRAL plan of step DM9 fixes it before phase 2. A fix belongs
  to VITRAL (pieces indexed by vertex, or a grid); the owner decides.
- **Local pass cost without clustering**: methods B and D evaluate the
  analytic point form factor of every link of the leaf and of its
  ancestors at every node; without clustering a root has a link to almost
  every patch, so the classroom (18 M links) needs thousands of point form
  factors per node.
- **Level 2 location** in the classroom: hundreds of secondary source
  polygons times 5250 receivers; the segment cleaning and the VITRAL
  clipper (`PolygonTopologicalMerger::mergeInPlace`) dominate.
- The segment cleaning of the location was cubic (restart after every
  merge, `remove` in the middle of the list, insertion sort); it is now a
  sweep in x order with marks and merge sorts. Cube level 1: same image;
  level 2: same 691 segments, image RMSE 3.6e-4 against the previous one
  (with the tolerance, the merge order of nearly collinear segments
  changes), identical at 1 and 72 threads.

### Phase 2: clustering, always on (decisions 11 to 13)

Clustering is part of the method from here on: no option turns it off, and
the phase 1 path (links between every pair of patch roots) is replaced, not
kept beside it. Galerkin stays unchanged (decision 1): the clustered method
does not use the `galerkin/clustering` classes; it may read the scene's
cluster octree (`Scene::clusteredRootGeometry`, built by `SceneBuilder`
from the patches), which is scene data, or build its own.

| Step | Work | Gate |
|---|---|---|
| DM9 | **Prerequisite, in VITRAL, by another agent**: `/tmp/clipperAndMarkEdgesOptimizationPlan.md` (Weiler-Atherton clipper without fatal aborts and with relative tolerances, union cost, `markEdges` near linear, profile of the constrained triangulation). Then here: `scripts/vitralSubset.sh --refresh` and `--check`; review whether `PlanarClipping::sanitizePolygon` before every clip is still needed | VITRAL plan's acceptance met and approved by the owner; subset identical; T0 without warnings; `discontinuityMeshingSegments.sh`; cube images at 1/2/72 threads identical; corpus TEST PASS |
| DM10 | Clustering design, written in this plan before code: cluster hierarchy over the patch roots; links between clusters and elements, stored with the receiver; cluster error bound and transport (isotropic, as [SILL1995a]; the oriented variant of [SILL1995b] only if the measurements ask for it); visibility of cluster links (rays; shadow regions only for element receivers whose source element lies on a source polygon); which task owns which links in each phase so that parallel Jacobi stays deterministic (receivers are no longer only patch roots); how the local pass treats links whose source or receiver is a cluster | Design section reviewed by the owner |
| DM11 | Clustered global pass: initial link(s) at the top of the hierarchy, refinement down through clusters to the triangle elements, gather and push-pull through clusters, in phases | Done: cube comparison and measurements below; 1/2/72 threads identical; ThreadSanitizer without reports. Owner approved the measured CPU and memory cost on 2026-12-14 |
| DM12 | Local pass with clusters: node values from the links of the leaf, its ancestors and its clusters, without one analytic point form factor per far link | Measurement gate met: cube and classroom smooth images and local-pass times below; classroom has visible triangular artifacts whose cause remains to be investigated |
| DM13 | Measurements on scenes `01` to `08`, levels 1 and 2, against Galerkin `parallel-jacobi` (the DM8 columns, plus clusters and the time of every pass) | Table in this plan; where the method stops (time, memory) and why |
| DM14 | **Study and analysis of the triangulator** with the DM13 numbers: profile the location and the local pass; decide, with evidence, whether VITRAL's clipper or triangulators need more changes than DM9's; if so, a new VITRAL plan for the owner | Analysis section in this plan; owner's decision |
| DM15 | Owner's decision to close phase 2: corpus script 25 and its golden image start here (decision 13); README and `doc/man.txt`; commit by the owner | Corpus AE = 0 with the new golden; owner's approval |

#### DM9 integration notes

The VITRAL C++ subset was refreshed from commit `82a901161` and checked
byte-identical (739 files). VITRAL `cpp/scripts/compile.sh` passed; RenderPark
T0 built with and without raytracing, with no warnings or duplicate classes.
`discontinuityMeshingSegments.sh` passed, the cube images at 1, 2 and 72
threads were byte-identical, and the 23-scene corpus passed with exact image
matches. The optional soda image checked by `testReviewResults.sh` was from an
earlier run and was within its existing tolerance, not rerun for DM9.

The existing `sanitizePolygon` calls are retained:
besides working around the former clipper abort, they remove narrow shadow
pieces and merge nearby vertices using RenderPark's own absolute thresholds.
The clipper fix alone does not establish that removing this geometry policy
preserves discontinuity and visibility classification. Revisit it with the
location and triangulator analysis in DM14.

The VITRAL report records incomplete large-case before/after comparisons and
explicit errors in some conforming and refined cases; edge marking is
output-sensitive rather than guaranteed near-linear. Those limits are not
resolved by the RenderPark integration.

#### DM10: clustering design (approved by the owner)

This section defines the phase 2 algorithm and supersedes the phase 1
descriptions of initial links, receiver ownership and the local pass above.
The cluster hierarchy, links and gather are connected; DM11 is not yet closed.
The existing Galerkin package is neither modified nor used by the new solver.

DM11 progress: the solver owns a tree built from the scene hierarchy and dense
face indices, with bounds, areas, four deterministic area samples and
area-weighted radiance and leaf extrema updated after each iteration. Patch
nodes reference their existing triangle roots. The focused hierarchy test is
`cpp/scripts/discontinuityClusterTest.sh`. `ClusterPair` builds the directed
non-overlapping initial frontier; `ClusterTransport` estimates sampled
coupling and flags coincident samples. A two-surface test covers the directed
frontier, geometric factor and coincident-sample flag. `ClusterRefinement`
provides a sampled decision for cluster pairs, including forced splits for
overlapping bounds and missed light samples. Cluster links are evaluated and
relinked in parallel with worker-owned requests and per-link outputs. A serial
merge follows input and child order; triangle links are attached during that
merge. Gathering groups links by receiver in input order: each cluster has one
worker and triangle receivers are handled by the worker of their patch.
Cluster received light is pushed down to patch roots before the triangle
push-pull. The smooth local pass includes the stored cluster contributions.
The ordered merge and receiver grouping are serial; transport evaluation and
receiver gathering run in the workers alongside triangle work.

On the square occluder, `cpp/scripts/discontinuityClusterConvergence.sh`
checks 1 and 2 threads and gives 1153 floor elements, RMS 0.008898 and
maximum error 0.041828. The cube at 1, 2 and 72 threads is identical across
threads. Initially, repeated centroid samples hid variation within a triangle:
the smooth cube had normalized RMSE 0.05416 against phase 1. Four distinct
interior sample positions reduced that RMSE to 0.000976 and the RMSE against
the Galerkin golden to 0.010949. At 72 threads the cube had 12394 elements,
105748 links (1329 cluster links) and 7.32 million shadow rays. This result is
not evidence of a speedup or of a reliable error bound. ThreadSanitizer reported
no races in the square occluder (one iteration) or cube (11 iterations) with
8 threads. The convergence script also checks a nonzero cluster-link gather
and identical floor elements at 1 and 2 threads. Both T0 configurations built
without warnings and the 23-scene corpus matched its golden images exactly.
The optional soda output checked by the image gate was not rerun here.

Relink/gather parallelization measurements (three runs per version, 72
threads, no image output, `/usr/bin/time`, medians; compared with the build
immediately before parallelizing those phases):

| Scene and options | Version | Wall (s) | CPU user + system (s) | Peak RSS (MB, 1024 KiB) |
|---|---|---:|---:|---:|
| cube, 11 iterations, events | previous | 2.66 | 13.59 | 8.44 |
| cube, 11 iterations, events | parallel | 2.52 | 14.87 | 8.44 |
| office2, 11 iterations, no discontinuities | previous | 9.47 | 64.11 | 31.71 |
| office2, 11 iterations, no discontinuities | parallel | 7.20 | 103.44 | 45.14 |

The office2 runs ended with the same 22627 elements, 239922 links, 47111
cluster links and 17726961 shadow rays. Its wall time fell by about 24%,
while CPU time rose by about 61% and peak RSS by about 42%. The cube's CPU
time rose by about 9%. These increases exceed the observed three-run spread;
on 2026-12-14 the owner approved the measured CPU and memory cost in exchange
for the reduction in wall time, under the ground rules of
`vitralAlignmentPlan.md`. On corridor (72 threads, one iteration, no
discontinuities), neither build completed the first iteration within 40 seconds
and a 12 GiB virtual-memory limit. Their incomplete-run CPU and peak RSS are
not comparable as completed workloads; no corridor performance conclusion is
drawn.

For this relink/gather change, the cube images match the preceding build and
each other exactly at 1, 2 and 72 threads. The focused hierarchy, cluster
gather/convergence and segment tests pass. ThreadSanitizer reports no races on
the cube at 8 threads and 11 iterations. Both T0 configurations build without
warnings and the 23 corpus images match exactly; the optional soda output was
not rerun. The owner approved the measured cost on 2026-12-14.

**Hierarchy and state.** Build a solver-owned hierarchy once per solve from
`Scene::clusteredRootGeometry`. Traverse its children in their existing order,
and its faces in ascending dense face index. A cluster with one child can be
collapsed; a primitive containing several patches gets a deterministic binary
subtree, split at the median face index, down to individual patches. Attach
each patch's existing one or two triangle roots under its patch node. A patch
node is a grouping node, not an additional radiating surface. Every triangle
root occurs exactly once; empty geometries are skipped. The result is a tree
even when the scene's primitive has many patches, and it does not depend on
worker scheduling. The scene's face table already checks for missing or
duplicate patches. An empty scene has no root and no links.

Each cluster stores the union of descendant triangle bounds, total descendant
surface area, and a stable preorder id. Triangle ids and cluster ids use
separate namespaces. Children and links have stable order. Cluster bounds and
the area-weighted representative samples below are built serially in that
order; they do not depend on radiance. A cluster has no material or normal.
It stores an area-weighted mean radiance and componentwise minimum and maximum
of descendant leaf radiances from the previous completed iteration, plus a
received-light accumulator for the current iteration. Patch reflectance and
emission stay on the patches and are applied only at triangle leaves. Area
averaging gives the same answer when a constant field is pulled up, regardless
of how a triangle is split. Zero-area or degenerate patches must be rejected
or skipped consistently with the existing mesh builder, never divided by zero.

**Directed links and coverage.** A link is a directed receiver/source pair;
either endpoint can be a cluster or a triangle element. Store it only on its
receiver. Start with one root-to-root pair, then expand overlapping pairs
before evaluating transport: if endpoints have common descendant patches,
split a cluster endpoint, receiver first on ties, in child order until the
descendant sets are disjoint or both endpoints are triangles. Drop pairs of
triangles on the same patch, just as phase 1 does, including the two roots of
a quadrilateral. Treat facing and twin/exclusion rules exactly as the existing
triangle path once both endpoints are triangles. No cluster-level facing or
occlusion sample alone can discard a pair. A receiver split replaces a link by
one link per receiver child; a source split replaces it by one per source
child. This partition maintains exactly one representation of each eligible
ordered leaf pair, with no self-interaction or double counting. A split
triangle retains its place in this tree; do not rebuild cluster membership.

**Transport and refinement.** For a triangle/triangle link retain the
existing cubature, visibility classifier, form factor and error decision. For
any cluster endpoint use a fixed, bounded set of area-weighted representative
surface samples, selected deterministically from the descendant triangle roots
by cumulative area in face-index and root order; each sample carries its
surface position, normal, patch and weight. Precompute this set per cluster,
using the same fixed sample count at every thread count. Compute the weighted
pair kernel `max(0,n_r·d) max(0,-n_s·d)/(pi |d|^2)` with the source area,
normalizing receiver weights to sum to one. This is an isotropic aggregate:
one area-mean radiance per source cluster, with sampled surface orientations,
not an oriented radiance basis. Trace visibility through `SceneQuery` between
the sampled surfaces, with the same endpoint patch and twin exclusions as
triangle rays. The samples are deterministic and worker scratch is private.
Never trace to an arbitrary point in empty cluster space. Near-coincident
samples, overlapping bounds, or an endpoint inside the other's bounds force
cluster subdivision before the kernel is evaluated.

Use the receiver samples' minimum and maximum visible point form factors,
and the source cluster's componentwise radiance extrema, in the nonnegative
estimate `rho_max * (B_max F_max - B_min F_min)`; use the patch reflectance
for a triangle receiver and the componentwise maximum descendant reflectance
for a cluster receiver. Compare the maximum color component with the existing
power threshold `maxSelfEmittedPower * linkErrorThreshold / (pi * receiverArea)`.
Use total descendant area for a receiver cluster. Clamp sampled factors to the
same physical range as the triangle path. These are sample-based estimates,
not mathematically conservative visibility or form-factor bounds: in
particular a thin occluder or an unsampled light can be missed. Do not delete
a cluster link solely because its sampled factor is zero. If the source has
nonzero maximum radiance but the selected samples miss all emitting/radiating
descendants, force source subdivision; if cluster samples all return zero
while the source maximum is nonzero, force a cluster endpoint to subdivide.
This avoids treating an unobserved light as proven invisible, but does not
remove the general sampling limitation. (Superseded by decision 14 on 2026-12-15: these
forced subdivisions made the cluster links grow threefold per refinement
round from the second iteration on; a zero sampled transport now keeps the
link.) Retain zero-contribution links for
later iterations, since source radiance can change. A fully triangle pair may
use the existing visibility classification and culling behavior.

When the estimate exceeds the threshold, split the larger endpoint by surface
area, receiver on a tie, except that a partial triangle receiver with relevant
discontinuity segments takes the existing discontinuity split first. If the
chosen endpoint cannot split, try the other; triangle subdivision obeys the
existing minimum area and sliver guard. Clusters always split until their
children are exposed; the minimum triangle area does not suppress cluster
splits. The existing round limit remains a hard stop, with a reported count of
links still requesting refinement. Shadow regions are used only when both
endpoints are triangles and the source lies on a source polygon; cluster links
always sample rays. The fixed sample count, link count, rays, unresolved links,
and time of each pass are reported for DM13. Accuracy and the cost of this
sampled approximation must be checked against phase 1 and the golden image in
DM11; no claim of an exact error bound or guaranteed speedup is made.

**Parallel ownership and Jacobi.** The immutable previous-iteration radiances,
extrema, topology and sample sets are shared during evaluate and gather. In
each round assign one task per receiver node with links, in stable node-id
order. A task alone writes that node's decisions and gather result; worker
request buffers are private. At the barrier, merge split requests, deduplicate
and create requested triangle children serially in stable tree order. Cluster
children already exist. For relinking, a receiver task writes only a private
ordered output buffer, including entries destined for child receivers; after
the barrier a deterministic serial merge orders entries by destination id,
parent link order and child order. Thus simultaneous parent and child tasks
never append to the same list. Newly created links are evaluated in the next
round. Gather sums each receiver's links in their stable order using only the
previous radiances; visibility and form factors are not recomputed in gather.

After gather, push accumulated received light from the cluster root to the
patch roots in parent-to-child order, then through each triangle tree. At a
triangle leaf compute `new = emission + reflectance * received`; pull the new
area-weighted means and componentwise extrema up through triangle and cluster
nodes in fixed child order. Use separate old and new buffers until all gather
tasks finish and the complete pull is done; swap at a barrier. Patch subtrees
can be pushed and pulled in parallel after the cluster prefix has been pushed;
cluster reductions occur in deterministic postorder. This prevents in-place
updates from mixing Jacobi iterations and gives the same arithmetic order at
1, 2 and 72 threads. Each worker owns its `WorkerScratch`, including clipper,
ray hit store and scene-query workspace.

**Local reconstruction.** Method A continues to use the solved triangle leaf
values. For B and D, sum the node's triangle-leaf and triangle-ancestor links
as before. Also walk its patch and cluster ancestors once and add the gathered
contribution of each ancestor's own links, stored before the final swap. That
contribution is constant over the receiver cluster: it is not recomputed once
per local node or expanded into all descendant source triangles. A link from a
triangle receiver to a source cluster likewise uses its stored cluster
contribution, constant over that receiver triangle. Triangle-to-triangle links
retain the point form factor and method D visibility resampling. Apply the
patch's emission and reflectance once after summing all incoming terms. Each
link appears at exactly one receiver level and is included once, so receiver
and source cluster links are neither omitted nor double counted. The stored
contributions correspond to the same source-radiance snapshot used for the
last gather, rather than a mixture of iterations. This is an approximation for
far links; DM12 compares smooth cube and classroom images and local-pass time.

**Implementation checks.** Alongside the gates in DM11 and DM12, exercise an
empty scene, one patch, two roots on one quadrilateral, overlapping hierarchy
bounds, an emissive patch hidden among dark cluster members, an occluder, and
multiple reflectances. Check coverage of directed leaf pairs after exhaustive
refinement on a small scene, energy averaging for a constant field, no
self-links, stable ordered links and images across thread counts, and that
cluster contributions in the local pass occur exactly once. Compare to the
phase 1 solver and report image differences and timings; the sample-based
estimate must not be presented as a proven bound.

#### DM12: local-pass measurements

On the 72-thread Xeon Gold 6154, with the corpus cameras, 11 iterations,
source level 1, Delaunay local triangulation and shading D, both images were
rendered at 1920 × 1080. The local-pass time is the solver's
`getLocalSeconds()`, read after `buildLocalPass()` by a temporary Linux
`LD_PRELOAD` timing wrapper. The cube image was byte-identical with and
without the wrapper. CPU is user plus system; peak RSS and wall time include
the entire process and image output. These are single runs, not a benchmark
distribution.

| Scene | Global pass (s) | Local pass (s) | Local triangles | Wall (s) | CPU (s) | Peak RSS (GiB) | Normalized RMSE vs Galerkin golden |
|---|---:|---:|---:|---:|---:|---:|---:|
| 01 cube | 2.505 | 0.178 | 7907 | 3.51 | 17.77 | 0.137 | 0.010949 |
| 07 classroom | 197.001 | 258.534 | 2704263 | 468.56 | 12259.27 | 9.301 | 0.015083 |

The classroom finished all 11 iterations with 310792 elements, 14988150
links (374465 cluster links), 273487 discontinuity segments and 1971
unclassified receiver/source pairs. The unclassified pairs fall back to ray
sampling; no causal link between them and the image artifacts has been
established. Triangular intensity artifacts are visible on the classroom walls
and ceiling compared with the Galerkin golden. Investigate their cause with the
DM13 measurements and DM14 profiling before the phase 2 acceptance decision;
the aggregate RMSE does not establish that the image is visually acceptable.
The previous non-clustered classroom smooth run was stopped in its local pass
after nine minutes, so it is not a completed like-for-like timing baseline.
The generated images and logs are under `cpp/output/dm12/` and are not golden
references.

`cpp/scripts/discontinuityClusterTest.sh` now checks that methods B and D add
the inherited cluster contribution, triangle-ancestor contribution and leaf
contribution once, and combine them with a triangle link; it also checks that
method A returns the leaf value. The cluster convergence/gather and segment
tests pass. No production code was changed in this measurement step.

#### DM13: measurements in progress

Started 2026-12-14. A sequential queue runs the eight corpus scenes with
Galerkin `parallel-jacobi` and discontinuity meshing at source levels 1 and
2, using 72 threads, the corpus cameras and iteration counts, smooth image
output and a 600-second, 24-GiB virtual-memory limit per run. The queue
snapshots the executable, libraries and complete `etc` scene tree; their hashes,
the Git revision, run logs, images, per-run status, `/usr/bin/time` results and
image RMSE against the corresponding Galerkin run are in
`cpp/output/dm13-20261214T083322Z-QzcW1E/`. A Linux-only interposer reads the
solver's local-pass time and triangle count without modifying the image. Each
run's status is written separately, including failures and timeouts. This is
an initial observation, not the completed DM13 comparison table.

| Scene | Method | Wall (s) | CPU (s) | Peak RSS (MiB) | Elements | Links | Clusters | Segments | Local pass (s) | RMSE vs Galerkin |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 01 cube | Galerkin | 1.22 | 14.50 | 141.86 | 5364 | 41105 | 34 | — | — | — |
| 01 cube | DM level 1 | 3.50 | 17.81 | 140.21 | 12394 | 105748 | 132 | 125 | 0.179 | 0.010949 |
| 01 cube | DM level 2 | 4.23 | 21.57 | 143.68 | 12966 | 119932 | 132 | 693 | 1.065 | 0.012136 |

Each CPU value is user plus system time for the complete run; values are
single runs and include image output. For a live queue see `queue.status` in
the output directory. Remaining scenes and conclusions are pending.

#### DM13 sequential rerun (100 GB RSS guard)

Each scene runs its Galerkin, level 1 and level 2 measurements sequentially,
with the existing 600-second limit per measurement. The process-group RSS is
sampled every 0.2 s and the group is killed above 100,000,000,000 bytes;
peak RSS below is the sampled aggregate. Run logs and individual `/usr/bin/time`
measurements are in `cpp/output/dm13-sequential-20261214/`. The executable and
inputs are the snapshot documented above. A killed scene is recorded before
advancing to the next scene.

| Sub-phase | Status | Wall (s) | Peak aggregate RSS (GiB) | Individual results |
|---|---|---:|---:|---|
| DM13.01 | completed | 9.28 | 0.147 | galerkin: 0; level1: 0; level2: 0 |
| DM13.02 | finished with failures | 1241.07 | 80.402 | galerkin: 0; level1: 124; level2: 124 |
| DM13.03 | finished with failures | 1227.99 | 75.904 | galerkin: 0; level1: 124; level2: 124 |

Review of the surviving sequential-run records after the system failure:

| Scene | Started | Completed | Interrupted or missing |
|---|---|---|---|
| 01 cube | Yes | All three methods exited 0 and produced images. | No interruption recorded. |
| 02 corridor | Yes | Galerkin exited 0. | Levels 1 and 2 timed out after 600 seconds (status 124). |
| 03 hospital | Yes | Galerkin exited 0. | Levels 1 and 2 timed out after 600 seconds (status 124). |
| 04 office 1 | Yes | Galerkin exited 0. | Level 1 started but has no exit status; level 2 has no start record. |
| 05 office 2 | No evidence in this run. | No evidence. | No evidence. |
| 06 office 3 | No evidence in this run. | No evidence. | No evidence. |
| 07 classroom | No evidence in this run. | No evidence. | No evidence. |
| 08 soda | No evidence in this run. | No evidence. | No evidence. |

The last recorded run was `04_level1`: its log reports one completed
iteration and the start of the next, but its timing file is empty and no
status was recorded. This identifies where the records stopped, not the cause
of the system failure. The level 1 `/usr/bin/time` records for scenes 02 and
03 report peak RSS of 84,301,636 and 79,835,592 KiB respectively. The actual
`scene-runner.sh` used for this rerun did not apply the 24 GiB virtual-memory
limit mentioned in its comment. No kernel out-of-memory, killed-process,
panic or lockup message was found in the preceding boot's journal; the cause
remains unconfirmed. Results from the earlier DM13 queue are separate from
this rerun.

The owner instructed us not to run these tests again after the system failure.
Investigate the existing logs and resource behavior before proposing any
further execution.

#### DM13 memory investigation (2026-12-15)

**Safety.** The machine freezes, without any kernel out-of-memory message,
when the allocated RAM approaches its 196 GB (no swap). `ulimit -v` and a
sampling supervisor are not reliable guards. Every run below was started
under a kernel-enforced cgroup limit,
`systemd-run --user --scope -p MemoryMax=<n>G -p MemorySwapMax=0`, with a
`timeout`. A test allocation over the limit was killed at once. The corridor
run that reached the limit was killed by the cgroup's out-of-memory killer at
48 GiB, and the rest of the system was unaffected.

**Leaks and memory errors: none found.** Valgrind memcheck on the cube
(level 2, 3 iterations, 1 thread, local pass and image included): 0 errors,
"All heap blocks were freed -- no leaks are possible" (1,216,888 allocations,
333 MB in total). The same on office2 (level 1, 2 iterations, 1 thread, no
image; 15,555 elements, 65,582 cluster links): 0 errors, no leaks
(1,608,873 allocations, 1.23 GB in total). Valgrind massif on the cube (level 2, 11 iterations): a peak
of 148 MB, flat after the first iteration, dominated by the screen buffers.
Valgrind is not usable on corridor or office1 (a single iteration needs
about 13,000 CPU seconds without instrumentation), so the large scenes were
measured with a temporary, uncommitted per-round instrumentation in a copy of
the sources (scratchpad build; production code unchanged). It reports, after
every refinement round, the resident memory, elements, triangle and cluster
links, stored segments and which rule of `ClusterRefinement::decide` and of
the triangle `decide` took each decision.

**Every scene completes iteration 1; the growth is in iteration 2.** In
iteration 1 only the emitters have radiance; from iteration 2 every
reflecting surface does. Corridor, level 1, 72 threads, current code:

| Point | Time (s) | RSS (GB) | Elements | Triangle links | Cluster links | Rule 1 | Rule 6 | Error rule KEEP |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| after location | 145 | 0.6 | 31,662 | 0 | 1,043,064 | — | — | — |
| end of iteration 1 (29 rounds) | 182 | 1.6 | 155,264 | 1,991,467 | 1,945,662 | 0 | 0 | 1,945,662 |
| iteration 2, round 1 | 187 | 2.1 | 155,305 | 2,043,692 | 5,846,799 | 1,083,761 | 484,885 | 309,704 |
| iteration 2, round 2 | 203 | 5.1 | 155,512 | 2,110,743 | 19,709,686 | 3,496,449 | 1,530,179 | 647,097 |
| iteration 2, round 3 | 261 | 15.1 | 156,183 | 2,191,342 | 54,466,150 | 12,511,495 | 5,470,122 | 1,280,614 |
| killed by the 48 GiB cgroup | 396 | 48 | | | | | | |

The cluster links triple every round while the elements barely change. The
stored discontinuity segments, over every node of every element tree, are
2.7 million (about 130 MB): the per-node segment copies are not the cause.

**Cause 1, an implementation bug against the approved DM10 design.**
`ClusterRefinement::decide` splits a link, before any error test, whenever
the source has nonzero radiance and the receiver (a cluster with any
descendant patch holding segments, or a triangle holding segments) is
"crossed" by discontinuities of any source (rules 1 to 3). DM10 says the
opposite: "When the estimate exceeds the threshold, split the larger
endpoint ..., except that a partial triangle receiver with relevant
discontinuity segments takes the existing discontinuity split first." With
every surface radiating, every link towards any patch with segments is
expanded to triangles regardless of its error. Moving rules 1 to 3 after the
error test (experiment A) reduced rule 1 to a few thousand decisions per round,
but the links still tripled:

| Corridor, experiment A | Cluster links | Rule 5 | Rule 6 |
|---|---:|---:|---:|
| iteration 2, round 1 | 4,857,216 | 116,216 | 1,076,696 |
| iteration 2, round 2 | 14,923,088 | 335,547 | 3,086,586 |
| iteration 2, round 3 | 40,978,335 | 840,981 | 11,728,739 |
| iteration 2, round 4 | 72,518,411 | 1,882,190 | 35,405,385 |

**Cause 2, a defect of the DM10 design itself (not in [LISC1993]).** Rule 6
("if cluster samples all return zero while the source maximum is nonzero,
force a cluster endpoint to subdivide") and rule 5 ("if the selected samples
miss all emitting/radiating descendants, force source subdivision") never
accept a zero sampled transport. With 4 samples per cluster, a zero is the
normal result for clusters that face away from each other or are mutually
hidden (separate rooms, the back of furniture), and after iteration 1 every
source has nonzero radiance. Such pairs are expanded until both ends are
triangles, where facing and visibility finally drop them: the clustering
degenerates into the quadratic pairing it was introduced to avoid. In
hierarchical radiosity with clustering ([SILL1995a]), a zero sampled
transport gives a zero error estimate and the link is kept. [LISC1993] has no
clustering at all; neither rule comes from it.

**Experiment B (rules 1 to 3 after the error test, rules 5 and 6 removed),
temporary build only:**

| Scene | Iterations | Result | Global pass (s) | Peak RSS (GB) | Elements | Links (cluster) |
|---|---:|---|---:|---:|---:|---:|
| 02 corridor | 3 | completed | 106 (+138 location) | 1.2 before the local pass | 210,051 | 6,356,191 (2,139,225) |
| 04 office1 | 11 | completed | 421 (+38 location) | 2.8 | 79,054 | 6,987,556 (6,346,716) |

office1 at level 1 is the run that was active when the machine failed on
2026-12-14. With experiment B its memory stays flat from iteration 2 to 11.
The images of experiment B have not been checked for missing light; the
removed rules exist to avoid an unobserved light being treated as invisible.

**CPU, measured with `perf` (the memory is solved, the time is not).**

- Global pass, office1, iteration 3, 30 s sample: 63% of the user time is
  in `ParallelJacobiSolver::workOnPhase`, on the instruction after the
  `lock xadd` of `nextClusterLink.getAndIncrement()`. The 72 workers
  contend for one atomic counter, once per cluster link (6.3 million links,
  every round). Work should be handed out in blocks.
- Local pass, corridor (experiment B, one iteration): about 55% shadow rays
  (BVH traversal and patch tests, from method D's 16 rays per partial link per
  node) and about 27% VITRAL's constrained Delaunay
  (`insertBoundary` 12%, `CsgDyadic` exact arithmetic 15%). Its memory was
  stable at 7.3 GB, but it did not finish within 950 s. This is DM14
  material.

**Minor findings.** The triangle `decide` splits a partial receiver
along its segments even when they belong to another source polygon
(`getNumberOfSegments() > 0` instead of the link's source); the counts are
small (at most a few thousand per round). The DM13 sequential runner had no
memory limit at all (`scene-runner.sh` dropped the `ulimit -v` of
`dm13Run.sh`, and its supervisor log is empty).

#### DM13 crash investigation 2 (2026-12-15, afternoon)

**What happened.** With the decision 14 fixes, `dm13Run.sh` ran the global
pass (level 1, no local pass, 64 GiB cgroup cap per run) of scenes 01-07
to completion. The machine then froze at 13:00:42, 41 s after 08 (soda) had
started its iteration 0 (discontinuity location), while two office1 runs
(32 GiB caps each) were also running: the caps added up to 128 GiB, far
below the 196.7 GB of RAM. A cgroup cap does kill an anonymous
over-allocation at once (verified again), so the freezing mechanism is
still unproven. The journal holds nothing but "perf: interrupt took too
long" (the NMI handler, a sign of extreme interrupt latency) shortly before
this freeze and the one of 2026-12-14; the evidence in `/tmp` was lost (it
is wiped at boot). There are no ECC errors (EDAC, 12 x 16 GB DIMMs, all
counters 0) and no thermal throttling; the cores idle at 63-65 C.

**Owner order (2026-12-15): scenes 02-08 are not run again until further
notice; only scene 01 (cube).** Every cube run now goes through
`cpp/output/dmCubeInvestigation/cubeRun.sh`: one run at a time, cgroup
`MemoryMax` without swap, `prlimit --as` (an over-allocation fails in
`malloc` at once, with no reclaim), a task limit and a timeout, and a
system recording with marks by mcpOsview (`/usr/local/src/mcpOsview`: a
recorder that writes `current.log` with `fdatasync` every 2 s, and every
sample when memory is short, plus an MCP server and a playback viewer).

Global pass of scenes 01-07 before the freeze (level 1, 11 iterations, 72
threads; RMSE against Galerkin; mean grey level of the images):

| Scene | Galerkin s | DM s | DM max RSS | RMSE | Mean grey Galerkin / DM |
|---|---|---|---|---|---|
| 01 cube | 1.3 | 3.9 | 0.13 GB | 0.0128 | 0.292 / 0.291 |
| 02 corridor | 40.6 | 343 | 1.75 GB | 0.0442 | 0.589 / 0.571 |
| 03 hospital | 24.1 | 527 | 2.92 GB | 0.1243 | 0.571 / 0.477 |
| 04 office1 | 14.7 | 402 | 2.82 GB | 0.3062 | 0.654 / 0.378 |
| 05 office2 | 2.1 | 7.2 | 0.15 GB | 0.0404 | 0.699 / 0.686 |
| 06 office3 | 5.2 | 174 | 1.28 GB | 0.0259 | 0.504 / 0.499 |
| 07 classroom | 29.8 | 127 | 1.07 GB | 0.0279 | 0.683 / 0.663 |

The memory of the global pass is under control. Office1 and the hospital
lose light, though (see "cluster transport bias" below).

**Cube measurements (main build, 2026-12-15).**

| Run | Elapsed | User / sys CPU | Max RSS | Notes |
|---|---|---|---|---|
| level 1, 1 thread | 6.0 s | 5.8 / 0.13 s | 150 MB | image identical to 72 threads |
| level 1, 72 threads | 3.6 s | 15.7 / 2.4 s | 141 MB | 12435 elements, 108317 links, converged by iteration 5 |
| level 2, 72 threads | 5.6 s | 130 / 2.6 s | 145 MB | 10 source polygons, 778 segments |
| level 3, 72 threads | 5.1 s | 93 / 2.5 s | 149 MB | 18 source polygons, 957 segments |
| level 2, 1 thread, 3 iterations | 25.9 s | 25.7 / 0.1 s | 153 MB | local pass alone 22.0 s |
| memcheck, level 2, 2 threads, 3 iterations | 19 min | | 320 MB | 0 errors; 1,566,160 allocations, all freed |

There is no leak and no growth on the cube. Two defects that the cube shows
only in miniature can explain failures on larger scenes:

1. **The location is brute force, and soda is the worst case.** For every
   (receiver, source polygon) pair, `DiscontinuityLocator::locateSource`
   scans every mesh of the scene for occluders, and emits an EV segment for
   every occluder vertex between the source and the receiver times every
   source edge, with no silhouette or visibility test; the VE segments are
   the edges of the unions of all occluders projected from each source
   vertex. The cost is O(sources x patches^2) tests, and the segments of a
   receiver grow as occluder vertices x source edges x sources, all built by
   72 workers at once. Soda (read statically, not run) has about 77,000
   patches (575 cylinders, 461 cones and 274 spheres tessellated with the
   default 5 divisions per quarter circle) and 5 spherical luminaires of
   about 200 non-coplanar quads each, so about 1,000 source polygons and
   77 million pairs: a receiver under the luminaires, behind some 10,000
   occluders, could produce on the order of 10^8 segments. Scenes 02-07
   have 1-130 source polygons. LISC1993 works with a few area sources and
   keeps only the significant events; it does not enumerate every occluder
   vertex for every source polygon.
2. **Thread churn.** `ParallelJacobiSolver::runPhase` creates and joins
   `numberOfThreads` threads for every phase of every round. A cube run at
   72 threads makes 25,920 `clone3` calls (strace), each with a stack
   `mmap`, `mprotect`, `madvise` and `munmap`: 71,419 TLB shootdowns and
   48,964 function-call IPIs, against 1 and 104 with one thread. Every
   shootdown interrupts all the cores that run the process. Each new thread
   also picks one of up to 576 glibc arenas, which fragments the heap
   across phases. Soda's Galerkin run (a different solver) spent 4209 s of
   system time against 3189 s of user time, which points the same way.

**Cluster transport bias (why office1 is dark).** `ClusterTransport` takes
the cosine of the sampled triangle at both endpoints, with 4 samples per
cluster, and its error estimate is the spread of the sampled values. A
cluster pair whose receiver samples face away (or are all hidden) gets
F = 0 and error 0 and is kept forever, while a pair with lit samples has a
large spread and is refined into accurate links: refinement selects the
underestimates, so light is lost in cluttered scenes. A receiver cluster
pushes what it gathers uniformly to its elements, which is the isotropic
model of [SILL1995a]; that model (and Galerkin's isotropic clusters) uses
the mean cosine, 1/4, at a cluster endpoint, so that only visibility can
make a sample zero.

**Shadow regions (uncommitted, cube only).** The penumbra used to be the
union of the vertex shadows S_v minus their intersection; with a large
source or a near occluder the vertex shadows do not overlap, and points
that see part of the source were classified as fully lit. The outer bound
of the penumbra is now, per convex occluder patch, the convex hull of the
occluder projected from every source vertex in front of the receiver; the
umbra stays the intersection of the S_v. The region classification is
trusted only for level 1 sources: the level 2 and higher sources are large
reflectors, often touched by their occluders, and use shadow rays. Cube,
shading D: level 1 RMSE against Galerkin 0.01087 (was 0.01089), level 2
0.01132 (was 0.01194), and the image is identical at 1 and 72 threads.

**Proposed next steps (for the owner).**

1. Bound the location: occluders through the scene index (a shaft between
   source and receiver) instead of every mesh; per pair, a limit on the
   occluders and on the EV segments, beyond which the pair is
   unclassified (shadow rays); sources grouped per luminaire.
2. A persistent pool of workers for the phases (created once per solve).
3. An in-process memory guard (the solver checks its own resident memory
   between phases and stops cleanly over a budget), and `prlimit --as` in
   every runner.
4. Isotropic cluster transport (mean cosine 1/4 at cluster endpoints).
5. Then, with the owner's authorization, the location alone on soda (count
   only, one thread, small caps), before any full run of scenes 02-08.

#### Steps 1 to 4 results (2026-12-15, evening; decision 15)

Every run under `output/dmCubeInvestigation/cubeRun.sh` or
`corridorRun.sh` (cgroup 8 GiB without swap, `prlimit --as` 24 GiB,
timeout, in-process guard for the corridor at 6 GiB), recorded by
mcpOsview with marks. A baseline of the cube (segments, elements after
every iteration, image; levels 1 and 2, 72 threads) was taken with the
binary before the changes.

| Check | Result |
|---|---|
| Step 1, occluder index and budgets, cube L1/L2 | segments, elements and image byte-identical to the baseline |
| Budgets forced to 1 occluder / 4 segments (temporary build) | 345 unclassified pairs, segments rolled back, no failure |
| Luminaire limit forced to 0 (temporary build) | 0 source polygons, solve completes |
| Step 2, worker pool: threads created, cube L2 t72 | 71 (was 25,920) |
| TLB shootdowns / CAL IPIs, cube L1 t72 | 7,750 / 11,428 (were 71,419 / 48,964) |
| Elapsed, cube L1 / L2 at 72 threads | 3.18 s / 4.23 s (were 3.77 s / 4.72 s) |
| 1 thread against 72 threads, cube L1 | image and elements identical |
| Step 3, guard at 0.005 GiB | stops after 0.08 s, exit status 3, message |
| Guard cost | /proc/self/statm read at most every 10 ms and after every phase (a read per patch cost 17k system calls and doubled the system time) |
| Step 4, isotropic cluster transport, cube L1 | RMSE against Galerkin 0.0394 (was 0.0109), darker (0.290 against 0.302), large flat triangles on the floor and walls, 12,091 elements (was 12,435); L2 0.0119 (was 0.0113). Reverted: the cube is again byte-identical to the baseline |

The isotropic cosine underestimates the transport, and therefore the
error, of the cluster links between flat clusters that face each other
(walls, cube faces), so their refinement stops early; the sample cosines
of the triangles are kept.

Corridor (scene 02, `--discontinuity-meshing-local-pass none`):

| Run | Elapsed | User / system | Max RSS | RMSE against Galerkin (3 iterations) |
|---|---|---|---|---|
| 1 iteration, 16 threads | 52 s | 231 s / 11 s | 0.91 GiB | 0.171 (not converged) |
| 3 iterations, 72 threads | 1 min 51 s | 755 s / 39 s | 1.18 GiB | 0.0452 |
| Galerkin, 3 iterations, parallel Jacobi, 72 threads | 22 s | 349 s / 434 s | 0.95 GiB | reference |

Location 8.4 s at 16 threads; 114 source polygons, 45,839 segments,
298,426 unclassified pairs (shadow rays), 3.4 to 6.9 million links, 2.0
to 2.2 million cluster links, 144k to 187k elements. During the whole
session the machine peaked at 13.1 GiB used of 187.6, with no memory
pressure, no OOM kill, no throttling and no ECC error. The Galerkin engine
itself spends more system than user time on the corridor (and did on soda:
4209 s against 3189 s). The cause is futex contention on a few global locks,
not thread creation nor NUMA balancing: see `doc/galerkinOptimizationPlan.md`.
That plan is outside this one (the Galerkin engine stays unchanged).

#### Unclassified corridor pairs and the local pass (2026-12-15, night)

The statistics now give the unclassified pairs by cause
(`DiscontinuityTable::UnclassifiedCause`). On the corridor (15,984 patches,
114 source polygons, about 1.8 million pairs) the 298,426 unclassified
pairs were 297,679 over the occluder budget, 747 abandoned clips and none
over the segment budget. The candidates were only filtered by the box of the
source and the receiver, which in a corridor lit from the ceiling holds most
of the tessellated objects. The location now also requires each occluder to
meet the shaft, the convex hull of the source and the receiver
(`DiscontinuityLocator::shaftPlanes`, `insideShaft`). A patch outside it
cuts no segment between them, so the result does not change: the cube is
byte-identical to the baseline at levels 1 and 2.

| Corridor, 1 iteration, 72 threads | Box only | Box and shaft |
|---|---|---|
| Unclassified pairs: occluder budget | 297,679 | 5,649 |
| Unclassified pairs: abandoned clip | 747 | 18,510 |
| Discontinuity segments | 45,839 | 859,626 |
| Shadow rays | 72.1 million | 47.1 million |
| Location time | 3.3 s | 8.7 s |
| Max RSS | 0.93 GiB | 1.30 GiB |

The pairs that are now located bring more Weiler-Atherton clip failures:
18,510 abandoned clips, which fall back to shadow rays.

Local pass `delaunay` on the corridor (72 threads, guard 6 GiB):

| Run | Elapsed | Max RSS | Local pass | RMSE against Galerkin (3 iterations) |
|---|---|---|---|---|
| 1 iteration | 1 min 25 s | 4.4 GiB | | 0.094 (not converged) |
| 3 iterations | 2 min 18 s | 4.7 GiB | 22.2 s, 14.1 million triangles | 0.0420 (0.0452 without the local pass) |

The local pass makes most of the memory (about 3.5 GiB of the 4.7). The
image is smooth, but it still has thin dashed dark lines along the ceiling
edge and some vertical seams on the walls.

#### Weiler-Atherton abandoned clips (2026-12-15, night)

A temporary instrumentation (removed; the VITRAL subset is unchanged)
classified the corridor abandons. None came from the 5000-node guards of the
intersection loops. All were cycles of the output traversals, with small
operands (median 10 and 4 vertices): shadow pieces clipped to the same
convex receiver outline, with overlapping collinear edges and touching or
nearly coincident vertices. The location produces these contacts by
construction.

| Operation | Inner traversal cycle | Outer traversal cycle |
|---|---|---|
| `clipPolygons`, umbra | 1,670 | 6,808 |
| `clipPolygons`, penumbra | 320 | 6,343 |
| `unionPolygons`, reported | 1,005 | 3,125 |
| `unionPolygons`, **not reported** | 440 | 4,998 |

**VITRAL bug:** `unionPolygons` calls `clipPolygons` twice, and the second
call resets `lastClipAbandoned`. An abandoned first clip is therefore not
reported, and the union is incomplete. The location then uses an incomplete
S_v or penumbra bound as if it were valid (5,438 unions in one corridor
location). An abandon that is reported only costs shadow rays. One that is
not reported can misclassify a region: a missing shadow or a light leak.

The 40 first cases and a harness are in
`cpp/output/dmCubeInvestigation/waCases/` (README there). The rpk subset
clipper abandons all 40. An uncommitted rework of the clipper in the VITRAL
checkout (2026-12-15, overlapping edges) abandons 24 and still loses the
flag in `unionPolygons` (15 cases).

Open: the VITRAL clipper fixes (the union flag, the degenerate contacts),
then a subset refresh; the seams of the local pass; the memory of the local
pass before larger scenes; soda still not allowed.

### Phase 3: features, one at a time (after the phase 2 commit)

Each feature is added to the clustered method behind its own option, off by
default, and measured on the same scenes `01` to `08` against the phase 2
results (time, memory, links, image difference):

| Step | Feature | Question |
|---|---|---|
| DM16 | Importance ([SMIT1992]) | Does it reduce the work for a given view without visible loss? |
| DM17 | Shooting (progressive refinement) | Does it reach a useful image sooner than Jacobi gathering? |
| DM18 | Owner's decision: which features stay, and which implementation is kept | Recorded in this plan |

Ports (Java, TypeScript, Turbo C++) come after phase 3, by owner decision.

## Risks

- Weiler-Atherton and degenerate contacts: in `cube.mgf` the box footprints
  coincide with floor edges and the shadows from the source vertices touch
  the box bases. Mitigation: the unclassified fallback (rays), and the
  synthetic scene before the cube.
- Slivers from cuts along nearly parallel segments: sliver guard, and the
  local pass does not depend on the shape of the global elements.
- Many segments: EV segments clipped to the penumbra; [LISC1993] section
  7.1 found the worst case pessimistic (about 11 segments per polygon).
- Cost of shading method D: rays only to the sources of level ≤ N
  ([LISC1993] table 1: at level 1, D costs little more than B).
- Large scenes without clustering: the initial links grow with the square
  of the number of patches, so the larger scenes of the efficiency set
  (`soda` above all) may exceed time or memory in phase 1. That result is
  recorded as such; it is the measurement that phase 2 (DM13) answers.
  Measured in DM8: confirmed (decision 10).
- Source levels ≥ 2: many large secondary sources; measured in DM8, not
  optimized in phase 1.
