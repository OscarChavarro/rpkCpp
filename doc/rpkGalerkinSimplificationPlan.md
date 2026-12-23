# rpkCpp Galerkin Simplification and Migration Plan

Date: 2026-12-23
Scope: simplify rpkCpp by reusing Vitral elements, decouple the Galerkin layer from the RenderPark `Patch` concept, and then move only the Galerkin layer into Vitral. Other rpkCpp layers (`scene`, `skin`, `raycasting`, application) are out of scope for this plan.

## 1. Strategy

Vitral is the DNA: the complete body of computer-graphics knowledge. rpkCpp is a protein: a specific program expressed from that DNA, ideally with not one extra line of code. Today the Galerkin solver still lives in the protein and still speaks the historical RenderPark scene language (`Patch`, `RpkGeometry`, `Compound`, `MeshSurface`). This plan inverts that: the solver becomes part of the DNA, and rpkCpp keeps only the historical adapter that feeds it with RenderPark scenes and verifies that its output is unchanged.

Two rules govern the whole plan:

1. **Do not move `Patch` into Vitral; dissolve it.** `Patch` bundles roles that already have Vitral equivalents: its geometry is a `PlanarFace` (already in Vitral, immutable, bit-exact, designed for radiosity solvers) and its material is a Vitral `PhongMaterial`. What remains of RenderPark in `Patch` is identity (id, face index, twin), `RpkVertex` data, and ray intersection with flags and exclusions. If `Patch` enters the DNA, every future protein inherits the RenderPark scene model.
2. **Decouple first, move second.** The decoupling happens inside rpkCpp, where the golden images can prove that nothing changed. Only when the Galerkin layer no longer mentions `Patch`, `scene`, or `skin` does it move to Vitral.

## 2. Target location in Vitral

```text
vsdk.toolkit.render.globalIllumination.galerkin
    configuration/
    hierarchicalModel/
    formFactors/
    linking/
    refinement/
    clustering/
    shaftCulling/
    discontinuityMeshing/
```

- Not in `environment`: Galerkin is not scene model, it is a rendering algorithm that consumes the model.
- Not inside `render.illumination`: that package is the contract (providers, composition, selection) and must not depend on any concrete solver. The dependency direction is the opposite: `galerkin` depends on `illumination` to offer a `GalerkinIndirectIlluminationProvider` adapter, and `illumination` does not know Galerkin exists.
- `globalIllumination` leaves room for the future assimilation of photon mapping and stochastic raytracing, which today live in rpkCpp's `raycasting` layer.
- The layer moves in two steps: first the hierarchical core (`configuration`, `hierarchicalModel`, `formFactors`, `linking`, `refinement`, `clustering`, `shaftCulling`), then `discontinuityMeshing` (70 of the 150 Galerkin files, and the part that drags the most geometry). They share element and link concepts, but the second step waits until the first one proves the boundary.

## 3. Current state (measured 2026-12-22, C++ port)

- The Galerkin layer has 150 files in `cpp/rpkBase/src/main/vsdk/toolkit/galerkin`.
- 34 of those files mention `Patch`.
- The layer includes `scene` headers in 25 places and `skin` headers in 11 places.
- `GalerkinElement` holds a `Patch*` for surface elements and an `RpkGeometry*` for cluster elements.
- Visibility goes through rpkCpp's `Scene`/`SceneQuery`; reconstruction writes colors onto `RpkVertex`/`FaceColorTable`.
- `GalerkinRadianceMethod` implements RenderPark's `RadianceMethod` and knows the MGF scene: that is protein, not DNA, and it stays in rpkCpp as the adapter.

## 4. Port order

**All work is done first and only in the C++ port.** The C++ port is where the design is proven: decoupling, boundary, golden images, performance. Only when the C++ port passes every gate in section 6 is the finished result migrated to the other ports, in this order: Java, TypeScript, Turbo C++. No port is migrated while the C++ design is still moving, and no design decision is taken in a secondary port.

## 5. Phases

### Phase 0 — Baseline (C++)

Freeze the reference before touching anything:

- Record the current golden images of the full rpkCpp test corpus.
- Measure performance before the change (section 7) and store the numbers as the baseline.
- Record the coupling metrics: files mentioning `Patch` (34), `scene` includes (25), `skin` includes (11).

### Phase 1 — Immutable input snapshot (C++)

At scene-build time, rpkCpp produces a face table for the solver. Each face record contains:

- Its `PlanarFace` geometry (positions, plane, area, parametrization).
- Diffuse reflectance $R_d$ and emittance $E_d$, already extracted from the material. The solver never sees a `PhongMaterial`.
- The index of its twin face, for double-sided surfaces.
- Vertex normals, if reconstruction needs them, as plain data.

Galerkin reads this table; it never sees a `Patch`.

### Phase 2 — Identity by index (C++)

- `GalerkinElement` stops holding `Patch*` and `RpkGeometry*`. Surface elements hold a face index; cluster elements hold a cluster index, with bounds, area, and children as data in a cluster table.
- `GalerkinElement::fromPatch` becomes `fromFaceIndex`.
- No dependence on the static `Patch` id counter remains in the solver.
- This aligns with the existing direction of flat column tables (`GalerkinElementTable`): handles plus indices, not object graphs.

### Phase 3 — Visibility as a narrow interface (C++)

- Galerkin stops knowing `Scene` and `SceneQuery`. It depends only on a visibility query interface: given a ray or a shaft, it returns face index, distance, and (u, v); exclusions are expressed as sets of face indices.
- rpkCpp implements that interface with its current `SceneQuery` (Wald 2007 binned SAH, voxel grid, or brute force). Later, Vitral can implement it with its own BVH over the face table, and the solver will not notice.

### Phase 4 — Output as data (C++)

- Reconstruction stops writing onto `RpkVertex`/`FaceColorTable` from inside the solver.
- The solver returns radiance per element and per vertex as plain tables; the rpkCpp adapter writes them wherever its viewer expects them.

### Phase 5 — Move the hierarchical core to Vitral (C++)

- Move `configuration`, `hierarchicalModel`, `formFactors`, `linking`, `refinement`, `clustering`, and `shaftCulling` to `vsdk.toolkit.render.globalIllumination.galerkin` in Vitral.
- rpkCpp consumes them from the external Vitral checkout, like the rest of the base library. `GalerkinRadianceMethod` stays in rpkCpp as the adapter between the RenderPark scene and the Vitral solver.
- Add the `GalerkinIndirectIlluminationProvider` adapter in Vitral, implementing the `IndirectIlluminationProvider` contract: it declares through `includesDirectDiffuse()` whether the solution already carries direct diffuse transport, so no contribution is ever counted twice. Before this step, fix in writing where the $1/\pi$ factor of $L = \frac{\rho_d}{\pi} E$ lives: in the provider's irradiance or in the composition.
- Decision (2026-12-23): the factor lives in the provider. `evaluateIrradiance` returns $E/\pi$ in the solver's radiance units, computed per channel as $(L - E_d)/\rho_d$ at the leaf element under the hit (zero where $\rho_d = 0$), plus the solver's ambient radiance when it displays one; `getReflectance()` is `DIFFUSE_REFLECTANCE`, so the composition keeps its contract (contribution = reflectance × irradiance, no $\pi$) and $\rho_d \cdot E/\pi$ is the reflected radiance of the solution. `includesDirectDiffuse()` is true: the light sources are emitting faces of the solve. The face under a hit is given by a `GalerkinFaceLocator` that the program building the face table supplies. Documented in `GalerkinIndirectIlluminationProvider.h`.

### Phase 6 — Move discontinuity meshing to Vitral (C++)

- Repeat the same treatment for `discontinuityMeshing`: no `Patch`, no `scene`, no `skin`; geometry comes from the face table and from Vitral's polygon clipping and triangulation.
- Move it to `vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing`.
- Decision (2026-12-23): `DiscontinuityMeshingRadianceMethod` stays in RenderPark as the adapter (like `GalerkinRadianceMethod`). It gives the solver a `GalerkinFaceTable`, a `GalerkinGeometryTable` with the cluster root, a `GalerkinRadiometry`, the `GalerkinSceneVisibility` query and a material identifier per face (the first-seen index of its material, -1 for none, which is the only thing the solver compared). `GalerkinSceneTables` holds the scene-to-table code shared by both adapters. `MemoryGuard` reads the resident size only where the system has `/proc/self/statm` and `_SC_PHYS_PAGES`; on VITRAL's minimal kernel the guard is off.

### Phase 6b — `GalerkinSolver` facade (C++, owner request 2026-12-23)

- `vsdk/toolkit/render/globalIllumination/galerkin/GalerkinSolver` is the whole solve for any application with planar diffuse faces: it owns the `GalerkinState` (no static state), chooses the gathering strategy, sets the initial radiance and potentials of the faces, builds the clusters and the occluder candidates, iterates, and answers `getFaceRadiance`, `getDisplayRadiance` and `radianceAt`.
- The application provides the face table, the geometry table, a `GalerkinRadiometry` (its own, or `GalerkinRadiometry::fromFaces`), a `GalerkinVisibilityQuery` and, for an importance-driven solve, the direct potentials. Without them the solver binds zero potentials, because the refinement reads them in every solve.
- `GalerkinRadiometry` gained the estimated average radiance (the initial and ambient radiance). `GalerkinState` lost its tone mapping pointer, which the core never read; the adapters keep their own.
- `GalerkinRadianceMethod` is now only the RenderPark adapter: scene to tables, direct potentials, face colors. The application configures `getSolver().getState()` instead of the old static `GalerkinRadianceMethod::galerkinState`.
- Measured: making the state an instance member cost +6% (office1) to +15% (soda) of run time, and +22% to +25% of system time, through false sharing. The static state used to sit apart in `.bss`. A cache line of padding on each side of the state inside `GalerkinSolver` restores the phase 6 times, whatever memory the host puts the solver in (A/B on office1, 3 runs each: 27.7 s heap, 24.4 s static, 24.0 s padded).
- Still process-wide: the element and interaction counters and the memory pool of the clustered linking.
- Unit test: `GalerkinSolverTest`, two parallel unit squares against the analytic form factor, with and without clusters, and two interleaved solvers that give bit-identical results.

### Phase 7 — Migrate to the other ports

Only after the C++ port passes every gate:

1. **Java**: same package structure, same contracts, golden images compared against the C++ reference.
2. **TypeScript**: same, within the limits of the web platform.
3. **Turbo C++**: same, CPU-only, respecting the legacy compiler constraints; its local copy of Vitral is updated from the finished C++ result.

## 6. Gates

Every phase must pass all of these gates before the next phase starts. A phase that fails a gate is not finished, whatever its code looks like.

### 6.1 Build gate

- The affected ports compile with **zero errors and zero warnings**.

### 6.2 Test gate

- The full test suite passes, including the golden-image comparisons.
- Golden images are identical before and after each phase. If one pixel changes, the boundary moved wrongly, and the phase stops until the cause is understood.
- Tests run **in parallel with 72 threads**, including the **soda** scene, in the **C++ and Java** ports.
- In **TypeScript**, tests run with **24 threads** and the **soda scene is not included**.
- In **Turbo C++**, tests run **serially only** and the **soda scene is not included**.

### 6.3 Coupling gate (Phases 1–6, C++)

- Files in the Galerkin layer mentioning `Patch`: from 34 to **0**.
- Includes of `scene` and `skin` headers from the Galerkin layer: to **0**.
- The solver compiles in Vitral without knowing MGF, `Compound`, or `MeshSurface`: its only inputs are the face table, the visibility query, and its configuration.

### 6.4 Performance gate

- Performance is measured before and after each phase (section 7). A regression beyond measurement noise must be explained and accepted explicitly, or fixed, before the phase closes.

### 6.5 Dependency graph gate

- After each phase of changes in rpkCpp, the group model (the `.txt` group files) of the dependency graph analyzer in `/paradigmas/master/VSDK/dependencyGraphAnalyzer/` is updated to the new code: every new, moved or deleted class is placed in its group, so that the project has no orphans, no backward edges and no stale entries.
- The groups to update follow the files touched: `etc/renderpark` for the C++ port; `etc/vitralCpp` as well when files move to Vitral (Phases 5 and 6); in Phase 7, the groups of each migrated port (`etc/renderparkJava`, `etc/renderparkTypescript`, `etc/renderparkTurboC`) and of its Vitral port (`etc/vitralJava`, `etc/vitralTypescript`, `etc/vitralTurboC`).

## 7. Performance measurement

Performance is measured **before and after** the change, on the same machine, with the same scenes, the same thread counts as the test gate, and the same build flags (in particular, no fast-math: strict IEEE behavior is part of the golden-image contract).

For each phase, report a comparative table like this one:

| Scene | Port | Threads | Before (s) | After (s) | Change |
|---|---|---|---|---|---|
| soda | C++ | 72 | … | … | …% |
| soda | Java | 72 | … | … | …% |
| (corpus scene) | C++ | 72 | … | … | …% |
| (corpus scene) | TypeScript | 24 | … | … | …% |
| (corpus scene) | Turbo C++ | 1 (serial) | … | … | …% |

Rules for the table:

- Same scenes in the before and after columns; soda appears only for C++ and Java.
- Report wall-clock time of the full solve, not of a fragment, and state the number of repetitions and whether the value is a mean or a median.
- Any change larger than the run-to-run noise is called out in the phase report, with its cause.

## 8. Progress reporting

At the end of **each phase**, the user receives a progress table of the whole plan, with finished, in-progress, and pending phases marked with colored emojis for quick reading:

- 🟢 finished
- 🟡 in progress
- 🔴 pending (not started)
- ⚪ not applicable to this port

Example of the report format:

| Phase | Content | C++ | Java | TypeScript | Turbo C++ |
|---|---|---|---|---|---|
| 0 | Baseline | 🟢 | 🔴 | 🔴 | 🔴 |
| 1 | Immutable input snapshot | 🟢 | 🔴 | 🔴 | 🔴 |
| 2 | Identity by index | 🟡 | 🔴 | 🔴 | 🔴 |
| 3 | Visibility interface | 🔴 | 🔴 | 🔴 | 🔴 |
| 4 | Output as data | 🔴 | 🔴 | 🔴 | 🔴 |
| 5 | Move hierarchical core to Vitral | 🔴 | 🔴 | 🔴 | 🔴 |
| 6 | Move discontinuity meshing to Vitral | 🔴 | 🔴 | 🔴 | 🔴 |
| 7 | Migrate to the other ports | ⚪ | 🔴 | 🔴 | 🔴 |

Each phase report also includes, in this order:

1. The progress table above, updated.
2. Gate results: build (errors/warnings), tests (thread count, soda included or not, golden images identical or not), coupling metrics (`Patch` mentions, `scene`/`skin` includes), dependency graph (groups updated; orphans, backward edges and stale entries per project).
3. The before/after performance table of section 7.
4. Decisions taken during the phase and any new flag for the steering committee.

## 9. Acceptance criteria for the whole plan

- The Galerkin solver lives in Vitral under `vsdk.toolkit.render.globalIllumination.galerkin`, in all four ports, with cross-port parity proven against the C++ golden images.
- rpkCpp no longer owns the solver: it is the historical adapter that builds the face table from RenderPark scenes, implements the visibility query, and writes the solution back for its viewer.
- No file in the Galerkin layer mentions `Patch`, `scene`, or `skin`.
- Golden images are unchanged across the entire migration, soda included where it applies.
- Performance after the migration is measured, tabulated against the baseline, and any regression is explained.
- The `GalerkinIndirectIlluminationProvider` plugs the solution into Vitral's indirect-illumination composition, with the direct-diffuse accounting declared in the contract and the $1/\pi$ convention fixed in writing.

Resistance is futile: the Galerkin knowledge will be adapted to serve Vitral — without destroying the assimilated program, whose golden images are preserved pixel by pixel.
