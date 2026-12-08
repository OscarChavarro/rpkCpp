# VRML 97 persistence in VITRAL (`vsdk/toolkit/io/geometry/vrml`)

Status: in progress. Phase 1 (the package) is closed: V0 to V10 done in
VITRAL C++ (2026-12-08; committed in VITRAL `de01ba11e` and `942553a17`),
and V11 done in RPK cpp (uncommitted): RenderPark writes its
`.wrl` model through the package, and its `io/wrl` is gone. Phase 2
(applications and codecs, V12 to V16): V12 done (2026-12-08, VITRAL `6efa517ee`),
V13 done (2026-12-08; C++ in VITRAL `f803b4eaa`, the ports with V16),
V14 and V15 done (2026-12-08, uncommitted), with the
kernel's report of `errors/*.wrl` through the C++ exception unwinder of
D17 (2026-12-08, uncommitted), V16 done: TurboC and Java (2026-12-08; most
of it in VITRAL `d8fffd8d5` and RPK `b377d94b`, the rest uncommitted) and
TypeScript (2026-12-08, uncommitted). Open: the owner's decision on the
1 ulp of `atan2` (§10.1, V16 Java). See §10 and §10.1.

History:

- 2026-12-08, first version: move RenderPark's ad hoc VRML writer into
  VITRAL as a writer only.
- 2026-12-08, owner decision: drop every ad hoc VRML reader and writer.
  Build, from scratch and in VITRAL C++ first, a general implementation of
  the VRML 97 scene description language. RenderPark then uses it in place
  of its own `io/wrl`. TurboC, Java and TypeScript follow after that.
- 2026-12-08, execution started: V0 notes, V0b scenes, V1 document model
  and V2 reader/writer in VITRAL C++ (§10.1).
- 2026-12-08, owner decision: a second phase, applications and codecs
  (§10, phase 2). `SceneEditorApplication` opens `.wrl` files in every
  port, cpp first, and reads every MIT `.ray` scene as
  `RaytracingOfflineExample` does. gzip, PNG and JPEG come from the
  platform in every port (Linux libraries in cpp, the JDK in Java, the
  browser or Node modules in TypeScript). Own minimal gzip and JPEG
  libraries are written only for the minimal kernel (cpp), tested in its
  `SceneEditorApplication`, then moved to VITRAL `pkgs/`. Old V12–V14
  (pure C++ codecs in `io`) are replaced; old V15 (ports) is now V16.
- 2026-12-08, owner decision (D16): the own codecs also serve the Linux
  and macOS builds of cpp, through CMake: in place of a system library
  that is not found, or of all of them when configured so.
- 2026-12-08, owner decision (D17): C++ exception unwinding in the
  kernel's `vitralStdC++`, so the kernel's programs catch exceptions as
  on the host.

Trees examined (2026-12-08):

| Short name | Location | Commit |
| --- | --- | --- |
| RPK | `rpkCpp/{cpp,java,typescript,turboc}` | `33219a41` |
| VITRAL | `/home/jedilink/VITRAL/vitral/{cpp,java,typescript,turboc}` | `5e2926b41` |

## 1. Goal and constraints

There will be a new VITRAL C++ package, `vsdk/toolkit/io/geometry/vrml`, with:

- `ReaderWrl`, which reads VRML text;
- `WriterWrl`, which writes it;
- `PersistenceWrl`, the entry point. It reads a `.wrl` file into a VITRAL
  `SimpleScene`, and writes a `SimpleScene` as a `.wrl` file.

It covers the whole scene description part of VRML 97. Animation,
behaviours and hyperlinks are parsed and kept, but not executed (§2).

Owner constraints:

1. **Pure C++11, no external libraries, in the package.** The `vrml`
   package uses only the `java::` layer and VITRAL classes. No external
   programs: VITRAL's `FileUncompressWrapper`, which runs `gzip` through a
   shell, is not used. Decompression and image decoding stay outside the
   package (revised 2026-12-08, D5 and D6): the application gives them
   through a `PersistenceElement` decorator and the `WrlResourceProvider`,
   with the platform's libraries in each port, and own minimal libraries
   only in the minimal kernel.
2. **No tessellation where it can be avoided.** The result is a
   `SimpleScene` holding the original geometries: a VRML `Sphere` becomes a
   VITRAL `Sphere`, not a mesh. Where VITRAL has no matching geometry, §6.3
   lists what to add. Converting to a triangle mesh is the last resort, and
   the import report records each time it happens.
3. **Object-oriented, short and clear, in the current VITRAL style.**
   Classes are immutable where possible, attributes are private, and
   constants are private static members. There is no `friend`.
4. **Built from scratch.** We may read the specification and free
   implementations to learn from them (§4), but we do not copy code.
5. **Only through VITRAL's `PersistenceElement` layer.** The package never
   uses `java::File`, `java::InputStream` or `java::OutputStream`, and never
   calls `fopen`, `fclose`, `open`, `close`, `read`, `write`, `fread`,
   `fwrite`, `fprintf` or similar. All bytes come from or go to a
   `PersistenceElement`. Other resources (`Inline`, `ImageTexture`,
   `Background` and `EXTERNPROTO` URLs) are fetched through a
   `WrlResourceProvider` interface that the application implements (§5.4).

Owner requirements added on 2026-12-08:

6. **Complete VITRAL geometry.** `Cone`/`Cylinder` get caps that can be
   switched independently (§6.3.1). Every new VITRAL geometry implements:
   - ray intersection;
   - export to `PolyhedralBoundedSolid`;
   - for volumes, CSG classification in Roth's scheme.

   Each new class goes in `volume/`, `surface/` or `curve/` according to
   its dimension (§6.3.2).
7. **Test scenes in VITRAL's root `etc`.** VRML 97 test scenes live in
   `etc/vrml/` of the VITRAL repository, so every port can use them. Some
   of them use the textures already in `etc`, such as a sphere with the
   Earth texture (§6.6).

Standing rules that apply:

- IEEE floating point (`-fno-fast-math -ffp-contract=off`).
- C++ first in VITRAL. Then `vitralSubset.sh --refresh` and `--check` in
  RPK.
- Code and documentation in English.
- No commits or staging by agents.

## 2. Scope: VRML 97 (ISO/IEC 14772-1:1997)

The target is the UTF-8 encoding of VRML 97 (`#VRML V2.0 utf8`). The
specification has 54 node types and 20 field types (§4). Every node type is
**parsed** and kept in the document model, so a document can be read and
written again without loss. What each node **does** in the imported
`SimpleScene` depends on its class:

| Class | Nodes | Import into `SimpleScene` |
| --- | --- | --- |
| Grouping | `Group`, `Transform`, `Switch`, `LOD`, `Billboard`, `Collision`, `Anchor`, `Inline` | Traversed. `Transform` gives the full affine placement (§6.2). `Switch` follows `whichChoice`. `LOD` takes level 0. `Billboard` acts as a `Group`. `Collision` ignores its proxy. `Anchor` acts as a `Group`, and its link is not followed. `Inline` is read through the resource provider. |
| Shape | `Shape`, `Appearance`, `Material`, `ImageTexture`, `PixelTexture`, `TextureTransform` | `SimpleBody` with a `SimpleMaterial` and a texture `Image` (§6.4). |
| Geometry | `Box`, `Sphere`, `Cone`, `Cylinder`, `IndexedFaceSet`, `ElevationGrid`, `Extrusion`, `IndexedLineSet`, `PointSet`, `Text` | Native VITRAL geometry, existing or new (§6.3). |
| Geometric properties | `Coordinate`, `Color`, `Normal`, `TextureCoordinate`, `FontStyle` | Data of the geometry that uses them. |
| Lights | `DirectionalLight`, `PointLight`, `SpotLight` | VITRAL lights (§6.5). |
| Bindable | `Viewpoint`, `Background`, `NavigationInfo`, `Fog` | `Viewpoint` → `Camera`; the first one is the active camera. `Background` → a VITRAL background (§6.5). `NavigationInfo` and `Fog` stay in the document only. |
| Information | `WorldInfo` | Document only. Also the scene name, if VITRAL gets one. |
| Behaviour (out of scope) | the 7 sensors, the 6 interpolators, `Script`, `ROUTE`, `TimeSensor` | Parsed and kept; written back unchanged. Never executed. |
| Media (out of scope) | `AudioClip`, `Sound`, `MovieTexture` | Parsed and kept. Not imported. |

The language itself is supported in full:

- `DEF`/`USE`, with node sharing kept (a shared node is a shared object);
- `PROTO`, expanded on import;
- `EXTERNPROTO`, resolved through the resource provider;
- `IS`;
- `ROUTE`, kept;
- field declarations with defaults, taken from the node interfaces of
  clause 6;
- comments.

Not supported now (decision D1):

- VRML 1.0 (`#VRML V1.0 ascii`). It is a different, Inventor-based
  language: state-inheriting `Separator`s.
- The X3D encodings. X3D's classic VRML encoding (`.x3dv`) shares the
  grammar, so it could be added later with another node table.

## 3. What exists today, and what happens to it

| Code | Languages | Fate |
| --- | --- | --- |
| RPK `io/wrl` (`VrmlWriter`, `VrmlFaceSet`), group `16_IO_VRML` | cpp, Java, TS, TurboC | cpp: deleted in V11; the `81_APP` adapter `RadianceModelWrl` in `Batch` uses the new package (§8). Java, TS, TurboC: when they repeat V11 (V16). |
| VITRAL `ReaderVrml`, `_ReaderVrmlParser`, `_ReaderVrmlNode` | Java, TS | Replaced by the ports of the new package (V16), then deleted together with their tests. |
| VITRAL `EnvironmentPersistence` `.wrl` entry | Java, TS | Points to the new package. A C++ entry is added in V9. |

What the old code teaches us:

- **RPK writer.**
  - Its camera stack (`cameraStack[20]`, `nextSavedCamera`) is dead code
    in all four ports. In C++ it computes a pointer before the start of the
    array.
  - Its up = −Y case gives a zero rotation axis.
  - Java's `String.format("%g")` is not C's `%g`, so the ports already
    write different bytes.
  - It writes the Galerkin model as polygons, not triangles, with
    per-vertex colors, and the model rotation turns the camera's up vector
    onto +Y.
- **VITRAL `ReaderVrml`.**
  - It guesses field types from how the values look: there is no node
    table, so `MFString` and `SFString` cannot be told apart.
  - It splits every polygon into a fan of triangles.
  - It ignores `scale`, `center` and `scaleOrientation`, and every
    primitive.

  None of it is kept.

## 4. References

| What | Where | Use |
| --- | --- | --- |
| Specification, ISO/IEC 14772-1:1997 | https://www.web3d.org/documents/specifications/14772/V2.0/index.html | The normative text. Concepts: `part1/concepts.html`. Field types: `part1/fieldsRef.html`. Node interfaces and semantics: `part1/nodesRef.html`. Grammar: `part1/grammar.html` (Annex A). Minimum support: `part1/conformance.html` (clause 7). |
| Castle Game Engine, which holds the engine of `view3dscene` | `apt-get source castle-game-engine` (Object Pascal, LGPL/GPL). The `view3dscene` source package holds only the viewer front end. | The most complete free VRML 1.0/97/X3D implementation: lexer, type-directed field parsing, PROTO expansion, `Extrusion` and `ElevationGrid` semantics. |
| White Dune | `apt-get source whitedune` (C/C++, GPL) | A VRML 97 editor in C++ with a writer. Useful for canonical output layout. |
| Coin3D | `apt-get source coin3` (C++, BSD-3) | VRML 97 node classes in C++ (`src/VRMLnodes`). Useful for field defaults and the semantics of `Extrusion`, `ElevationGrid` and `IndexedFaceSet`. |
| Test models | NIST VRML 97 test suite, if it can still be found; the examples in spec Annex D | Conformance corpus for step V2. |

Reading rule: these sources are for understanding behaviour and edge cases
only. No code is copied or translated, whatever the license, so the
implementation stays a clean-room work under VITRAL's license.

Downloaded on 2026-12-08 (owner's go-ahead) into
`/paradigmas/master/algoritmos_basicos_3d/vrmlReferences/`, outside both
repositories. Its `README.md` lists the contents, the licenses and the
files to read. The NIST corpus there has 770 `.wrl` files. They were
converted back from Web3D's X3D versions of the original NIST VRML Test
Suite, which is no longer online. The specification's Annex D examples are
18 more `.wrl` files.

## 5. Architecture

There are three layers and one entry point. Each layer depends only on the
layers below it.

```
PersistenceWrl  (entry point: PersistenceElement <-> SimpleScene)
   |-- WrlSceneImporter / WrlSceneExporter   (document <-> SimpleScene)
   |-- ReaderWrl / WriterWrl                 (bytes <-> document)
   `-- document model                        (WrlDocument, WrlNode, ...)
```

### 5.1 Document model (the language, no VITRAL scene types)

All of these classes are immutable after construction, with private
attributes and getters.

| Class | Responsibility |
| --- | --- |
| `WrlFieldType` | Enumeration of the 20 field types (`SFBool` … `MFVec3f`), and whether each one is single or multiple. |
| `WrlFieldValue` | A typed value: the type plus the numbers (`double`; spec floats are parsed as doubles and printed back exactly), integers, strings or node references. `SFImage` is stored as its integer list. |
| `WrlFieldDeclaration` | Access (`field`, `exposedField`, `eventIn`, `eventOut`), type, name, and default value. |
| `WrlNodeType` | A node type name and its field declarations. Built-in types come from `WrlBuiltInNodeTypes`. `PROTO`s give user types. |
| `WrlBuiltInNodeTypes` | The 54 interfaces of clause 6 as one private static table, read through getters. This table is what lets the parser read every field by its declared type. |
| `WrlNodeField` | One field as written in a node: name and value, or the `IS` target inside a PROTO body. |
| `WrlNode` | Type, optional `DEF` name, the fields written explicitly, the interface of a `Script`, and the `PROTO`/`ROUTE` statements written among its fields. Getting a field falls back to the declared default. |
| `WrlStatement` | One statement of a file or PROTO body: a node, a prototype or a route, in file order. |
| `WrlPrototype` | A `PROTO` (interface and body) or an `EXTERNPROTO` (interface and URLs). |
| `WrlRoute` | A `ROUTE`, kept only to write it back. |
| `WrlDocument` | Header and statements in order (root nodes, prototypes, routes). It **owns** every node, prototype and route: `DEF`/`USE` makes a graph with shared nodes, so ownership is one list per kind in the document, and nodes refer to each other by plain pointers. |

No builder class was needed: the parser (and later the exporter) collects
a node's fields in lists and builds the immutable node from them at once.

### 5.2 Reading and writing text

| Class | Responsibility |
| --- | --- |
| `_WrlTokenizer` | Bytes from a `PersistenceElement` (`readBytes`, buffered by the tokenizer itself) into tokens. It handles UTF-8, `#` comments, commas as white space, quoted strings with `\"` and `\\` escapes, and line numbers. |
| `ReaderWrl` | Static facade: `readDocument(PersistenceElement*, diagnostics)` returns a `WrlDocument` (or `nullptr` when an error stopped the parse) and the diagnostics with line numbers. |
| `_WrlParser` | The Annex A grammar, type-directed through `WrlNodeType`. It handles `DEF`/`USE` and PROTO scopes (one per prototype body), `IS` with the Table 4.4 access rules, `PROTO`, `EXTERNPROTO`, `ROUTE` type checks and `Script` interfaces. Unknown nodes and fields, undefined names and wrong `IS`/`ROUTE` types are reported and skipped; malformed values and structure stop the parse. It also reads `WrlBuiltInNodeTypes`' interface table. |
| `WriterWrl` | A `WrlDocument` as text, through `PersistenceElement::writeBytes`. Layout is canonical: two-space indentation, one field per line, up to 8 values per line, only the fields written in the document, `SFImage` pixels in hexadecimal. A node is written whole once and then with `USE`; a node shared without a `DEF` name gets a generated one (`_1`, ...). Numbers are written in their shortest round-trip text (`java::Double::toString`, which every port emulates, without a trailing `.0`) by default, or with 1–17 significant digits. |
| `WrlDiagnostic` | Immutable: severity, line and message. Errors do not throw. The reader returns a status (`PersistenceStatus` style) and the diagnostics, which also suits TurboC. |

### 5.3 Scene mapping

| Class | Responsibility |
| --- | --- |
| `WrlSceneImporter` | `WrlDocument` → `SimpleScene`. It walks the scene graph with a stack of affine placements, expands `PROTO` instances, resolves `Inline` and `EXTERNPROTO` through the provider, and maps the nodes as §6 describes. Everything it cannot represent goes into a `WrlImportReport`: node, line and reason. |
| `WrlSceneExporter` | `SimpleScene` → `WrlDocument`. One `Transform` per body, its geometry as the matching node (§7), its material as `Appearance`, and its cameras, lights and background. |
| `WrlImportReport` | Folded into the diagnostics (V5): every loss is a `WrlDiagnostic` warning with the line of its node, in the same list as the reading problems. One class less. |
| `WrlCameraMapping` | `Camera` ↔ `Viewpoint`: orientation as axis and angle, and the field of view of the smaller window side. It depends on `Camera` only, so RPK can use it without `SimpleScene` (§8). |

### 5.4 Entry point and resources

`PersistenceWrl` offers these static operations (as built in V9):

- `bool importEnvironment(PersistenceElement *source, const java::String &baseUrl, WrlResourceProvider *provider, SimpleScene *scene, java::ArrayList<WrlDiagnostic> *diagnostics)`:
  read, expand the prototypes, import. On any error nothing is imported
  and it returns false;
- `bool exportEnvironment(PersistenceElement *destination, const SimpleScene &scene, const WrlExportConfiguration &configuration, java::ArrayList<WrlDiagnostic> *diagnostics)`;
- callers that want the document only use `ReaderWrl::readDocument` and
  `WriterWrl::writeDocument` directly.

`WrlResourceProvider` is an abstract class that the application
implements:

- `PersistenceElement *open(const java::String &url)` returns null when
  the resource is not available. The package resolves the URL first, with
  the static `resolve(url, baseUrl)` (fragment removed; a URL with a scheme
  or a leading `/` is kept, any other is taken from the folder of the
  naming file), so that nested files resolve against their own URL. (Done
  in V3 with `open` only.)
- `Image *readImage(const java::String &url)`, with the URL already
  resolved, keeps image decoding out of this package. Row 0 of the image
  is the top of the picture; the importer turns it into VITRAL's texture
  convention. The default returns null. (Done in V9.)
- In C++, `io/geometry/WrlFileResourceProvider` serves local files and
  `file:` URLs (`ImagePersistence` for images) to
  `EnvironmentPersistence`; other schemes are not opened.

VRML 97 requires PNG and JPEG (Table 7.1), and the textures in `etc` are
PNG (`miniearth.png`, `jed1.png`) and JPEG (the cube maps). The package
does not decode them: `readImage` does, in the application (D6).

- VITRAL C++ on Linux already decodes PNG through libpng (`WITH_PNG`, on
  by default) and JPEG through libjpeg (`WITH_JPEG`, off by default) in
  `io/image/ImagePersistence`, besides its own Targa and RGBE readers.
- Java has the JDK (`javax.imageio`); TypeScript has the browser's image
  decoding, or a Node module.
- The minimal kernel builds VITRAL with `VITRAL_WITH_ZLIB`,
  `VITRAL_WITH_PNG` and `VITRAL_WITH_JPEG` against Vitral's own codecs in
  `pkgs/zlib`, `pkgs/libpng` and `pkgs/libjpeg` (V14, V15): each a header
  with the subset of the real library's API that `GzipPersistenceElement`
  and `ImagePersistence` call. The Linux and macOS builds use them in
  place of a system library they do not find, or with
  `-DVITRAL_OWN_CODECS=ON` (D16).

An `ImageTexture` whose image cannot be decoded is reported, and the body
keeps its material.

`WrlExportConfiguration` (getters and setters) holds:

- `significantDigits`;
- the up axis (§6.1);
- the `WorldInfo` title and info;
- the `NavigationInfo` type and headlight;
- whether default values are omitted.

Compressed input: many `.wrl` files are gzip-compressed (D5). The
application opens them through a `PersistenceElement` decorator that
inflates, so the package reads plain bytes and the decorator serves every
reader. In cpp it is `GzipPersistenceElement` in `io`, on zlib's
`inflate` API (a `WITH_ZLIB` option found like `WITH_PNG`); in Java,
`java.util.zip.GZIPInputStream`; in TypeScript, the platform's gzip
(`DecompressionStream` in the browser, the `zlib` module in Node). In the
minimal kernel, zlib's API comes from Vitral's own `zlib` (`pkgs/zlib`),
which has what `GzipPersistenceElement` calls (V14).

## 6. Mapping VRML 97 to VITRAL

### 6.1 Axes and units

- VRML is Y up, and VITRAL is Z up.
- The importer applies one root rotation, +90° about X, which maps +Y to
  +Z. The exporter applies its inverse. This matches what
  `ReaderObj`/`WriterObj` do.
- Configuration can turn it off.
- Units are metres and radians, as VITRAL uses.

### 6.2 Placement

A `Transform` is `T·C·R·SR·S·SR⁻¹·C⁻¹`. Its product with the parent
placement goes into `SimpleBody::setAffinePlacement`, forward and inverse
(VITRAL supports any affine placement).

Shared geometry (`USE`) becomes one `Geometry` object referenced by several
bodies. VITRAL already distinguishes owned from shared materials and
textures. Geometry has the same pair (`setGeometry` owns,
`setGeometryReference` does not; checked in V5–V6).

### 6.3 Geometry

| VRML | VITRAL (`environment/geometry/…`) | Status |
| --- | --- | --- |
| `Sphere` | `volume/Sphere(radius)` | exists |
| `Box` | `volume/Box(size)` | exists, centred like VRML |
| `Cylinder` | `volume/Cone(r, r, h)`, placed by axis Y→Z and −h/2 (VITRAL's base is at z = 0) | exists; needs independent caps (§6.3.1) |
| `Cone` | `volume/Cone(bottomRadius, 0, height)`, same placement | exists; needs independent caps (§6.3.1) |
| `IndexedFaceSet` | (a) all triangles → `surface/TriangleMesh`; (b) all quads → `surface/QuadMesh`; (c) otherwise a new **`surface/PolygonMesh`** (decision D2) | `TriangleMesh` and `QuadMesh` exist. `PolygonMesh` is new. Per-face colors or normals (`colorPerVertex FALSE`) split vertices but do not tessellate. `ccw`, `convex`, `solid` and `creaseAngle` are kept. |
| `ElevationGrid` | new **`surface/ElevationGridSurface`** (a height field as a surface; VITRAL's `HeightFieldSolid` is a solid block) | new |
| `Extrusion` | new **`surface/ExtrusionSurface`** (spine, cross section, scale, orientation, caps) | new |
| `IndexedLineSet` | new **`curve/PolylineSet`** (curves, with colors per vertex or per line) | new |
| `PointSet` | new **`PointCloud`**, in a new `point/` package (decision D11) | new |
| `Text` | needs a pure C++ font outline source. VITRAL's `Freetype2FontReader` uses FreeType, which constraint 1 rules out. | Reported, not imported (decision D7) |

Until a class exists, the importer may fall back to a `TriangleMesh` and
record the fallback in the report (decision D3).

#### 6.3.1 `Cone` and `Cylinder` with independent caps

VRML switches the parts of these nodes independently:

- `Cylinder`: `side`, `top`, `bottom`;
- `Cone`: `side`, `bottom`.

Today VITRAL's `Cone` has only one `withCaps` switch, and only in its B-rep
construction. `Cone` gets one immutable flag per part: lateral surface,
bottom disk and top disk. They are set in the constructor and read through
getters. Every operation follows the flags:

| Operation | What changes |
| --- | --- |
| Ray intersection (`doIntersectionFirstHit`, `queryFirstHit`, `emitRayCrossings`) | A missing part is not hit. |
| `exportToPolyhedralBoundedSolid` | All parts present gives the closed solid, as today. Otherwise an open lamina. The existing `buildOpenLamina` and `Tube::createWasherLamina` cover the side-only case and the disks, and are generalized to any combination. |
| CSG classification (`classifyRay`, Roth scheme) | Defined only for the closed solid. With a part missing the geometry no longer bounds a volume: `classifyRay` reports it as unsupported, and does not guess an interior. |
| Bounds, `classifyPoint` | Bounds do not change. `classifyPoint` follows the same rule as `classifyRay`. |

The `Cone` tests are repeated for all 8 combinations, including the
degenerate ones (only a disk, or nothing). The existing MGF and STEP
callers keep the default (all parts present), so their results do not
change.

#### 6.3.2 What every new VITRAL geometry must implement

Each new class goes in `volume/`, `surface/` or `curve/` according to its
dimension. It must implement:

1. **Ray intersection**: the `Geometry` contract, which is
   `doIntersectionFirstHit`, `queryFirstHit`, `emitRayCrossings` (all
   crossings along the ray), `querySurfaceDetail` (normal, texture
   coordinates, tangent frame), and `getMinMax`.
   - For `curve/PolylineSet` and `point/PointCloud`, a ray hit needs a
     thickness: a pick radius given at construction. Otherwise a hit has
     measure zero.
2. **`exportToPolyhedralBoundedSolid`**, giving VITRAL's half-edge B-rep:
   - **volume**: a closed, valid solid (`PolyhedralBoundedSolidValidationEngine`);
   - **surface**: an open lamina, as `Cone::buildOpenLamina` does;
   - **curve**: a wire B-rep built with `mvfs`/`mev`;
   - **point**: isolated vertices, one `mvfs` each.

   For curves and points, V7 must first check that
   `PolyhedralBoundedSolid` accepts several disconnected shells. If it
   does not, this is a VITRAL change of its own, decided by the owner.
   (V7: it does. `validateIntermediate` asked every face for a plane,
   which the faces of a wire or of a lone vertex do not have; since D15 a
   flag lets it accept them.)
3. **For volumes only, CSG classification in Roth's scheme** (Roth 1982,
   "Ray casting for modeling solids"):
   - `classifyRay` (`RaySolidClassification`): the in/on/out intervals of
     the ray against the solid;
   - `classifyPoint`, `classifyPointCertified` and `classifyBoxCertified`.

   VITRAL's `environment/scene/csg` combines these classifications. A
   surface that happens to be closed (a capped, closed `ExtrusionSurface`,
   or a closed `PolygonMesh`) does not classify by itself. It takes part in
   CSG through its `PolyhedralBoundedSolid` export, which is a volume.

Every geometry ships with unit tests in
`base/src/test/vsdk/toolkit/environment/geometry/<dimension>/`:

- intersection against its own B-rep export (same hits within tolerance);
- bounds;
- B-rep validity;
- for volumes, `classifyRay` intervals on rays through, tangent to and
  missing the solid, including a CSG union and difference with a `Box`.

### 6.4 Appearance

`Material` becomes a `SimpleMaterial`:

| VRML field | `SimpleMaterial` |
| --- | --- |
| `diffuseColor` | diffuse |
| `ambientIntensity` × `diffuseColor` | ambient |
| `specularColor` | specular |
| `emissiveColor` | emission |
| `shininess` × 128 | Phong exponent |
| `transparency` | opacity = 1 − transparency |
| `solid` FALSE | double sided |

With no `Material`, the body is unlit (`emission` = color), as clause 4.14
requires. The importer reports any loss of meaning.

Textures:

- `PixelTexture` is decoded here: `SFImage` is plain integers.
- `ImageTexture` goes through `readImage`.
- `repeatS`/`repeatT` and `TextureTransform` have no field in VITRAL. When a
  mesh has explicit `TextureCoordinate`s, the transform is applied to the
  coordinates exactly. Otherwise it is reported.
- Clause 6 defines how textures map onto each primitive. On a `Sphere` the
  texture wraps counterclockwise, seen from +Y, starting at the meridian
  that crosses −Z. `Box`, `Cone` and `Cylinder` each have a fixed mapping
  per face or part. The importer must make VITRAL's texture coordinates
  give the same image:
  - If the primitive's parametrization differs only by a rotation about its
    axis (for example, VITRAL's `Sphere` starts its meridians at +X), the
    importer adds that rotation to the body placement. This is exact.
  - Otherwise the primitive gets a VRML texture convention option.

  The `earth.wrl` scene (§6.6) is the visual check, and a unit test
  samples the texture coordinates at known points.

### 6.5 Lights, cameras, background

- `PointLight`, `SpotLight` and `DirectionalLight` map to the VITRAL classes
  of the same names. Attenuation, `radius`, `beamWidth` and `cutOffAngle`
  are mapped where `PointLight`/`SpotLight` have the parameter, and reported
  otherwise.
- VRML scopes a `DirectionalLight` to its siblings. VITRAL lights are
  global, so this is reported.
- `Viewpoint` becomes a `Camera` through `WrlCameraMapping`. The first one
  is the active camera.
- `Background` with only `skyColor[0]` becomes a `SimpleBackground`. With
  six URLs it becomes a `CubemapBackground`. Sky and ground gradients are
  reported.

### 6.6 Test scenes in VITRAL `etc/vrml/`

The scenes are written by hand as VRML 97 files in the root `etc` folder of
the VITRAL repository, in a new `etc/vrml/`. This makes them available to
every port, the same way the `etc/polygons` and `etc/solids` test files
are. They reuse the textures already in `etc`. URLs are relative, such as
`../textures/miniearth.png`, so that the resource provider has to resolve
them against the scene's URL.

| File | Content | Checks |
| --- | --- | --- |
| `earth.wrl` | A `Sphere` with `ImageTexture { url "../textures/miniearth.png" }`, a `Viewpoint` facing the prime meridian, and a `DirectionalLight` | Sphere texture convention (§6.4). PNG through the provider (V12 with libpng, V14 with the kernel's `libpng`). |
| `earthPixel.wrl` | The same sphere with a small `PixelTexture` (an 8×4 inline `SFImage` with distinct quadrants) | Texture mapping before any PNG decoder exists. |
| `texturedBox.wrl` | `Box` with `../textures/jed1.png`, `repeatS FALSE`, and a second box with a `TextureTransform` | Per-face box mapping; reported transform. |
| `primitives.wrl` | `Box`, `Sphere`, `Cone`, `Cylinder`, each with its own `Material`, in `Transform`s | Primitives stay primitives; material mapping. |
| `capsCombinations.wrl` | The 8 `Cylinder` and 4 `Cone` combinations of `side`/`top`/`bottom` | §6.3.1. |
| `indexedFaceSets.wrl` | Triangles only, quads only, mixed and concave polygons (`convex FALSE`), `colorPerVertex FALSE`, explicit `Normal` and `creaseAngle`, `ccw FALSE`, `solid FALSE`, `TextureCoordinate` | D2 choice of class; no tessellation. |
| `transforms.wrl` | Nested `Transform`s with `center`, `scaleOrientation` and non-uniform `scale`; `DEF`/`USE` shared geometry | §6.2; shared geometry. |
| `grouping.wrl` + `inlined.wrl` | `Group`, `Switch`, `LOD`, `Billboard`, `Collision`, `Anchor`, and an `Inline` of `inlined.wrl` | Grouping semantics; `Inline` through the provider. |
| `prototypes.wrl` + `protoLibrary.wrl` | `PROTO` with `IS` nested 5 deep, and an `EXTERNPROTO` into `protoLibrary.wrl` | V3. |
| `elevationGrid.wrl`, `extrusion.wrl`, `linesAndPoints.wrl` | Each new geometry; `extrusion.wrl` includes a closed, capped ring (a volume through its B-rep) | V7. |
| `lightsAndBackground.wrl` | `PointLight`, `SpotLight`, `DirectionalLight`, two `Viewpoint`s, `NavigationInfo`, `Fog`, `WorldInfo`, and a `Background` cube map from `../cubemaps/dorise1/entorno0.jpg` … `entorno5.jpg` | §6.5; JPEG through the provider (V12 with libjpeg, V14 with the kernel's own `libjpeg`). |
| `behaviourKept.wrl` | `TimeSensor`, an interpolator, `ROUTE`, `Script`, `TouchSensor`, `Sound` | Parsed, not executed, written back unchanged (D4). |
| `syntax.wrl` | Comments, commas, string escapes, UTF-8 strings, empty `MF` fields, single values without brackets, `SFInt32` in hexadecimal, exponents | Tokenizer and reader. |
| `errors/*.wrl` | One malformed file per kind of error, each with its expected diagnostic line in a comment | Diagnostics (V2). |
| `earth.wrl.gz` | `earth.wrl` compressed with gzip | V12 (zlib), V14 (the kernel's own `zlib`). |

Every name, including those that the files reference, must also be added
to TurboC's `mappings_83.csv`. On DOS, `File::toPlatformName` then maps the
relative URLs that the application's provider resolves.

The NIST corpus and the Annex D examples stay outside the repository
(§4), because of their size. Tests that use them are optional and are
skipped when the folder is missing.

## 7. Writer

`WrlSceneExporter` writes VITRAL geometry as the matching VRML node:

- `Sphere` → `Sphere`;
- `Box` → `Box`;
- `Cone` with equal radii → `Cylinder`;
- `Cone` with a zero top radius → `Cone`;
- `TriangleMesh`, `QuadMesh` and `PolygonMesh` → `IndexedFaceSet`, polygons
  kept;
- the new classes → their nodes.

VITRAL geometries with no VRML node (`Torus`, a truncated `Cone`, `Tube`,
`BlobSolid`, `ParametricBiCubicPatch`, ...) are written as an
`IndexedFaceSet` from their VITRAL tessellation, and the export report
records it.

A body placement becomes a `Transform`:

- An affine map with positive determinant always has the form
  `R·SR·S·SR⁻¹`, through its singular value decomposition, so any such
  placement can be written.
- A placement with a reflection cannot be written, because VRML scales
  must be positive. It is reported, and its mesh is written already
  transformed.

Two round trips are tested:

- `text → document → text → document` gives equal documents;
- `SimpleScene → text → SimpleScene` gives equal scenes, within
  `significantDigits`.

## 8. RenderPark replacement

The new package replaces RPK's `io/wrl` only after VITRAL C++ passes V2–V10.

RPK does **not** need the `SimpleScene` half. `SimpleScene`/`SimpleBody`
bring in lights, backgrounds, snapshots, normal maps and ellipsoid
distances, none of which RPK's `vitralSubset.txt` has today. The `81_APP`
adapter in `Batch` builds the document directly:

- the Galerkin leaves become one `IndexedFaceSet` node: quads stay quads,
  with a `Coordinate`, a per-vertex `Color` and `solid` = back-face culling;
- the RPK camera becomes a `Viewpoint` through `WrlCameraMapping`;
- the model `Transform` turns camera-up onto +Y, as today;
- the `WorldInfo` and `NavigationInfo` nodes carry RPK's current strings
  (WALK, no headlight).

`WriterWrl` then writes the document. RPK takes the document model,
`ReaderWrl`/`WriterWrl` and `WrlCameraMapping`. It does not take the scene
mapper (decision D8).

The gate for the replacement: read the old file and the new one with
`ReaderWrl`. They must give the same documents, except for number
formatting (exact when RPK asks for C-`%g`-like 6 digits, as today) and
the dropped dead code.

## 9. Decisions for the owner

| # | Question | Recommendation |
| --- | --- | --- |
| D1 | VRML 1.0 and X3D classic encoding | VRML 97 only now. VRML 1.0 later as a second reader into the same `SimpleScene`; `.x3dv` later as a second node table. |
| D2 | `IndexedFaceSet` model | `TriangleMesh`/`QuadMesh` when uniform, else a new `PolygonMesh` in VITRAL `surface/`. |
| D3 | Geometry that VITRAL lacks, until its class exists | Fall back to `TriangleMesh`, recorded in the report, so that real files import from the first version. |
| D4 | Behaviour, media, hyperlinks | Parse, keep and write back. Never execute. |
| D5 | gzip input | **Revised 2026-12-08 (owner):** a `PersistenceElement` decorator outside the package, on the platform's gzip: zlib in cpp, the JDK in Java, the browser or Node in TypeScript (V12, V16). Own minimal `zlib` only for the minimal kernel (V14). |
| D6 | PNG/JPEG for `ImageTexture` and `Background` | **Revised 2026-12-08 (owner):** decoded by the application's `readImage`, with the platform's libraries: libpng and libjpeg in cpp (`ImagePersistence`), the JDK in Java, the browser or a Node module in TypeScript. Own minimal `libjpeg` only for the minimal kernel, which already has its PNG (V14). Progressive JPEG and GIF are left out. |
| D7 | `Text` | Reported only, until VITRAL has a pure C++ font outline source. |
| D8 | RPK uses the document API, not `SimpleScene` | Yes (§8). |
| D9 | Number format | Shortest round-trip text by default (`Double.toString` emulation, same bytes in all ports); optional fixed significant digits (`%.*g` into a memory buffer, no stream). RPK asks for 6. Done in V2. |
| D10 | Style for the later TurboC port | Write the C++11 code in the subset VITRAL already uses: `java::ArrayList`/`HashMap`, no lambdas, no `auto`, no exceptions, no `std::` containers, names of at most 31 characters. Then TurboC is a mechanical port. |
| D11 | Where `PointCloud` goes: it has dimension 0, and neither `volume/`, `surface/` nor `curve/` fits | A new sibling package `environment/geometry/point/`. The alternative is `curve/`. |
| D12 | Ray hits on curves and points | A pick radius given at construction (§6.3.2). |
| D13 | Own codecs (owner, 2026-12-08) | Written from scratch, with the least code that does the job, first as libraries of the minimal kernel (`src/main/lib/zlib`, `src/main/lib/libpng`, `src/main/lib/libjpeg`). Each one offers only the subset of the real library's API that VITRAL's code calls, so VITRAL compiles unchanged for the kernel, and decodes only the variants VITRAL reads today (owner, 2026-12-08): other color formats, bit depths, gray where not used, EXIF and the like are added when something needs them. gzip is not a library of its own: it is zlib's gzip framing, added to the kernel's `zlib`. Then they move to VITRAL `pkgs/` (V15). Choosing at run time between own and platform libraries, to measure performance, and using them in TurboC, come later, outside this plan. |
| D14 | The kernel's PNG decoder derived from stb_image, while D13 asks for own minimal code | **Done 2026-12-08 (owner):** split in two own minimal libraries, `libpng` over a separate `zlib` (§10.1). |
| D15 | Faces without area (wires, lone vertices) in `validateIntermediate` | **Done 2026-12-08 (owner):** `validateIntermediate(solid, acceptingFacesWithoutArea)`. A face whose Newell area is below `collapsedFaceAreaThreshold` needs no plane when the flag is true. Viewers and editors pass true (`PolyhedralBoundedSolidExample`, and `SceneEditorApplication` where it validates); the library (constructions, splitter, set operations, STL, STEP) and the tests pass false, as before. Ports in V16. |
| D16 | The own codecs outside the kernel (owner, 2026-12-08) | **Done 2026-12-08 (V15):** `cpp/base` uses the system's libjpeg, libpng and zlib when it finds them, Vitral's own ones (`pkgs/`) in place of each one it does not find, and the own ones for all with `-DVITRAL_OWN_CODECS=ON`; libpng and zlib go together. The own codecs link under `vitral_` names (`__asm__` labels), so a program may also load the system's (GUI toolkits do). Every variant of `SceneEditorApplication` and every program over `cpp/base` gets them without change. |
| D17 | The kernel has no C++ exception unwinding: `__cxa_throw` of `vitralStdC++` prints "terminate called" and aborts | **Done 2026-12-08 (owner: the unwinder):** `vitralStdC++` unwinds with the `.eh_frame` call frame information and the `__gxx_personality_v0` tables (`.gcc_except_table`), on x86_64 and i386, so `ReaderWrl`'s exceptions are caught in the kernel as on the host and the readers keep Java's shape. |

## 10. Steps (VITRAL C++ first)

#### Phase 1: the package

Each step ends with `cpp/scripts/compile.sh` passing in VITRAL, with its
unit tests in `base/src/test/vsdk/toolkit/io/geometry/vrml/`.

| Step | Work | Gate |
| --- | --- | --- |
| **V0** References | **Done** (2026-12-08, §4): the spec mirror; `apt-get source castle-game-engine whitedune coin3`; the NIST suite; `vrmlReferences/notes.md` on grammar edge cases, PROTO expansion, and `Extrusion`/`ElevationGrid` details. | Notes reviewed. No code copied. |
| **V0b** Test scenes (**done**) | Write the §6.6 scenes in VITRAL `etc/vrml/` by hand. Add their names to TurboC's `mappings_83.csv`. | Each file is checked against Annex A by hand. Later the V2 reader accepts it, except the `errors/` files, which must give their expected diagnostics. |
| **V1** Document model + `WrlBuiltInNodeTypes` (**done**) | §5.1, with the 54 interfaces transcribed from clause 6. | A test checks every built-in type against a list taken from the spec: field names, types, access and defaults. |
| **V2** `_WrlTokenizer`, `ReaderWrl`, `WriterWrl` (**done**) | §5.2 | Parse → write → parse gives equal documents, for `etc/vrml`, the Annex D examples and the V0 corpus. Syntax errors give diagnostics with the right line. Reading uses only `PersistenceElement`: a `grep` gate fails on `File`, `Stream`, `fopen`, `fread`, `fwrite`, `fprintf`, `printf` and `open(` in the package. |
| **V3** `PROTO`, `EXTERNPROTO`, `IS` (**done**) | Expansion as a document → document operation. | Tests with nested prototypes (depth 5, per clause 7), and `IS` on fields and `exposedField`s. |
| **V4** `WrlCameraMapping` (**done**) | §5.3 | `Camera` → `Viewpoint` → `Camera` round trip. The up = −Y case. Field of view with aspect below 1. |
| **V5** Importer: grouping, placement, primitives, appearance, lights, cameras, background (**done**) | §6.1, §6.2, §6.4, §6.5; `Sphere`, `Box`, `Cone`, `Cylinder` | Scene tests: types, placements and materials match the hand-computed values. The report lists exactly the expected losses. |
| **V6** `Cone` with independent caps; `IndexedFaceSet` → `TriangleMesh`/`QuadMesh`/fallback (**done**; the fallback is `PolygonMesh`, brought forward from V7) | §6.3.1 for `Cone`: intersection, B-rep export (closed solid or open lamina), Roth classification only when closed. §6.3 for meshes. | `Cone` tests for all 8 part combinations. Existing MGF, STEP and CSG tests unchanged. `capsCombinations.wrl` and `indexedFaceSets.wrl` import without tessellation; vertex and face counts equal the files'. |
| **V7** New geometries: `surface/PolygonMesh` (done in V6), `surface/ElevationGridSurface`, `surface/ExtrusionSurface`, `curve/PolylineSet`, `point/PointCloud` (D11) (**done**) | One sub-step each, in that order. Each implements the §6.3.2 contract: ray intersection, `exportToPolyhedralBoundedSolid`, and Roth classification for volumes. The first curve sub-step checks multi-shell B-reps. | The §6.3.2 tests pass for each class. The importer stops falling back for that node (`elevationGrid.wrl`, `extrusion.wrl`, `linesAndPoints.wrl`). The closed extrusion ring takes part in a CSG difference through its B-rep. |
| **V8** `WrlSceneExporter` (**done**) | §7 | `SimpleScene → text → SimpleScene` round trip for every geometry class. The decomposition of non-uniform scales is tested. |
| **V9** `PersistenceWrl`, `WrlResourceProvider`, `EnvironmentPersistence` entry (**done**) | §5.4. `Inline` and `EXTERNPROTO` resolved through a memory-backed test provider. | Tests with a provider over memory buffers (`FilePersistenceElement::ofBytes`): no file is touched. |
| **V10** Independent check (**done**, without `view3dscene`) | Import the V0 corpus. Optionally compare with `view3dscene`/`tovrmlx3d` (installing it is another download; ask). | No crash. Every report line is justified. |
| **V11** RPK cpp (**done**) | Add the package files to `cpp/scripts/vitralSubset.txt`, then `--refresh` and `--check`. Make the `Batch` adapter (§8). Delete `io/wrl`. Update the DGA groups: remove `16_io_vrml.txt`, add the files to `12_vitral.txt`. | §8 gate on `01_runCubeJacobi` and one office scene. Compile + those two runs only, because no corpus scene writes `.wrl`. |

#### Phase 2: applications and codecs (owner, 2026-12-08)

The package is used by `SceneEditorApplication` (VITRAL
`cpp/testsuite/ApplicationCases/SceneEditorApplication` and its Java,
TypeScript and TurboC counterparts; the minimal kernel runs the cpp one as
`sceneEditor`). Each step ends with its port's build passing and its own
gate; TurboC tests at the end, as usual.

| Step | Work | Gate |
| --- | --- | --- |
| **V12** `SceneEditorApplication` opens `.wrl` (cpp) (**done**) | File → Import accepts `.wrl` and `.wrl.gz`, through the `EnvironmentPersistence` entry of V9. The application implements `WrlResourceProvider`: files by resolved URL, images through `ImagePersistence` (libpng; libjpeg with `WITH_JPEG` turned on where found), and `.gz` through the new `GzipPersistenceElement` (zlib, D5). Diagnostics are shown in the GUI (warnings with their line numbers); a file with errors is not imported and leaves the scene as it was. Every GUI variant of the cpp editor (Xm/Xaw with OpenGL 1 and 4, GTK 4, X11 framebuffer) compiles. | Every `etc/vrml/*.wrl` (with `inlined.wrl` and `protoLibrary.wrl` reached through their parents), `earth.wrl.gz`, and every `etc/vrml/errors/*.wrl`: no crash; each error file shows the diagnostic and line written in its comment, and the scene is unchanged; `earth.wrl` shows the Earth with the prime meridian in front of the `Viewpoint`, and `lightsAndBackground.wrl` its cube map. Checked through the editor's MCP protocol where it has the tool (adding a scene import tool is part of the step), else by GUI automation. A changed VITRAL file that is in an RPK subset is copied with `--refresh` and checked with `--check`. |
| **V13** `.ray` in `SceneEditorApplication` (all ports, cpp first) (**done**) | `RaytracingOfflineExample` reads every MIT scene of `etc/geometry/mitscenes` (31 `.ray` files), but the editor does not. Find out why for each failing scene and fix it. Lead to confirm first: `Scene::importMitScene` moves bodies, lights, backgrounds and cameras out of its temporary `SimpleScene`, but not that scene's images and normal maps, which are deleted with it while textured, bump-mapped and cube-map bodies still reference them. | Per port: the 31 scenes import without a crash (valgrind clean on the import in cpp), and the editor's raytraced view of each one, at the same size and camera, matches that port's `RaytracingOfflineExample` image (AE 0, or each difference explained). |
| **V14** (D13) Own gzip and `libjpeg` in the minimal kernel (**done**) | From scratch, minimal code: the kernel's `zlib` (done for PNG: RFC 1950–1951 `uncompress`) gets the gzip framing (RFC 1952) and the streaming zlib API subset that `GzipPersistenceElement` calls; `libjpeg` (ITU-T T.81 baseline: Huffman, 4:4:4, 4:2:2 and 4:2:0, restart markers; the libjpeg API subset that `ImagePersistence` calls), in `cpp/x86_64_smp_kernel/src/main/lib/`. The kernel builds VITRAL with `WITH_ZLIB` and `WITH_JPEG` on against them. The kernel's root image gets `etc/vrml`, the textures and `etc/cubemaps/dorise1`. | First on the host: test vectors; `etc/cubemaps/dorise1/*.jpg` within ±1 per channel of libjpeg; gzip streams made by zlib inflate to the same bytes. Then the test that decides: the kernel's `sceneEditor` imports every V0b scene, among them `earth.wrl` (PNG through the kernel's `libpng`), `earth.wrl.gz` (`zlib`) and `lightsAndBackground.wrl` with its cube map (`libjpeg`), and reports the `errors/*.wrl` as V12 does. |
| **V15** (D13) Move the own libraries to VITRAL `pkgs/` (**done**) | `pkgs/zlib`, `pkgs/libpng` and `pkgs/libjpeg` as CMake projects with their host tests, as the other `pkgs` projects; the kernel builds them from there. `pkgs/README.md` updated. Then (D16) `cpp/base` takes them in place of a system library it does not find, or for all with `-DVITRAL_OWN_CODECS=ON`, on Linux and macOS. | Host tests pass from `pkgs`; V14's kernel gate passes again; V12's editor gate passes on an editor built with `-DVITRAL_OWN_CODECS=ON`. |
| **V16** Ports (**done**) | TurboC, then Java, then TypeScript, 1:1 with VITRAL C++. Delete the Java/TS `ReaderVrml`. Then RPK Java, TS and TurboC repeat V11. The new geometries, the `Cone` caps and the `validateIntermediate` flag of D15 (true in each port's `SceneEditorApplication` and `PolyhedralBoundedSolidExample`) are ported with the package. Then each port's `SceneEditorApplication` repeats V12 with its platform: Java with `GZIPInputStream` and `javax.imageio`; TypeScript with the browser's `DecompressionStream` and image decoding (a Node decoder module only with the owner's approval of the dependency); TurboC with plain `.wrl` and the images it decodes, gzip, PNG and JPEG reported (own codecs in TurboC are outside this plan). | Each port: the same unit tests on `etc/vrml`, byte-identical `WriterWrl` output for the same documents, and V12's editor gate. TurboC tests at the end, as usual. |


### 10.1 Progress log

**2026-12-08, V0–V2 (VITRAL C++, uncommitted).**

- Package `cpp/base/src/main/vsdk/toolkit/io/geometry/vrml/`: 16 classes
  (`WrlFieldType`, `WrlFieldValue`, `WrlFieldDeclaration`, `WrlNodeType`,
  `WrlStatement`, `WrlNodeField`, `WrlNode`, `WrlRoute`, `WrlPrototype`,
  `WrlDiagnostic`, `WrlDocument`, `WrlBuiltInNodeTypes`, `_WrlTokenizer`,
  `_WrlParser`, `ReaderWrl`, `WriterWrl`), listed in
  `cpp/base/CMakeLists.txt`.
- `WrlBuiltInNodeTypes` holds the 54 interfaces of clause 6 as VRML
  interface text (`Name [ declarations ]`), generated mechanically from the
  spec pages and read once by the parser: defaults go through the same code
  as files.
- The tokenizer reads whole blocks with `readBytes` when the element knows
  its length, else byte by byte with `readUInt8`.
- Tests: `cpp/base/src/test/vsdk/toolkit/io/geometry/vrml/ReaderWrlTest.cpp`
  (9 tests). They cover the built-in table, values and defaults, `DEF`/`USE`,
  Annex A number syntax, every `etc/vrml/*.wrl` (no error, stable
  write → read → write), each `etc/vrml/errors/*.wrl` (first error on the
  expected line, with the expected message start), PROTO/ROUTE/Script
  interfaces, generated `DEF` names, and a source gate against file and
  stream calls.
- External corpus (optional test, `VITRAL_VRML_CORPUS=<directory>`):
  - Annex D: 17 of 18 read and round trip. `exampleD.13.2.wrl` has an extra
    `}` in the spec itself and is rightly rejected.
  - NIST: 726 of 770 read and round trip stably. The 44 rejections are not
    VRML 97: X3D fields left by the X3D → VRML conversion (`metadata`,
    `centerOfRotation`, `description`), DEF names containing `.`, duplicate
    Script declarations, a Script that `USE`s itself (a cycle; §4.4.2
    requires a DAG), the X3D `KeySensor` and a `ROUTE` between different
    types.
- `etc/vrml/prototypes.wrl` was corrected: it mapped the `field`
  `Box.size` to an interface `exposedField`, which Table 4.4 forbids. Now
  `boxColor` is the `exposedField` (mapped to `Material.diffuseColor`) and
  `boxSize` the `field`.

**2026-12-08, V3 (VITRAL C++, uncommitted).**

- `WrlPrototypeExpander::expand(document, baseUrl, provider, diagnostics)`
  gives a new document with built-in node types only:
  - Each PROTO instance becomes a copy of the first node of its body. The
    copy takes `IS` values from the instance, with the interface defaults
    when the instance has none, and the instance's DEF name when it has
    one.
  - Copies are made once per node and expansion scope, so `USE` keeps
    sharing (the two spheres of `Pair` share one `Appearance`).
  - Left out, as VRML draws none of it: PROTO declarations, the other body
    nodes and routes, `IS` on events. Also left out, with a warning:
    instances of an EXTERNPROTO that no URL resolves, and routes to or
    from an instance.
  - Nesting is limited to 64 levels, which stops EXTERNPROTO cycles with
    an error.
- `WrlResourceProvider` (abstract, `open(url)` plus static
  `resolve`/`getFragment`).
  - An EXTERNPROTO takes the first of its URLs that gives a file holding
    the named PROTO, or the first PROTO of the file when the URL has no
    fragment.
  - A URL whose data is not VRML 97 (the `.x3d` entries of NIST URL lists)
    gives a warning, and the next URL is tried.
- `WriterWrl` now gives every node a unique written name (`name_2`, ...),
  since the copies of a PROTO body repeat its DEF names.
- Tests: `WrlPrototypeExpanderTest.cpp` (5 tests).
  - `prototypes.wrl` expands as its comment says: the Level5 → Level1
    chain, the EXTERNPROTO `Pillar` from `protoLibrary.wrl`, and the
    shared `Appearance`.
  - Script interfaces with `IS`, and kept and dropped routes.
  - A missing EXTERNPROTO, nested libraries with relative URLs, and an
    endless EXTERNPROTO cycle.
- The corpus test also expands every valid file and checks that the
  expanded document round trips. That holds for all of NIST; its
  EXTERNPROTO samples give the spheres their descriptions expect.
- valgrind: no errors and no leaks, on the unit tests and on the NIST
  EXTERNPROTO and PROTO directories.

**2026-12-08, V4 (VITRAL C++, uncommitted).**

- `WrlCameraMapping` has two static operations, and depends on `Camera`,
  `Matrix4x4d` and `Quaterniond` only.
  - `applyViewpoint(position, axis, angle, fieldOfView, placement, camera)`
    aims a camera as the Viewpoint. `placement` is the parent transform
    times the Y-up → Z-up rotation; with scales or shears, the up vector
    is re-orthogonalized against the front.
  - `computeViewpoint(camera, toViewpoint, ...)` gives the inverse. The
    rotation matrix goes to axis and angle through
    `Matrix4x4d::exportToQuaternion` (Shoemake's branches), so the
    half-turn case (up = −Y, angle π) gets its proper axis. That is the
    case RPK's writer gets wrong today.
  - `fieldOfView` is the angle of the smaller side, and `Camera::fov` is
    vertical in degrees; `verticalDegrees` and `fieldOfViewOf` convert
    between them through the viewport aspect.
- Tests: `WrlCameraMappingTest.cpp` (5 tests).
  - The default Viewpoint is VITRAL's default view (front +Y, up +Z,
    45°).
  - 175 orientations round trip Camera → Viewpoint → Camera to 1e-9.
  - The upside-down half turn, a portrait viewport, and a scaled and
    sheared placement.
- Found in VITRAL, not changed: the inline `Matrix4x4d::transformPoint` and
  `transformDirection` apply the transpose (row vectors), while
  `multiply(Vector3Dd)` and `translation` use column vectors. Nothing else
  calls them. The package uses `multiply` and `withoutTranslation`.

**2026-12-08, V5 (VITRAL C++, uncommitted).**

- `WrlSceneImporter::importScene(document, baseUrl, provider, scene,
  diagnostics)` expands the prototypes, then walks the roots under the
  Y-up → Z-up rotation:
  - grouping: `Transform` (T·C·R·SR·S·SR⁻¹·C⁻¹), `Group`, `Anchor`,
    `Collision`, `Billboard` (reported), `Switch`, `LOD` (level 0,
    reported when it has more);
  - `Shape` → `SimpleBody` with its affine placement and a primitive:
    - `Sphere` → `Sphere`;
    - `Box` → `Box`;
    - `Cylinder` → `Cone(r, r, h)`;
    - `Cone` → `Cone(r, 0, h)`;
  - a geometry node shared by `USE` gives one geometry: the first body
    owns it, the others reference it;
  - each body owns its own copy of the `SimpleMaterial`;
  - each `PixelTexture` becomes one image owned by the scene (row 0 = the
    bottom row of the SFImage, sampled at v = 0).
- Local frames:
  - `Cone` and `Cylinder` get `Rx(−90°)·T(0, 0, −h/2)`.
  - `Sphere` gets `Rx(−90°)·Rz(90°)`, so VITRAL's meridians (starting at
    +X) match VRML's texture seam at −Z. This is exact; the test samples
    the four quarter colors of `earthPixel.wrl` by ray casting.
- Material, §6.4:
  - no `Material` gives unlit white (emission 1, diffuse 0);
  - an unlit texture becomes a lit diffuse one, and is reported.
- Lights:
  - `PointLight` and `DirectionalLight` (color × intensity);
  - `SpotLight` with `radius = cos(beamWidth)` and
    `falloff = cos(cutOffAngle)`; VITRAL blends between them with a smooth
    step, VRML linearly;
  - `on FALSE` is skipped;
  - attenuation, `ambientIntensity` and the sibling scope of a nested
    `DirectionalLight` are reported.
- Cameras and background:
  - each `Viewpoint` → `Camera` through `WrlCameraMapping`, the first one
    active;
  - the first `Background` → `SimpleBackground` (`skyColor[0]`), with
    gradients and panorama URLs reported.
- Reported and left for later steps:
  - the other geometry nodes (V6, V7);
  - `ImageTexture` and `MovieTexture` (V13, V14);
  - `Inline` (V9);
  - open `Cone`/`Cylinder` parts (V6);
  - `TextureTransform` and `repeatS`/`repeatT`;
  - texture coordinates of `Box`/`Cone`/`Cylinder` (VITRAL's, not
    VRML's);
  - `Fog` and `Sound`.
  - `NavigationInfo` (headlight) is ignored for now.
- Tests: `WrlSceneImporterTest.cpp` (5 tests) on `primitives.wrl`,
  `transforms.wrl`, `earthPixel.wrl`, `lightsAndBackground.wrl` (exactly
  the 5 expected warnings, with their lines) and `behaviourKept.wrl`.
- Over the 726 valid NIST files: no crash, 4139 bodies, 179 lights and
  1586 cameras. The most common reports are the geometry nodes of V6/V7
  and `Text`. valgrind is clean on the tests and on a sample of 91 NIST
  files.
- Found in VITRAL and fixed on 2026-12-08, by owner order, in all four
  VITRAL ports. `Sphere::doExtraInformation` took the `x < EPSILON`
  branch, meant for negative x, for every x in [0, EPSILON], so near the
  +Y and −Y meridians u was off by 0.5.
  - Now the branch follows the sign of x. On x = 0 it takes the limit
    from x > 0. The poles keep no longitude (NaN, so no UV and no
    tangent), as `SphereTest.RequestedAndAvailableAreDistinctAndResettable`
    expects.
  - Values outside that strip are unchanged, bit for bit.
  - Two new tests in `SphereTest.cpp`.
  - Gates: C++ `compile.sh` passed 1797/1797. VITRAL Java compiles
    (`:base:compileJava`), TypeScript type-checks (`@vitral/base` build),
    and the TurboC copy passes `checkTurboCpp.py` and a C++98 syntax check.
  - `Sphere` copied into the four RPK subsets; `--check` passes for Java,
    TypeScript and TurboC.
  - The C++ subset still differs in `AlgebraPrimitives.cpp`. That gap
    dates from VITRAL `5e2926b41` and was left as it was.

**2026-12-08, V6 (VITRAL C++, uncommitted).**

- `Cone` has one flag per part (side, bottom, top), fixed in a new
  constructor and read with `hasSide`, `hasBottom` and `hasTop`. The old
  constructor gives the closed cone. `isClosed()`: the side and every disk
  of radius greater than 0.
  - Rays hit only the parts present. The classic
    `doIntersectionFirstHit` of the closed cone is unchanged bit for bit
    (same EPSILON, same tie order).
  - New typed queries:
    - `queryFirstHit`, `querySurfaceDetail` and `emitRayCrossings`:
      entering and leaving for the closed cone, `Tangent` for an open one,
      as the washer of `Tube`;
    - `classifyRay` (Roth) and `classifyPoint`: for the closed cone, from
      its interior interval (slab ∩ side quadric, one interval since it is
      convex); an open one reports `Unsupported`;
    - `doContainmentTest` of an open cone: `LIMIT` near a present part,
      else `OUTSIDE`.

    The closed `Cone` used to report `Unsupported` to all of them. It now
    takes part in CSG ray classification; certified point and box
    classification is still not implemented, so
    `ConservativeBoundsTest` is unchanged.
  - `exportToPolyhedralBoundedSolid` follows the flags (`withCaps` false
    still drops both disks):
    - closed: the solid, as before;
    - side alone: the lamina, as before;
    - side and one disk: a cup, a circular lamina at the rim swept twice
      (by each face) to the disk end, so it has the topology of a sphere;
    - disks alone: one circular lamina per disk, two shells when both;
    - nothing: an empty solid.

    Only Euler operators already in the RPK subsets are used.
  - RPK uses `Cone` only through `exportToPolyhedralBoundedSolid(n, 1,
    false)`, which did not change. `Cone.h`/`Cone.cpp` copied to the RPK
    C++ subset, and RPK C++ builds. The `AlgebraPrimitives.cpp` gap
    remains.
- New `surface/PolygonMesh` (immutable), the fallback of D2:
  - polygons of any size, convex or not, never triangulated;
  - optional normals, colors and texture coordinates per vertex;
  - `convex`, `solid` and `creaseAngle` kept;
  - ray hits by plane and crossing number, borders included; normals and
    texture coordinates by mean value coordinates (Hormann and Floater
    2006), exact for linear data on concave faces;
  - crossings `Unclassified` with the face index, as `TriangleMesh`;
  - `exportToPolyhedralBoundedSolid` through
    `PolyhedralBoundedSolidMeshConstructions`: the solid of a closed mesh,
    else a lamina whose back sheet shares the border vertices. A chord (an
    inner edge between two border vertices) would be in both sheets, so on
    the back sheet it is split at its middle. A non-manifold mesh gives
    nullptr.
- `_WrlIndexedFaceSetImporter`, used by `WrlSceneImporter`:
  - all triangles → `TriangleMesh`, all quadrilaterals → `QuadMesh`, else
    `PolygonMesh`;
  - `ccw FALSE` reverses the faces;
  - normals, colors and texture coordinates per vertex or per face,
    through their index fields;
  - a point whose corners have different attributes is split. The first
    vertex keeps the index of the point; the others go at the end. Without
    splits the mesh has the file's points, used or not, in their order.
  - Reported: faces with fewer than 3 vertices or indexes out of range,
    attribute indexes out of range, `creaseAngle` without normals (faces
    shaded flat), and a texture without `texCoord` (VRML's default mapping
    is not generated yet).
- Tests: 39 new, gate 1813/1813, valgrind clean on the touched tests.
  - `ConePartsTest.cpp` (8): the 8 combinations for hits, crossings,
    Roth classification, containment and B-rep; rays through, tangent to
    and missing the cone; CSG union and difference with a `Box`.
  - `PolygonMeshTest.cpp` (6).
  - `WrlSceneImporterTest`: `capsCombinations.wrl` (12 bodies with their
    flags) and `indexedFaceSets.wrl`.
- NIST (770 files): no crash, and no `IndexedFaceSet` left unimported.
  Most frequent reports: `TextureTransform` (575), textures without
  `texCoord` (454), `Text` (388), `Extrusion` (214), `ElevationGrid` (202).
- Pending from V6: the Java, TypeScript and TurboC VITRAL ports of `Cone`
  and `PolygonMesh`, with the rest of the package (cpp first).

**2026-12-08, V7 (VITRAL C++, uncommitted).**

- New `surface/PolygonalSurface`: the base of the surfaces stored as a
  `PolygonMesh` (ray queries, bounds and B-rep delegated to it, with the
  hits given as the derived surface's). A derived class may refine the
  detail of a hit (`refineDetail`).
- New `surface/ElevationGridSurface` (VRML 6.17), immutable, with all the
  fields of the node: 2 triangles per cell, split along the diagonal from
  (i + 1, j) to (i, j + 1); normals and colors per vertex or per cell;
  VRML's default texture coordinates; `ccw`, `solid`, `creaseAngle`. Grids
  whose field sizes do not match are invalid (no hits, indeterminate
  bounds). The B-rep is a lamina.
- New `surface/ExtrusionSurface` (VRML 6.18), immutable:
  - the spine-aligned cross-section planes of 6.18.2 (closed spines,
    straight spines, points where the spine is straight, reversed Z);
    `scale` and `orientation` per spine point, or one for all;
  - sides as 2 triangles per quadrilateral, so a twisted quadrilateral is
    exact; caps as one polygon each, concave allowed; VRML's texture
    coordinates for sides and caps;
  - the B-rep joins the repeated points of a closed cross section and, when
    on the same places, of a closed spine. A closed ring is a solid (a
    torus of genus 1) and takes part in a `SUBTRACT` with a `Box`, with the
    expected volume. VRML makes caps also on a closed spine: the two are on
    the same place looking to opposite sides, so the B-rep leaves the pair
    out.
- New `curve/PolylineSet` (VRML 6.24) and `point/PointCloud` (6.36), in a
  new `point/` package (D11). Colors per point or per polyline. For ray
  queries (D12) each segment is a capsule and each point a sphere of the
  pick radius given at construction; a hit is on the border of their union,
  as computed by the package-internal `element/_RayPickIntervals` and
  `element/_RayPickVolumes`. The bounds include the pick radius.
  - B-reps: a wire, one shell per polyline (`mvfs`, `smev`, and `smef` to
    close a closed polyline), and one vertex-only shell per point.
  - `PolyhedralBoundedSolid` accepts several disconnected shells, and the
    topology of these B-reps is sound (Euler–Poincaré per shell, every
    edge with its two halves). `validateIntermediate` rejects them: its
    planarity check asks every face for a plane, which the faces of a wire
    or a lone vertex do not have. (Settled by D15: a flag of
    `validateIntermediate` accepts faces without area; the tests now
    check both values.) The tests check the topology through
    `PolyhedralBoundedSolidTopologySummary` too.
- Importer:
  - `_WrlIndexedFaceSetImporter` renamed `_WrlGeometryNodeImporter`; it
    also converts `ElevationGrid`, `Extrusion`, `IndexedLineSet` and
    `PointSet`. None of the four is reported as not imported any more.
  - Line colors follow the face rules (`colorIndex`, per vertex or per
    polyline; a point of two colors is split).
  - Lines and points take only the `emissiveColor` of their `Material`
    (4.14.2).
  - The pick radius of lines and points is 1/200 of the diagonal of their
    points' box.
  - Reported: `creaseAngle` (faces shaded flat), polylines with fewer than
    2 points or indexes out of range, `ElevationGrid` field sizes that do
    not match.
  - Fix: a Shape under a non-uniform scale was left out as "singular":
    `Matrix4x4d::inverse` left the last row of the inverse a rounding off
    [0 0 0 1], which `AffinePlacement` rejects. The importer now sets that
    row of the affine inverse exactly. `Matrix4x4d` is not changed.
- Tests: 22 new (`ElevationGridSurfaceTest` 4, `ExtrusionSurfaceTest` 6,
  `PolylineSetTest` 5, `PointCloudTest` 2, `WrlSceneImporterTest` 5,
  among them `elevationGrid.wrl`, `extrusion.wrl` and `linesAndPoints.wrl`),
  all 1761 C++ unit tests pass, valgrind clean on the new tests.
  `compile.sh`: C++ ctest 1835/1835 and TypeScript pass. Java stops at
  `verifyAttributeNames` because of 9 names from VITRAL `5e2926b41`
  (`Bounds2Di`, `Vector2Di`, `Vector3Di`), which predate this step and are
  not part of it. The one name of this step that failed
  (`ElevationGridSurface::uvs`) is renamed. TurboC's `mappings_83.csv`
  takes the `etc/vrml` names.
- NIST (770 files, 726 read): no crash.
  - 5604 bodies, 170 more than before the scale fix.
  - No `ElevationGrid`, `Extrusion`, `IndexedLineSet` or `PointSet` left
    unimported, except 6 grids of `test_xSpacing.wrl` and
    `test_zSpacing.wrl`, whose `zDimension` is missing (0) in the
    translated file.
  - Every imported grid (288), extrusion (215), polyline set (101) and
    point cloud (17) exports its B-rep.
- RPK: no RPK subset file changed; the four subsets are still identical to
  VITRAL, except for the known `AlgebraPrimitives.cpp`.
- Pending from V7: the Java, TypeScript and TurboC VITRAL ports of the new
  classes (cpp first).

**2026-12-08, D14 (VITRAL minimal kernel, uncommitted).** The kernel's
PNG reader, derived from stb_image (7,086 lines with its own zlib
decoder), is replaced by two own minimal libraries in
`cpp/x86_64_smp_kernel/src/main/lib/` (801 lines in all):

- `zlib/`: `zlib.h` with `uncompress` and its types and codes, and
  `ZlibInflater.cpp`: zlib header, stored, fixed and dynamic blocks,
  Adler-32. Whole input and output in memory, back references read from
  the output, Huffman codes decoded bit by bit from canonical counts.
- `libpng/`: `png.h` with only the libpng read API that
  `ImagePersistence` calls (the simplified `png_image_*` API and the write
  stubs are gone, as nothing in the kernel calls them), and
  `PngDecoder.cpp`: 8 bit, non interlaced gray, RGB and RGBA, the five
  filters, ancillary chunks skipped, CRCs not checked. Gray stays because
  `etc/icons/marker72.png` is a GUI icon; every other variant fails
  `png_read_info`.

Checks:

- Host, ASan and UBSan: the 195 `etc` PNGs through the
  `importRGB`/`importRGBA` call sequences give the same bytes as the old
  decoder (390 of 390).
- 626 zlib streams from Python's zlib (levels 0–9, all strategies,
  sync-flushed blocks, empty input) inflate to the same bytes, and
  truncated, corrupted, wrong-checksum, too-small-buffer and random
  streams are rejected. One flipped byte that real zlib also accepts with
  the same output is the only exception.
- Palette, 16 bit, interlaced, gray with alpha, short data, a bad filter,
  oversized and truncated PNGs are rejected.
- Kernel: `scripts/run64.sh -n` and `run32.sh -n` build. In QEMU, x86_64
  and i386, `sceneEditor` shows its PNG tool bar icons (RGB with masks,
  and the gray `marker72.png`).

VITRAL HEAD did not build the kernel since `dd24bb44f` (2026-12-06):
`render/GeometryTessellator.cpp`, `ParametricCurvePainter.cpp` and
`TriangleArrayBuilder.cpp` included `<limits>` and `<algorithm>`, which
the kernel does not have, and since `b50303ad3` the framebuffer renderer
used `ProjectedLinesViewBuilder`, missing from the kernel's (and the
`x11_framebuffer` variant's) source list. The kernel checks above were
therefore made in a temporary worktree at `dd24bb44f^`. Fixed the same
day by owner order (uncommitted): `java::Double::MAX_VALUE` and
`java::Math::max` in those files, one shared
`SceneEditorApplication/framebufferSources.cmake`, `cpp/scripts/compile.sh`
now builds the x86_64 kernel, and the rules are in `cpp/README.md`
("Keeping the minimalistic kernel building").

**2026-12-08, V8 (VITRAL C++, uncommitted).** V0–V7 are VITRAL commit
`de01ba11e`.

- `WrlSceneExporter::exportScene(scene, configuration, diagnostics)` gives
  a new `WrlDocument`, which `WriterWrl` writes. In file order:
  `WorldInfo` and `NavigationInfo` (when the configuration has them), the
  active `SimpleBackground` as `Background`, the cameras as `Viewpoint`s
  (the active one first, as the bound one), the lights, and one
  `Transform` with a `Shape` per body.
- `WrlExportConfiguration` (getters and setters): significant digits,
  Z up to Y up (on by default; the exact inverse of the importer's
  rotation), omitting default values (on by default), `WorldInfo` title
  and info, `NavigationInfo` types and headlight.
- `WrlTransformDecomposition` (public, immutable): an affine map with a
  positive determinant as the fields of a Transform, through the polar
  decomposition L = R x (V x S x V^T): R is `rotation`, V is
  `scaleOrientation`, S is `scale`. V comes from the symmetric eigenvalue
  problem of L^T x L (cyclic Jacobi); a uniform scale gets the identity as
  its orientation. Its `axisAngleOf` is also what `WrlCameraMapping` now
  uses, instead of its own copy.
- Package-internal `_WrlGeometryNodeExporter`, the inverse of
  `_WrlGeometryNodeImporter`, with the same convention maps for `Sphere`,
  `Box` (re-centred) and `Cone`/`Cylinder`:
  - `Sphere`, `Box`, `Cone` with equal radii (`Cylinder`, with its three
    parts) or a zero top radius (`Cone`);
  - `TriangleMesh`, `QuadMesh`, `PolygonMesh` as `IndexedFaceSet`, with
    their normals, colors and texture coordinates per vertex;
  - `ElevationGridSurface`, `ExtrusionSurface`, `PolylineSet` and
    `PointCloud` with every field of their nodes;
  - any other geometry (a truncated `Cone`, `Torus`, ...) as an
    `IndexedFaceSet` of the faces of its B-rep, or of its triangles
    (`GeometryTriangulator`), reported. A B-rep face with holes is
    triangulated in its plane (`MonotoneDecompositionTriangulator`),
    since an `IndexedFaceSet` has no holes.
- Package-internal `_WrlNodeBuilder`: collects the fields of a built-in
  node with the types of their declarations and leaves out defaults.
- A geometry, material or texture shared by several bodies is written
  once and then with `USE`. Textures are written as `PixelTexture`
  (`ImageTexture` needs the resource provider of V9).
- Materials: the inverse of the import mapping (§6.4); the unlit white
  material of a Shape without `Material` is written as no `Material`;
  lines and points take only the emission. Reported: an ambient color not
  proportional to the diffuse one, `ambientIntensity` or a Phong exponent
  out of range, reflection, refraction and transmittance.
- Lights: intensity is the largest component of the emission and color
  the emission over it; above 1 is reported. A `SpotLight`'s beam width
  and cut-off angle are the arc cosines of its radius and falloff; its
  exponent is reported. Other lights (`AmbientLight`) are reported.
- A placement with a reflection is reported, and the geometry is written
  already placed (lines and points keep their node; other geometry its
  polygons, reversed so that they still face outside).
- Names become VRML identifiers (`identifierOf`): invalid characters to
  `_`, a leading digit or sign gets a `_`, keywords get one after.
- Fix found on the way: `SimpleScene::getActiveBackground` and
  `getActiveCamera` read their list without a range check (a scene without
  a background crashed); the exporter checks the indexes itself.
  `SimpleScene` gains `const` getters for its cameras and backgrounds, as
  for bodies and lights.
- Tests: `WrlTransformDecompositionTest` (7) and `WrlSceneExporterTest`
  (9): `SimpleScene → text → SimpleScene` for every geometry class under
  placements with non-uniform scales along rotated axes, with materials;
  shared geometry, material and texture (`USE`); lights, cameras and
  background; a reflected placement; a truncated `Cone`; identifiers;
  configuration; stable text (write → read → write); and the `etc/vrml`
  scenes imported, exported and imported again (same geometry classes,
  placements and bounds). All VRML tests pass; valgrind clean.
  `compile.sh`: C++ ctest 1851/1851.
- NIST (726 files read): import → export → write → read → import gives
  the same bodies (5604), geometry classes and placements (within
  1e-9 relative), lights and cameras, with no export warning.
- RPK: no RPK subset file changed (still identical but for the known
  `AlgebraPrimitives.cpp`).
- Size: about 1,500 lines of C++ for the exporter part (estimate: 450), mostly
  the per-node mapping and the decomposition.

**2026-12-08, V9 (VITRAL C++, uncommitted).**

- `vrml/PersistenceWrl` (§5.4): `importEnvironment` reads, expands and
  imports, and leaves the scene as it was on any error;
  `exportEnvironment` exports and writes.
- `WrlResourceProvider::readImage(url)`, default null.
  `io/geometry/WrlFileResourceProvider` (outside the package) opens local
  paths and `file:` URLs, and decodes images with `ImagePersistence`.
- `EnvironmentPersistence` reads `.wrl` (any case of the extension)
  through `PersistenceWrl` and that provider: the first error is thrown as
  `java::IOException`, warnings are logged. `exportEnvironmentWrl` writes
  a scene.
- Importer:
  - `Inline` imports the first URL that opens and reads, in place, with
    its own URL as the base of the URLs inside it. A URL that opens but is
    not VRML 97 gives way to the next (4.5.2), as for `EXTERNPROTO`.
  - Cycles (a URL being inlined) and nesting past 32 levels are reported
    and left out. The expanded documents live until the import ends,
    since nodes are keys of the importer's maps.
  - Warnings inside an `Inline` go on the line of the outermost `Inline`,
    with the file and line inside it in the message. `EXTERNPROTO`
    library problems likewise go on the line of the instance (they had
    line 0).
  - `ImageTexture` takes the first URL whose image is read, flipped to
    VITRAL's rows. `MovieTexture` is reported as not decoded.
  - A `Background` with six readable panorama images becomes a
    `CubemapBackground`: VRML front (−Z), right, back, left, bottom and
    top are VITRAL's faces of the same names after the Y-up to Z-up turn.
    Fewer than six, or one unreadable, falls back to the sky color.
  - `etc/vrml/lightsAndBackground.wrl` had its faces in the wrong fields
    (seen with the cube map now imported). They were reordered on the same
    lines.
- Fixes found on the way:
  - `SimpleScene::getActiveCamera` on an empty camera list (as for
    backgrounds in V8): the importer checks first.
  - A `Transform` with a zero scale (legal VRML) threw
    `VSDKFatalException` from `Matrix4x4d::inverse`. `Matrix4x4d` gains
    `isInvertible()`, the same scale-free test as `invert`; the Shape is
    reported and left out.
  - `ImagePersistence::importRGB` freed `malloc`ed lines with `delete[]`
    and copied them into a 256-byte buffer without a bound (valgrind on
    the corpus).
- Tests: `PersistenceWrlTest` (11), with a provider over memory buffers
  that touches no file. It covers nested relative `Inline`s, URL
  fallback, self inclusion, an `Inline` with errors and one that is not
  VRML, `EXTERNPROTO`, `ImageTexture` rows and URL fallback, panorama to
  cube map (each VRML direction sees its face), an incomplete panorama, a
  document with an error leaving the scene unchanged, export and import
  again, and a zero scale. `EnvironmentPersistenceTest` gains three: `.wrl`
  and `.WRL`, `earth.wrl` with its PNG, and `lightsAndBackground.wrl`
  with its JPEG cube map. The importer's tests keep their expectations.
  valgrind clean. `compile.sh`: C++ ctest 1866/1866, and the minimal
  kernel builds.
- Size: about 170 lines for `PersistenceWrl` and the file provider, and
  350 more in the importer, expander and `EnvironmentPersistence`
  (estimate: 300).

**2026-12-08, V10 (VITRAL C++, uncommitted).**

- A scratch harness imported 1069 files through `PersistenceWrl` and
  `WrlFileResourceProvider`: the 770 NIST files, the 18 Annex D examples
  and 5 part 2 files of the spec, the 244 `.wrl` files of the Castle Game
  Engine, Coin3D and White Dune source packages, and the 32 of
  `etc/vrml`.
- No crash after the zero-scale fix (`nxtdials.wrl` of White Dune had
  one). 957 imported, 112 rejected:
  - NIST: 44, as in V2: X3D fields of the converted files
    (`centerOfRotation`, `metadata`, `description` of `MovieTexture`), `USE`
    of a name defined only in X3D, `KeySensor`, and type errors in their
    `ROUTE`s.
  - `etc/vrml/errors/`: all 15, each with its expected error.
  - Spec: the Annex D example with the stray `}` (V2).
  - Coin3D (39): 27 VRML 1.0 headers, VRML 1.0 nodes, and its
    `models/io/incorrect` files.
  - Castle (4) and White Dune (9): X3D nodes and fields (`Effect`,
    `TrimmedSurface`, `metadata`, `attrib`, `shadowVolumesMain`), duplicated
    interface names, `IS` to undeclared fields, an X3D header.
- Every kind of warning was checked:
  - unsupported features, all of §6: `TextureTransform`, `Text`,
    `creaseAngle`, gradients, texture mapping of `Box`/`Cone`/`Cylinder`,
    default `IndexedFaceSet` texture coordinates, `Fog`, `Sound`,
    `Billboard`, `LOD`, light `ambientIntensity` and attenuation, scoped
    `DirectionalLight`, `MovieTexture`, `ROUTE`s to left out nodes;
  - missing files, checked one by one: textures named in folders that do
    not hold them, GIF images (not decoded), `doesNotExist.wrl` of
    `grouping.wrl`, NIST `invalid_url.wrl`, the Annex D `Inline`s;
  - panoramas with fewer than six faces: the NIST `set_*url` tests set
    one face, `test_wholejpeg/png` four;
  - empty geometry: `IndexedFaceSet`s whose coordinates an interpolator or
    script fills at run time, and `ElevationGrid`s without `zDimension`;
  - the zero-scale Shapes of `nxtdials.wrl`.
- valgrind on 181 of the files (every eighth, plus `etc` and the spec):
  clean.
- `view3dscene` was not installed: it is optional and is another
  download.

**2026-12-08, V11 (RPK cpp, uncommitted).**

- `cpp/scripts/vitralSubset.txt` gains the 36 files of the package that
  RPK takes: the document model, `ReaderWrl`/`WriterWrl` with their
  tokenizer, parser and diagnostics, `WrlCameraMapping` and
  `WrlTransformDecomposition`. Not the scene mapping (D8). The files were
  copied with `Matrix4x4d` and `ImagePersistence.cpp` (V9 fixes).
  `--refresh` was not used, since it would also copy VITRAL's
  `AlgebraPrimitives.cpp`, which needs `Vector2Di`/`Vector3Di`/`Bounds2Di`.
  `--check`: identical but for that known file.
- `RenderparkApplication/src/RadianceModelWrl` (81_APP) holds the
  Galerkin leaves as faces and builds the §8 document:
  - `WorldInfo` and `NavigationInfo`, with RenderPark's strings;
  - a `Viewpoint` from `WrlCameraMapping::computeViewpoint` under the
    model rotation;
  - a `Transform` that turns camera-up onto +Y, with one
    `IndexedFaceSet`.
  Colors keep three significant digits, as before. Up = −Y now rotates
  π about X, where the old code had a zero axis.
- `Batch` writes the document with `WriterWrl` at 6 significant digits
  (C's `%g`), through a `ByteArrayOutputStream` that is copied to its
  stream, since the element closes its stream. `io/wrl` (`VrmlWriter`,
  `VrmlFaceSet`) is deleted, with its dead camera stack.
- DGA (`etc/renderpark`): `16_io_vrml.txt` removed, the 36 files in
  `12_vitral.txt`, `RadianceModelWrl` in `81_app.txt`. `analyze_grouping`:
  no backward relation. Its 6 orphans and the 2 stale members of
  `61_raycasting` are the `Rand48`, `SplitMix64Sequence` and
  `StratifiedSampling2D` move of `33219a41`, not this step.
- Gate: `01_runCubeJacobi` and `04_runOffice1` with
  `-radiance-model-savefile`, old binary against new. Both files read
  with `ReaderWrl`, written canonically and compared token by token:
  same documents. 88,327 and 2,553,186 numbers are all equal, except 1
  and 2 rounding-noise components of the `Viewpoint` orientation (below
  1e-12, where both are 0). The new files are 8% larger, from the
  canonical indentation. `classAudit.py` passes; the build has no
  warnings.
- Size: about 250 lines in `RadianceModelWrl` and `Batch`, against 400
  deleted in `io/wrl`.

**2026-12-08, D15 (VITRAL C++, uncommitted).**

- `PolyhedralBoundedSolidValidationEngine::validateIntermediate` takes a
  second, required parameter, `acceptingFacesWithoutArea`. With it, the
  planarity strategy skips faces whose Newell area
  (`PolyhedralBoundedSolidGeometricValidator::faceArea`) is below
  `collapsedFaceAreaThreshold`. A wire's faces go and come back along its
  edges, so their points need not be coplanar, but their area is zero.
  The topological checks still run. `validateStrict` and
  `validateBooleanInputs` keep the strict behaviour.
- Call sites: 73 in the library and tests pass false (unchanged
  behaviour); the 25 of `PolyhedralBoundedSolidExample` pass true. The
  C++ `SceneEditorApplication` does not call it today (it only shows the
  B-reps of volumes); it passes true when it does. The TypeScript one
  does, and passes true in V16.
- Tests: `PolylineSetTest` and `PointCloudTest` check that the wire and
  the vertex-only B-reps are valid with the flag and invalid without; a
  new test checks that a box stays valid either way and a box with a
  corner moved off its faces stays invalid either way. `compile.sh`: C++
  ctest 1867/1867, the minimal kernel builds.
- RPK: the changed subset files were copied (identical but for
  `AlgebraPrimitives.cpp`). RPK never calls `validateIntermediate`
  itself, and its library calls keep false, so its output cannot change.
  It builds without warnings.
- DGA, checked with `analyze_grouping`:
  - `vitralCpp`: the 72 orphans placed. The package goes in
    `36_io_vrml`, `WrlFileResourceProvider` in `37_io_geometry`,
    `PolylineSet`, `_RayPick*` and the other new files in their `22_*`
    groups, and `PointCloud` in a new `22_geometry_point`. The polygonal
    surfaces (`PolygonalSurface`, `PolygonMesh`, `ElevationGridSurface`,
    `ExtrusionSurface`) go in a new `23_geometry_polygonal_surface`:
    `PolygonMesh` exports to the B-rep, which uses `InfinitePlane` of
    `22_geometry_surface`, so at level 22 they made the two groups
    mutual. The stale STL and GL names of the now STL-free base are
    removed.
  - `renderpark`, `renderparkTurboC`, `rpk` and `renderpark-typescript`:
    `Rand48`, `SplitMix64Sequence` and `StratifiedSampling2D` in
    `12_vitral`, their old places removed; Java's `vsdk.toolkit.common.Random`
    and its Panama `java.lang.invoke`/`java.nio.file.Path` names removed,
    and `14_random` with them; TypeScript's `Random48` and `SampleIndex`
    removed.
  - `vulkanSimple`: the 27 VITRAL orphans placed as in `vitralCpp`, and 31
    stale STL/GLFW names removed. `LabelImageComposer` (it uses only
    color and media) moved from render to `20_processing` there and in
    `vitralCpp`, since `GlfwSystem` (62) uses it.
  - Result: these six projects have no backward relation, orphan or stale
    member. Left as they were: the same-level mutual pairs
    `64_GUI_GIZMO`/`64_GUI_VIEWPORT` (`vitralCpp`) and
    `78_VULKAN_IMAGE`/`78_VULKAN_MEMORY` (`vulkanSimple`), and the VITRAL
    Java/TypeScript/TurboC projects, whose backward edges and stale
    members are in code this plan did not touch.

**2026-12-08, V12 (VITRAL C++, committed in `6efa517ee`).**

- gzip: `GzipPersistenceElement` in `io` (about 230 lines), a
  `FilePersistenceElement` over a private stream that inflates with zlib
  (`inflateInit2` with gzip framing), member after member, ignoring the
  bytes after the last one as Java's `GZIPInputStream` does. A corrupt or
  truncated stream ends the bytes, and `getProblem` tells why (the
  `PersistenceElement` operations never throw). `WITH_ZLIB` (ON, found
  like `WITH_PNG`) defines `VITRAL_WITH_ZLIB`; without it the class gives
  nothing. The minimal kernel compiles it without zlib until V14.
- `EnvironmentPersistence::importEnvironment(file, scene, messages)`: the
  warnings go to the list (each "name: line N: warning: ...") instead of
  the log. `.wrl.gz`, `.wrz` and any `.wrl` with the gzip magic number are
  inflated whole before reading, so a corrupt stream leaves the scene as
  it was. An error throws `IOException` with "name: line N: error: ...".
  `WrlFileResourceProvider::open` inflates gzip files too (`Inline`).
- Editor (`SceneEditorApplication`, every GUI):
  - `GuiEventExecutor::importObjects(file, messages)` catches the error,
    leaves it in the status bar and returns false (the Xt variants did
    not catch the exception: an error would have ended the program). On
    success the status bar says how many warnings there were and the
    first one; they all go to the console. The X11 framebuffer variant
    shows them, or the error, in a message dialog; GTK shows the error in
    its status bar.
  - `Scene::importEnvironment`: the first imported `Viewpoint` becomes
    the camera of the viewports (VRML 97, 4.6.10), an imported
    `Background` is shown until Cycle background is used, and the
    textures are turned on when the file brings some.
  - New `model/BodyPlacement`: the importer places every shape with an
    affine map (§6.2), but the editor edits position, rotation and scale.
    On import, maps whose axes are orthogonal and keep their orientation
    get position, rotation and scale; the others (a `scaleOrientation`
    with a non-uniform scale: the third sphere of `transforms.wrl`) keep
    the affine map, and can be moved but not rotated nor scaled. The
    history (`BodyTransformState`), the MCP description (an `affine`
    matrix instead of `scale` and `rotation`), the gizmos, the projected
    views, the volume command and the base `HiddenLineRenderer` work with
    such bodies; before, any of them threw on the first sheared body.
  - MCP tool `scene.import` (both Xt protocols): reads a path as File →
    Import does and answers with the warnings or the error and the counts.
  - `etc/gui/dialogs.json`: the import dialog gets the `wrl` and `gz`
    filters. The dialog test of each port counts 8 filters now (cpp run;
    Java, TypeScript and TurboC edited, not run).
- Found by the visual check, fixed in the package: VITRAL images keep the
  top row of the picture first, and the CPU shaders sample row 0 at
  v = 1 (`sample(u, 1 - v)`). The importer turned `ImageTexture` images
  upside down and kept `PixelTexture` rows from the bottom, so every
  texture was upside down (the Earth had the Sahara below the equator).
  Now decoded images are kept as they are, `PixelTexture` rows are put
  from the last row up, and the exporter writes the rows from the last
  one. Three tests that encoded the old convention now check where the
  shaders sample, and the exporter test checks that `SFImage` starts at
  the bottom row.
- Gate:
  - Through MCP, on `xm_opengl4` and `xaw_opengl1`: every `etc/vrml/*.wrl`
    and `earth.wrl.gz` import without a crash, with their warnings and
    lines; each `errors/*.wrl` gives the error and line of its comment and
    leaves a scene with one sphere as it was.
  - Raytraced view (xlib technology): `earth.wrl` and `earth.wrl.gz` show
    the Earth from the `Viewpoint`, Gulf of Guinea in the centre, north
    up; `lightsAndBackground.wrl` shows its cube map upright; the sheared
    sphere of `transforms.wrl` is drawn by the hidden line and hidden
    surface views, and the rotation gizmo takes it without failing.
  - X11 framebuffer, by xdotool: File → Import of `grouping.wrl` shows its
    three warnings in the dialog, and of `errors/missingBrace.wrl` the
    error, with the scene unchanged.
  - The six variants build without warnings; unit tests: 15 new or
    changed (gzip, import), valgrind clean.
- Left open (OpenGL views of the editor, not the package): the OpenGL 4
  renderers light with `lights[0]` only, as a point light at
  `getPosition()`, which for a `DirectionalLight` is its direction (the
  Earth looks dark there); and `OpenGL4SceneRenderer::drawBody` takes only
  `RGBImageUncompressed` textures, while `ImagePersistence::importRGBA`
  gives RGBA ones, so VRML textures are not drawn by OpenGL (the
  raytraced views draw them).

**2026-12-08, V13 in C++ (VITRAL, committed `f803b4eaa`).**

- Three causes, none of them in `ReaderMitScene`:
  - The lead was right: `Scene::importMitScene` moved the bodies, lights,
    backgrounds and cameras out of its temporary scene, but not the images
    and normal maps that scene owns, so they were deleted on return while
    the bodies and the cube map still referenced them. `bumpMapping.ray`
    ended the editor at the first raytraced image; the textured scenes
    read freed memory. New `SimpleScene::transferOwnedElementsTo(target)`
    gives every owned element, resources included, and the editor uses
    it.
  - The image of Rendering → Raytrace (and of the MCP tool
    `render.raytrace_png`) used `Scene::activeCamera` and
    `qualityTemplate`, which every viewport drawing overwrites: the image
    had the camera of the viewport drawn last, whatever the selected one.
    New `ApplicationModel::raytraceImage` takes the camera and the
    renderer configuration of the selected viewport; the Xt OpenGL 1 and
    4 bridges (GTK included) and the framebuffer variant call it. After an
    import the selected Perspective viewport has the camera of the file.
  - As `RaytracingOfflineExample`, scenes with normal maps get Phong
    shading (Gouraud does not perturb the normals).
- Leaks found by valgrind on the way, fixed: `ReaderObj` built a material
  per mesh that nobody deleted (a mesh kept by value in a group does not
  own them); `TriangleMeshGroup` now owns the materials and textures a
  reader hands to it (`takeOwnershipOfMeshResources`, copies do not own),
  the materials of skipped empty objects are deleted, and the body is
  created after the file is read (it leaked when reading threw).
  `TriangleMeshGroup` is in the RPK subset: copied by hand, RPK cpp builds
  (the lists are empty there, so RPK images cannot change).
- Gate (cpp): through MCP on `xm_opengl4` and `xaw_opengl1`, the 31 scenes
  imported one after another, each raytraced at the size of the file:
  AE 0 against `RaytracingOfflineExample --parallel` for all 31. Editor
  under valgrind (memcheck) importing and raytracing the 31: no error in
  VITRAL or editor code (2 reports inside the glibc loader while Mesa is
  opened). Base tests of the readers and scene: valgrind clean, leak check
  included. X11 framebuffer by xdotool: `bumpMapping.ray` imports and
  raytraces. The six variants build without warnings.
- Pending for V13 (done with V16): the Java, TypeScript and TurboC editors, one port at a
  time. Java and TypeScript do not have the deleted resources problem
  (garbage collected); the camera of the full raytraced image must be
  checked there.


**2026-12-08, V14 (VITRAL C++, uncommitted).**

- Own codecs, written from scratch for the kernel (first in
  `cpp/x86_64_smp_kernel/src/main/lib/`, moved in V15):
  - `zlib`: the inflater became a streaming state machine (zlib and gzip
    headers with FEXTRA, FNAME, FCOMMENT and FHCRC, stored, fixed and
    dynamic blocks, a 32 KiB window, Adler-32 and CRC-32 trailers), under
    `inflateInit2`, `inflate`, `inflateReset`, `inflateEnd`, and
    `uncompress` over it with zlib's return codes.
  - `libpng`: the reader split from its state (`PngStruct.h`) and a
    writer of 8 bit RGB images (stored deflate blocks, one IDAT per row
    chunk), so the kernel drops `VITRAL_PNG_READ_ONLY` and
    `ImagePersistence` loses that case. Errors jump with the C library's
    `setjmp` on hosts and with `__builtin_setjmp` in the kernel, chosen
    by `VITRAL_PNG_BUILTIN_SETJMP`: a test of `<setjmp.h>` does not work,
    as a freestanding clang still finds the host's header.
  - `libjpeg`: a baseline reader with libjpeg's default methods (slow
    integer IDCT `jidctint`, smooth upsampling of 2x1, 2x2 and 1x2 chroma,
    fixed point YCbCr), so its samples are libjpeg's, and a baseline 4:4:4
    writer with the Annex K tables scaled by the quality as libjpeg does.
  - Every function links under a `vitral_` name (`__asm__` label).
- Host gate: the 24 `etc` JPEG images and 17 made by ImageMagick (4:4:4,
  4:2:2, 4:2:0, 4:4:0, gray, restart markers, qualities 5 to 100, odd
  sizes) decode to the same bytes as libjpeg-turbo (difference 0, not
  just ±1); progressive files are refused. Written JPEG files are read by
  libjpeg-turbo (PSNR 24 to 54 dB from quality 10 to 95), with the same
  samples as the own reader. The 195 `etc` PNG images give the same bytes
  as libpng, as RGB and as RGBA; written PNG images read back unchanged,
  rows of 75,000 bytes included. zlib: 1451 cases against Python's zlib,
  `earth.wrl.gz` in pieces of 1 byte up. 700 damaged or cut inputs
  under ASan and UBSan: no fault.
- Kernel: `objsBase` gets `VITRAL_WITH_ZLIB` and `VITRAL_WITH_JPEG`; the
  root image gets `etc/vrml` (`errors/` included), `etc/textures` and
  `etc/cubemaps/dorise1`. The editor's Rendering → Raytrace no longer
  ends the program when `output.jpg` can not be written.
- Kernel gate (QEMU, `sceneEditor` driven through the serial line, which
  is its keyboard): the 18 V0b scenes and `earth.wrl.gz` import, with the
  warnings of V12. Raytraced: `earth.wrl` (PNG texture), `earth.wrl.gz`
  (zlib) and `lightsAndBackground.wrl` (the `dorise1` cube map through
  the own libjpeg) give V12's images.
- Not passed: the `errors/*.wrl` end `sceneEditor` with "terminate called
  after throwing an instance of java::IOException". The kernel's C++
  runtime has no unwinder (D17), so no exception can be caught there.
- Seen on the way: the serial line of the kernel stops sending when QEMU
  starts with no client on its socket, and again while `sceneEditor`
  starts (the input still works). Outside this plan.

**2026-12-08, V15 (VITRAL C++ and pkgs, uncommitted).**

- `pkgs/zlib`, `pkgs/libpng` and `pkgs/libjpeg`: `src/main` and
  `src/test`, each a CMake project building a static, position
  independent library (`vitral_zlib`, `vitral_png`, `vitral_jpeg`; libpng
  adds `../zlib` itself), with GoogleTest host tests built when the
  project is configured alone or from `pkgs/` (`pkgs/cmake/
  VitralCodecPackage.cmake`). `pkgs/CMakeLists.txt` builds them without
  a JDK (`WITH_OWN_CODECS`). `pkgs/README.md` documents them.
- Host tests (15): checksums, the three block types, one byte at a time,
  gzip in pieces against the plain file, broken streams; decoded samples
  of 12 JPEG and 5 PNG images of `etc` against hashes of libjpeg-turbo
  and libpng; writers read back; a CRC check of every written chunk;
  files that are not images. All pass, alone and under ASan and UBSan.
- The chunk check found a bug of the PNG writer: the empty IEND chunk had
  CRC 0, because `crc32` with a null buffer gives the initial value (as
  zlib's). libpng does not check IEND; ImageMagick refuses the file.
- The kernel compiles the sources from `pkgs/` (`VITRAL_PKGS_DIR`).
- D16, `cpp/base/CMakeLists.txt`: system codec when found, own one in
  place of a missing one, own ones for all with `VITRAL_OWN_CODECS`;
  libpng and zlib together. Configured with it, `libvitral_base.so` has
  no direct dependency on the system's libpng, libjpeg or zlib, its tests
  pass (1804, and the optional external corpus skipped), and `xaw_opengl4` passes V12's editor gate (the 18 scenes,
  `earth.wrl.gz`, the 15 errors), with raytraced PNG files, cube map and
  texture as with the system's libraries. The six variants build without
  warnings with the system's libraries.
- Kernel gate repeated on the kernel built from `pkgs/`: the 18 scenes and
  `earth.wrl.gz` import with the same warnings, and the raytraced
  `lightsAndBackground.wrl`, `earth.wrl` and `earth.wrl.gz` are V14's.
  `texturedBox.wrl` and `earthPixel.wrl` raytrace black, as on the host
  with the system's libraries: they have no light, and the editor's
  raytracer does not add VRML's default headlight (outside the codecs; to
  be looked at with the editor). The `errors/*.wrl` still wait for D17.

**2026-12-08, D17 (VITRAL kernel, uncommitted).**

- `vitralStdC++/src/unwind.cpp` and `Unwind.h`: the base level of the
  Itanium ABI (`_Unwind_RaiseException`, `_Unwind_Resume`, the context
  accessors). It finds a frame's FDE in `.eh_frame`, runs its call frame
  instructions up to the return address (DWARF expressions are refused)
  and computes the caller's registers; the two phases of the ABI, search
  and cleanup. `DW_CFA_GNU_args_size` (i386) is taken off the stack
  pointer at a landing pad. What depends on the CPU mode is in
  `os/kernel/<arch>/`, as the kernel's guide asks: `UnwindRegisters.h`
  (the DWARF register numbers) and `unwind_registers.S` (capture of the
  first registers, resume at a landing pad).
- `cxa_runtime.cpp`: the thrown object's header, `__cxa_throw`,
  `__cxa_begin_catch`, `__cxa_end_catch`, `__cxa_rethrow`,
  `__cxa_get_exception_ptr`, `__cxa_call_unexpected` and
  `__gxx_personality_v0`, which reads the call sites and actions of
  `.gcc_except_table`: exact types, public base classes (also at an
  offset), pointers to them, `catch (...)`, cleanups and exception
  specifications. The caught exceptions and the uncaught count are per
  thread, through two `pthread` keys (the kernel has no thread local
  storage). `std::uncaught_exception` counts; the default terminate
  handler names the exception and its `what()`, as libstdc++ does.
  `current_exception` and `rethrow_exception` are still stubs.
- `linker64.ld` and `linker32.ld` keep `.eh_frame` (between
  `__eh_frame_start` and `__eh_frame_end`) and `.gcc_except_table` (in
  `.rodata`): 206 KB more in the 64-bit image. An `ALIGN` inside the
  `.eh_frame` output section shifted every PC relative pointer of lld's
  `.eh_frame` by the padding (i386 found it); the section has none now.
- `tests/exceptionTest/ExceptionTest.cpp` (standard C++ and pthreads
  only) and `ExceptionTestProgram.cpp` (its built-in program entry, which
  registers itself in `.programs`), with `-DBUILD_TESTS=ON` (the old
  `pthreadtest` entry is kept, used only when its sources exist): 13 cases (exact type, base class, base at an
  offset, skipped handlers, `catch (...)`, pointer to a base, destructors
  of 21 frames with `uncaught_exception`, rethrow, a throw inside a
  handler, the thrown object destroyed once, `std::bad_cast`, handlers
  after calls with stack arguments, 4 threads throwing at once). All pass
  on x86_64 and on i386 (QEMU); `exceptiontest uncaught` prints the
  terminate report and the shell goes on.
- Kernel gate: the 15 `errors/*.wrl` show the editor's import error
  dialog with the line and message of the host, and `sceneEditor` goes
  on; `earth.wrl.gz` and `lightsAndBackground.wrl` raytrace as in V15,
  `indexedFaceSets.wrl` and `grouping.wrl` show V12's warnings. VITRAL
  `cpp/scripts/compile.sh` passes; `run64.sh -n` and `run32.sh -n` build.
  The kernel's `README.md` and `AGENTS.md` say that the programs unwind
  exceptions.
- Seen on the way: twice in about 25 QEMU boots the serial line stopped
  during the SMP start-up messages (x86_64 and i386), before any program
  runs; the next boots were clean. Outside this plan.
- `doc/rustPortMigrationPlan.md` (VITRAL) still names the old kernel
  paths of `ZlibInflater.cpp` and `PngDecoder.cpp`; it belongs to another
  plan and is left as is.

**2026-12-08, V16 TurboC (VITRAL TurboC and RPK TurboC, uncommitted).**

- VITRAL `turboc/base`, 1:1 with VITRAL C++ (three-way merges of the C++
  changes since `942553a17^` onto the TurboC files, then the TurboC rules
  of `turboc/README.md`):
  - the `io/geometry/vrml` package (35 classes), `WrlFileResourceProvider`,
    `GzipPersistenceElement` (built with `WITH_ZLIB`), the new geometries
    (`PointCloud`, `PolylineSet`, `PolygonalSurface`, `PolygonMesh`,
    `ElevationGridSurface`, `ExtrusionSurface`), `Cone` caps and parts,
    `TriangleMeshGroup` ownership, `SimpleScene::transferOwnedElementsTo`,
    `Matrix4x4d::isInvertible`, the `ImagePersistence` fixes and D15's
    `validateIntermediate(solid, acceptingFacesWithoutArea)`;
  - `EnvironmentPersistence` imports `.wrl`, `.wrz` and `.wrl.gz` and
    exports `.wrl`. Where C++ throws `IOException`, TurboC returns the
    problem through a `String* problem` out-parameter (empty when the file
    was read);
  - the unit tests of the C++ port on `etc/vrml` (15 new or merged test
    programs), in `VitralTest.h` form;
  - 89 rows in `turboc/scripts/mappings_83.csv`.
- TurboC `SceneEditorApplication` repeats V12 and V13: `.wrl` import with
  warnings and errors in the status bar and the console, the MCP tool
  `scene.import`, the first `Viewpoint` as the viewports' camera, imported
  `Background`s, and `BodyPlacement` (sheared VRML placements are moved but
  not rotated nor scaled; the others are decomposed for the gizmos). Its
  `Scene::importEnvironment` takes the `String* problem` out-parameter.
  TurboC has no `PolyhedralBoundedSolidExample`, so D15's flag is true
  only where the editor validates.
- Checks: VITRAL `turboc/scripts/compile.sh` (all modules, testsuite, both
  editor variants) builds without warnings; the changed files build with
  `VSDK_CHECK_BOOLEAN`; `checkTurboCpp.py` gives no new finding;
  `map_to_83.py --dry-run` passes. The tests were built, not run (TurboC
  tests at the end of the plan).
- RPK TurboC repeats V11: `turboc/scripts/vitralSubset.txt` gains the same
  36 files as cpp, copied by hand with the changed VITRAL files (`--check`:
  473 files identical); the adapter `app/RadianceModelWrl` and `Batch` as in
  cpp; `rpkBase` `io/wrl` deleted; `turboc/mappings.csv` updated
  (`RADMWRL`); the TurboC DGA groups (`16_io_vrml.txt` removed, the files in
  `12_vitral.txt`, the adapter in `81_app.txt`): 0 backward, 0 orphans. The
  CMake build is clean; the §8 gate runs with the TurboC tests.
- Seen on the way, outside this plan: the legacy `turboc/Makefile` of RPK
  (`-fno-exceptions`) and VITRAL's `VSDK_WITHOUT_EXCEPTIONS` build do not
  compile with a modern gcc even on unchanged files (`throw` in `java/io`,
  `Double.cpp`, system headers); `turboc/mappings.csv` of RPK has 30 stale
  rows and the duplicate 8.3 name `POBOSOFA.CPP` (two
  `polyhedralBoundedSolid` folders), and VITRAL's `mappings_83.csv` a stale
  row for `_GeometricFaceOrientationStrategy.h`.

**2026-12-08, V16 Java (VITRAL Java and RPK Java; most in VITRAL `d8fffd8d5`).**

- VITRAL `java/base`, 1:1 with VITRAL C++: the `io/geometry/vrml` package
  (31 classes, plus three enums that C++ nests), `GzipPersistenceElement` on
  the JDK's `GZIPInputStream`, the new geometries, `Cone` caps and parts,
  `TriangleMeshGroup` ownership, `SimpleScene.transferOwnedElementsTo`,
  `Matrix4x4d.isInvertible` and D15's flag (true in
  `PolyhedralBoundedSolidExample`, as in C++). `EnvironmentPersistence`
  reads `.wrl`, `.wrz` and `.wrl.gz`. The old `ReaderVrml`,
  `_ReaderVrmlParser`, `_ReaderVrmlNode` and their test are deleted.
- Port rules that caught real bugs, all fixed: C++ reference
  out-parameters (one-element arrays in Java), boxed `Double`/`Integer`
  compared with `==` (the cause of exported defaults not being omitted),
  map lookups where a stored null means "seen" (`containsKey`), list
  aliasing after `clear()`, signed bytes, and `NULL` inside string
  literals turned into `null` by the converter. After the sync with
  `d8fffd8d5`, 24 unused imports of the converter were removed from the
  package (among them the lights, `Background` and `ImageTexture` in
  `WrlBuiltInNodeTypes`, which would have pulled the scene into RPK).
- Tests: the C++ unit tests on `etc/vrml` (14 test classes, 96 tests, one
  skipped: the optional external corpus); the full base suite passed
  (3990 tests). `GzipPersistenceElementTest` has 6 tests, not 7: the C++
  test of the build without zlib has no Java counterpart. The gzip error
  messages were aligned with the C++ wording. Java's base module decodes no
  PNG or JPEG without the `awt` module, so the image tests probe for a
  decoder first, as the C++ ones check `VITRAL_WITH_PNG`/`VITRAL_WITH_JPEG`.
- `WriterWrl` byte parity (C++ against Java, `etc/vrml`, document and scene
  modes at 0, 4, 6 and 17 digits): 136 files, 134 identical, all
  diagnostics identical. The two others are the `texturedBox` scene export
  at 0 and 17 digits: the `Viewpoint` angle differs by 1 ulp, from `atan2`
  in `WrlTransformDecomposition` (glibc against Java's fdlibm; they differ
  in about a fifth of random arguments). **Owner decision pending:** accept
  it, or give VITRAL C++ a portable `atan2` so that C++, Java and TypeScript
  agree.
- `SceneEditorApplication` repeats V12 and V13: `BodyPlacement`,
  `BodyTransformState` with the affine case, the gizmos and `createVolume`
  guarded for sheared bodies, `Scene.importEnvironment` (first `Viewpoint`,
  `Background`s, texture on), `GuiEventExecutor.importObjects` with the
  warnings and the error, the MCP tool `scene.import`, the MCP serializer's
  `affine` rows, `ApplicationModel.raytraceImage` from the selected
  viewport, `.ray` scenes read by path (their textures are relative to the
  file), and a non-fatal `exportJPG`. Gates on Xvfb through MCP: every
  `etc/vrml/*.wrl` and `earth.wrl.gz` imports; the 15 `errors/*.wrl` give
  their error at the line their comment names and leave the scene as it
  was; with the `awt` module, `earth.wrl.gz` is textured and
  `lightsAndBackground.wrl` gets its cubemap. V13: the 31 MIT scenes
  raytraced in the editor at each file's size against
  `RaytracingOfflineExample`: AE 0 on all 31.
- RPK Java repeats V11: `java/scripts/vitralSubset.txt` gains the 22 classes
  of the package that RPK takes (the C++ 18 and the four that Java splits
  out: `WrlFieldTypeId`, `_WrlScope`, `_WrlToken`, `_WrlTokenKind`) and the
  changed VITRAL files, copied by hand (`--check`: 256 + 5 identical);
  `RadianceModelWrl` and `Batch` as in C++ (`WriterWrl` at 6 digits through
  a `ByteArrayOutputStream`); `rpkBase` `io/wrl` deleted; DGA
  (`etc/renderparkJava`): `16_io_vrml.txt` removed, the package in
  `12_vitral.txt`, `java.math` in `01_java.txt`, the adapter in
  `81_app.txt`: 0 backward, 0 orphans. §8 gate, C++ against Java with
  `-radiance-model-savefile`: `04_runOffice1` gives byte-identical files
  (19.7 MB); `01_runCubeJacobi` differs in one line, the rounding-noise
  components of the `Viewpoint` axis (5e-14 and 4e-17 against 7.5e-17).
- Sync with VITRAL `d8fffd8d5`: its `ImagePersistence.cpp` reads GIF through
  the new `ImagePersistenceGif`, so the RPK cpp subset takes that class too
  (`--check`: identical but for the known `AlgebraPrimitives.cpp`); RPK cpp
  builds. The TurboC and TypeScript subsets were already identical.

**2026-12-08, V16 TypeScript (VITRAL TypeScript and RPK TypeScript, uncommitted).**

- VITRAL `typescript/base`, 1:1 with VITRAL Java (and so with C++): the
  `io/geometry/vrml` package (31 modules), the new geometries
  (`PolygonalSurface`, `PolygonMesh`, `ElevationGridSurface`,
  `ExtrusionSurface`, `PolylineSet`, `PointCloud`, `element/_RayPick*`),
  `Cone` caps and parts, `SimpleScene.transferOwnedElementsTo`,
  `Matrix4x4d.isInvertible`, `QuadMesh.initVertexUvsArray`, the texture key
  of `RendererConfigurationController`, `HiddenLineRenderer` for bodies
  without a decomposed placement, and D15's flag (true in the web `SceneEditorApplication` and
  `PolyhedralBoundedSolidExample`, false in the library and the tests).
  `WriterWrl` has a file-private exact decimal (`_WrlDecimal`, on `bigint`)
  in place of Java's `BigDecimal`.
  `typescript/fs`: `GzipPersistenceElement` on `node:zlib` (the stream is
  inflated whole; a truncated one gives the bytes before the cut and its
  problem, a corrupt one gives no bytes and its problem),
  `WrlFileResourceProvider`, and `EnvironmentPersistence` reads `.wrl`,
  `.wrz` and `.wrl.gz` with the warnings in `messages`. `ReaderVrml`,
  `_ReaderVrmlParser`, `_ReaderVrmlNode` and their test are deleted.
- Converter bug classes found and fixed: Java fields without initializer
  are `undefined`, not `null`, in TypeScript (`WrlBuiltInNodeTypes`'s
  lazy table never got built); dropped `(long)` casts and integer
  divisions (`Math.trunc`); two dimensional arrays left with undefined
  rows; repeated non-null assertions; overload sets of subclasses that did
  not cover the base's; `null` providers the strict types refused.
- Tests: the Java tests of the package and the geometries as vitest specs
  (base 55: the geometries, `PersistenceWrlTest`, the camera mapping and
  the transform decomposition; fs 35: `ReaderWrlTest`,
  `WrlPrototypeExpanderTest`, `WrlSceneImporterTest`,
  `WrlSceneExporterTest`, which read `etc/vrml`), `GzipPersistenceElement`
  (6), `EnvironmentPersistence` (+6), `SimpleSceneTest` (new in TypeScript:
  Java's 5 and the transfer), `SphereTest` (+2), the controller (+1). The
  pre-existing TypeScript `WrlTransformDecompositionTest` was replaced by
  the port of Java's. Base suite 2419 passed (10 skipped), fs 231 passed;
  `typescript/scripts/compile.sh`, eslint, prettier and `check:names` pass.
- `WriterWrl` byte parity (the 136 conversions of the Java gate, document
  and scene modes at 0, 4, 6 and 17 digits): all 136 files and their
  diagnostics identical to Java's; against C++, the same two `texturedBox`
  files differ by the 1 ulp of `atan2` (V8 uses fdlibm, as Java).
  `formatNumber` against Java's on 400,000 random doubles (random bits,
  integers, decimals, powers of ten, subnormals) at 9 digit counts: no
  difference in 3.6 million texts.
- `@vitral/webgl` `WebEnvironmentPersistence` reads VRML 97 in the
  browser. Its `WrlResourceProvider` is synchronous, as the package wants,
  so the files and images a document names are fetched first: passes of the
  import into a scratch scene record what the provider was asked for and
  did not have, those are fetched (gzip inflated by `DecompressionStream`,
  images decoded by `WebImagePersistence`), until a pass asks for nothing
  new; the URLs are resolved by the package itself. No new dependency.
  Over HTTP in Node, against `@vitral/fs` on the 33 files of `etc/vrml`:
  the same bodies, lights, cameras, backgrounds, warnings and errors (Node
  decodes no PNG, so only `texturedBox`'s Box texture warnings differ there;
  in the browser they are equal too).
- Web `SceneEditorApplication` repeats V12 and V13 as the Java one:
  `BodyPlacement`, `BodyTransformState` with the affine case, the gizmos,
  projected views and `createVolume` guarded for sheared bodies,
  `Scene.importEnvironment`, `GuiEventExecutor.importObjects` with the
  warnings and the error, `importSummary`, the MCP tool `scene.import`
  (`window.vitralEditorMCP`), `affine` rows in `scene.describe`,
  `ApplicationModel.raytraceImage` from the selected viewport, and
  `importMitScene` through `transferOwnedElementsTo` and Phong for normal
  maps. Gates in headless Chrome driven through the DevTools protocol
  (dev server on its own port): every `etc/vrml/*.wrl` and `earth.wrl.gz`
  import, with the same warnings as `@vitral/fs` (texturedBox's included);
  the 15 `errors/*.wrl` give their error at the line of their comment and
  leave the one-sphere scene as it was; `earth.wrl` and `earth.wrl.gz`
  raytrace to the same image, the Earth from its `Viewpoint`, north up;
  `lightsAndBackground.wrl` shows its cube map upright; the sheared sphere
  of `transforms.wrl` keeps its `affine` rows when moved and rotate and
  scale do not fail on it; no exception in the page. V13: the 31 MIT
  scenes raytraced in the editor at each file's size against the
  TypeScript `RaytracingOfflineExample --parallel`: AE 0 on all 31.
- RPK TypeScript repeats V11: `typescript/scripts/vitralSubset.txt` gains
  the 22 modules Java takes and the changed VITRAL files, copied by hand
  (`--check`: 325 identical); `RadianceModelWrl` and `Batch` as in Java;
  `rpkBase` `io/wrl` deleted (sources, dist and an empty `base` folder);
  DGA (`etc/renderparkTypescript`): `16_io_vrml.txt` removed, the package
  in `12_vitral.txt`, the adapter in `72_app.txt`: 0 backward, 0 orphans,
  0 stale. §8 gate, C++ against TypeScript with `-radiance-model-savefile`:
  `04_runOffice1` gives byte-identical files (19.7 MB); `01_runCubeJacobi`
  differs in the same line as Java (the rounding-noise components of the
  `Viewpoint` axis); both images AE 0 against C++.
- Left open: the `render.raytrace_png` description still says "the camera
  of the last drawn viewport" in C++, Java and TypeScript, while the image
  now comes from the selected one; the web app's `app.spec.ts` fails on the
  explorer folder list (it predates these changes).

## 11. Size estimate

About 3,500 lines of C++, without the new geometries:

| Part | Lines |
| --- | --- |
| Document model | 600 |
| Built-in node table | 450 |
| Tokenizer and reader | 750 |
| Writer | 300 |
| Importer | 800 |
| Exporter | 450 |
| Camera mapping and entry point | 150 |

The rest is estimated separately:

| Part | Lines |
| --- | --- |
| Each new geometry, with the §6.3.2 contract (intersection, B-rep export, classification for volumes) | 500–900, plus tests |
| `Cone` with independent caps | 200 |
| `GzipPersistenceElement` on zlib (cpp) | 150 |
| `SceneEditorApplication` `.wrl` import with diagnostics, per port | 300 |
| `.ray` fix in `SceneEditorApplication` | unknown until V13 finds the causes |
| Own `zlib` (streaming inflate, zlib and gzip framing, `uncompress`, checksums; done: 743 lines) | 350 + 150 |
| Own `libpng` (reading, and 8 bit RGB writing; done: 718 lines) | 400 |
| Own baseline `libjpeg` (reading as libjpeg does, and baseline writing; done: 1,196 lines) | 700 |
| Host tests of the three (done: 648 lines) | — |
| Kernel C++ exception unwinding (D17; done: about 1,300 lines in `vitralStdC++` and `os/kernel/<arch>/`, and a 390 line self-test) | 600 |

## 12. Out of scope

- Executing behaviour: sensors, interpolators, `Script`, `ROUTE` and
  `TimeSensor`.
- Following `Anchor` links.
- Audio and video.
- VRML 1.0 and X3D (D1).
- `Text` (D7).
- Progressive JPEG and GIF (D6).
- Choosing at run time between the own codecs and the platform's
  libraries, for performance measurements (D13); the choice is made when
  configuring (D16).
- The own codecs in TurboC (D13).
- The MGF groups (`30_IO_MGF_BUILDER`, `32_IO_CONTEXT`, `33_IO_MGF_RPK`,
  `34_IO_MGF`), which belong to `doc/rpkMgfSeparationPlan.md`.
