# MGF reader: complete it, bring it closer to VITRAL, make it smaller

Status: closed. C++ was done 2026-12-09 (M0–M8; D6 and D7 decided the same
day: the emittance by the color's efficacy becomes the default, the Phong
exponent stays). The Java, TypeScript and Turbo C++ ports followed in
`doc/mgfPortsPlan.md` (Java and TypeScript 2026-12-09, Turbo C++
2026-12-16). On 2026-12-16 `MgfReaderConfiguration`'s quarter circle
divisions were split into lights and reflectors in the four ports (78
files, 6 377 lines, 46 tests).

**Destination.** In VITRAL's base library the reader goes to the package
`base/src/main/vsdk/toolkit/io/geometry/mgf` (in C++,
`cpp/base/src/main/vsdk/toolkit/io/geometry/mgf`), beside the other
format packages of `io/geometry` (`3ds`, `gts`, `mit`, `obj`, `ply`,
`vrml`; VITRAL `16249e0d8`). This settles the roadmap's decision D9. When
the reader is in VITRAL, the specification folder
`doc/references/mgfFileFormatSpecs/` is copied to VITRAL's
`doc/references/` (§5, M8).

**Scope (owner, 2026-12-08).** For now the reader only has to support the
scenes of the image corpus (`cpp/scripts/corpus.sh`): `cube`, `corridor`,
`floor_gloss`, `hospital/hosp`, `office1/graz`, `office2/office2`,
`office3/office`, `salon/classroom` and `macbeth`, with their includes.
Code that is not used must not be there, but what the MGF specification
defines stays even when no corpus scene uses it, with a unit test (M1).

The MGF reader is the last part of RenderPark's `io` package. This plan
prepares it for the move into VITRAL `io` (VITRAL
`doc/renderingConvergenceRoadmap.md` §8, step 7a). It has three goals:

1. **Persistence through VITRAL.** All input goes through VITRAL's
   `PersistenceElement`. The reader has no file operations of its own and
   no `java::io` classes.
2. **Completeness.** The reader fills the gaps against the MGF
   specification (Version 1.0, 28 entities) (`doc/references/mgfFileFormatSpecs/`). The main gap is in
   the color and material data: CIE chromaticities, spectra, efficacy and
   the index of refraction are read and then dropped or collapsed.
3. **Simplicity.** The reader gives the same results with fewer lines. The
   dispatch machinery, the contexts and the file handling it inherited from
   Greg Ward's 1995 C parser are kept today only because they were ported
   line by line.

Unless the owner approves a step that changes results (§6), every step must
give the same results as the baseline: the same builder calls, diagnostics
and images.

## 1. Current state

Measured on the working tree of 2026-12-08, after the VRML persistence move
(`d539b501` plus uncommitted changes).

### 1.1 Size

| Package | Files | Lines | What it holds |
| --- | --- | --- | --- |
| `rpkBase/.../io/mgf` | 26 | 4 048 | Parser, entity handlers, primitive tessellation on VITRAL solids |
| `rpkBase/.../io/context` | 40 | 1 664 | Parse state: 26 headers, 18 of them classes with public fields, plus `ParseRuntimeContext` with 17 reference aliases |
| `rpkBase/.../io/mgfBuilder` | 3 | 174 | `MgfSceneBuilder` (interface), `MgfMaterialDefinition` |
| **Reader total** | **69** | **5 886** (5 231 non-blank) | |
| `rpkBase/.../io/mgfRpk` | 2 | 472 | `MgfRpkSceneBuilder`: RenderPark's model (`Patch`, `RpkVertex`, skin) |

The line count is `cat io/mgf/* io/context/* io/mgfBuilder/* | wc -l`, run in
`cpp/rpkBase/src/main/vsdk/toolkit`. The plan uses the same command to
measure progress; since M3 the reader is `io/mgf` alone, so the command is
`cat io/mgf/* | wc -l`. Since M8 the reader is VITRAL's: the command is
`cat io/geometry/mgf/* | wc -l` in `cpp/base/src/main/vsdk/toolkit`.

### 1.2 Dependencies (dependencyGraphAnalyzer, project `renderpark`)

Queried with `describe_nodes` on prefix `vsdk/toolkit/io/`. The 71 nodes of
the four MGF groups are:

- `30_io_mgf_builder`;
- `32_io_context`;
- `33_io_mgf_rpk`;
- `34_io_mgf`.

The owner's reading is confirmed:

- **The parser (`io/mgf`, `io/context`, `io/mgfBuilder`) reaches no part of
  RenderPark.** It does not reach the radiosity engine, the raytracers,
  the scene model (`23_elements`, `24_skin`, `25_scene`) or the options.
  It uses only:
  - the `java::` layer;
  - VITRAL linear algebra;
  - VITRAL `Cie` and `ColorRgb`;
  - VITRAL `PhongLobe`;
  - VITRAL `Logger`, `CircularArrayList`, `VSDK`;
  - the VITRAL solids `Sphere`, `Cone`, `Tube`, `Torus`, `Prism` and
    `PolyhedralBoundedSolid` (tessellation);
  - VITRAL `FileUncompressWrapper`.
- **Only `io/mgfRpk/MgfRpkSceneBuilder` touches RenderPark.** It uses
  `Patch` and `RpkVertex` (`23_ELEMENTS`) and `Compound`, `MeshSurface`,
  `MeshSurfaceVisitor` and `RpkGeometry` (`24_SKIN`). Nothing in the
  parser includes it.
- **The parser's users:**
  - `RpkApplication` and `SceneBuilder` (`81_APP`) call `readMgf` and
    `mgfFreeMemory`;
  - `options/OptionsGroupCore.h` (`71_APP_OPTIONS`) includes
    `ParseRuntimeContext.h` to set the reader options: single sided,
    quarter circle divisions, monochrome and color space.
- **The groups have no backward relations.** The edges are:
  - 34 → 32 (39);
  - 34 → 30 (2);
  - 32 → 30 (2);
  - 33 → 30 (1).
- **A grouping slip, fixed on 2026-12-08.** The DGA listed
  `io/mgf/MgfSurfaceNormalModel` in `12_vitral.txt` in the four projects,
  but the files live in RPK's `rpkBase`, not in VITRAL. They are now in
  `34_io_mgf.txt`, with `MgfBoundaryFaceEmitter.h` and
  `MgfVitralPrimitiveTessellator.h`, which were in `32_io_context.txt` but
  are used only by `io/mgf`. The four projects report 0 orphans and 0
  backward relations.

The `java::` classes it reaches:

- I/O, the ones this plan removes:
  - `FileInputStream`, `BufferedInputStream` and `InputStream`;
  - `File` (through `MgfEntityControl::mgfOpen`);
  - `System` (`err.printf` and `exit`).
- Language layer, which stays because VITRAL itself is written on it:
  - `String`, `StringBuilder`, `StringTokenizer`;
  - `Character`, `Double`, `Math`;
  - `ArrayList`, `HashMap`.

### 1.3 How it reads files today

- **Top file.** `MgfEntityControl::mgfOpen` calls
  `FileUncompressWrapper::openInputStreamCompressWrapper`. It picks the
  file by extension:
  - `.gz` through an external `gunzip`;
  - `.Z` through `uncompress`;
  - `.bz2` through `bunzip2`;
  - any other file through `java::FileInputStream`.
- **Standard input.** A file name starting with `#` opens `/dev/stdin`
  through `java::File` and `java::FileInputStream`.
- **Lines.** `readInputLine` reads byte by byte through
  `InputStream::read`. A line ending in `\` continues on the next line.
  Lines are limited to 4 096 characters.
- **`i` includes.** The included name is resolved against the folder of
  the including file, then opened the same way. A new `ReaderContext` is
  pushed onto a linked list.
- **`xf -a` arrays.** The body of the array is read again for every
  element:
  - `mgfGetFilePosition` stores the line number;
  - `mgfGoToFilePosition` reopens the file and skips that many lines.

  This fails on pipes and standard input (`MGF_ERROR_FILE_SEEK_ERROR`).
  The fields `isPipe`, `fileContextId` and `FilePositionContext` exist
  only for this.
- **Diagnostics.** Most diagnostics go through `Logger`. Errors in included
  files go through `java::System::err.printf`. A missing entity handler
  calls `java::System::exit(1)`, which cannot happen, see §1.4.

### 1.4 Machinery inherited from the C parser

Ward's parser lets an application support a subset of the entities. It
keeps two tables of handlers:

- `handleCallbacks`, the application's handler of each entity;
- `supportCallbacks`, the parser's support handler that runs first.

`mgfAlternativeInit` fills the gaps with alternative handlers. For example,
it expands `sph` into cones when the application has no sphere handler.
It also checks that the supported set is consistent.

RenderPark always registers the same full set (`initMgf`). That makes most
of this machinery dead or constant:

- **Unreachable alternative handlers.** These never run, because the
  corresponding entities always have handlers:
  - `ENTITY_SPHERE`, `ENTITY_TORUS`, `ENTITY_CYLINDER`, `ENTITY_RING`,
    `ENTITY_CONE`, `ENTITY_PRISM`;
  - `ENTITY_FACE_WITH_HOLES`, so `MgfFaceWithHolesEntityExpander`, 56
    lines, is dead (`fh` goes to `handleFaceWithHolesEntity`);
  - `mgfPutCSpec` and `mgfPutCxy`.
- **Constant work.** The consistency check and its `System::exit` always
  pass. The `iNeed`/`uNeed` bit masks compute the same answer every time.
- **Indirection.** Dispatch goes through `EntityDispatchContext`,
  `MgfEntityHandlerAdapter`, `HandlerRoleContext` (20 roles) and three
  handler arrays. A `switch` on the entity number does the same job.
- **Fixed behavior that a table expresses.** This is the only part of the
  machinery that does something:
  - `cspec` and `cct` first run the color handler (support), then the
    spectrum → xy conversion helper;
  - `ies` is discarded.
- **Leftovers:**
  - `mgfSetNrQuartCircDivs` only checks its argument;
  - `mgfDiscardUnNeededEntity` returns OK;
  - `doDiscreteConic` duplicates the `switch` it is called from.

`ParseRuntimeContext` holds nine sub-states with public fields, plus 17
reference aliases marked "transitional". Both break the owner's rules:

- no public attributes;
- constants are private static members.

### 1.5 Color and material data: what is read and what is lost

The color handlers follow Ward's `c_hcolor`:

- `c`, `cxy`, `cspec`, `cct` and `cmix` all work;
- `ColorContext` keeps 41 spectral samples (380–780 nm, 10 nm steps, fixed
  point, maximum 10 000), the (x, y) chromaticity, the efficacy and flags.

The losses happen when a material is converted
(`MgfMaterialEntitySupport::mgfGetCurrentMaterial`):

| # | Data in the file | What the reader does | Spec |
| --- | --- | --- | --- |
| C1 | `cspec` / `cct` spectrum of each material component | Collapsed to (x, y) at once; the spectrum never leaves the parser | `cspec`, `cct`, application notes 6.1.1 |
| C2 | The color's luminous efficacy (`ColorContext::eff`) | Computed only inside `mixColors`, never used. `ed` (lumens/m²) becomes W/m² through one constant, `Cie::WHITE_EFFICACY` = 183.07, which VITRAL's comment says comes from no reference (it cites 179 for Radiance) | `ed`: "using the current color to determine the spectral characteristics" |
| C3 | `cxy` validity | Checks x ≥ 0, y ≥ 0, x + y ≤ 1 (the triangle), not the spectral locus. Sets the color's flags before validating, so a rejected `cxy` leaves the color half changed | `cxy`: x, y "must fit within the curve of the visible spectrum" |
| C4 | `ir n_real n_imag` | Kept only when the material has a transmission component. The imaginary part (metals) is lost for opaque materials | `ir`, `m` ("if the index of refraction has an imaginary part, then the surface is a metal") |
| C5 | `rs` / `ts` roughness α | Phong exponent (0.6/α)². The comment cites the MGF docs, but they recommend roughness = sqrt(2/n), that is n = 2/α², 5.6 times larger | application notes, "Converting between Phong specular power and Gaussian roughness" |
| C6 | The full material record | `MgfMaterialDefinition` carries only RGB `PhongLobe`s, after gamut clipping, reflectance/transmittance renormalization and monochrome. The CIE data never reach the builder, so a second builder (VITRAL `SimpleScene`, roadmap §8 item 3) cannot do its own conversion | roadmap decision D7: "radiometric as the source of truth plus an explicit converter" |
| C7 | `ies` luminaires | Discarded silently | `ies` |
| C8 | `sides 1` with `ts` (5 mm pane semantics) | Not modeled | `m` |

C1, C2, C4 and C6 are data the reader has and drops. C3 is a validation
gap. C5 is a deviation from the documented conversion. C7 and C8 are
features RenderPark never had. Decision D1 asks the owner which of these
the request "it does not read all the CIE xy data" refers to.

## 2. Target

### 2.1 Entry point

The reader takes the shape of VITRAL's newest reader, `ReaderWrl`, which
reads only through `PersistenceElement`:

```cpp
// Reads one MGF stream; included files come from the resolver.
// Returns MGF_OK or the first error (already reported).
static int MgfReader::read(
    PersistenceElement *source,          // positioned at the start; not owned
    const java::String &sourceName,      // for diagnostics and include resolution
    MgfIncludeResolver *includes,        // opens `i` files; may be nullptr
    const MgfReaderConfiguration &configuration,
    MgfSceneBuilder *builder);
```

- **`MgfIncludeResolver`.** An interface with
  `PersistenceElement *open(const java::String &name, const java::String &includingName)`.
  It resolves the name and opens it. Its file implementation
  (`MgfFileIncludeResolver`):
  - resolves the name against the folder of the including file, as today;
  - opens it with `FilePersistenceElement::open`;
  - detects gzip by its magic number (`GzipPersistenceElement::startsWithGzipMagic`
    and `GzipPersistenceElement::of`), not by the extension.

  It is the reader's only contact with the file system. The application
  opens the top file through it as well. It mirrors
  `WrlResourceProvider`/`WrlFileResourceProvider`; see decision D2 on
  sharing one interface.
- **`MgfReaderConfiguration`.** It holds what `ParseOptionsContext` holds
  today:
  - single sided;
  - quarter circle divisions;
  - the initial material.

  Monochrome and the `Cie` color space were here until M4; they are now
  options of `MgfMaterialConverter`, which the scene builder owns. It has
  private fields and getters/setters, like `WrlExportConfiguration`.
  `OptionsGroupCore` sets it instead of reaching into the parse context.
- **The parse state** becomes private to the reader. The application no
  longer creates a `ParseRuntimeContext` or calls `mgfFreeMemory`.
- **Lines** come from `PersistenceElement::readAsciiLine`, with the
  continuation applied to the text. A line has any length (D12).
- **`xf -a` arrays** keep the lines of the array body in memory and replay
  them, instead of seeking back. This works on any element, including gzip
  and standard input. It removes:
  - `FilePositionContext`, `skipLines` and `mgfGoToFilePosition`;
  - `isPipe` and `fileContextId`;
  - `MGF_ERROR_FILE_SEEK_ERROR`.
- **Standard input.** If it stays (D3), the application wraps it in a
  `FilePersistenceElement` over `java::System::in`. The reader does not
  know about it.
- **Diagnostics** all go through `Logger`, with today's texts. The
  `System::err.printf` of included-file errors becomes a `Logger` report
  with the same text.

### 2.2 Structure

These shapes are known to give the same output with less code:

- **Dispatch.** One `switch` on the entity number in `MgfReader`, with the
  `cspec`/`cct` → xy step and the `ies` skip written out. It replaces:
  - `EntityDispatchContext`, `MgfEntityHandlerAdapter`, `HandlerRoleContext`;
  - the three handler arrays;
  - `mgfAlternativeInit`, `initMgf` and `ensureSessionHandlerRegistry`;
  - `MgfFaceWithHolesEntityExpander`.
- **State.** A few classes with private fields, getters and setters
  replace the 40 `io/context` files and the 17 aliases:
  - the color, material and vertex registries;
  - the transform stack;
  - the object and surface scope;
  - the reader stack.

  The entity names and error messages become private static tables.
- **Package.** `io/context` and `io/mgfBuilder` merge into `io/mgf`
  (§2.3), so that the move into VITRAL is one package,
  `io/geometry/mgf`.
- **Naming.** The names follow VITRAL's conventions (D5):
  - `MgfReader` is the entry point (VITRAL: `ReaderWrl`, `ReaderObj`);
  - package-private helpers take the `_` prefix (`_ReaderObjLines`).

### 2.3 Package structure and DGA groups

Today the reader spans four packages, one DGA group each:

| Group | Package | Content | Depends on |
| --- | --- | --- | --- |
| `30_io_mgf_builder` | `io/mgfBuilder` | The builder contract: `MgfSceneBuilder` (interface) and `MgfMaterialDefinition` | VITRAL only |
| `32_io_context` | `io/context` | The parse state (color, material, vertex, transform, object and reader contexts) and the entity and error tables | 30, VITRAL |
| `33_io_mgf_rpk` | `io/mgfRpk` | `MgfRpkSceneBuilder`, the contract's implementation that builds RenderPark's model | 30, RPK model (23, 24) |
| `34_io_mgf` | `io/mgf` | The parser: lines, entity handlers, transforms, primitive tessellation | 32, 30, VITRAL |

**Why the split exists.** The separation plan
(`doc/rpkMgfSeparationPlan.md`) put the builder contract between the
parser and RenderPark's model. Its two sides are what the DGA groups make
visible:

- the parser (30, 32, 34) does not reach RenderPark;
- only 33 does.

The numbers only encode the layering: a group may depend on lower numbers
only. 33 and 34 do not depend on each other, so their order is arbitrary.

**Why "context".** MGF calls its named, re-selectable state "contexts":

- the color context (`c`);
- the material context (`m`);
- the vertex context (`v`);
- the transformation context (`xf`);
- the object context (`o`).

Ward's C parser kept them as C structs (`C_COLOR`, `C_MATERIAL`,
`C_VERTEX`, `XF_SPEC`) and globals. The port turned each struct and each
group of globals into a class with the suffix `Context`, in its own
package. The name was then stretched to things that are not MGF contexts:

- enumerations (`EntityTypeContext`, `ParseErrorContext`);
- a token validator (`TokenValidationContext`);
- the reader stack (`ReaderContext`, `ReaderDispatchContext`).

**The merges the owner asked about:**

- **33 with 34: no.** It would put RenderPark's builder into the parser's
  package and group. That hides the property the split was made for: the
  parser does not depend on RenderPark. It would also block the move,
  because 34 goes to VITRAL and 33 stays in RenderPark.
- **32 with 30: no.** 30 is the public contract that any builder (RPK's
  today, a VITRAL `SimpleScene` builder later) implements. 32 is the
  parser's private state. Merging them would make the contract carry
  parser internals.
- **Flattening the parser: yes.** 32 is private to 34 (only `io/mgf` and
  the application's options use it, and the options stop using it in M3).
  So 32 merges into 34. 30 can join them too, as VITRAL's `vrml` package
  keeps `WrlResourceProvider` (the interface its users implement) beside
  `ReaderWrl`.

**The result:**

| Where | Package | DGA group |
| --- | --- | --- |
| RPK, before the move | `io/mgf` (parser, state, builder contract) | `34_io_mgf` |
| RPK, before the move | `io/mgfRpk` | renumbered above 34, as `35_io_mgf_rpk` |
| VITRAL, after the move | `io/geometry/mgf` | VITRAL's io group; RPK's `12_vitral` |
| RPK, after the move | `io/mgfRpk` | `35_io_mgf_rpk`, depending on `12_vitral` only |

The flattening happens in M3, after the dead code (M1) and the I/O change
(M2), so that each move goes through the gates with less code.

**Done in M3 (2026-12-09).** `io/context` and `io/mgfBuilder` are gone; the
DGA project `renderpark` has `34_io_mgf` (70 nodes) and `35_io_mgf_rpk`,
with 0 orphans, 0 backward relations and 0 stale members. The classes that
held no MGF context lost the suffix:

| Before | After | What it is |
| --- | --- | --- |
| `ParseRuntimeContext` | `MgfReaderState` | Everything the reader keeps for one scene; private parts with getters |
| `ParseOptionsContext` | `MgfReaderConfiguration` | Options (§2.1) |
| `ReaderDispatchContext` | `MgfInputStack` | The inputs being read, push/pop |
| `ReaderContext` | `MgfInput` | One input: lines, continuation, array replay |
| `EntityTypeContext`, `EntityNamingContext` | `MgfEntity` | Entity numbers and names, private static table |
| `ParseErrorContext` | `MgfError` | Error codes and messages, private static table |
| `TokenValidationContext` | `MgfTokenValidator` | Token checks |
| `ColorRegistryContext`, `MaterialRegistryContext`, `VertexRegistryContext` | `MgfColorRegistry`, `MgfMaterialRegistry`, `MgfVertexRegistry` | Named contexts and the current one |
| `MaterialSelectionContext` | `MgfMaterialSelection` | Owns the definitions given to the builder |
| `GeometryAssemblyContext` | `MgfGeometryAssembly` | Builder, open surface, object name |
| `TransformScopeContext` | `MgfTransformStack` | Open `xf` contexts, push/pop |
| `TransformSequenceContext`, `TransformArrayContext` | `MgfTransformArray`, `MgfTransformArrayDimension` | `-a` arrays and counters |
| `ObjectScopeContext` | `MgfObjectContexts` | Open `o` contexts |

The MGF contexts keep the name: `MgfColorContext`, `MgfMaterialContext`,
`MgfVertexContext`, `MgfTransformContext` (and `MgfTransform`, the matrix
and scale of one). All of them have private fields except
`MgfColorContext` and `MgfMaterialContext`, which M4 replaces.

### 2.4 Completeness (C1–C6)

- **`MgfColor`** replaces `ColorContext` as a value class with private
  state. It keeps:
  - the spectrum (C1), in today's fixed-point samples so that every
    conversion stays bit-identical;
  - the (x, y) chromaticity;
  - the efficacy (C2).

  `cxy` validates before it changes anything (C3).
- **`MgfMaterialDefinition` carries the MGF material as written** (C6), for
  each of `rd`, `td`, `ed`, `rs` and `ts`:
  - the photometric value;
  - its `MgfColor`.

  It also carries:
  - the roughness of `rs` and `ts`;
  - `ir` as a complex number, always (C4);
  - the sides.
- **`MgfMaterialConverter`** (new, in `io/mgf`) holds the
  conversion that `mgfGetCurrentMaterial` does today. It turns the record
  into the three `PhongLobe`s, through VITRAL `Cie`:
  - gamut clipping;
  - the reflectance and transmittance checks;
  - efficacy;
  - roughness to exponent;
  - monochrome.

  `MgfRpkSceneBuilder` calls it. A future VITRAL `SimpleScene` builder can
  call it or do its own conversion. Its default options reproduce today's
  numbers exactly, except C2 (D6). The changes of C2 and C5 are options
  of the converter; the owner made C2 the default (D6) and kept C5 off
  (D7).
- **The C1 spectrum, C2 efficacy and C4 complex index reach the builder**,
  which today loses them.
- **C7 `ies`:** the reader reports a warning ("ies entity not supported,
  skipped") instead of skipping it silently. A real IES LM-63 reader is out
  of scope (§8).

## 3. Gates

| Gate | What it checks | When |
| --- | --- | --- |
| **G-build** | `cpp` builds with no new warnings (`-Wall -Wextra`, IEEE flags) | every step |
| **G-trace** | A new trace builder (M0) writes every `MgfSceneBuilder` call as text. Doubles are written as `%a` (hexadecimal, exact); material definitions are written in full. The trace of every fixture and corpus scene must be byte-identical to the baseline trace | every step that touches the reader |
| **G-oracle** | `cpp/scripts/mgfOracle.sh --compare <baseline>`: exit status, diagnostics and scene statistics of the 28 fixtures and 9 corpus scenes (37 records after M5) | every step that touches the reader |
| **G-unit** | GoogleTest: the specification tests of M1 and the later steps pass. Until M7 RenderPark's `rpkBaseTests`; since M8 VITRAL's `vitral_base_tests --gtest_filter='MgfReader*'` (`~/VITRAL/vitral/cpp/build/base`) | every step that touches the reader |
| **G-images** | The image corpus, `runAllParallel.sh --threads 72`, AE = 0 against the goldens | only when the owner asks; one port at a time |
| **G-vitral** | `~/VITRAL/vitral/cpp/scripts/compile.sh` passes and the subset is byte-identical (`cpp/scripts/vitralSubset.sh --check /home/jedilink/VITRAL/vitral`) | steps that change VITRAL (D2) |
| **G-lines** | Lines measured with the command of §1.1, reported per step | every step |

G-trace replaces the binary model byte comparison that the separation plan
used (`-obf`). That format was removed on 2026-12-06. G-trace is stronger
than G-oracle: G-oracle compares only counts, while the trace pins every
vertex, face, material and scope, in order. The trace builder later becomes
the VITRAL unit test harness for the reader (roadmap §8 item 6).

A step that is meant to change results (§6) runs the gates against a
baseline recorded right before it. The diff of the trace is the review
artifact: it must contain only the intended changes.

## 4. Fixtures

`etc/mgfOracles/` already covers:

- every primitive, under a mirroring transform;
- `fh`;
- `cspec`, `cct` and `cmix`;
- `td`, `ts` and `ir`;
- `xf -a` arrays;
- includes with transforms;
- 16 error scenes.

New fixtures, added in the step that needs them (M0):

| Fixture | Purpose |
| --- | --- |
| `f05_compressedInclude.mgf` + `f05_part.mgf.gz` | An `i` of a gzip file, before and after the switch from the external `gunzip` to `GzipPersistenceElement` |
| `f06_arrayInInclude.mgf` | `xf -a` inside an included file and an include inside an array body (the seek → replay change) |
| `f07_continuation.mgf` | `\` continuations with LF line ends, one of them inside an `o` name |
| `f09_crlfLineEnds.mgf` | `f07` with CRLF line ends (D10): its trace is `f07`'s |
| `f08_colorData.mgf` | Every color path into every material component: named and template colors, `cxy` at the edge of the triangle, spectra cut at 380/780 nm, `cmix` of spectral and xy colors, `ir` with an imaginary part on an opaque material, `ies` |
| `e18_cxyOutsideLocus.mgf` | A `cxy` inside the triangle but outside the spectral locus (C3): a warning, an error in strict mode |
| `e19_rejectedCxyKeepsColor.mgf` | A `cxy` outside the triangle, after the color was used (C3): an error. The reading ends there, so the unchanged color is checked by unit tests |

## 5. Steps

### Progress

| Step | Content | Status |
| --- | --- | --- |
| M0 | Baseline: trace tool, trace and oracle records | done 2026-12-08 |
| M1 | Dead code out; specification unit tests | first pass done 2026-12-08 |
| M2 | Input through `PersistenceElement` and `MgfIncludeResolver`; arrays replayed from memory | done 2026-12-09 |
| M3 | Dispatch tables, state encapsulated, `io/context` and `io/mgfBuilder` flattened into `io/mgf` (§2.3) | done 2026-12-09 |
| M4 | `MgfColor`, full `MgfMaterialDefinition`, `MgfMaterialConverter` (C1, C2 data, C4, C6, C7 warning) | done 2026-12-09 |
| M5 | Validation fixes that change only error behavior (C3) | done 2026-12-09 |
| M6 | Changes of results the owner approves (C2 conversion, C5) | options done 2026-12-09; defaults wait for D6/D7 |
| M7 | Naming (D5), DGA groups, docs | done 2026-12-09 |
| M8 | Move into VITRAL `io/geometry/mgf`; specification folder copied to VITRAL `doc/references/` | C++ done 2026-12-09; the Java, TypeScript and Turbo C++ readers in `mgfPortsPlan.md` (done 2026-12-16) |

Lines of the reader (`io/mgf`, `io/context`, `io/mgfBuilder`, the command
of §1.1):

| After | Files | Lines |
| --- | --- | --- |
| Baseline | 69 | 5 886 |
| M1, first pass | 62 | 5 074 |
| M2 | — | 5 193 |
| M3 | 70 | 5 754 (5 055 non-blank) |
| M4 | 78 | 6 025 (5 268 non-blank) |
| D10–D12 | 78 | 6 005 (5 250 non-blank) |
| M5 | 78 | 6 154 (5 393 non-blank) |
| M6 (options) | 78 | 6 215 (5 446 non-blank) |
| M7 | 78 | 6 215 (5 446 non-blank) |
| M8 (in VITRAL) | 78 | 6 214 (5 445 non-blank) |
| Lights and reflectors split (2026-12-16) | 78 | 6 377 (5 595 non-blank) |

M2 added the new API (`MgfReader`, `MgfReaderConfiguration`, the
resolvers). M3 added about 560 lines of getters, setters and push/pop
methods that replace public fields and the 17 aliases; the logic did not
grow. The reductions left are M4 (color and material) and the removal of
the handler `Support` classes' repeated lookups.

M2–M4 do not change results: G-trace, G-oracle and G-unit must be
identical to the last record. M5 changes only the error fixtures it
targets. M6 changes images and needs the owner's approval for each item.

### M0. Baseline (done)

1. **Trace tool.** `cpp/testsuite/MgfReaderTrace` (D4): the program
   `mgfReaderTrace <scene>` reads a scene with RenderPark's settings
   through `MgfTraceSceneBuilder`, a `MgfSceneBuilder` that writes each
   call on one line, doubles as `%a`, and passes the call on to
   `MgfRpkSceneBuilder`. `cpp/scripts/mgfTrace.sh --record <dir>` and
   `--compare <dir>` run it on the `etc/mgfOracles` fixtures and the nine
   corpus scenes (30 scenes); `mgfOracle.sh` covers the same 30 (macbeth
   added).
2. **Records.** The tree before M1 was built in a scratch folder and both
   gates recorded from it. Recording twice gave identical output.
3. **Fixtures f05–f08, e18, e19** (§4) are added in the step that needs
   them: f05–f07 in M2, f08 in M4, e18–e19 in M5.

### M1. Dead code and specification tests

**Scope rule.** Only the corpus scenes have to be read today, but the
reader implements a format. Code goes away only when one of these holds:

- no input reaches it (an unused function, a field nobody reads, a
  dispatch path no entity takes, a handler of the C parser's
  callback scheme that RenderPark never registers);
- it implements something the MGF specification does not define.

What the specification defines stays, even when no corpus scene uses it,
and gets a unit test (gate G-unit). The tests check the rule of the
entity's manual page, not the reader's numbers (G-trace pins those):

- `cpp/rpkBase/src/test/vsdk/toolkit/io/mgf/MgfReaderSpecificationTest.cpp`,
  29 GoogleTest cases;
- `MgfReaderTestSupport` writes the MGF text to a temporary folder and
  reads it with RenderPark's settings through a recording builder;
- the target `rpkBaseTests` (`cpp/rpkBase/src/test/CMakeLists.txt`) is
  built by the superbuild when local GoogleTest sources exist
  (`RPK_GOOGLETEST_SOURCE_DIR`, by default the copy in VITRAL's build); it
  never downloads.

Covered: `f` (right hand rule, concave N-gons), `fh` and unknown entities
ignored, comments and `\` continuations, `v` templates and position at
use, `n`, `xf` (`-t`, `-rz`, `-s`, `-mx`, `-mz`, `-i`, `-a`, pop), `i`
with a transform, nested `o`, `m` templates and the unnamed black
absorber, `rd`, `rs`, `td`, `ts`, `ir` (complex), `ed`, `sides`, `c`
templates, `cxy`, `cspec`, `cct`, `cmix` (CIE and spectral), `ies`
skipped, `prism` (the manual's cube, both signs of the length), `sph`,
`cyl`, `cone`, `ring` and `torus` (area and orientation, both signs).
Disabling `prism` or `cct` in the dispatch makes their tests fail.

**First pass, 2026-12-08** (−812 lines, −7 files):

- removed, unreachable: the handler arrays and their registration
  (`EntityDispatchContext`, `HandlerRoleContext`, `ParseContext`,
  `MgfEntityHandlerAdapter`, `ensureSessionHandlerRegistry`,
  `mgfAlternativeInit`, `initMgf`, `mgfHandlerFromType`,
  `mgfHandlerMatches`), the alternative color handlers (`mgfPutCSpec`,
  `mgfPutCxy`, `mgfECSpec`, `mgfECMix`, `mgfColorTemperature`: their
  work is done by the color handler plus the spectrum → xy step in the
  dispatch), `mgfSetMonochrome`, `mgfDiscardUnNeededEntity`,
  `mgfDefaultHandlerForUnknownEntities`, `distanceSquared`,
  `HUGE_DISTANCE`, `MgfSurfaceNormalModel::FLAT_SOLID`,
  `BINARY_FILE_NAME_FIELD_LENGTH`, the `s` argument format of `xf`;
- removed, not MGF: `fh` (faces with holes, an extension of Ward's
  parser that the specification does not list) with
  `MgfFaceWithHolesEntityExpander`, `xf -r` (axis and angle) and
  `xf -sx/-sy/-sz`. An `fh` line is now ignored like any unknown entity;
  only the fixture `f02_faces` changes (its `fh` face is gone);
- the dispatch became one `switch` in `MgfEntityControl::mgfHandle`;
- new trace and oracle records after the pass; every corpus scene is
  identical to the baseline.

**Still to check** in later passes: `ObjectScopeContext::getInnermostName`,
the unexecuted error paths found by coverage (they are kept when an input
reaches them), and the code that M2 and M3 make dead.

### M2. Input through VITRAL persistence

1. Add `MgfIncludeResolver` and `MgfFileIncludeResolver` (§2.1, D2).
2. Change the reader's input from `java::InputStream` to
   `PersistenceElement`. This touches:
   - `ReaderContext`;
   - `readInputLine` and `mgfReadNextLine`;
   - `mgfOpen`, `mgfClose`;
   - `handleIncludedFile`.

   Lines come from `readAsciiLine`, with today's continuation rule, which
   §7 discusses.
3. **`xf -a` replay.** Replace the seek-based replay with lines kept in
   memory. Remove:
   - `FilePositionContext`, `skipLines`, `mgfGetFilePosition` and
     `mgfGoToFilePosition`;
   - `isPipe` and `fileContextId`;
   - the seek error.
4. **New entry point.** Add `MgfReader::read(PersistenceElement *, ...)`
   (§2.1). `SceneBuilder::sceneBuilderReadFile` opens the scene through
   the resolver and passes the element. The `#` standard input case
   follows D3. The test support reads from memory instead of a temporary
   folder.
5. **Diagnostics.** Replace `System::err.printf` and `System::exit` in the
   reader with `Logger`, keeping the texts.
6. **Clean includes.** The reader includes no `java/io/*` and no
   `java/lang/System.h`. `FileUncompressWrapper` stays in VITRAL for its
   other users (`ScreenBuffer`, `Batch`), but the reader no longer uses it.
7. **Fixtures** f05–f07 (§4), recorded before the change.
8. **Gates:**
   - G-build, G-unit;
   - G-trace and G-oracle identical, f05 and f06 included;
   - G-lines;
   - DGA: the reader's nodes no longer reach `java/io/*` or `System.h`.

**Result (2026-12-09).** Fixtures f05–f07 gave the same trace and oracle
output with the pre-M1 binaries and with M2. The VITRAL
`GzipPersistenceElement` joined the subset (zlib, `VITRAL_WITH_ZLIB`).
`SceneBuilder` reads through `MgfFileIncludeResolver` and `MgfReader::read`;
the `#` standard input case is gone (D3), and so are `.Z` and `.bz2` (D9).
The seek error remains for one case: an array whose body ends in another
input than the one it started in. Two behavior changes no record covers:

- a line longer than 4 095 characters became an error
  (`MGF_ERROR_LINE_TOO_LONG`), as in Ward's parser; before it was split in
  two lines (later D12: any length);
- a `\` before CRLF now continues the line (D10).

### M3. Dispatch tables, state and package

1. **Tables.** The entity names and the error messages become private
   static tables; the entity-name buffer `char [29][6]` and
   `TransformArrayContext::arg[8]` become `java::String`s.
2. **Merge.** Group the `io/context` classes by owner, as listed in
   §2.2:
   - color registry;
   - material registry;
   - vertex registry;
   - transform stack;
   - object and surface scope;
   - reader stack.

   Fields become private with getters/setters. Each group keeps its
   current semantics, including the "clock" change counters that decide
   when a material or vertex is new. A context used by one class only
   becomes that class's private state.
3. **Remove** `ParseRuntimeContext`'s aliases. `MgfReaderConfiguration`
   replaces `ParseOptionsContext` (§2.1). `OptionsGroupCore` sets the
   configuration and no longer includes parse state.
4. **Package** (§2.3). Move what is left of `io/context`, and the builder
   contract of `io/mgfBuilder`, into `io/mgf`. DGA: `32_io_context` and
   `30_io_mgf_builder` empty into `34_io_mgf`; `33_io_mgf_rpk` becomes
   `35_io_mgf_rpk`.
5. **Gates:** G-build, G-unit, G-trace, G-oracle and G-lines; DGA with 0
   orphans and 0 backward relations.

**Result (2026-12-09).** All gates passed after each sub-step: G-trace and
G-oracle identical on the 33 records, G-unit 29 tests, no warnings, DGA as
in §2.3. The state classes own what they point to (`MgfInputStack`,
`MgfTransformStack` and `MgfTransformContext` delete on pop; the material
definitions belong to `MgfMaterialSelection`), so the reader's
`freeMemory` and `mgfObjectFreeMemory` are gone. The array counter text
stays a `char[8]` written with `snprintf`, as before, so that a counter
above 7 digits is cut the same way. Not changed in M3: the object name of `o` was
taken from the raw input line (`line.substring(2)`), not from the token, so
`o \` + newline + `name` gave a name with the backslash and newline in it
(fixture `f07`); fixed after M4 (D11).

### M4. Color and material completeness

1. **`MgfColor`.** It replaces `ColorContext` (§2.4). It keeps the
   fixed-point spectrum and the cached xy and efficacy, as today, so that
   every conversion gives the same bits. The CIE observer and primaries
   tables become private static members.
2. **`MgfMaterialDefinition`** carries the material record of §2.4: values,
   colors, roughness, complex `ir`, sides.
3. **`MgfMaterialConverter`.** Move the conversion of
   `mgfGetCurrentMaterial` into it (§2.4). Its default options reproduce
   today's numbers. `MgfRpkSceneBuilder` calls it.
4. **`ies` warning** (C7). This adds one diagnostic line to scenes with
   `ies`. Only `f08` has one, so the oracle baseline of `f08` is
   re-recorded in this step, and the trace stays identical.
5. **Trace builder and unit tests.** The trace writes the full record (C1,
   C2, C4 visible). The trace format changes, so this step records the
   trace baseline again twice:
   - from the M3 build, extended with a converter call that writes the old
     lobes;
   - from the new build.

   The material lines must agree on the lobes, and the geometry lines must
   be identical. New unit tests check that the spectrum, the efficacy and
   the complex index reach the builder.
6. **Gates:**
   - G-build, G-unit, G-oracle and G-lines;
   - G-trace on geometry and lobes;
   - G-images, if the owner asks for it here: this step moves the
     material conversion, the riskiest refactor of the plan.

**Result (2026-12-09).**

- **Classes.** `MgfColor` replaces `MgfColorContext`: private state, the CIE
  observer and primaries as private static tables, the same fixed-point
  arithmetic. Its change counter was written and never read, so it is gone.
  `MgfMaterial` is the material as written (`MgfMaterialComponent` for each of
  `rd`, `td`, `ed`, `rs`, `ts`: value, color, roughness; complex `ir`; sides),
  and `MgfMaterialContext` is that material plus the change counter.
  `MgfMaterialDefinition` is name, `MgfMaterial` and the sides the reader
  applies; it has no lobes.
- **Converter.** `MgfMaterialConverter` holds the conversion of
  `mgfGetCurrentMaterial`, unchanged, and its options (color space,
  monochrome) left `MgfReaderConfiguration`. `MgfRpkSceneBuilder` owns one and
  the application sets it. The conversion warnings keep their file and line:
  `defineMaterial` receives an `MgfWarningReporter`, which the reader state
  implements.
- **`ies`** now gives "ies entity not supported, skipped".
- **Validation order.** `cxy`, `rd`, `td`, `ed`, `rs`, `ts` and `ir` check
  their arguments before they change the context. The first error ends the
  reading, so the half-changed contexts of before were never seen; no record
  changes. M5 keeps only the spectral locus check of C3.
- **Fixture `f08`** was recorded with the M3 build first.
- **Gates.**
  - G-build: no warnings.
  - G-trace: the trace gained a `materialRecord` line per material, with the
    record of C1, C2 and C4 (in `f08`, the metal's `ir 0.2 3` reaches the
    builder). Without those lines, the trace of the 34 scenes is identical to
    the M3 record; the `.err` of `f08` gained only the `ies` line.
  - G-oracle: identical, except the `ies` line of `f08`.
  - G-unit: 34 tests; the 5 new ones check that the spectrum, the black body,
    the efficacy, the complex index of an opaque material and the roughness
    reach the builder.
  - DGA: 0 orphans, 0 backward relations.
  - G-images: not run (the owner did not ask).
- **Lines** grew by 271: the new classes and the converter's getters. The
  color tables are the same numbers.

### Owner decisions D10–D12 (2026-12-09)

- **D10, CRLF.** No code change: `f09_crlfLineEnds.mgf` (a CRLF copy of
  `f07`) has `f07`'s trace with the M4 build and after; unit test
  `CrlfLineEnds`.
- **D11, object names.** `o name` gives the surface the entity's argument,
  so a continued `o` line, blanks or tabs no longer reach the name. The
  `o` contexts that the reader opens for each `xf -a` instance now name
  their surfaces too (`a0.`, `a1.`, ...): the `o` page of the
  specification says the standard parser assigns object contexts to
  instanced geometry. The rule of which surface takes the name is
  RenderPark's and did not change. Unit test `ObjectNameIsTheArgument`.
- **D12, line length.** `MgfInput::readNextLine` reads lines of any length;
  the 4 096-character limit, `MGF_ERROR_LINE_TOO_LONG` and the parser's
  1 023-word limit are gone. A primitive still has at most 1 022 vertices
  per face (`MgfBoundaryFaceEmitter::MAXIMUM_FACE_VERTICES`, the old value),
  and `f` keeps its own limit of 100 with a warning. Unit test `LongLines`.
- **Gates** against a record of the M4 build that includes `f09`:
  - G-build: no warnings.
  - G-trace: only `endSurface` names changed, in `f04`, `f06`, `f07`,
    `f09`, `corridor` (57 kept surfaces) and `hospital` (16 kept
    surfaces); vertices, faces, materials, scopes, statuses and
    diagnostics are identical. The name only reaches `MeshSurface`'s
    debug listing, not the images.
  - G-oracle: identical on the 35 scenes.
  - G-unit: 37 tests.
  - DGA: 0 orphans, 0 backward relations.

### M5. Validation (C3)

1. `cxy` validates before changing the color.
2. `cxy` outside the spectral locus is an error in strict mode and a
   warning otherwise (D8).
3. Unit tests for both rules.
4. **Gates:**
   - G-build, G-unit;
   - G-trace and G-oracle identical except `e18` and `e19`, whose new
     outputs the owner reviews;
   - corpus scenes identical. If a corpus scene has a `cxy` outside the
     locus, stop and report it.

**Result (2026-12-09).**

- **Corpus.** Five of the nine corpus scenes have a `cxy` inside the
  triangle but outside the locus: `cube` and `corridor` (`0 0.38`,
  `0.75 0.1`), `floor_gloss` (`0 0.5`), `hospital` (`0 0.38`, `0.75 0.1`,
  `0.4 0`, `0 0`, `0.5 0.5`) and `office2` (`0 0.2`). As an error they would end the
  reading of those scenes, so the owner chose D8 (d): an error only in strict
  mode.
- **Locus.** The fixed-point observer table of `MgfColor` is too coarse at
  the ends of the spectrum (its 770 nm sample gives (1, 0)). `MgfColor` holds
  the official CIE 1931 2° spectrum loci, every 1 nm from 360 to 699 nm (it
  does not move after 699 nm), as private static tables. The source is
  CIE 018:2019, table 6, dataset `CIE_cc_1931_2deg.csv`
  (DOI 10.25039/CIE.DS.mifmy4x4), downloaded from `files.cie.co.at`; its MD5
  matched the one the CIE publishes. The polygon is within 0.00003 of the
  curve, so `isInsideSpectralLocus` accepts points within 1e-4 of it. A
  5 nm table would run up to 0.0042 inside the curve, near 515 nm.
  `hospital`'s `cxy 0.5 0.5` is 0.0007 outside and gets the warning.
- **Order.** In strict mode the locus is checked before the color changes.
- **Gates.**
  - G-build: no warnings.
  - G-trace: the traces of the 37 scenes are identical. The `.err` files
    gained the warning "cxy outside the spectral locus, kept as given": one
    in `e18` and `f08` (`cxy 0 1`), two in `corridor` and `office2`, one in
    `cube` and `floor_gloss`, 14 in `hospital` (9 lines, some files
    included twice).
  - G-oracle: identical except the same warning lines.
  - G-unit: 40 tests; `SpectralLocus`, `CxyOutsideTheLocus` (lenient and
    strict) and `CxyOutsideTheTriangle` are new.
  - DGA: 0 orphans, 0 backward relations.
- **Lines** grew by 149: mostly the two 340-value tables (68 lines).
- No application option sets strict mode yet.

### M6. Changes of results (owner's approval per item)

Each item is a converter option that becomes the default only after
approval:

- **C2.** Emittance by the efficacy of the color instead of
  `WHITE_EFFICACY_LUMENS_PER_WATT` (D6).
- **C5.** Phong exponent 2/α² as the MGF notes recommend, instead of
  (0.6/α)² (D7).

**Gates:**

- G-trace: the diff shows only the intended lobe changes;
- G-unit: the exponent test follows the chosen default;
- G-images, at the owner's request; the goldens are recaptured only with
  the owner's authorization.

**Result, options (2026-12-09).** Both items are `MgfMaterialConverter`
options, off by default: `setEmittanceByColorEfficacy` (C2) and
`setMgfNotesPhongExponent` (C5). With them off, G-trace and G-oracle are
identical on the 37 scenes. G-unit has 42 tests: two check each option
against the default. The trace program took `-colorEfficacy` (since D6,
`-whiteEfficacy` instead),
`-notesPhongExponent` and `-strict` (`MGF_TRACE_OPTIONS` in
`mgfTrace.sh`), so the effect of each option is measured without changing
the default:

- **`-colorEfficacy` (D6).** Every emitter of the corpus changes. The lamps
  given by `cxy` near white get ×0.60 their power (×0.59 to ×0.60). For a
  color given by xy, the parser (as Ward's) computes the efficacy as the mix
  `x·eff(x̄) + y·eff(ȳ) + z·eff(z̄)` of the observer curves, which gives
  303 lm/W for white instead of 178 lm/W for a flat spectrum and 183.07 for
  `WHITE_EFFICACY_LUMENS_PER_WATT`. The default color (flat spectrum) gets ×1.03; `f01`
  and `f08` emitters ×1.15. 11 of the 37 scenes change.
- **`-notesPhongExponent` (D7).** Every glossy material changes, by ×5.56
  (2/0.36): 80 materials in 9 scenes; for example `cube`'s `vloer`
  3 600 → 20 000 and `office1`'s 47 materials 56.2 → 312.5.
- **`-strict` (D8, M5).** Reading stops at the first `cxy` outside the
  locus: `corridor` and `hospital` lose every face, `floor_gloss` keeps 1 of
  136, `cube` 53 of 66 and `office2` 46 of 422.

The defaults change only with the owner's decision on D6 and D7, with
G-images and recaptured goldens.

**Result, owner decisions (2026-12-09).** D6: the efficacy of the color
is the default (`MgfMaterialConverter` starts with
`isEmittanceByColorEfficacy()` true; false gives the white efficacy, the
trace option `-whiteEfficacy`). D7: the exponent stays (0.6/α)²; the notes'
2/α² stays an option. With D6, G-trace changes in the 11 scenes listed
above and only in the emission of their emitters (46 lines, nothing else);
G-oracle changes in the same 11 scenes and only in the radiometric lines
(maximum self-emitted power and radiance, estimated average radiance, the
tone map's adaptation luminance). The new baselines are `trace-d6` and
`oracle-d6`; `mgfTrace.sh` with `MGF_TRACE_OPTIONS=-whiteEfficacy` still
matches `trace-m5`. The Java port follows both (its trace equals
`trace-d6`). The goldens (G-images) wait for the owner's order.

**Units in the names (owner, 2026-12-09).** Where the interpretation of
units matters, the names carry them, in the four VITRAL ports:
`Cie::getEfficacyInLumensPerWatt`, `WHITE_EFFICACY_LUMENS_PER_WATT`,
`MgfColor::getEfficacyInLumensPerWatt`,
`setBlackBodyTemperatureInKelvin`, `MINIMUM_WAVE_LENGTH_NANOMETERS`,
`C1_IN_WATT_SQUARE_METERS`, and in the converter
`edInLumensPerSquareMeter`, `edInWattsPerSquareMeter`,
`esInWattsPerSquareMeter` and `edEfficacyInLumensPerWatt`. The getters of
the reader's helpers follow VITRAL's attribute naming rule
(`scripts/checkAttributeNames.py`): `getChromaticityX/Y`,
`getCurrentColor`, `getCurrentMaterialContext`, `getCurrentVertex`,
`getDefaultMaterialContext`, `getDefaultVertexContext`,
`getTransformMatrix`.

### M7. Naming and documents

1. **Naming** (D5). The entry class becomes `MgfReader`. The helper
   classes take the VITRAL naming.
2. **DGA groups.** Update `etc/renderpark/*.txt` for the new files;
   `analyze_grouping` must report 0 orphans and 0 backward relations.
3. **Docs:**
   - this plan's progress table;
   - `doc/vitralAlignmentPlan.md` completed list;
   - VITRAL roadmap §8: the reader's new size and file list.
4. **Report** the line count against the 5 886 baseline.

**Result (2026-12-09).**

- **Naming.** VITRAL's convention (as `io/geometry/obj`: `ReaderObj` and its
  `_ReaderObj*` helpers): a class used only inside the reader takes the `_`
  prefix, in its name and its file name. The 28 internal classes (56 files)
  were renamed, `_MgfInput`, `_MgfReaderState`, `_MgfEntityControl` and so
  on. The other 12 are what callers outside `io/mgf` use (RenderPark's
  application, `MgfRpkSceneBuilder`, the trace program):
  - the main class `MgfReader`, with `MgfReaderConfiguration`,
    `MgfIncludeResolver`, `MgfFileIncludeResolver` and the result codes of
    `MgfError`;
  - the model delivered to the caller: `MgfSceneBuilder`,
    `MgfMaterialDefinition`, `MgfMaterial`, `MgfMaterialComponent`,
    `MgfColor` and `MgfWarningReporter`;
  - `MgfMaterialConverter`, which the caller's builder uses.

  The log component names of three handlers follow the new class names.
  The rest of this plan (§1, §2 and the results of M0–M6) uses the names of
  its time.
- **DGA.** `34_io_mgf.txt` lists the new files: 78 nodes, 0 orphans, 0
  backward relations.
- **Docs.** `doc/vitralAlignmentPlan.md` (completed list) and VITRAL's
  `doc/renderingConvergenceRoadmap.md` (§1.2 counts, §3 layout, §8, §10.1,
  D7 and D9) describe the reader as it is now.
- **Gates.** G-build without warnings (the application, the trace program
  and the tests rebuilt), G-unit 42 tests, G-trace and G-oracle identical
  on the 37 scenes.
- **Lines.** 6 215 (5 446 non-blank) against the 5 886 baseline: 329 more
  (+5.6 %), in 78 files instead of 69. What grew: the getters and setters
  of the encapsulated state (M3), the material record and the converter
  (M4), the CIE 1931 locus tables (M5, 68 lines) and the converter options
  (M6). What shrank: the dead code (M1), `io/context`'s 40 files and the
  17 aliases (M3), file positions and the seek path (M2).

### M8. Move into VITRAL (at the owner's order)

1. **Code.** The parser package `io/mgf` goes to VITRAL's
   `cpp/base/src/main/vsdk/toolkit/io/geometry/mgf` (§2.3); by D2 its
   `MgfIncludeResolver` stays apart from WRL's `WrlResourceProvider`. It is
   listed in `cpp/scripts/vitralSubset.txt` and copied back by hand;
   `cpp/scripts/vitralSubset.sh --check` must report it identical.
   `io/mgfRpk` stays in RenderPark.
2. **Tests.** `MgfReaderSpecificationTest` moves to VITRAL's base tests
   (`src/test/vsdk/toolkit/io/geometry/mgf`), with a VITRAL builder in
   place of `MgfRpkSceneBuilder`. The trace tool stays in RenderPark, as
   the gate against RenderPark's own builder.
3. **Specification.** `doc/references/mgfFileFormatSpecs/` is copied to
   VITRAL's `doc/references/mgfFileFormatSpecs/`, and the references in
   the moved code point to it.
4. **Gates:** G-vitral (`~/VITRAL/vitral/cpp/scripts/compile.sh` and the
   subset check), G-unit in VITRAL, G-trace and G-oracle identical in RPK.
5. **Next plan.** The Java, TypeScript and Turbo C++ readers follow the
   C++ one (owner: C++ first).

**Result, C++ (2026-12-09).**

- **Code.** The 78 files are in VITRAL's
  `cpp/base/src/main/vsdk/toolkit/io/geometry/mgf`, listed in VITRAL's
  `cpp/base/CMakeLists.txt`, beside `io/geometry/vrml`. Only the include
  path changed, and three texts that named RenderPark or this plan: the
  converter's comment, and two diagnostics that told to recompile with a
  larger RenderPark constant ("Objects are nested too deep for the scene
  builder", "too many vertices in face (more than 100), skipped"); no
  scene of the gates gives them. RenderPark takes the package in its subset
  (`cpp/scripts/vitralSubset.txt`, 85 new lines, copied by hand); its
  `rpkBase/.../io/mgf` is gone, and `io/mgfRpk/MgfRpkSceneBuilder`, the
  application and the trace program include `vsdk/toolkit/io/geometry/mgf/`.
- **D2.** No unification: by the owner, MGF and WRL are independent
  readers, each with its own resolver (`MgfIncludeResolver`,
  `WrlResourceProvider`).
- **Tests.** `MgfReaderSpecificationTest` and its support are in VITRAL's
  `cpp/base/src/test/vsdk/toolkit/io/geometry/mgf`, in `vitral_base_tests`.
  `MgfSceneRecord` no longer forwards to `MgfRpkSceneBuilder`: it answers as
  RenderPark's builder does (handles in creation order, a surface kept when
  it has faces, at most 100 nested objects, RenderPark's cases of
  `endObject`). RenderPark's `rpkBaseTests` (made in M1 for these tests
  only) and its CMake block are removed. The trace program stays in
  RenderPark: it is the gate against RenderPark's real builder.
- **Specification.** `doc/references/mgfFileFormatSpecs/` (65 files) is
  copied to VITRAL's `doc/references/`, which the code's references name.
- **DGA.** `renderpark`: the 78 nodes moved to `12_vitral`, and
  `34_io_mgf` is gone; 0 orphans, 0 backward relations. `vitralCpp`: new
  group `36_io_mgf` (78 nodes, beside `36_io_vrml`), 0 backward relations;
  the 10 orphans left are `io/geometry/max3ds`, which were orphans before.
- **Gates.**
  - G-vitral: `~/VITRAL/vitral/cpp/scripts/compile.sh` passes (the kernel
    build without the STL included), no warnings; `vitralSubset.sh --check`:
    557 files identical.
  - G-unit in VITRAL: 42 tests pass.
  - G-build in RenderPark: no warnings.
  - G-trace and G-oracle: identical on the 37 scenes.
- **Not done here:** the Java, TypeScript and Turbo C++ readers (VITRAL and
  RenderPark), in a later plan (owner: C++ first).

## 6. Decisions of the owner

| # | Question | Recommendation |
| --- | --- | --- |
| D1 | Which CIE data did "it does not read all the CIE xy data" mean? §1.5 lists the candidates C1–C8 | Plan C1, C2 data, C3, C4, C6 and the C7 warning as above. Treat C2 conversion and C5 as decisions D6/D7 |
| D2 | Include resolver: a reader-specific `MgfIncludeResolver`, or one VITRAL interface shared with WRL (a generalized `WrlResourceProvider`)? | **Owner, 2026-12-09: no unification.** MGF and WRL are independent readers; each keeps its resolver |
| D3 | Keep reading from standard input (scene name starting with `#`)? | Drop it. Nothing uses it, and the reader can still read any `PersistenceElement`. If kept, it lives in the application |
| D4 | Where the trace builder and its program live | Done: `cpp/testsuite/MgfReaderTrace`, linked with `rpkBase`; no application option |
| D5 | Rename to VITRAL conventions now (`MgfReader`, `_`-prefixed helpers) or at the move? | **Owner, 2026-12-09: now.** Every class gets `_` except the main class and the model delivered to the caller. Done in M7 |
| D6 | C2: convert `ed` with the color's own efficacy? | **Owner, 2026-12-09: yes, by default** in the four ports; the white efficacy stays an option. 11 of the 37 scenes change; the goldens are recaptured on the owner's order |
| D7 | C5: Phong exponent 2/α² (MGF notes) or keep (0.6/α)²? | **Owner, 2026-12-09: keep (0.6/α)²**; 2/α² stays an option, off |
| D8 | C3: `cxy` outside the spectral locus, error or warning? | **Owner, 2026-12-09: an error**, then, once M5 found that five corpus scenes have such colors, **an error in strict mode only** (`MgfReaderConfiguration::setStrict`); by default a warning that keeps the color as given, as Ward's parser does |
| D9 | `.Z` and `.bz2` inputs (external `uncompress`/`bunzip2` today) | Drop them. Only gzip goes through VITRAL (`GzipPersistenceElement`), and no corpus scene is compressed |
| D10 | A `\` before CRLF: continue the line (since M2) or not (before, and Ward's parser)? | **Owner, 2026-12-09: continue.** CRLF files read as LF files do; `f09` pins it |
| D11 | The name of `o`: the raw input line (`line.substring(2)`) or the entity's argument? | **Owner, 2026-12-09: the argument**, as Ward's parser. Done; see "Owner decisions D10–D12" in §5 |
| D12 | A line longer than 4 095 characters: an error (M2, as Ward's parser), split (before) or read whole? | **Owner, 2026-12-09: read whole.** Done; see "Owner decisions D10–D12" in §5 |

## 7. Risks

- **CRLF continuations (closed, D10).** `readAsciiLine` drops `\r`, so
  since M2 a `\` before CRLF continues the line; before, and in Ward's
  parser, it did not. The owner accepted it; `f09` and a unit test pin it.
- **Array replay in memory.** An array body is held in memory once per
  array level. MGF arrays are small. A body with an include in it replays
  the include, as today. `f06` covers it.
- **Gzip by magic number, not by extension.** A `.gz` file that is not
  gzip used to fail and now reads as plain text. A gzip file without
  `.gz` used to fail and now reads. Both are improvements, but they are
  visible.
- **Dead code versus the format.** Coverage of the corpus is not a
  reason to remove code: what the specification defines stays and gets a
  unit test (M1). Only unreachable code and extensions outside the
  specification go.
- **Encapsulation versus line count.** Getters and setters add lines. M3
  must still give a net reduction, measured by G-lines. Where a
  context is used by one class only, it becomes that class's private
  state instead of a class with accessors.
- **Material conversion moved (M4).** This is the most likely place for a
  silent change, for example the clamp order or the monochrome step.
  G-trace pins the lobes. G-images is recommended at that step.
- **Concurrent work.** Other sessions edit VITRAL and the DGA groups.
  Touch only the lines of this plan's files, and VITRAL only under D2.

## 8. Out of scope

- The Java, TypeScript and Turbo C++ readers: `doc/mgfPortsPlan.md`, which
  followed the C++ reader as the separation plan did (done 2026-12-16).
- The `SimpleScene` builder (roadmap step 7b). The move itself (step 7a)
  is M8, at the owner's order.
- A real IES LM-63 luminaire reader (C7) and dielectric pane semantics
  (C8).
- Spectral rendering. The spectrum reaches the builder (C1), but
  RenderPark stays RGB.
