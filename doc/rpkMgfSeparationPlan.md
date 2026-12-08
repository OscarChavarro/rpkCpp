# Separating MGF parsing from scene construction

> Current status (owner decision, 2026-12-06): binary scene persistence has
> been removed from all four ports. `io/bin`, `MgfSceneBuilderPair`, the
> binary import/export options and automatic binary fallback no longer exist.
> MGF support is required in every build. The binary-format steps and gates
> below are historical records; `scripts/mgfOracle.sh` now compares only
> MGF exit statuses, diagnostics and scene statistics.

Status: S0–S7 done in the four ports (2026-12-06), not committed yet.
S8–S11, the binary format decoupled from RenderPark (decision D2 of §6),
are planned and not started. See the progress table at the start of §5.

The MGF reader of RenderPark parses the format and builds RenderPark's
model in the same handlers:

- `RpkVertex`;
- `Patch`, with its twins;
- `MeshSurface` and `Compound`;
- `RpkMaterial`.

This plan puts a builder interface between the two halves. After it:

- the parser (`io/mgf`, `io/context`) depends only on the `java::` layer and
  VITRAL types;
- the RenderPark model is built by one implementation of that interface.

The model it builds is the same down to the byte. This is step 7 of
VITRAL's `doc/renderingConvergenceRoadmap.md` (§8), first half. Moving the
parser into VITRAL `io` and writing a second builder that produces a
`SimpleScene` are follow-up work, out of scope here.

## 1. Current state

Measured on `cpp/` at `f73255a8`.

The reader has 66 files:

- 22 in `rpkBase/.../io/mgf`;
- 44 in `rpkBase/.../io/context`.

It is about 6 000 lines. Entry point:
`MgfParserLoader::readMgf(fileName, ParseRuntimeContext *, epsilon)`, called
by `SceneBuilder::sceneBuilderReadFile`. It returns a `ParseSnapshotContext`,
which `BinaryModelSerializer` writes for `-obf` and which
`BinaryModelDeserializer` rebuilds for `.bin` input.

Where the parser creates or touches RenderPark objects:

| Place | What it builds or reads |
| --- | --- |
| `MgfVertexFaceEntitySupport::getVertex`, `installPoint`, `installNormal`, `installVertex` | `Vector3Dd` points and normals in the current surface lists; `RpkVertex` with an empty patch list. `VertexContext::vertex` caches the `RpkVertex *` |
| `getBackFaceVertex` | The back vertex of a two-sided material: a negated normal and a new `RpkVertex`, linked through `RpkVertex::back` |
| `newFace` | `new Patch(n, v1, v2, v3, v4, epsilon)`, with the first and third vertices swapped when the transform reverses orientation; appended to the current face list |
| `newFace` | `context->radianceMethod->createPatchData(face)` when `face->getMaterial() != nullptr`. A new `Patch` has no material until `MeshSurfaceVisitor::initializeFacesDefaults`, so the call never runs, in all four ports |
| `handleFaceEntity`, `doComplexFace` | Face and twin pairs (`setTwin`). The back vertices of the whole polygon are created before its faces, interleaved with the front vertices (`v0, back0, v1, back1, ...`), even when the polygon then turns out degenerate |
| `MgfObjectNameSupport::mgfObjectNewSurface`, `mgfObjectSurfaceDone` | The four surface lists, and a `MeshSurface` per surface with faces (or the lists are discarded). `MeshSurfaceVisitor::initializeFacesDefaults` gives each face the mesh material. The object name comes from the input line when it starts with `o ` |
| `handleObjectEntity`, `push/popCurrentGeometryList` | The geometry stack, and a `Compound` per non-empty object; `allGeometries` for deletion |
| `MgfMaterialEntitySupport::mgfGetCurrentMaterial`, `materialLookup`, `mgfMaterialChanged` | MGF colors to RGB (CIE, monochrome), range checks with warnings, luminous efficacy, roughness to Phong exponent, three `PhongLobe`s, then an `RpkMaterial` in the material list. Lookup is by name through that list |
| `MgfParserLoader::readMgf`, `mgfBuildModel`, `mgfFreeMemory` | The geometry list, the snapshot (parser state and model outputs mixed), and the deletion of geometries and materials |
| `ParseRuntimeContext`, `GeometryAssemblyContext`, `MaterialSelectionContext`, `ParseOptionsContext`, `ParseSnapshotContext`, `VertexContext` | Headers that include `Patch`, `RpkVertex`, `RpkGeometry`, `RpkMaterial`, `RadianceMethod` |

The application also uses the parser context as storage of its own:

- `RpkApplication` keeps the selected radiance method in
  `mgfContext->radianceMethod`, deletes it from there, and hands it to the
  debug tools;
- it sets the initial material (`mgfContext->currentMaterial =
  &defaultMaterial`);
- `SceneBuilder::sceneBuilderApplyModelToMgfContext` copies a deserialized
  snapshot back into the parser context.

What already sits on the right side and stays in the parser:

- tokens, entities, includes, transforms;
- colors and the CIE conversion;
- the VITRAL primitive tessellation, which emits `v` / `n` / `f` entities
  back into the parser:
  - `MgfVitralPrimitiveTessellator`;
  - `MgfBoundaryFaceEmitter`;
  - `MgfSurfaceNormalModel`;
- faces with holes;
- the convexity test and the split of concave faces.

The other ports have the same structure, with fewer files in Java (13 in
`io/mgf`) and TypeScript (14). Turbo C++ mirrors C++ (26 + 42 files). All
four have the dead `createPatchData` call and the `-obf` export.

## 2. Target

```
io/mgf, io/context            parser: MGF syntax, contexts, transforms, colors, primitive tessellation,
                              polygon validation and splitting. Depends on java::, VITRAL and the builder interface
io/mgfBuilder/                builder interface, VITRAL / java:: types only (own package since S10, see S11):
  MgfSceneBuilder             the interface (abstract class)
  MgfMaterialDefinition       value object: name, emission / reflection / transmission lobes, refraction index, sidedness
  MgfSceneBuilderPair         forwards every call to two builders (S9)
io/mgfRpk/                    RenderPark builder: RpkVertex, Patch and twins, MeshSurface, Compound, RpkMaterial,
                              geometry stack, owned lists
io/bin/                       scene build file: the builder calls, written and replayed (S8, S9)
```

The C++ port uses `io/mgfRpk` (decision D1 still open: it could also be
`skin/mgf`). The
rule that matters is that nothing under `io/mgf` or `io/context` includes:

- `Patch`, `RpkVertex`;
- `RpkGeometry`, `MeshSurface`, `Compound`;
- `RpkMaterial`;
- `RadianceMethod`, `Scene`;
- any other `rpkBase` model header.

### 2.1 The builder interface

One call per decision the parser takes today, in the order it takes them.
That order is what keeps the patch and vertex numbering, the list order and
therefore the `-obf` bytes unchanged. As implemented in C++
(`io/mgfBuilder/MgfSceneBuilder.h`, in `io/mgf` until S11):

```cpp
class MgfSceneBuilder {
  public:
    static constexpr int OBJECT_CLOSED_WITH_GEOMETRY = 0;   // results of endObject
    static constexpr int OBJECT_CLOSED_EMPTY = 1;
    static constexpr int OBJECT_STACK_UNDERFLOW = 2;

    virtual ~MgfSceneBuilder() {}

    // Materials: handle = definition index from 0; -1 is the builder's initial material
    virtual int defineMaterial(const MgfMaterialDefinition *definition) = 0;   // the builder copies the lobes
    virtual void selectMaterial(int materialHandle) = 0;

    // Surfaces (a run of faces with one material) and objects ('o' scopes)
    virtual void beginSurface() = 0;
    virtual bool endSurface(const java::String &objectName) = 0;   // true: kept (it had faces)
    virtual bool beginObject() = 0;                                // false: nested too deep
    virtual int endObject() = 0;
    virtual void beginScene() = 0;
    virtual void endScene() = 0;                                   // what is open at top level is the scene

    // Vertices, created lazily when a face first uses them in the current transform
    virtual int addVertex(const Vector3Dd &point, const Vector3Dd *normal) = 0;
    virtual void addBackVertex(int vertexHandle) = 0;              // once per vertex, two-sided materials
    // A triangle or convex quadrilateral, already split by the parser
    virtual void addFace(int numberOfVertices, const int *vertexHandles, bool reversed, bool withBackFace) = 0;
};
```

Semantics the RenderPark builder (`io/mgfRpk/MgfRpkSceneBuilder`) reproduces
exactly:

1. **`addVertex`**: appends the point, the normal (if any) and an
   `RpkVertex` to the current surface lists, in that order. The parser keeps
   the returned handle and the transformed point in `VertexContext`
   (`vertexHandle`, `vertexPoint`, instead of `RpkVertex *`), with the same
   reuse rules (`clock`, `xid`, null normal). A vertex may be reused by
   later surfaces, as before.
2. **`addBackVertex`**: the parser calls it right after resolving each
   vertex of a face with a two-sided material, which keeps the
   `v0, back0, v1, ...` interleaving, also for faces it then drops as
   degenerate.
3. **`addFace`**: creates the face, with the first and third vertices
   swapped when `reversed`; with `withBackFace` it creates the twin over the
   back vertices in reverse order, also through the swap, and links both.
   The parser computes face normals, convexity and the split of concave
   faces on the transformed points it keeps, and compares vertices by
   handle.
4. **`endSurface`**: builds the `MeshSurface` only when the surface has
   faces, otherwise discards its lists. The parser keeps the `o `-line
   object name rule, passes the name and clears it when the surface is kept.
5. **Materials**: `mgfGetCurrentMaterial` builds an `MgfMaterialDefinition`
   (name, the three `PhongLobe`s or null, refraction index, sidedness); the
   parser keeps the definitions for `materialLookup`, the `clock` logic and
   the sidedness test. The initial material is the builder's handle -1; the
   application gives its name and sidedness to the parser
   (`MaterialSelectionContext::setInitialMaterial`) and the `RpkMaterial` to
   the builder.
6. **Errors and warnings** stay in the parser, with the same texts (the
   nesting error now names `MgfRpkSceneBuilder::MAXIMUM_GEOMETRY_STACK_DEPTH`).

The snapshot (`ParseSnapshotContext`) keeps its fields and its binary layout.
It moved to `io/mgfRpk`, because it includes the model headers;
`MgfRpkSceneBuilder::buildSnapshot` fills it from the parser context and its
own lists, and `applySnapshot` takes the geometry and materials of a
snapshot read from a binary model. Changing the binary format is out of
scope.

## 3. Gates

| Gate | Check | When |
| --- | --- | --- |
| G-build | Clean build of the port with no errors and no warnings (`-Wall -Wextra -pedantic` in C++ and Turbo C++; the Java incubator warning of the native random generator was accepted until that generator was removed on 2026-12-08, see `java/README.md`); class audit; no `friend` | Every step |
| G-model | `-obf` byte-identical against the baseline build of the same port for every fixture of §4 and every corpus scene except `08_soda` | Every step from S2 on |
| G-errors | One scene per faulty line: same messages, same exported model as the baseline | S2, S3d, end of each port |
| G-deps | No `rpkBase` model header under `io/mgf` or `io/context` (grep); DGA `analyze_grouping` of the port with 0 red relations, and no edge from the parser groups to the builder or model groups | End of S3, and of each port |
| G-images | Port corpus (`scripts/runCorpus.sh`, `scripts/testReviewResults.sh`): C++ AE = 0 against `cpp/etc/goldenImagesForTests`, the other ports with their `--exact` / `--golden` gates. One port and one scene at a time | End of each port |
| G-time | MGF reading time ("Reading took") of `02_corridor` and `08_soda` (read only: `-iterations 0 -batch`) within the spread of the baseline | End of the C++ port |

Baseline: the outputs of the build that closes S0, recorded once with
`scripts/mgfOracle.sh --record <dir>` (`RPK_BIN` and `RPK_LIB_DIR` select the
saved baseline binaries, or a `git worktree` build of the S0 commit). The
script reads the scenes through short relative paths from the port folder,
as the corpus does.

## 4. Fixtures

The corpus scenes miss several MGF features and nearly every error path:

- torus, prism;
- `fh`, `cct`, `cmix`;
- `td`, `ts`, `ir`;
- `xf` arrays.

The parser-to-builder event order, which this plan relies on, needs these
extra cases:

- two-sided and one-sided materials mixed in one object;
- a material change in the middle of an object;
- a material redefined after use (`clock`);
- convex quadrilaterals;
- concave quadrilaterals and polygons with more than four vertices;
- a face with holes (`fh`);
- a degenerate face with a two-sided material (back vertices created, no
  face);
- a mirroring transform (`xf -mx`, which reverses orientation);
- the same named vertex under two transforms, and across two surfaces;
- vertices without normals;
- nested named objects;
- an empty object;
- `o` without a name at top level (underflow);
- every primitive, each in a reversing and a non-reversing transform;
- `i` includes, with transforms;
- `c` / `m` / `v` templates.

They are in `etc/mgfOracles/` (shared by all ports):

| Files | Contents |
| --- | --- |
| `f01_materialsAndSides.mgf` | `cxy`, `cspec`, `cct`, `cmix`, color and material templates, `sides`, `rd` / `rs` / `td` / `ts` / `ir` / `ed`, out-of-range reflectance, material change inside an object, material redefinition |
| `f02_faces.mgf` | Convex and concave quadrilaterals, a pentagon, `fh`, degenerate faces with one- and two-sided materials, `xf -t`, `-mx`, `-my`, `-rz` with `-s`, vertices without normals, vertex redefinition |
| `f03_primitives.mgf` | `sph`, `cyl`, `cone` (also with a zero radius), `ring` (also a disk), `torus`, `prism`, plain and under `xf -mx` |
| `f04_objectsAndIncludes.mgf`, `f04_included.mgf` | Nested and empty objects, `xf -a` arrays, `i` with and without transforms, vertex templates |
| `e01` to `e17` | One faulty line each (undefined references, argument count and type, unknown entity, context underflow, missing include, unclosed objects, two-vertex face, bad `ir`, a face after an empty object, an object end at top level) |

`scripts/mgfOracle.sh --record <dir>` reads every `f*` and `e*` scene and the
corpus scenes except soda, and stores per scene the `-obf` model, the exit
status and the messages without timings. `--compare <dir>` records again and
reports every difference (exit status 1). One script per port, following
the `scripts/` conventions of each port.

Pre-existing reader bugs found while writing the fixtures (present at the S0
baseline, all four ports to be checked):

1. `x01` (now `e16`): closing an empty object does not start a new surface
   (`handleObjectEntity` only calls `mgfObjectNewSurface` when the object had
   geometry), so a following face with the same material is appended to a
   null face list: segmentation fault.
2. `x02` (now `e17`): `popCurrentGeometryList` tests `geometryStackHeadIndex < 0` before
   decrementing, so an `o` end at top level reads `geometryStack[-1]` instead
   of reporting the underflow: segmentation fault.
3. `e15`: an object still open at the end of the file replaces the scene
   (`readMgf` sets `geometries` to the open object's list): the earlier
   geometry is lost and the program exits with status 1 and no message.

4. Reading any binary model (`.bin` input, `-ibf`) fails at the S0
   baseline: "Patch dominant axis disagrees with its vertices", exit
   status 1, for every scene. The oracle records it (`.binlog`), so the
   refactoring keeps the same behavior; the cause is not investigated here.

Bugs 1 and 2 were fixed in S3f, after the byte-identical refactoring, so that
G-model stayed a pure refactoring gate until then. Bug 3 was fixed in the
four ports on 2026-12-06, as the owner chose: each object still open at the
end of the file is reported as an error ("Object 'name' is not closed at the
end of the file", innermost first) and closed as an `o` line would, so the
geometry read before it is kept and the exit status is 0, as after the other
input errors. `e12` (one face outside and one inside an unclosed object)
had the same cause: it now keeps both faces instead of only the second.
Bug 4 is outside this plan.

## 5. Steps

### Progress

State on 2026-12-06. Nothing of it is committed yet: the owner commits.

| Step | Scope | State | Gates passed | Open |
| --- | --- | --- | --- | --- |
| S0 | VITRAL sync, all ports | Done | G-build, G-images (all ports) | — |
| S1 | Fixtures and oracle (C++) | Done | 27 scenes recorded (`f01`–`f04`, `e01`–`e17`, corpus) | — |
| S2 | Parser cut off from application state (C++) | Done | G-build, G-model | — |
| S3 | Builder (C++), S3a–S3f | Done | G-build, G-model, G-errors, G-deps, G-images 23/23, G-time | — |
| S4 | Java | Done | G-build, G-model (27 identical, `e16`/`e17` fixed), G-deps, G-images 23/23 | — |
| S4b | Second VITRAL sync (`FilePersistenceElement`) | Done | VITRAL: 4 ports clean, no warnings, tests pass; RPK: 4 ports build, G-model and G-images 23/23 in each | — |
| S5 | TypeScript | Done | G-build, strict `tsc`, G-model (27 identical, `e16`/`e17` fixed), G-deps, G-images 23/23 | — |
| S6 | Turbo C++ | Done | G-build (with class audit), 8.3 mappings, G-model (27 identical, `e16`/`e17` fixed), G-deps, G-images 23/23 | — |
| S7 | Close | Done | Alignment plan and VITRAL roadmap §8 updated; bug 3 fixed in the four ports | Owner: commit |
| S8 | Build record and new binary format beside the old one (C++) | Planned | — | — |
| S9 | Switch `-obf`/`-ibf` to the new format, remove the snapshot (C++) | Planned | — | — |
| S10 | Java, TypeScript, Turbo C++ in parallel | Planned | — | — |
| S11 | Close of D2 | Planned | — | — |

G-model compares each port with its own S0 baseline, built from a pristine
copy of the S0 tree; "27 identical" means model, status, log and
binary-read log, with stack trace line numbers masked or ignored. The owner
took the decisions of §6 on 2026-12-06: D1 and D3 as applied, D2 changed
(steps S8–S11), D4 left to a plan of its own, D5 replaced by parallel port
work. Bug 3 (`e15`, and `e12` with it) was fixed afterwards in the
four ports; their oracle outputs change as intended, every other scene
stays identical.

### S0. VITRAL sync for all ports

Bring the uncommitted VITRAL working tree into the four subsets before
touching the reader, so that the separation starts from the current base and
its baseline is the synced tree.

1. Check that no other session is editing `~/VITRAL/vitral` (a VITRAL Claude
   session may be working there). Wait until it is idle instead of syncing a
   moving tree.
2. For each port (`cpp`, `java`, `typescript`, `turboc`), one at a time:
   - run `scripts/vitralSubset.sh --refresh ~/VITRAL/vitral`, then
     `--check` (with the AWT list too in Java);
   - review what changed;
   - adapt RenderPark where the VITRAL API or semantics moved (on
     2026-12-05, `File::canWrite` changed to Java semantics, for example).
3. A change that a RenderPark build needs in a VITRAL file is made in VITRAL
   first, where `./scripts/compile.sh` must pass for that port. Then refresh
   again.
4. G-build in the four ports. Do not run the corpus here: G-images of S2
   covers it.

Exit: four subsets identical to VITRAL, four clean builds. The owner commits.
That commit is the baseline of every later gate.

Done 2026-12-05: the only VITRAL change was the new
`io/image/ImagePersistenceTarga` (C++ and Turbo C++ lists, 8.3 name
`IMAGPTAR` in `turboc/mappings.csv`); clean builds in the four ports (Java
with the accepted incubator warning).

### S1. Fixtures and oracle (C++)

Write the §4 fixtures, the error scenes and `cpp/scripts/mgfOracle.sh`.
Build the baseline worktree. Record its outputs. Check that the oracle
detects a change: a deliberate change of vertex order in a scratch build
must fail G-model.

Done 2026-12-05: 27 scenes recorded from the S0 binaries; a rotation of the
vertices of mirrored faces in `newFace` gave 11 differences (hospital, f02,
f03, f04), and the restored build compared identical.

### S2. Cut the parser off from the application state (C++)

- Delete the dead `createPatchData` call in `newFace`.
- Move the radiance method out of `ParseOptionsContext` / `ParseRuntimeContext`
  into `RpkApplication`, the debug tools and `SceneBuilder`, which are its
  real owners.
- The initial material (`mgfContext->currentMaterial = &defaultMaterial` in
  `RpkApplication`) stays until S3d, where it becomes the builder's
  material 0: a parameter added in S2 would only be removed again.

Gates: G-build, G-model, G-errors, G-images (the first full corpus after the
sync).

### S3. Introduce the builder, one concern at a time (C++)

Done 2026-12-05 (S2 and S3, C++). S3a to S3c went in as one step, because
the surface lists are shared by vertices, faces and surfaces; S3d and S3e
followed, each with G-build and G-model (all identical). Results:

- `io/mgf` and `io/context` include only `java::`, VITRAL and their own
  headers (`Numeric` was replaced by `VSDK::EPSILON`, of the same value, and
  two helpers moved to `MgfTessellationMath`);
- DGA `renderpark`: new groups `30_io_mgf_builder` (interface and material
  definition, used by `io/context`) and `33_io_mgf_rpk` (builder and
  snapshot, used by `io/bin`); 976 nodes, no orphans, no backward relations;
  `io/mgf` and `io/context` use only groups 01, 11, 12, 30, 32 and 34;
- G-time: reading `02_corridor` and `08_soda` within the baseline spread
  (soda 1.31 to 1.46 s against 1.34 to 1.48 s);
- G-images: the 23 corpus images match the C++ goldens (soda is out of the
  corpus);
- S3f: bug 1 is fixed in the face handler (a face with no open surface opens
  one), not by reopening a surface after every object end: that variant
  changed the mesh names of hospital, office1 and office3, because the next
  `o name` line then names the first mesh of its object.

Create `MgfSceneBuilder`, `MgfMaterialDefinition` and the RenderPark
implementation (`MgfRpkSceneBuilder`). `readMgf` takes the builder as a
parameter. `SceneBuilder` creates it, and the builder owns the model until
`mgfFreeMemory` (split into a parser part and a builder part) releases it.
Move one concern per sub-step, each gated by G-build and G-model:

- **S3a, vertices**:
  - `installPoint`, `installNormal` and `installVertex` move to `addVertex`;
  - `VertexContext::vertex` becomes a handle;
  - `getBackFaceVertex` moves to `addPolygonVertex`.
- **S3b, faces**:
  - `newFace` and the twin logic move to `addFace`;
  - `handleFaceEntity` and `doComplexFace` call `beginPolygon` /
    `addPolygonVertex` / `addFace` / `endPolygon`;
  - the degenerate and convexity tests run on the parser's transformed
    points instead of `RpkVertex`.
- **S3c, surfaces and objects**:
  - the four surface lists, `MeshSurface` and `initializeFacesDefaults` move
    to `beginSurface` / `endSurface`;
  - the geometry stack, `Compound` and `allGeometries` move to
    `beginObject` / `endObject`;
  - `GeometryAssemblyContext` keeps only parser state (`inSurface`,
    `inComplex`, the current names).
- **S3d, materials**:
  - `mgfGetCurrentMaterial` returns an `MgfMaterialDefinition`;
  - `RpkMaterial` creation, the material list and its deletion move to the
    builder;
  - `MaterialSelectionContext` holds a handle and a name table;
  - the initial material becomes the builder's material 0.
- **S3e, snapshot and application**:
  - `ParseSnapshotContext` moves to the builder package and is assembled
    from both halves;
  - `BinaryModelSerializer` / `BinaryModelDeserializer` include it from
    there;
  - `SceneBuilder::sceneBuilderApplyModelToMgfContext` applies a
    deserialized snapshot to the builder instead of the parser context;
  - the transitional reference aliases of `ParseRuntimeContext` that point
    at model state are removed.
- **S3f, reader bugs** (§4): fix the three pre-existing bugs, after the
  refactoring so that the fixes are the only behavior change of the step.
  `x01` and `x02` become `e16` and `e17` (an underflow error message, no
  crash), and `e15` keeps the geometry read before the open object or
  reports the unclosed object, whichever the owner chooses. Record a new
  baseline for these three scenes only; every other scene must still compare
  identical.

End of S3: G-errors, G-deps, G-images, G-time. Update the DGA group files of
`renderpark`:

- the builder package gets its own group above `34_io_mgf`;
- `io/mgf` and `io/context` must only depend on groups below them.

### S4. Java

Repeat S1 to S3 with `java/scripts/mgfOracle.sh` and the Java baseline. The
Java file split is coarser (13 `io/mgf` files), so map the C++ classes one
to one, with the same names. Keep the Java port's existing differences (for
example, the direct potential stored on patches) out of this change. JVM
`-Xmx32g` for the corpus, one scene at a time.

Done 2026-12-05, as one step after the C++ port (same classes, packages and
call order; `MgfSceneBuilder` is a Java interface). Results:

- G-model against a baseline recorded from a pristine copy of the S0 tree:
  the 27 scenes other than `e16` and `e17` give byte-identical models and
  the same status; logs differ only in stack trace line numbers. `e16` now
  exits 0 and `e17` exits 1 with the C++ underflow message;
- the `.bin` read fails at the baseline too ("Face table: ... reached
  twice"), with another message than C++ (bug 4); the oracle keeps it;
- G-images: the 23 corpus images match the C++ goldens;
- `java/scripts/mgfOracle.sh` runs the JVM with `-Xmx32g` and the
  `RPK_JAVA_OPTIONS` variable, which a baseline tree needs to point
  `rpk.native.random.library` at its own native library. It sources
  `corpusPrepare.sh` in a child shell given the script's absolute path,
  because that script finds its folder through `$0`: run from the
  repository root, the classpath came out empty and every scene failed with
  "Could not find or load main class";
- G-deps: `io/mgf` and `io/context` reach only `java.*`, VITRAL and the
  builder group; DGA `rpk` gets the same two groups as C++, with no orphans
  and only its known backward relation (`RayExclusionSet` to `RpkGeometry`).

### S4b. Second VITRAL sync

On 2026-12-06 the owner asked to take VITRAL's working tree again, in the
middle of the plan: `PersistenceElement` became an interface (a positioned
channel of typed data with labels), and its static byte helpers moved to the
new `FilePersistenceElement`, with `PersistenceLabel` beside it, in the four
VITRAL ports. Each VITRAL port compiled from clean with no warnings, and its
tests passed (`turboc` checked with `compileWithMake.sh` and `make check`,
the combination VITRAL's own `scripts/compile.sh` uses: the CMake library
links PNG support that the make-built tests do not define, and mixing both
fails `ReaderObjTest`). In RenderPark:

- each port's subset list gained the two new classes (closure of the
  includes and imports), with the 8.3 names `FPERSELM` and `PERSLABL` of
  VITRAL's Turbo C++ mapping;
- the binary model reader and writer and the VRML writer call
  `FilePersistenceElement` instead of `PersistenceElement` (C++, Turbo C++,
  Java; the TypeScript port does not use either);
- DGA: the new classes are in `12_vitral` of each project, with
  `java.lang.AutoCloseable` in `01_java` for Java;
- the oracles of the later steps compare against the S0 baselines: the sync
  must leave every model byte-identical. C++: 29 scenes identical, 23 images
  match; Java: models identical, logs differ only in stack trace line
  numbers, 23 images match; TypeScript and Turbo C++: see S5 and S6.

### S5. TypeScript

As S4. Watch the `.call()` argument shift and the lost integer casts listed
for the TypeScript port, in particular in the vertex handle and index code.

Implemented 2026-12-05 (same classes, packages and call order as C++;
`MgfSceneBuilder` is an abstract class). The TypeScript port still has the
EDF/BRDF/BTDF material model and VITRAL TypeScript has no `PhongLobe`, so a
small `MgfMaterialLobe` (diffuse and specular colors, exponent) carries the
lobes of `MgfMaterialDefinition`; it goes away when the port takes VITRAL's
material model. Build, strict `tsc -p tsconfig.check.json`, G-deps and the
DGA groups of `renderpark-typescript` pass. `typescript/scripts/mgfOracle.sh`
runs Node on the build of this folder, or of the folder in `RPK_TS_ROOT` (a
pristine copy of the S0 tree is built for the baseline).

Done 2026-12-06, with the VITRAL sync of S4b:

- G-model against the S0 baseline: the 27 scenes other than `e16` and `e17`
  give the same model, status, log and binary-read log; `e16` no longer
  stops with a `TypeError` and exits 0, and `e17` exits 1 with the C++
  underflow message instead of "Unmatched context close";
- the oracle sends the program's output through a pipe: written straight
  into a file, this port overwrites part of what it wrote before (lines lose
  their start, differently on each run), which made every log differ. It
  also masks the build folder and the line:column of the stack frames, so
  a baseline built in another folder compares;
- G-images: the 23 corpus images match the C++ goldens, hospital and office3
  included (their earlier drift is gone).

### S6. Turbo C++

As S4, with the `-m32` C++98 build. Add the new files to
`turboc/mappings.csv` with their 8.3 names. The builder interface uses
virtual calls only, which Turbo C++ 3.0 supports, and no templates beyond
the existing `java::` containers.

Implemented 2026-12-05, translated from the C++ change to this port's
dialect (`NULL`, `enum` constants, C casts, no `override`/`final`/`= delete`,
identifiers of at most 31 characters). As in TypeScript, `MgfMaterialLobe`
stands in for VITRAL's `PhongLobe`, which this port's material model does not
use yet. New 8.3 names: `MGSCBUIL`, `MGMADEFI`, `MGMALOBE`, `MGRPSCBU`,
`MGFORACL`; `ParseSnapshotContext` keeps `PASNCORS` in `MGFRPK/`. The build
with its class audit, G-deps (`io/mgf` and `io/context` include only
`java/` and VITRAL) and the DGA groups of `renderparkTurboC` pass. Applying
the C++ diff with `patch` put fuzzy hunks into the wrong function; every
file was then checked against the C++ code translated to the dialect.

Done 2026-12-06, with the VITRAL sync of S4b:

- G-model against the S0 baseline (`RPK_BIN` and `RPK_LIB_DIR` select the
  baseline build): the 27 scenes other than `e16` and `e17` are identical;
  `e16` and `e17` no longer end with a segmentation fault (status 139) and
  give status 0 and 1, with the same messages as C++ and Java;
- G-images: the 23 corpus images match the C++ goldens.

### S7. Close

- Update `doc/vitralAlignmentPlan.md` and VITRAL's roadmap §8 with what was
  done.
- Record the decisions of §6 that the owner took.
- Leave the move of the parser to VITRAL and the `SimpleScene` builder for a
  plan of their own.

Done 2026-12-06: `doc/vitralAlignmentPlan.md` lists the split under its
completed alignment, and VITRAL's roadmap marks §8 item 1 and the first half
of step 7 of its sequence as done. The decisions of §6 have been applied as
recommended (D1 `io/mgfRpk`, D2 snapshot and binary format unchanged, D3
`createPatchData` removed, D4 `doComplexFace` kept in the parser, D5 port
order). The owner confirmed D1 and D3 and changed D2, D4 and D5 (§6).
Bug 3 (`e15`) was fixed as the owner chose (§4). Still with the owner: the
commit.

### S8. Build record and new binary format, beside the old one (C++)

D2 as the owner decided it: the binary model stops being a dump of
RenderPark's objects and of the parser state. Today `ParseSnapshotContext`
and `io/bin` (about 2900 lines in C++) write and read `Patch`, `RpkVertex`,
`RpkGeometry`, `RpkMaterial`, and the parser's `ReaderContext`,
`TransformStackContext`, `ColorContext` and current names; derived patch
data (bounds, normal, plane constant, area, Jacobian, dominant axis) is
stored as 32-bit floats. That is also the likely cause of bug 4: the stored
dominant axis was computed from double coordinates, and the patch read
back has float coordinates.

The new format stores what the parser gives the builder, so it is as
independent of RenderPark as `io/mgf` is:

- `io/mgf/MgfSceneRecorder`, an `MgfSceneBuilder` that records every call
  in order: `beginScene`, `defineMaterial` (the `MgfMaterialDefinition` with
  its lobes), `selectMaterial`, `beginSurface`, `endSurface` (object name),
  `beginObject`, `endObject`, `addVertex` (point, optional normal),
  `addBackVertex`, `addFace` (vertex handles, reversed, with back face),
  `endScene`;
- the record replays into any builder, calling the same methods in the same
  order: the RenderPark builder builds the same model as from the MGF file,
  and a later `SimpleScene` builder (roadmap §8 item 2) can read the same
  files;
- `io/bin` writes and reads the record: a magic and a new version, then the
  call stream as opcodes and operands, little-endian, numbers as 64-bit
  IEEE doubles. Nothing derived is stored: the builder computes it again;
- while parsing with `-obf`, a builder that forwards each call to two
  builders feeds the recorder and the RenderPark builder.

`io/bin` then depends on `io/mgf`, the `java` layer and VITRAL only.

Gate G-replay, the old writer kept for this step only: for the 29 oracle
scenes, the RenderPark model built by replaying the new `.bin`, written with
the old serializer, must be byte-identical to the one built from the MGF
file. That proves that the replay builds the same model, before the old
format is removed.

Done 2026-12-06 in C++, with a simpler shape than the one above: no
in-memory record. The classes are:

- `io/bin/MgfSceneBuildWriter`: an `MgfSceneBuilder` that encodes each call
  as it comes;
- `io/bin/MgfSceneBuildReader`: decodes the file and makes the calls on the
  target builder, checking codes, handles and face sizes first;
- `io/bin/MgfSceneBuildFormat`: the layout, documented in the class, and
  the constants;
- `io/mgf/MgfSceneBuilderPair`: gives every call to the RenderPark builder
  and to the writer, and returns the results of the first.

The `MgfSceneBuilder` contract now fixes vertex handles as creation order
from 0, as it already did for materials, so that recorded handles mean the
same for any builder. A temporary option `-obuild <file>` wrote the new
file beside the old `-obf` one, and the old writer could also export a model
read from a build file.

G-replay result: 27 of 29 scenes give byte-identical old-format models. The
other two differ only in parser state that the old format saved:

- `e11`: the transform left open by the faulty `xf`;
- `e15`: the name of the object open at the end of the file.

Their vertices, patches, geometries and materials are the same, and every
log of reading back equals the log of reading the MGF file, except the
messages of the parser itself (`e07`: the missing include file).

### S9. Switch the options and remove the snapshot (C++)

- `-obf` writes and `-ibf` reads the new format; the old one is not read any
  more (the files of the old version are refused with a message naming the
  version);
- remove `ParseSnapshotContext`, the old `io/bin` reader and writer,
  `MgfRpkSceneBuilder::buildSnapshot` and `applySnapshot`, and
  `SceneBuilder::sceneBuilderApplyModelToMgfContext`: the parser state is not
  saved, it means nothing once the file is read. The application takes the
  geometries and materials from the RenderPark builder;
- `mgfOracle.sh`: the baseline `.bin` files change once. New gates:
  - G-model: every model built from MGF is unchanged, shown by the logs,
    which must be identical except for the export line;
  - G-roundtrip: reading each `.bin` back gives the same log statistics as
    reading the MGF file (bug 4 must be gone), and the 23 corpus images
    rendered from `.bin` inputs match the goldens;
  - G-deps: DGA groups of `io/bin` without RenderPark packages;
- G-images and G-time as before.

Done 2026-12-06 in C++:

- `-obf` writes the scene build file: the RenderPark builder and the writer
  receive the calls through `MgfSceneBuilderPair`. `.bin` and `-ibf` inputs
  replay into the RenderPark builder. The temporary `-obuild` option is gone;
- removed: `ParseSnapshotContext`, `io/bin/reader` and `io/bin/writer` (21
  files), `buildSnapshot`, `applySnapshot` and
  `sceneBuilderApplyModelToMgfContext`. The three classes of the format now
  live directly in `io/bin`;
- refused inputs, each with a message and exit status 1:
  - a file of the old format, with a message naming `RPK_MGF_BIN_1` and
    asking to write it again with `-obf`;
  - a truncated file, naming the call where it ends;
  - a file that is not a build file;
- oracle against the S3 baseline: the 29 statuses and MGF reading logs are
  identical; every `.bin` and every binary-read log changes, as intended;
- G-roundtrip: for the 29 scenes, the log of reading the `.bin` equals the
  log of reading the MGF file, so bug 4 is gone. The corpus was run twice,
  one scene at a time, from the MGF files (writing each scene's `.bin` with
  the scene's own read options) and from those `.bin` files: 23/23 images
  match the goldens in both runs;
- G-deps: DGA `renderpark` 0 orphans, 0 backward relations. `io/bin`
  includes only the `java` layer, VITRAL (`FilePersistenceElement`,
  `PhongLobe`, `Logger`) and `io/mgf`;
- the outputs of this oracle (`oracleS9` in the session scratch folder) are
  the reference of G-crossport.

### S10. Java, TypeScript and Turbo C++, in parallel

One agent per port (the owner's D5), each mirroring S8 and S9. New gate
G-crossport: the four ports write byte-identical `.bin` files for the 29
oracle scenes; the C++ files are the reference.

Memory protocol (the machine collapsed on 2026-11-26 when three port agents
ran their corpora at once): the agents edit and build in parallel, but do
not run the oracle or the corpus. The main session runs those gates for one
port at a time, one scene at a time, Java with `-Xmx32g`.

### S11. Close of D2

Update `doc/vitralAlignmentPlan.md`, the VITRAL roadmap §8, the DGA groups
and the Turbo C++ 8.3 mappings of the new and removed files.
 The baselines and oracle outputs of
the gates live in a session scratch folder and are lost on reboot: rebuild
them from the S0 commit when needed.

## 6. Decisions of the owner

Taken on 2026-12-06.

| # | Question | Decision |
| --- | --- | --- |
| D1 | Package of the RenderPark builder | `rpkBase/.../io/mgfRpk`, as applied: engine code shared by the viewer and the batch program, and the parser package stays clean for the later move |
| D2 | Keep `ParseSnapshotContext` and the binary format, although they mix parser state and model? | No: decouple them from RenderPark as D1 did with the parser, even if the `.bin` format changes. Steps S8–S11 |
| D3 | Remove the dead `createPatchData` call, or make it run? | Removed, as applied: radiance data is created when the method initializes the scene |
| D4 | Keep concave face splitting (`doComplexFace`) in the parser? | Kept in this plan. Replacing it with VITRAL's `OptimizedTriangulator` goes to a plan of its own, which measures the effect on behavior and efficiency |
| D5 | Port order after C++ | No order: one agent per port (Java, TypeScript, Turbo C++) running in parallel, under the memory protocol of S10 |

## 7. Risks

1. **Hidden order dependence.** Patch identifiers come from the static
   counter reset by `Patch::setNextId(1)`. Vertex and list order are in the
   binary model. Any reordering of builder calls changes `-obf` bytes. This
   is why G-model runs on every sub-step and why §2.1 fixes the call order.
2. **Shared vertices across surfaces.** A cached vertex created in one
   surface's list can be used by faces of a later surface. The handle table
   must reproduce that, not create a new vertex per surface.
3. **Degenerate polygons with two-sided materials** create back vertices
   without faces. The fixtures cover it.
4. **Concurrent VITRAL edits during S0.** Sync only a quiet tree, and keep
   the S0 commit as the single baseline.
5. **Ports drift.** Java and TypeScript still differ from C++ in places
   (`doc/portsParityPlan.md`). Compare each port with its own baseline, never
   with C++ bytes.
