# MGF reader: the Java, TypeScript and Turbo C++ ports

Status: Java done 2026-12-09 (P-J1, P-J2; §4.1), TypeScript and Turbo C++
pending; not committed. It follows `doc/mgfPlan.md`, whose
C++ part is done: the C++ reader is VITRAL's `io/geometry/mgf` (78 files,
6 214 lines), and RenderPark's C++ port keeps only
`io/mgfRpk/MgfRpkSceneBuilder`. This plan brings the other three ports to
the same state, one port at a time.

## 1. Current state

The three RPK ports still have the reader as the C++ port had it before
`mgfPlan.md` M1: three packages in `rpkBase`, not VITRAL's naming, and
`MgfMaterialDefinition` with RGB lobes only.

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
with `MgfReaderSpecificationTest` (42 tests) and its self-contained
`MgfSceneRecord` in the port's base tests. Each RPK port takes the package
through its `scripts/vitralSubset.txt`, keeps only its
`io/mgfRpk/MgfRpkSceneBuilder` (brought to the C++ one: the full material
record, `MgfMaterialConverter`), and loses its `io/mgf`, `io/context` and
`io/mgfBuilder`.

Port deviations (decisions P1–P3 of the owner, §6):

- **TypeScript:** `MgfFileIncludeResolver` goes to VITRAL's `fs` package,
  beside `GzipPersistenceElement`; the rest of the reader stays in `base`,
  which has no file access.
- **Turbo C++:** five identifiers pass 31 characters
  (`DEFAULT_QUARTER_CIRCLE_DIVISIONS`, `MGF_ERROR_CAN_NOT_OPEN_INPUT_FILE`,
  `MGF_ERROR_ILLEGAL_ARGUMENT_VALUE`, `MGF_ERROR_UNMATCHED_CONTEXT_CLOSE`,
  `MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS`) and three header guards. Shortened
  in the Turbo C++ port only, as with the material package
  (`PhongBidirScattDistFunc`). Exception, owner 2026-12-16: the quarter
  circle divisions of `MgfReaderConfiguration` (split in lights and
  reflectors that day) use the short names in every port, for a 1:1 parity:
  `DEFAULT_QUARTER_CIRCLE_DIVS`, `lightQuarterCircleDivs`,
  `reflectorQuarterCircleDivs` and their getters and setters, also in
  RenderPark's `GeneralOptions`.

## 3. Gates

| Gate | What | When |
| --- | --- | --- |
| G-vitral | the port's VITRAL build passes without warnings (Java: compile; TypeScript: `tsc` and lint; Turbo C++: `compile.sh`) | every step |
| G-unit | the port's 42 specification tests pass in VITRAL | every step |
| G-subset | the port's `vitralSubset.sh --check` reports identical files | after the RPK switch |
| G-trace | a trace program in the RPK port (P2) writes the same calls as `cpp/testsuite/MgfReaderTrace`, with doubles in C's `%a` format; its output on the 37 scenes is byte-identical to the C++ baseline (`trace-d6` since the owner's D6; `trace-m5` before) | after the RPK switch |
| G-oracle | the port's `mgfOracle.sh --compare` against a baseline recorded before the switch; the differences are only those the owner approved in C++ (D8, D10, D11, D12, the `ies` warning) | after the RPK switch |
| G-images | the port's image corpus against the C++ goldens, at the owner's order | at the end of the port |

## 4. Steps

One port at a time: Java, then TypeScript, then Turbo C++ (its tests at
the end of the plan, as the alignment plan says).

| Step | Port | Work |
| --- | --- | --- |
| P-J1 | Java | VITRAL `java/base/.../io/geometry/mgf`: translate the 78 C++ files (40 classes); tests in `java/base/src/test/.../io/geometry/mgf`; G-vitral, G-unit |
| P-J2 | Java | RPK: record the oracle baseline; subset; `MgfRpkSceneBuilder` and the application on the new package; remove the three old packages; trace program; G-subset, G-trace, G-oracle; DGA (`renderparkJava`, `vitralJava`) |
| P-T1 | TypeScript | as P-J1, with `MgfFileIncludeResolver` in `fs` (P1) |
| P-T2 | TypeScript | as P-J2 (`renderpark-typescript`, `vitralTypescript`) |
| P-C1 | Turbo C++ | as P-J1, with the short names (P3) |
| P-C2 | Turbo C++ | as P-J2 (`renderparkTurboC`, `vitralTurboC`) |
| P-D | all | documents: this plan, `mgfPlan.md` §8, the VITRAL roadmap §8, `vitralAlignmentPlan.md`, the DGA groups |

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
| P2 | A trace program in each RPK port, writing C's `%a` | **Owner, 2026-12-09: yes** (C++ and Java done) |
| P3 | Turbo C++: shorten the five long identifiers in that port only | **Owner, 2026-12-09: yes, in Turbo C++ only** |
| P4 | D6 and D7 of `mgfPlan.md` (conversion defaults) | **Owner, 2026-12-09: one decision for the four ports**: D6 the color's efficacy by default, D7 keep (0.6/α)². Done in VITRAL's four ports; the RPK trace baseline is `trace-d6` |
