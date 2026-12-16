# MGF reader: the Java, TypeScript and Turbo C++ ports

Status: all steps done. Java and TypeScript were done on 2026-12-09
(§4.1, §4.2) and Turbo C++ on 2026-12-16 (§4.3). The documents (P-D) were
updated on 2026-12-16 (§4.4), and the work is committed (rpkCpp 4d53329b,
VITRAL 543db09a5). One gate is left open: G-images of the
TypeScript port, whose corpus does not run until its memory use is
analyzed (§4.4). The plan follows `doc/mgfPlan.md`, whose C++ part is done.
The reader is VITRAL's `io/geometry/mgf` in all four ports, and each
RenderPark port keeps only its own builder,
`scene/builder/MgfRpkSceneBuilder` (`io/mgfRpk` until 2026-12-11).

## 1. State before the plan

On 2026-12-09 the three RPK ports had the reader as the C++ port had it
before `mgfPlan.md` M1: three packages in `rpkBase`, not VITRAL's naming,
and `MgfMaterialDefinition` with RGB lobes only.

| Port | `io/mgf` + `io/context` + `io/mgfBuilder` | Lines | Users outside the reader |
| --- | --- | --- | --- |
| Java | 13 + 26 + 2 files | 5 209 | `MgfRpkSceneBuilder`, the application (`SceneBuilder`, `RpkApplication`, `OptionsGroupCore`) |
| TypeScript | 14 + 27 + 3 files | 5 346 | the same |
| Turbo C++ | 26 + 40 + 3 files | 5 984 | the same |

Each port has `scripts/mgfOracle.sh` (diagnostics and statistics per scene)
but no trace program.

What the C++ reader needs from VITRAL, per port (the `java` layer apart):

| Dependency | Java | TypeScript | Turbo C++ |
| --- | --- | --- | --- |
| `PersistenceElement`, `FilePersistenceElement` | yes | yes | yes |
| `GzipPersistenceElement` | yes | only in the `fs` package (node) | yes |
| `Sphere`, `Cone`, `Tube`, `Torus`, `Prism`, `PolyhedralBoundedSolid` | yes | yes | yes |
| `PhongMaterial`, `ColorRgb`, `Cie`, `Matrix4x4d`, `CircularArrayList`, `Logger` | yes | yes | yes |

## 2. Target

In each VITRAL port, the package `io/geometry/mgf` translated 1:1 from the
C++ one (same classes, same `_` names, same order of fields and methods),
with `MgfReaderSpecificationTest` (42 tests when the plan started, 46
since 2026-12-16) and its self-contained `MgfSceneRecord` in the port's
base tests. Each RPK port takes the package through its
`scripts/vitralSubset.txt`, keeps only its `MgfRpkSceneBuilder` (brought to
the C++ one: the full material record, `MgfMaterialConverter`), and loses
its `io/mgf`, `io/context` and `io/mgfBuilder`.

Port deviations (decisions P1–P3 of the owner, §6):

- **TypeScript:** `MgfFileIncludeResolver` goes to VITRAL's `fs` package,
  beside `GzipPersistenceElement`; the rest of the reader stays in `base`,
  which has no file access.
- **Turbo C++:** five identifiers passed 31 characters
  (`DEFAULT_QUARTER_CIRCLE_DIVISIONS` and four error codes) and so did three
  header guards. The four error codes and the guards are shortened in the
  Turbo C++ port only, as with the material package
  (`PhongBidirScattDistFunc`):
  - `MGF_ERROR_CAN_NOT_OPEN_INPUT`;
  - `MGF_ERROR_ILLEGAL_ARGUMENT_VAL`;
  - `MGF_ERROR_UNMATCHED_CTX_CLOSE`;
  - `MGF_ERROR_WRONG_NUMBER_OF_ARGS`;
  - the guards `__MGF_TRANSFORM_ARRAY_DIM__`,
    `__MGF_VERTEX_FACE_ENTITY_SUPP__` and
    `__MGF_VITRAL_PRIM_TESSELLATOR__`.

  The quarter circle divisions of `MgfReaderConfiguration` are an
  exception (owner, 2026-12-16). They were split into lights and
  reflectors that day, and every port uses the short names, for 1:1
  parity: `DEFAULT_QUARTER_CIRCLE_DIVS`, `lightQuarterCircleDivs` and
  `reflectorQuarterCircleDivs`, with their getters and setters, also in
  RenderPark's `GeneralOptions`.

## 3. Gates

| Gate | What | When |
| --- | --- | --- |
| G-vitral | the port's VITRAL build passes without warnings (Java: compile; TypeScript: `tsc` and lint; Turbo C++: `compile.sh`) | every step |
| G-unit | the port's specification tests pass in VITRAL (42 at the start; 46 in every port since 2026-12-16) | every step |
| G-subset | the port's `vitralSubset.sh --check` reports identical files | after the RPK switch |
| G-trace | a trace program in the RPK port (P2) writes the same calls as `cpp/testsuite/MgfReaderTrace`, with doubles in C's `%a` format (Turbo C++: the same text, written from the bytes of the double); its output on the 37 scenes is byte-identical to the C++ baseline (`trace-d6` since the owner's D6; `trace-m5` before) | after the RPK switch |
| G-oracle | the port's `mgfOracle.sh --compare` against a baseline recorded before the switch; the differences are only those the owner approved in C++ (D8, D10, D11, D12, the `ies` warning) | after the RPK switch |
| G-images | the port's image corpus against the C++ golden images, at the owner's order. Since 2026-12-16 the ports have no golden images of their own, apart from 11 old TypeScript images (§4.4) | at the end of the port |

## 4. Steps

One port at a time: Java, then TypeScript, then Turbo C++ (its tests at
the end of the plan, as the alignment plan says).

| Step | Port | Work | Status |
| --- | --- | --- | --- |
| P-J1 | Java | VITRAL `java/base/.../io/geometry/mgf`: translate the 78 C++ files (40 classes); tests in `java/base/src/test/.../io/geometry/mgf`; G-vitral, G-unit | done 2026-12-09 (§4.1) |
| P-J2 | Java | RPK: record the oracle baseline; subset; `MgfRpkSceneBuilder` and the application on the new package; remove the three old packages; trace program; G-subset, G-trace, G-oracle; DGA (`renderparkJava`, `vitralJava`) | done 2026-12-09 (§4.1); G-images 2026-12-16 (§4.4) |
| P-T1 | TypeScript | as P-J1, with `MgfFileIncludeResolver` in `fs` (P1) | done 2026-12-09 (§4.2) |
| P-T2 | TypeScript | as P-J2 (`renderpark-typescript`, `vitralTypescript`) | done 2026-12-09 (§4.2); G-images open (§4.4) |
| P-C1 | Turbo C++ | as P-J1, with the short names (P3) | done 2026-12-16 (§4.3) |
| P-C2 | Turbo C++ | as P-J2 (`renderparkTurboC`, `vitralTurboC`) | done 2026-12-16 (§4.3) |
| P-D | all | documents: this plan, `mgfPlan.md` §8, the VITRAL roadmap §8, `vitralAlignmentPlan.md`, the DGA groups | done 2026-12-16 (§4.4) |

### 4.1 Java result (2026-12-09)

- **P-J1.** VITRAL Java `io/geometry/mgf`: the 40 classes of the C++
  package, in the same order, and `MgfReaderSpecificationTest` (42 tests,
  pass) with `MgfReaderTestSupport` in `java/base/src/test`. Java
  adaptations: C++ value types get a copy constructor and `assign`
  (`MgfColor`, `_MgfMaterialContext`, `_MgfVertexContext`); out parameters
  of the immutable `Vector3Dd` become results or one-element arrays;
  `strtod` and `strtol` become `_MgfTokenValidator.parseFloat` and
  `parseInt` (C prefix rules); `_MgfTessellationMath.formatFloat` is an
  exact C `%.12g` (identical to C on 200 000 doubles), since the tessellator
  writes the text the reader parses again; the Java `Logger` takes `null`
  (static methods) or `this`. `Matrix4x4d` gained `transformPoint` and
  `transformDirection`, as in C++.
- **P-J2.** `java/scripts/vitralSubset.txt` takes the package,
  `GzipPersistenceElement` and the new `Matrix4x4d` (closure by
  `vitralClosure.py`); `MgfRpkSceneBuilder` converts through its
  `MgfMaterialConverter`; the application passes an
  `MgfReaderConfiguration`; `io/mgf`, `io/context` and `io/mgfBuilder` (41
  files) are gone. New `java/testsuite/MgfReaderTrace` (module
  `:testsuite:MgfReaderTrace`, C's `%a` checked against glibc on 200 000
  doubles) and `java/scripts/mgfTrace.sh`; `mgfOracle.sh` reads
  `macbeth.mgf` as the C++ one does.
- **Gates.** G-vitral: VITRAL Java and RPK Java compile without warnings,
  class audit clean. G-unit: 42/42. G-subset: identical, except
  `io/image/ImagePersistence.java`, changed in VITRAL by 6f822e38c (PNG and
  JPEG decoders), not part of this step. G-trace: the 37 Java traces and
  exit statuses are byte-identical to the C++ `trace-m5` (35 MB, spheres
  and tori included, so no libm difference showed). G-oracle: against the
  Java baseline the differences are the ones approved in C++: the warnings
  on `cxy` outside the locus (D11, 7 scenes), the `ies` warning (`f08`),
  `f02` without its `fh` face (not an MGF entity, 12 m2 less), the
  `Logger` frame of `e07`, and two fixed failures (`e17` and `f09`, which
  threw in the old Java reader, `f09` on its CRLF line ends); with the Java `Logger`
  frames removed, the 37 logs and statuses are identical to the C++
  `oracle-m5`. DGA: `rpk` 0 backward, 0 orphans, 0 stale (reader in
  `12_vitral`, `33_io_mgf_rpk` renamed `35_io_mgf_rpk` as in C++, the three
  old groups deleted); `vitral` (Java) gets `36_io_mgf` like `vitralCpp`,
  no new backward edge (its other orphans and its one backward edge
  predate this step).

### 4.2 TypeScript result (2026-12-09)

- **P-T1.** VITRAL TypeScript `base/.../io/geometry/mgf`: the C++ package
  in 39 modules. `MgfFileIncludeResolver` is in the `fs` package, beside
  `GzipPersistenceElement` (P1). `MgfReaderSpecificationTest` (vitest, 42
  tests then) and `MgfReaderTestSupport` are in `base/src/test`.
- **P-T2.** RenderPark TypeScript gets a new workspace, `typescript/fs`
  (package `vitral-fs`). Its files come from `scripts/vitralFsSubset.txt`
  (9 files) and it has its own module declarations in `fs/node.d.ts`,
  since RenderPark TypeScript has no `@types/node`. `vitralSubset.sh` checks
  `base` and `fs`. `base/package.json` got `exports`, so `vitral/dist/X`
  and `@vitral/base/X` are the same module. `MgfRpkSceneBuilder` and the
  application use the new package, and `io/mgf`, `io/context` and
  `io/mgfBuilder` are gone. The trace workspace is
  `typescript/testsuite/MgfReaderTrace`, run by `typescript/scripts/mgfTrace.sh`.
- **Gates.**
  - G-vitral: `tsc` and lint are clean.
  - G-unit: all tests pass.
  - G-subset: identical.
  - G-trace: equal to the C++ `trace-d6` on 36 of the 37 scenes. In the
    hospital, 204 vertex normals differ by up to 4 ulp. The cause is that
    V8's `Math.cos` (fdlibm, like Java's `StrictMath`) rounds cos(55°) one
    ulp away from glibc's (`blokken2`, `-rz 55`). Porting fdlibm would not
    help, since it would need a correctly rounded `cos`. This is a
    difference of the math library, which §5 accepts. On 2026-12-16 the
    trace was compared again with the C++ trace of that day: the same 36
    scenes are identical, the same 204 hospital lines differ, the 37 exit
    statuses are identical, and so are the diagnostics once the `Logger`
    frames are removed.
  - G-oracle: equal to the C++ `oracle-d6` on the 37 scenes once the
    `Logger` frames are removed. The TypeScript `freeModel` lacked the
    "Freeing N geometries" line, which was added.
  - DGA: the `renderpark-typescript` catalog gets `fs/src/main`. The reader
    is in `12_vitral`, `11_java` and `03_node`, and the three old groups are
    deleted. `vitralTypescript` gets `36_io_mgf`.

### 4.3 Turbo C++ result (2026-12-16)

- **P-C1.** VITRAL Turbo C++ `base/.../io/geometry/mgf`: the 78 files of the
  C++ package (6 476 lines) under the port's rules:
  - no STL (the `java` layer);
  - `BOOLEAN`;
  - enumerations instead of `constexpr`;
  - identifiers of at most 31 characters (P3, §2);
  - one loop variable per function;
  - heap arrays instead of large stack arrays;
  - `long` where 16-bit `int` would overflow.

  `MgfReaderSpecificationTest` (46 tests) and `MgfReaderTestSupport` are in
  `base/src/test`. The package is registered in `base/CMakeLists.txt`,
  `base/Makefile`, `base/src/test/Makefile` and the DOS 8.3 name table
  `scripts/mappings_83.csv`. The reader's sources compile without warnings
  with the CMake flags and with the legacy makefiles. All 365 base tests
  pass.
- **P-C2.** RenderPark Turbo C++ takes the package and `GzipPersistenceElement`
  through `scripts/vitralSubset.txt`. It links the i386 zlib
  (`VITRAL_WITH_ZLIB`; `WITH_ZLIB` in the makefiles). `MgfRpkSceneBuilder`
  and the application (`SceneBuilder`, `RpkApplication`, `GeneralOptions`)
  use `MgfReaderConfiguration`, `MgfFileIncludeResolver` and
  `MgfReader::read`. The 69 files of the old `io/mgf`, `io/context` and
  `io/mgfBuilder` are gone. Turbo C++ has no `%a`, so the trace program
  `testsuite/MgfReaderTrace` writes the same text from the bytes of each
  double; `scripts/mgfTrace.sh` runs it. The DOS 8.3 tools of the port
  were rebuilt from VITRAL's:
  - `mappings.csv`: every directory 8.3, base rows equal to VITRAL's;
  - `map_to_83.py` and `map_from_83.py`;
  - the new checks `checkMappings83.py` and `validateDos83.py`.

  The DOS build itself is not part of this plan.
- **Gates.**
  - G-vitral: no warnings.
  - G-unit: 46/46.
  - G-subset: 596 identical files.
  - G-trace: the 37 traces and statuses are byte-identical to the C++
    ones.
  - G-oracle: equal to the C++ oracle, except where the line
    "Initialisations done." appears, which predates the plan. Against the
    old Turbo C++ reader, the only differences are the ones approved in
    C++: D6, D11, the `ies` warning, `f02` and `f09`.
  - DGA: in `renderparkTurboC` the reader is in `12_vitral` and zlib in
    `04_imagelibs`, and `30_io_mgf_builder`, `32_io_context` and
    `34_io_mgf` are deleted. `vitralTurboC` gets `36_io_mgf`, with the same
    78 nodes as `vitralCpp`.

### 4.4 Documents and image gates (2026-12-16)

- **P-D.** The following were updated to the state of the code:
  - this plan;
  - `mgfPlan.md` (status, M8 and §8);
  - `vitralAlignmentPlan.md`;
  - `turboc/README.md`;
  - the README's golden image paragraph;
  - VITRAL's `doc/renderingConvergenceRoadmap.md` §8.

  The DGA groups of the 8 projects have 0 orphans, 0 backward edges and 0
  stale nodes. The Java and TypeScript tests had lost the C++ test
  `MonochromeOption` (the converter's `--monochrome`). It is back in both,
  so the four ports run the same 46 tests.
- **Golden images of the ports.** Owner order, 2026-12-16: a port's golden
  image that is pixel-identical to the C++ one is removed, and the port
  compares with the C++ image.
  - Turbo C++: its outputs equal the C++ golden images (its own images of
    `03`, `04`, `06` and `07` were older, recorded before D6), so its 23
    images were removed. Its `testReviewResults.sh` and
    `runZVisibility.sh` read `../cpp/etc/goldenImagesForTests`.
  - Java: its 24 images (soda included) matched and were removed, and its
    scripts changed in the same way. `--capture-references` is gone, since
    golden images are captured only in C++.
  - TypeScript: 13 images matched and were removed. 11 differ and stay,
    untracked, in `typescript/etc/goldenImagesForTests`:
    - `03`, `04`, `06` and `07`, recorded before D6;
    - `21`, `22`, `23a` to `23d` and `24`, recorded before the tone
      mapping fixes.

    Its gate compares with the C++ image first and accepts one of these
    as a port reference only when the output equals it. Such an image is
    removed once the output equals the C++ one. The two old `.ppm` files
    left there are read by no script.
- **G-images.**
  - Turbo C++, serial runs: 22 of the 23 images are identical to the C++
    golden images. `12_floorBidirectionalPathTracing` is the same picture
    with other noise (RMSE 0.083, a desynchronized `Rand48` stream). A
    build of the old reader gives the identical image, so the difference
    predates this plan.
  - Java, `scripts/runAllParallel.sh --threads 72`, the 23 corpus
    images (soda is outside the corpus): all 23 match the C++ golden
    images. Scene 13, with parallel Random Walk, gives RMSE 0.0048 at 50%
    size, within its bound of 0.006; every other image has AE 0. The run
    took 13 min 43 s, with a peak of 15.9 GiB in one JVM, under a 48 GiB
    cgroup, and showed no memory pressure. The Java trace, compared again
    that day with the C++ trace, is byte-identical on the 37 scenes; the
    exit statuses are identical, and so are the diagnostics once the
    `Logger` frames are removed.
  - TypeScript: open. Its corpus does not run until its memory use is
    analyzed (owner, 2026-12-12).

## 5. Risks

- **Exact doubles.** The C++ reader runs with `-fno-fast-math
  -ffp-contract=off`. Java and TypeScript give the same doubles if the
  translation keeps the order of every operation; `Math.sqrt`, `sin` and
  `cos` must be the ones the other VITRAL ports already match with C++.
  G-trace finds any difference at its first call. The owner accepts
  differences that come only from the math library (Java `Math`
  versus glibc); in Java none showed (§4.1).
- **The xy locus table** (340 points) and the CIE tables are data: copy
  them, do not regenerate them.
- **Line reading.** The C++ `_MgfInput` reads bytes; TypeScript strings are
  UTF-16. The fixtures `f09` (CRLF) and the long-line tests cover it.

## 6. Decisions of the owner

| # | Question | Recommendation |
| --- | --- | --- |
| P1 | TypeScript: `MgfFileIncludeResolver` in `fs` | **Owner, 2026-12-09: yes** |
| P2 | A trace program in each RPK port, writing C's `%a` | **Owner, 2026-12-09: yes** (done in the four ports) |
| P3 | Turbo C++: shorten the five long identifiers in that port only | **Owner, 2026-12-09: yes, in Turbo C++ only** |
| P4 | D6 and D7 of `mgfPlan.md` (conversion defaults) | **Owner, 2026-12-09: one decision for the four ports**: D6 the color's efficacy by default, D7 keep (0.6/α)². Done in VITRAL's four ports; the RPK trace baseline is `trace-d6` |
