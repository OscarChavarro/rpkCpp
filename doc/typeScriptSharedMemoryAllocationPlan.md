# TypeScript shared memory allocation plan

Status (2026-11-29, 20:15): main steps 0 to 9 and the preparation phases P1 to
P6 are done and committed in VITRAL (5d54a48b to 48fcce31, 12cd4d58 to
8d6d191f); the RenderPark subsets were refreshed after those commits. Main
steps 10 to 12 (RenderPark) are in progress; see the summary table in
"Progress" at the end.

This plan covers how VITRAL TypeScript (`~/VITRAL/vitral/typescript`) and its
applications (the RenderPark TypeScript port in `rpkCpp/typescript`,
`RaytracingOfflineExample` and `SceneEditorApplication`) can run on several
threads with **one copy of the data**, as the C++ pthreads and Java threads
do, instead of one copy per worker. `doc/vitralAlignmentPlan.md` stays the
governing plan; this one adds the TypeScript platform work under its ground
rules.

Order of work: the preparation phases P1 to P6 (section 5) change VITRAL's
Java and C++ ports first, because the concurrency hazards of section 4 are a
design problem of the whole toolkit, not of TypeScript. The main steps 0 to
12 (section 7) then do the TypeScript and application work. Step 0 (baseline)
and step 1 (send the scene once) do not depend on the preparation and can
run at any time.

## 1. The problem

A Node `worker_thread` or a browser Web Worker is an OS thread of the same
process, but it runs its own V8 isolate with its own heap. JavaScript objects
can not be shared between isolates. The only memory two workers can both read
and write is a `SharedArrayBuffer` (SAB), or a shared `WebAssembly.Memory`,
accessed through typed arrays, with `Atomics` for synchronization.

Today every parallel program of VITRAL TS works around that by giving each
worker its own copy of the data:

| Program | How a worker gets its data | Cost |
| --- | --- | --- |
| `RaytracingOfflineExample` (`RaytracerTileWorker.ts`) | Re-reads the scene file (`ReaderMitScene`) and rebuilds the snapshot; builds the mesh acceleration structures again on its first band, although the main thread already built them (`SimpleRaytracer.prepareAccelerationStructures`) | N parses, N BVH builds, N scenes in RAM |
| `SceneEditorApplication` (`web-scene-raytracing-backend.ts`, `scene-raytracer-tile.worker.ts`) | `encodeSimpleSceneSnapshot` (an `ObjectGraphTransfer`) on the main thread, `decodeSimpleSceneSnapshot` in each worker once per frame | The encoded graph is a field of **every band request** (`ParallelRaytracer.drainTiles`), so it is structured-cloned `8 x N` times per frame, then decoded N times |
| `ShadersExample` (`raytracer-tile.worker.ts`) | Small descriptor; heavy textures rebuilt once per resource generation | N copies of the textures |
| RenderPark parallel Jacobi and Random Walk final tracing (`RefinementReplicas.ts`) | Every worker is a full replica: it runs the whole program with the same command line and keeps its Galerkin state in lockstep by replaying the records of every worker in serial order | RSS = live data x threads (corridor 1.3 GB, classroom 1.9 GB, soda 5.8 GB -> 169 GB at 24 threads); per-replica GC; `vm.max_map_count` had to be raised |

In all four cases the result also travels by copy: the raytracer worker
renders into a private full-size image, slices its band and returns it, and
the owner splices it (`ParallelRaytracer.spliceBand`).

The owner's rule (2026-11-28): in-memory data structures must live in shared
memory, one copy for all workers, as with pthreads.

## 2. What VITRAL TS already has

- `java/concurrent/WorkerProtocol.ts`: a request/response/notice protocol with
  cancellation, and `BrowserWorkerExecutor` (base) and `NodeWorkerExecutor` /
  `installNodeWorkerRuntime` (fs). One request at a time per worker; only
  structured-clone values cross.
- `java/concurrent/ObjectGraphTransfer.ts`: encodes a graph of objects of an
  agreed list of classes (by index, since bundlers rename classes), keeping
  identity and cycles, leaving `transient` fields out, and rebuilds it with
  `Object.create(prototype)`. Typed arrays are carried as `{ t: view }`, that
  is, by the structured clone. **A view over a SAB is shared, not copied, by
  the structured clone**, so this class already becomes a "thin graph, shared
  bulk" transfer once the bulk arrays live in SABs (step 5).
- `render/raytracing/SimpleSceneSnapshotTransfer.ts`: the list of the 70+
  classes a scene can hold, and the transient fields (`entityListeners`,
  `rayIntersector`).
- `common/memoryManagement/MemoryPool.ts`: a LIFO pool of objects
  (`init/allocate/free/clear/expand`), counterpart of C++ `MemoryPool<T>`
  (block allocator of `T`) and Java's `MemoryPool`. It has no notion of shared
  memory.
- `common/Entity.ts`: base of the model, with `getSizeInBytes()` (returns 0 by
  default) and the size constants `DOUBLE_SIZE_IN_BYTES`, `VECTOR3D_SIZE_IN_BYTES`...,
  and two lazily created per-instance fields that are not model data
  (`controlSpecifications`, `entityListeners`).
- No SAB or `Atomics` use in `base/` or `fs/`. RenderPark's
  `RefinementReplicas` has its own SAB lock, condition, barrier and growable
  buffers (`maxByteLength`, `grow`), which are generic and belong in VITRAL.

### Data shapes found in VITRAL TS

| Shape | Examples | Fit for SAB |
| --- | --- | --- |
| Bulk numeric data already in typed arrays | `TriangleMesh` (`vertexPositions`, `vertexNormals`, `vertexUvs`, `triangleIndexes`, `triangleNormals`: `Float64Array`/`Int32Array`), `RGBImageUncompressed.data` (`Uint8Array`), `ZBuffer.depth` (`Float32Array`), `BinnedSahHierarchy` packed arrays (`packedBounds`, `packedLinks`, `packedOrder`, the flat layout of `doc/flatBinaryTreeContract.md`), `GridSpatialIndex.gridBoxArray` | Direct: only where the buffer is allocated changes |
| Bulk numeric data in `ArrayList<number>` or `number[][]` | `GridSpatialIndex` (`cellStart`, `cellItems`, `groupMembers`...), `BinnedSahTriangleHierarchy.leafVertices`, `TriangleMesh.incidentTrianglesPerVertexArray`, `textureRanges`, `materialRanges` | Needs a typed array once built (freeze step) |
| Small immutable values | `Vector3Dd`, `ColorRgb`, `Quaterniond`, `Matrix4x4d` (`number[][]`) | Not as individual SAB records: inline their scalars in the table of the owner |
| Few, heterogeneous objects | `SimpleSceneSnapshot`, `SimpleBody`, `AffinePlacement`, materials, lights, backgrounds, `CameraSnapshot` | Keep as per-worker JS objects (cloned), sharing their bulk arrays |
| Large pointer graphs | `PolyhedralBoundedSolid` half-edge nodes, `Vertex`/`Triangle` objects, `BinnedSahHierarchyNode` during the build, CSG trees, algebraic expression trees | Struct-of-arrays tables with integer references (step 9), only where size matters |
| Query state written into shared objects | `TriangleMesh.intersectionTriangleIndex`, `TriangleMeshGroup.intersectionInformation`, `BinnedSahHierarchy.nodeStacks/distanceStacks/traversalDepth`, lazy `calculateNormals` inside queries, `RaytraceStatistics` counters | Not a memory problem: a concurrency design problem shared by every port (section 4), solved in Java and C++ first (section 5) |

The last row is not specific to TypeScript, nor to shared memory: section 4
shows that the same fields are a hazard, or a cost, in the Java and C++ ports
today, where threads already share one heap. TypeScript hides it only because
each worker has its own copy of every object.

### RenderPark TS data shapes

The scene input (`Patch`, `Vertex`, `PlanarFace`, materials) and the Galerkin
state (`Element`, `GalerkinElement`, `Interaction`) are pointer graphs with
public fields (`parent`, `regularSubElements`, `interactions: unknown[]`,
`K: number[]`, `radiance: ColorRgbMutable[]`...). The Galerkin state grows
during each iteration (subdivision creates elements, refinement creates and
deletes links). `doc/gpuPlanResidentSolver.md` already specifies a flat
layout for exactly this state (elements and links as parallel arrays indexed
by number, bump-counter allocation, counting sort by receiver), and its step
2 is "element and link arrays as a CPU data structure first". That layout is
the one this plan puts in SABs: one layout for C++, the TypeScript workers and
the GPU.

## 3. Constraints and decisions

1. **No shared JavaScript objects.** The TC39 "shared structs" proposal is not
   available in production engines. "An `Entity` in shared memory" therefore
   means: the **data** of the entity lives in SAB-backed columns, and each
   worker has a lightweight **handle** object (prototype + table + row
   index) that reads and writes it. An allocator for `Entity` subclasses
   allocates records (rows), not objects.
2. **Do not convert every `Entity`.** Only the data that dominates memory
   moves: bulk arrays first (steps 3 to 8, most of the gain for the
   raytracers), pointer graphs later and only where their size matters
   (steps 9 to 12). Scene-level objects stay ordinary objects, cloned per
   worker; they are a few kilobytes.
3. **Hot loops read columns, not handles.** Following
   `java-port-allocation-churn` lessons, kernels (ray traversal, form
   factors, gathering) index the typed arrays directly, as
   `BinnedSahHierarchy` already does with its packed arrays. Handles serve the
   API and the cold paths, and are cached or reused, never allocated per
   access.
4. **Determinism.** Parallel results must match the serial ones (AE = 0 on the
   golden images, as today). Allocation of new rows during a parallel phase
   must not depend on thread timing: either per-worker staging followed by a
   commit in serial order (what `RefinementRecord` does now), or a
   deterministic prefix sum. A plain shared bump counter is allowed only where
   the order of rows is not observable.
5. **Phase discipline instead of fine-grained locking.** Shared data is
   either read-only during a phase or written by a single owner per cell;
   phases are separated by barriers. This avoids relying on the tear-freedom
   of non-atomic `Float64Array` accesses and matches the C++ design (ground
   rule 3: shared query inputs stay read-only during a solve).
6. **Explicit lifetime.** A SAB region is not garbage collected by element.
   Regions are owned by a scene version (raytracer) or a solve (Galerkin) and
   released as a whole. `MemoryPool`-style `clear()` resets them.
7. **Growable SABs with reserved maximum.** As `RefinementReplicas` does:
   `new SharedArrayBuffer(initial, { maxByteLength })`, length-tracking views
   (`new Float64Array(buffer)` without a length), re-created by a reader when
   `buffer.byteLength` changed. Growth is done by the single writer of a phase.
   The reservation is virtual address space (one mapping per buffer, which
   also avoids the `vm.max_map_count` problem of many V8 heaps).
8. **One port at a time, cross-port API.** The allocator interface, the
   tables and the workspaces exist in Java 17 and C++ with the same names,
   backed by the ordinary heap (ground rule 6 of the governing plan); the
   workspaces and the allocator interface are introduced there first, by the
   preparation phases.
   Only the SAB backing is TypeScript specific. Changes of data layout in the
   RenderPark solver are cross-port changes and follow the C++-first rule.
9. **Fallback always available.** Where SABs are unavailable (a browser page
   that is not `crossOriginIsolated`), the same code runs with a heap
   allocator and the current copy-based transfer. The program is slower and
   bigger, but correct.

### Platform facts to respect

- Browser SABs require cross-origin isolation:
  `Cross-Origin-Opener-Policy: same-origin` and
  `Cross-Origin-Embedder-Policy: require-corp` (or `credentialless`). The
  testsuite's `run.sh` and `angular.json` do not set them today, so
  `SharedArrayBuffer` is undefined in the scene editor.
- `Atomics.wait` blocks and is forbidden on the browser main thread; the owner
  must use `Atomics.waitAsync` or messages there. Node allows it everywhere
  (RenderPark's main thread is a replica that waits).
- Growable SAB support must be checked for each target browser; the fallback
  is a fixed-size region sized after the build phase.
- `TextDecoder.decode` rejects SAB-backed views in browsers: strings in shared
  string tables must be copied to a heap buffer before decoding (names are not
  hot data).

## 4. The concurrency contract of VITRAL (all ports)

### The root cause

The `Geometry` query contract that VITRAL inherited from its original Java
design is a stateful two-phase query: `doIntersectionFirstHit` finds the hit
and leaves "the last hit" inside the geometry object; `doExtraInformation` and
`doIntersectionInformation` read it back later. A traversal also keeps its
working storage (stacks) where it is convenient for the implementation, and
some data is completed lazily by the first query that needs it. This is
correct when one thread owns the scene. When several threads trace one shared
scene, the scene must be a read-only input, and the result of "the last
query" can not belong to an object that every thread queries at the same
time. That is a property of the program structure, independent of the
language and of how memory is managed. Each port has patched the symptoms in
its own way, with three different meanings for the same API:

| Hazard | Java | C++ | TypeScript |
| --- | --- | --- | --- |
| `TriangleMesh` last-hit index (`TriangleMeshIntersectionIndex`) | `ThreadLocal<Integer>`: per thread, at the cost of a thread-local lookup and a boxed value on every ray | `java::AtomicLong` shared by all threads: no data race, but last writer wins, so `doIntersectionInformation()` may return the triangle of another thread's ray | Plain field |
| `TriangleMeshGroup` last hit (mesh, triangle) | `ThreadLocal<int[]>` | Plain `int` members written by every ray of every thread (`setIntersectionIndexes`): a data race, undefined behaviour in the C++11 memory model, under `ParallelRaytracer` today | Plain `number[]` |
| `BinnedSahHierarchy` traversal stacks | `new int[64]` and `new double[64]` per traversal: correct, but an allocation per ray (the churn of `java-port-allocation-churn`) | Arrays on the C stack: correct and free | Cached in the instance with a `traversalDepth` level counter: correct for nesting in one thread, wrong as soon as two threads use one instance |
| `GridTriangleHierarchy` query state | Visitor object created per query (allocation per ray) | Per-query workspace on the stack | Visitor object created per query (allocation per ray); not a sharing hazard |
| Lazy completion inside a query | — | `doIntersectionInternal` still runs `calculateNormals()` when the normals are missing (a resize of a shared array from a tracing thread), though `prepareAccelerationStructure` normally did it before | Same guard as C++ |
| `TriangleMeshGroup.doExtraInformation` | Re-runs the whole first-hit query to recover what the first call knew | Same | Same |
| `RaytraceStatistics` (global counters) | `LongAdder` statics: correct, shared | `AtomicLong` globals: correct, contended | Module statics per isolate: every worker counts in its own copy and the counts are lost |

Only the C++ traversal stacks follow the design the parallel RenderPark
solver already uses (caller-owned workspaces, ground rule 3 of
`doc/vitralAlignmentPlan.md`). The others are a race (C++ group), a wrong
answer under concurrency (C++ mesh index), a per-ray cost (Java), or a
hazard that appears the moment data is shared (TypeScript). RenderPark is
exposed too: its scene queries (`SceneQuery`, `SceneFaceRayTest`) run over
VITRAL's `BinnedSahHierarchy`, `BinnedSahSpatialIndex` and `GridSpatialIndex`,
and its `vitralSubset.txt` takes `RaytraceStatistics`.

### The contract

The preparation phases make every port follow one contract, the same one
the GPU traversal (`doc/flatBinaryTreeContract.md`) and the RenderPark
workspaces already follow:

1. **Shared input is immutable during a parallel phase.** Geometries,
   indices, materials and snapshots are completed by builders
   (`prepareAccelerationStructures`, normals, packing) before the threads
   start, and are only read afterwards. Queries are `const` in C++.
2. **A query result belongs to the query.** Everything a later call needs
   (mesh index, triangle index, barycentric coordinates) travels in the
   caller's `RayHit`, never in the geometry.
3. **Query scratch belongs to the caller.** Traversal stacks and reusable
   visitors live in a per-thread workspace created by the renderer thread and
   passed down; convenience overloads without a workspace create a temporary
   one, for cold callers only.
4. **No lazy completion inside queries.** A query on an unprepared object
   either uses a const fallback (brute force) or reports the misuse; it never
   writes the shared object.
5. **No global mutable state in queries.** Statistics are counted in the
   workspace and merged by the owner at the join, in a fixed order.

With this contract, a TypeScript worker that reads a shared scene needs
nothing new: its workspace is an ordinary per-worker object, and the shared
data is read-only. Step 4 of the main plan, which was the riskiest one,
becomes a 1:1 port of the preparation phases.

## 5. Preparation phases in VITRAL Java and C++

These phases change VITRAL's Java and C++ ports before any shared memory
work. They follow the VITRAL rules: change VITRAL first, keep the ports 1:1
(Turbo C++ follows C++ with the same design; TypeScript follows in main step
4), run `./scripts/compile.sh` in VITRAL, then refresh and check the
RenderPark subsets (`scripts/vitralSubset.sh --refresh` / `--check`) and pass
the RenderPark golden gate, since the subset includes these files. Every
phase must leave images bit-identical (the C++ `-fno-fast-math
-ffp-contract=off` rule makes that a fair test) and report the timing of the
raytracing examples and of the corridor.

### Phase P1. Hit identity travels in `RayHit`

- `RayHit` gets the identification of the hit primitive: mesh index (for
  groups), triangle index, and the barycentric coordinates the interpolation
  already computes. C++ `TriangleMesh::doIntersectionInternal` already returns
  `outTriangleIndex` internally; that becomes the public path.
- `doExtraInformation(ray, t, hit)` reads the indices from the `RayHit` given
  by the first-hit call instead of from the geometry. `TriangleMeshGroup`
  stops re-running the first-hit query (a speed-up in every port).
- Remove `TriangleMeshIntersectionIndex`, the `intersectionTriangleIndex`
  members of `TriangleMesh` and `TriangleMeshGroup`, and
  `setIntersectionIndexes`. `doIntersectionInformation()` is used only by the
  acceleration tests (`TriangleAccelerationTest.java`,
  `triangle_acceleration_tests.cpp`, `TriangleAcceleration.spec.ts`); the tests
  switch to the `RayHit` fields and the method goes.
- Gate: acceleration tests (linear against accelerated, same triangle), all
  raytracing example images bit-identical.

### Phase P2. Caller-owned traversal workspaces

- `BinnedSahTraversalWorkspace`: node and distance stacks of `STACK_SIZE`,
  one pair per nesting level (top level over instances or meshes, bottom
  level over triangles), plus the reusable leaf visitors of
  `BinnedSahTriangleHierarchy`, `TriangleMeshGroup` and
  `BinnedSahInstanceHierarchy`.
- `GridTraversalWorkspace` for `GridTriangleHierarchy` / `GridSpatialIndex`,
  holding the reusable `GridTriangleRayTest` (reset per query instead of
  allocated).
- `RayQueryWorkspace` aggregates them, plus the statistics counters of P4.
  The `Geometry` query methods gain an overload with the workspace
  (`doIntersectionFirstHit(ray, hit, workspace)`); the current signatures
  remain and create a temporary workspace, for cold callers.
- `SimpleRaytracer` owns one workspace per thread (Java and C++
  `ParallelRaytracer` tile workers each create one), and passes it down.
- Java: the per-ray `new int[64]`, `new double[64]` and visitor allocations
  disappear (expected speed-up, to be measured). C++: the stacks move from
  the C stack to the workspace with the same cost; the reason is one design
  in every port.
- Gate: images bit-identical; Java and C++ timing reported; RenderPark scene
  queries switched to the workspace overloads with the golden gate.

### Phase P3. Const queries and no lazy completion

- Move every lazy completion out of the query paths (`calculateNormals` in
  `TriangleMesh::doIntersectionInternal` and its Java counterpart, any lazy
  pack or build found by the audit) into the builders, and give the prepared
  objects an `isPrepared()` query. An unprepared object answers through the
  const brute-force path.
- In C++, mark `doIntersectionFirstHit`, `doExtraInformation` and the
  traversal methods `const` across the `Geometry` hierarchy. The compiler then
  proves that no query writes a shared object: it is the checker of P1 to P3
  for all ports, since the ports are 1:1. Java and TypeScript get the
  equivalent guarantee from the tests of P6.
- Audit, with the compiler's help, the other geometries of the snapshot
  (`Sphere`, `Box`, `Cone`, `Torus`, `QuadricSurface`, `BlobSolid`,
  `HeightFieldSolid`, `VoxelVolume`, `SubdividedBezierPatch`,
  `PolyhedralBoundedSolid`, CSG) for the same pattern, and fix each one the
  same way.

### Phase P4. Statistics without shared counters

- `RaytraceStatistics` keeps its static API for serial callers, but the
  counting moves to the counters of `RayQueryWorkspace`; `ParallelRaytracer`
  merges the workspaces of its threads at the join, in thread order.
- This removes the contention of the C++ atomics and the Java adders, and
  defines how TypeScript workers report their counts (each one returns its
  counters with its last band, or writes them to a shared counter array).

### Phase P5. Immutable prepared snapshot and flat storage

- Document and enforce that a `SimpleSceneSnapshot` is frozen once its
  acceleration structures are prepared: `ParallelRaytracer` (Java, C++)
  prepares, or checks that the snapshot is prepared, before starting threads,
  as C++ already does in `RaytracerSimple`.
- Make the flat layout of `doc/flatBinaryTreeContract.md` the canonical
  storage of `BinnedSahHierarchy` in Java and C++ (`int[]`/`double[]` arrays,
  not `ArrayList<BinnedSahHierarchyNode>` and `ArrayList<Integer>`), as
  TypeScript's packed copy already is; then TypeScript drops its duplicate
  node list. Freeze the incrementally built `ArrayList<Double>` /
  `ArrayList<Integer>` of `GridSpatialIndex` and `GridTriangleHierarchy` into
  primitive arrays at the end of the build (Java loses boxing in the hot
  loop).
- Add the `ArrayAllocator` interface with its heap implementation in Java and
  C++, and route the bulk arrays of `TriangleMesh`, images, `ZBuffer` and
  the hierarchies through it. In TypeScript, main step 3 then only adds the
  shared implementation.

### Phase P6. Concurrency gates in every port

- A stress test per port: one prepared snapshot traced by 1, 2 and N threads,
  images compared with the serial one (AE = 0), with several scenes of
  `RaytracingOfflineExample` (meshes, groups, BVH and grid acceleration).
- C++: run the raytracing tests and a parallel RenderPark run under
  ThreadSanitizer (`-fsanitize=thread`, in a separate build directory, keeping
  the IEEE flags). Before P1 it should report the `TriangleMeshGroup` race;
  after P1 to P4 it must report nothing.
- Java: the stress test with many more threads than cores to shake out
  interleavings.

### What the preparation phases remove from the main steps

- Main step 4 (scratch audit) becomes the TypeScript port of P1 to P4: the
  audit was done in Java and C++, and C++ `const` proved it.
- Main step 3 only adds the shared implementation of an interface that
  already exists and is already used everywhere (P5).
- Main steps 6 and 7 no longer need per-worker preparation of the scene: the
  snapshot arrives prepared and frozen (P5), and statistics have a merge
  rule (P4).
- Main step 9 builds on flat hierarchies that already exist in all ports.
- RenderPark main steps 10 and 11 read VITRAL scene queries that are already
  const with caller workspaces (P2, P3).

## 6. Target architecture in VITRAL

```
java/concurrent/               (base, platform neutral; next to WorkerProtocol)
  SharedMemorySupport           isAvailable(), isCrossOriginIsolated()
  SharedLock, SharedCondition   lock/condition over an Int32Array word (from RefinementReplicas)
  SharedBarrier                 generation barrier with a last-arriver action (from RefinementReplicas)
  SharedCounter                 Atomics add/load; work distribution (next tile, next item)

vsdk/toolkit/common/memoryManagement/
  ArrayAllocator                allocateFloat64/Float32/Int32/Uint8/Uint32(n): typed arrays
  HeapArrayAllocator            default: new Float64Array(n)...  (Java/C++ counterparts)
  SharedArrayAllocator          sub-allocates aligned ranges of a SharedRegion
  SharedRegion                  a set of growable SABs + header; describe() / attach(descriptor)
  SharedTable<Schema>           struct-of-arrays rows: columns, row count, kind tag, ranges
  SharedStringTable             UTF-8 bytes + offsets
  MemoryPool                    unchanged API; a shared variant hands out table rows

java/concurrent/
  WorkerProtocol                + an "attach" request: region descriptors sent once per version
  ObjectGraphTransfer           + verification that large typed arrays are SAB-backed
  WorkerPool                    N executors started once, attached once, dispatching by SharedCounter
```

The flow of a parallel computation becomes:

1. The owner builds the data with a `SharedArrayAllocator` (scene import,
   acceleration structures, Galerkin initial state).
2. The owner sends each worker, once per scene version, the region
   descriptors (SABs are shared by the structured clone) plus a thin
   `ObjectGraphTransfer` encoding of the scene-level objects, whose typed
   arrays are views over the region.
3. Workers take work items from a `SharedCounter`, read the shared data
   through their own handles and workspaces, and write their results into
   shared output arrays (image bands, depth bands, records), each cell owned
   by one worker.
4. Messages carry only control and progress.

## 7. Main steps (TypeScript and applications)

Each step ends with the existing gates of its program: pixel parity with the
serial run (AE = 0) and with the goldens, vitest suites, `./scripts/compile.sh`
in VITRAL, and the measurements of step 0 repeated (peak RSS, wall time at
1, 2 and N threads). VITRAL changes are made in VITRAL first and then synced
into the RenderPark subset (`scripts/vitralSubset.sh --refresh` / `--check`).

### Step 0. Baseline

Measure, without code changes:

- `RaytracingOfflineExample`: peak RSS, worker start-up time (parse + BVH
  build per worker) and render time, serial and parallel, for a light scene,
  a mesh-heavy one (`cow`) and a BVH-heavy one, at 1, 2, 8 and N threads.
- `SceneEditorApplication`: frame time of an F11 raytrace, bytes posted per
  frame (encoded snapshot size x requests), decode time per worker.
- RenderPark TS: peak RSS and wall time for cube, corridor and classroom
  (Jacobi and Random Walk) at 1, 2 and N threads, with
  `RPK_REPLICA_MEMORY_LOG` for the live heap of one replica. One port and one
  scene at a time (memory limits of the machine).

### Step 1. Quick win without shared memory: send the scene once per version

`ParallelRaytracer.drainTiles` puts `sceneDescriptor` in every band request.
Split the protocol so a worker receives the scene once per `sceneVersion`
(an `attach`-like first request, or the descriptor only on the first band of
a version) and bands carry only the band. This removes `8 x N - N`
structured clones per frame in the scene editor today, independently of SABs,
and introduces the per-version attachment that step 6 reuses.

### Step 2. Shared synchronization primitives in VITRAL

Move the generic parts of `RefinementReplicas` (lock, condition with
sequence word, generation barrier with last-arriver action, failure flag,
growable buffer helper `ensureLength`) to VITRAL `java/concurrent` (next to
`WorkerProtocol` and `ObjectGraphTransfer`, the package of the concurrency
pieces without Java counterpart) as
`SharedLock`, `SharedCondition`, `SharedBarrier`, `SharedCounter`, plus
`SharedMemorySupport`. Vitest suites that run them over `node:worker_threads`.
RenderPark switches to them with no behaviour change (parallel Jacobi gate).

### Step 3. Shared `ArrayAllocator` implementation

Requires P5. The `ArrayAllocator` interface, its heap implementation and its
use by the bulk-data classes (`TriangleMesh`, `TriangleMeshGroup`, images,
`NormalMap`, `ZBuffer`, the flat hierarchies, `GridSpatialIndex`,
`GridTriangleHierarchy`, `HeightFieldSolid`, `VoxelVolume`) already exist in
the three ports. TypeScript only adds `SharedArrayAllocator` over a
`SharedRegion`, and fills in `getSizeInBytes()` for these classes so the
region and the heap can be accounted for per scene.

### Step 4. TypeScript port of the concurrency contract

Requires P1 to P4. Port them 1:1 to TypeScript: hit identity in `RayHit`,
`RayQueryWorkspace` with the traversal stacks (the instance-cached
`nodeStacks`, `distanceStacks` and `traversalDepth` of `BinnedSahHierarchy`
move there, keeping the no-allocation property), reusable grid visitors,
no lazy completion in queries, and statistics counted per workspace. There is
no audit left to do: C++ `const` already proved where the writes were.

Add the fields that are not model data (`entityListeners`,
`controlSpecifications`, `rayIntersector`, caches) to the transient set of
`SimpleSceneSnapshotTransfer`. Gate: the P6 stress test in TypeScript, that is,
the same scene rendered by two and N workers over one shared snapshot,
compared with the serial image.

### Step 5. `ObjectGraphTransfer` over shared bulk data

No new encoding is needed: typed arrays over SABs are shared by the
structured clone. Add:

- a test proving that a write by one worker is seen by another through a
  decoded graph (sharing, not copying);
- an optional strict mode that fails when a typed array above a size
  threshold is not SAB-backed, so a regression to copying is caught;
- a note in `SimpleSceneSnapshotTransfer` about which arrays are expected to
  be shared.

### Step 6. Worker pool and in-place output

- `WorkerPool` (or an extension of `ParallelRaytracer`): workers are attached
  once per scene version with the region descriptors and the thin graph;
  bands are taken from a `SharedCounter`, not handed out by the owner one
  message per band.
- The result `RGBImageUncompressed` and the `ZBuffer` are allocated in the
  region; each worker writes its band in place (bands never overlap), so
  `spliceBand` and the per-worker full-size image disappear. Progress becomes
  a shared counter that the owner reads (`Atomics.waitAsync` in the browser,
  polling or `Atomics.wait` in Node), with notices kept for compatibility.
- Without shared memory, the current per-band message path stays as the
  fallback.

### Step 7. `RaytracingOfflineExample`

The main thread imports the scene and prepares the acceleration structures
with a `SharedArrayAllocator`, exports the snapshot once (frozen, as P5
requires), and attaches the workers with it. Each worker creates its own
`RayQueryWorkspace` and returns its statistics counters for the P4 merge. Workers no longer re-read the file nor rebuild the BVH.
Expected: peak RSS close to one scene plus N small heaps, and start-up time
of N workers close to module loading only. Gate: AE = 0 against the serial
image for every scene of `runAll.sh`; `runEfficiencyTest.sh` timings
recorded.

### Step 8. `SceneEditorApplication`

- Serve the testsuite cross-origin isolated: COOP/COEP headers in `run.sh`
  and in the `serve` options of `angular.json`, and in any deployment; check
  that every resource the page loads is same-origin or sends CORP/CORS.
  `SharedMemorySupport.isAvailable()` decides the path at run time.
- Snapshot lifetime while editing: a frame renders a frozen version. The
  editor builds the next version into a new region (or copies only the
  changed bodies, with unchanged meshes and images reused by reference since
  they are immutable during a frame) and releases the previous region when no
  frame uses it. Releasing is a region-level `clear`, never per object.
- Measure frame time and memory against step 0.

### Step 9. `SharedTable`: struct-of-arrays records for `Entity` subclasses

This is the "memory allocator for `Entity` subclasses" proper, needed only for
large pointer graphs:

- A schema per class: scalar columns (`f64`, `f32`, `i32`, `u8`), fixed arity
  vectors inlined (a `Vector3Dd` is three `f64` columns, a `Matrix4x4d` 16),
  references as `i32` row indices (-1 for null), polymorphic references as
  (kind tag, row), variable-length lists as (first, count) ranges into an
  index column, strings as string table ids.
- A class registry with an agreed order, as `ObjectGraphTransfer` does, so
  kind tags mean the same thing in every worker.
- Handles: a subclass of the existing class whose getters and setters read the
  columns, created lazily per worker and cached by row, so code written
  against getters keeps working; kernels index the columns directly.
- Row allocation through `MemoryPool`-compatible methods (`allocate`,
  `free`, `clear`, `expand`), with the determinism rule of section 3.

First candidates in VITRAL, only if step 0/7 measurements show them as
significant: the `PolyhedralBoundedSolid` half-edge structure (used by the
raytracer and by the booleans), and legacy `Vertex`/`Triangle` object meshes.

### Step 10. RenderPark: shared scene input

The main thread reads the MGF scene, builds patches, vertices, faces and the
scene acceleration structures into shared tables and arrays (steps 3 and 9),
and attaches the workers to them. Workers stop re-running the import. This
part is read-only during the solve, so it needs no synchronization. Gate:
parallel Jacobi images AE = 0 at 1, 2 and N threads; RSS of the scene counted
once.

### Step 11. RenderPark: shared Galerkin state

1. In C++ first (governing plan rule): the flat element and link arrays of
   `doc/gpuPlanResidentSolver.md` step 2 as the CPU data structure, with the
   structural fingerprint of the current solver. Then Java and TypeScript, 1:1,
   with the TypeScript arrays allocated in a `SharedRegion`.
2. Parallel Jacobi over the shared state: workers refine items read from a
   `SharedCounter`, reading frozen element and link data and writing only
   their own `RefinementRecord`; after the barrier, **one** thread (or a
   deterministic partition) commits the records in serial order into the
   shared arrays. Replaying every record in every replica disappears.
3. Random Walk final tracing: workers trace their rows over the shared
   solution (radiance arrays and element hierarchy) instead of re-running the
   iterations.

### Step 12. Remove the replicas

Delete the replica machinery that the shared state makes unnecessary:
`RefinementReplicas` replica start-up by command line, `RefinementReplicaMain`,
`RefinementReplicaSandbox`, `ReplicaMemory` (per-iteration GC, young
generation limits), the structural checks between replicas, and the
`vm.max_map_count` workaround. Update `doc/` and the memory notes. Gate: the
full TypeScript golden suite, one scene at a time, and the exit criterion of
section 10: soda in TypeScript, in parallel with 72 threads (never serially),
under the 192 GB of the host at peak RSS, with a result comparable to C++.

## 8. Risks

- **Ergonomics.** Handle classes over columns are more code than plain fields,
  and debuggers show indices instead of objects. Mitigation: generate
  handles from the schema; keep the conversion limited to the classes that
  dominate memory.
- **Performance of handles.** Megamorphic handle getters in hot loops would be
  slower than today's monomorphic objects. Mitigation: kernels read typed
  arrays directly (decision 3); measure each step against step 0 and report
  slowdowns to the owner with what they buy (ground rule 1).
- **Hidden shared mutation.** A query that writes a shared object gives
  nondeterministic pixels in every port, not only in TypeScript. Mitigation:
  the contract of section 4, enforced by C++ `const` (P3), ThreadSanitizer and
  the stress tests of every port (P6), and AE = 0 gates at several thread
  counts.
- **Cost of the preparation in Java and C++.** New query overloads and
  workspaces touch the `Geometry` hierarchy of every port. Mitigation: the old
  signatures stay as cold-path overloads; each phase is bit-identical and
  timed; Java is expected to gain (no per-ray allocations, no `ThreadLocal`,
  no group re-query).
- **Browser isolation.** COOP/COEP can break third-party resources or embedding
  of the testsuite. Mitigation: the copy fallback (decision 9).
- **Memory without GC.** Leaked regions are invisible to the garbage collector.
  Mitigation: regions owned by a version or a solve, accounting through
  `getSizeInBytes()`, and a report of region usage in the parallel runs.
- **Port drift.** A TypeScript-only data layout would break the 1:1 rule.
  Mitigation: the allocator and table interfaces exist in every port, and the
  RenderPark layout change goes C++ first.

## 9. Alternatives considered

- **Keep rebuilding per worker** (current): simple and deterministic, but
  memory and start-up scale with the number of threads; it does not fit soda
  at 24 threads.
- **Compile the kernels to WebAssembly with a shared memory**: real shared
  memory with a C-like heap, but it is a second code base that leaves the 1:1
  TypeScript port; rejected.
- **`fork()`-like copy on write**: Node workers have no copy on write between
  isolates; child processes would share nothing either.
- **TC39 shared structs**: would allow shared objects directly; not available
  in production engines. Worth revisiting when it ships, since the schemas of
  step 9 would map onto it.

## 10. Progress

Summary (2026-11-29, 18:30, checked against the VITRAL working tree). By the owner's order, TypeScript follows the
other ports only at the end of the plan: the TypeScript port of P2 to P6 is
main step 4, and the TypeScript tests run once the scene is traced by
`worker_threads` over shared memory (main steps 5 and 6); until then
TypeScript is checked by its build, lint and type-check only.

Exit criterion of the plan (set by the owner, 2026-11-29): RenderPark
TypeScript renders `soda` (`08_runSoda.sh`) in parallel with 72 threads
without its peak RAM exceeding the 192 GB of the host, with a result
comparable to the C++ port's soda run. It runs only at the very end, once the
earlier gates show that memory is really shared between the threads. Two
criteria are compared between TypeScript and C++: peak memory consumption
and total wall time (and the image against C++). Soda is never tried
serially. Every parallel
gate records its peak RAM (`/usr/bin/time -v`, maximum resident set size: the
Node worker threads share one process).

| Item | C++ | Java | Turbo C++ | TypeScript | State |
| --- | --- | --- | --- | --- | --- |
| Step 0, baseline | - | - | - | done | done |
| Step 1, scene sent once per version | - | - | - | done | done |
| Step 2, shared synchronization primitives | - | - | - | done | done |
| P1, hit identity in `RayHit` | done | done | done | done | committed in VITRAL (5d54a48b to 48fcce31) |
| P1b, `doExtraInformation` tests only the known triangle | done | done | done | done | committed in VITRAL |
| P2, caller-owned traversal workspaces | done | done | done | done | committed in VITRAL (12cd4d58 to 8d6d191f); tests, 93 images and RenderPark 18/18 pass in Java, C++ and Turbo C++; TypeScript builds and lints, RenderPark TS compiles |
| P3, const queries, no lazy completion | done | done | done | done (tested at main steps 6 and 7) | committed in VITRAL (12cd4d58 to 8d6d191f); tests, 93 images, `compile.sh` and RenderPark 18/18 pass in the three ports |
| P4, statistics in the workspace | done | done | done | done (tested at main steps 6 and 7) | committed in VITRAL (12cd4d58 to 8d6d191f); tests, 93 images and `--stats` counts equal to HEAD in the three ports; RenderPark 18/18 in the three ports. In the code, each `SimpleRaytracer` run merges its workspace counters into `RaytraceStatistics` when it ends (`RaytraceStatistics::merge`), not `ParallelRaytracer` at the join in thread order as section 5 says |
| P5, frozen snapshot, flat storage, `ArrayAllocator` | done | done | done | done (tested at main steps 6 and 7) | committed in VITRAL (12cd4d58 to 8d6d191f); tests, 93 images and `--stats` equal to HEAD in the three ports after each part; RenderPark cpp and java 18/18 (turboc not reported). In the code: `BinnedSahHierarchy` keeps flat `int[]`/`double[]` arrays in every port (no node list), `GridSpatialIndex` has primitive arrays, and `ArrayAllocator` reaches meshes, images, `ZBuffer`, `NormalMap`, volumes and hierarchies; `GridTriangleHierarchy` still keeps `triangleBoxes` as `ArrayList` (Java `ArrayList<Double>`, C++ `java::ArrayList<double>`); `ParallelRaytracer` prepares the snapshot before the threads start, without a frozen check |
| P6, concurrency gates (stress, ThreadSanitizer) | done | done | done | stress test passes (fs suite 47/47) | committed in VITRAL (12cd4d58 to 8d6d191f); stress test 4/4 in the three ports (`parallel_raytracer_stress_tests.cpp`, `ParallelRaytracerStressTest.java`, `ParallelRaytracerStress.spec.ts`), ThreadSanitizer without reports (VITRAL tests and RenderPark) |
| Step 3, `SharedArrayAllocator`, `getSizeInBytes` | done (sizes) | done (sizes) | done (sizes) | done | committed in VITRAL (12cd4d58 to 8d6d191f); see "Main steps 3 and 4 in TypeScript" |
| Step 4, TypeScript port of P1 to P6 | - | - | - | done | committed in VITRAL (12cd4d58 to 8d6d191f); TypeScript builds and lints, RenderPark TS compiles |
| Step 5, `ObjectGraphTransfer` over shared bulk data | - | - | - | done | committed in VITRAL (12cd4d58 to 8d6d191f); see "Main step 5 in TypeScript" |
| Step 6, worker pool and in-place output | - | - | - | done | committed in VITRAL (12cd4d58 to 8d6d191f); see "Main step 6 in TypeScript" |
| Step 7, `RaytracingOfflineExample` over a shared snapshot | done (`setArrayAllocator` moves) | done (`setArrayAllocator` moves) | done (`setArrayAllocator` moves) | done | committed in VITRAL (12cd4d58 to 8d6d191f); see "Main step 7"; four-port parallel gate passes, simple scenes identical to Java in TypeScript with 72 workers |
| Step 8, `SceneEditorApplication` cross-origin isolated | - | - | - | done | committed in VITRAL (12cd4d58 to 8d6d191f); see "Main step 8 in TypeScript"; frames identical in shared and copy modes (headless Chrome) |
| Step 9, `SharedTable`, `SharedStringTable` | - | - | - | done | committed in VITRAL (12cd4d58 to 8d6d191f); see "Main step 9 in TypeScript"; TypeScript only, no VITRAL consumer yet |
| RenderPark subsets after the commits | refreshed | refreshed | refreshed | refreshed | 2026-11-29 20:15: the four `vitralSubset.sh --check` pass (cpp 343, java 195 + 5, turboc 334, typescript 242 files) |
| Step 11.1a-c, Galerkin links in a flat table | done | done | done | done | compiles in the four ports, not run; see "Step 11.1c in C++" and "Step 11.1 in Java, Turbo C++ and TypeScript" |
| Step 11.1d, elements in a flat table | done | done (colour cells, aligned to C++) | done | done (colour cells, aligned to C++) | compiles in the four ports, not run |
| Step 11.1e, element link lists in a table | done | done (and parity audit) | done | done | compiles in the four ports, not run; C++ `createInitialLink` culling bug fixed in C++ and Turbo C++ |
| Step 11.2, parallel Jacobi over the shared state | - | - | - | coded (builds, not run) | `RefinementWorkers`, serial commit by the main thread only |
| Step 10, shared scene input | - | - | - | coded and run (cube AE = 0, soda AE = 2 as C++) | workers rebuild the scene from shared flat arrays; acceleration structure rebuilt per worker |
| Soda exit criterion | - | - | - | met: 72 threads, 811 s, peak RSS 51.9 GB, AE = 2 as C++ | see "Soda in TypeScript, parallel Jacobi with 72 threads" |
| Steps 11.3, 12, full gates | - | - | - | pending | 11.3 Random Walk final tracing; 12 removes the replicas; then the golden suite one scene at a time in every port |

P3 in short:

- `doIntersectionFirstHit`, `doExtraInformation` and `getMinMax` are
  `const` across the C++ and Turbo C++ `Geometry` hierarchy.
- `TriangleMesh` no longer computes normals inside the query: it has
  `faceNormal()` (stored normal, or the same expression evaluated for an
  unprepared mesh) and `isPrepared()`.
- `ParametricBiCubicPatch` builds its intersector with the patch matrices,
  not during the query under a global lock, in all three ports.
- `Arrow` loses `lastElement`, which was written and never read.

RenderPark subsets against the VITRAL working tree:

- cpp and java are identical (337 and 193 + 5 files).
- turboc differs in `KDTree.h/.txx` (VITRAL replaced the static member
  `KDTree<T>::KD_MAX_RADIUS` with a file-scope const; RenderPark's
  `PhotonMap.cpp` still uses the old name).
- typescript differs in `JavaArray.ts`, `String.ts`,
  `ImageNotRecognizedException.ts` and `ImagePersistence.ts` (VITRAL
  47eadf22).

### Step 0, baseline (2026-11-28, 72 cores, Node 22)

`RaytracingOfflineExample`, default `wald2007` mesh acceleration, wall time
and peak RSS of the whole process (`/usr/bin/time`); the parallel run uses
one worker per core (72). Serial and parallel images are byte-identical.

| Scene | Serial | Parallel (72 workers) |
| --- | --- | --- |
| `cow` | 3.9 s, 0.18 GB | 8.5 s, 7.8 GB |
| `performanceTest` | 0.8 s, 0.12 GB | 5.6 s, 5.3 GB |
| `balls_cowobj` | 50.9 s, 0.17 GB | 23.2 s, 8.8 GB |
| `heightfield_terrain` | 7.2 s, 0.13 GB | 8.0 s, 6.4 GB |

Every worker re-reads the scene and rebuilds it: memory grows 40 to 60 times,
and for light scenes the parallel run is slower than the serial one.

RenderPark TS, parallel Jacobi, cube (11 iterations): 1 thread 9.9 s, 0.66 GB;
4 threads 7.6 s, 0.66 GB; 8 threads 7.5 s, 0.80 GB; images byte-identical.
Corridor, parallel Jacobi shortened to 4 iterations (the 21 of
`02_runCorridor.sh` take about an hour per thread count in TypeScript):
1 thread 693 s, 2.4 GB; 8 threads 151 s, 13.4 GB; images byte-identical. The
RSS at 8 threads is the cost of the replicas this plan removes.

### Step 1

`ParallelRaytracer` sends the scene descriptor only with the first band each
worker takes in an `execute` call (`null` afterwards);
`ParallelRaytracerTileRenderer` rejects a new scene version without a
descriptor. Tests in `ParallelRaytracer.spec.ts`.

### Step 2

VITRAL `base/src/main/java/concurrent/`: `SharedMemorySupport`, `SharedLock`,
`SharedCondition`, `SharedCounter`, `SharedBarrier` (exported by the
barrel); tests in `base/src/test/java/concurrent/SharedSynchronization.spec.ts`
(one thread) and `fs/src/test/java/concurrent/SharedSynchronizationWorkers.spec.ts`
(four `node:worker_threads` over one block of memory). RenderPark: the five
files added to `typescript/scripts/vitralSubset.txt`, and `RefinementReplicas`
delegates its lock, condition, barrier, failure and buffer growth to them,
with the same control word layout. Gates: cube and corridor parallel Jacobi
byte-identical at 1, 4/8 threads (above); Random Walk final tracing
(`floor_gloss`, 3 iterations, 4 samples per pixel) at 4 threads gives the
same image with the new and the previous `RefinementReplicas` (AE = 0).

Pre-existing finding, not caused by this work: in that Random Walk run, the
image at 4 threads differs from the one at 1 thread (AE = 1146400) with the
previous `RefinementReplicas` too, although its documentation says the rows do
not depend on the number of workers. To be investigated separately (it may be
expected for the final tracing, or a parity bug of the replicas).

### Phase P1 (Java, C++, Turbo C++; 2026-11-29)

`RayHit` carries `meshIndex` and `triangleIndex` (-1 when unknown), reset by
`clear` and `resetForDistanceOnly`, copied by `clone`, with getters and
setters. `TriangleMesh::doIntersectionInternal` writes the triangle into the
`RayHit` it is given, `TriangleMeshGroup::doIntersectionFirstHit` writes mesh
and triangle (both -1 on a miss). Removed: `TriangleMeshIntersectionIndex`,
the last-hit members of `TriangleMesh` and `TriangleMeshGroup` (the C++ plain
`int`s were a data race between tracing threads; the Java `ThreadLocal` is
gone too), `setIntersectionIndexes` and `doIntersectionInformation()`. The
acceleration tests compare the `RayHit` indices, and a new test
(`RayHit.CarriesTheHitPrimitive` / `RayHit_CarriesTheHitPrimitive`) checks
that two queries over one mesh keep their own results, and the clone, reset
and miss cases. Turbo C++: `base/CMakeLists.txt`, `base/Makefile`,
`scripts/mappings_83.csv`, and `base/base.bat` and `base/baselink.bat`
regenerated with the functions of `map_to_83.py` (they also lacked four
sources added since their last regeneration). RenderPark: the file removed
from the cpp, java and turboc subsets and from `turboc/mappings.csv`
(the turboc subset keeps its pre-existing `KDTree` difference: RenderPark's
`PhotonMap.cpp` still uses `KDTree<T>::KD_MAX_RADIUS`, which VITRAL moved to
file scope).

Gates:

| Port | Tests | Raytracing example, P1 against HEAD |
| --- | --- | --- |
| C++ | `compile.sh`, ctest 755/755 | 116 images byte-identical (29 scenes x Wald 2007 serial and parallel, voxel grid, brute force) |
| Java | `compile.sh`, 133 test classes without failures | 93 images byte-identical (31 scenes x 3 methods, parallel) |
| Turbo C++ | `make check`: 54 programs, 426 cases, 0 failures; `checkTurboCpp.py` clean on the changed files | 93 images byte-identical (31 scenes x 3 methods, parallel) |

RenderPark gates (scenes run one at a time): turboc 18/18; cpp and java 17/18.
The failing scene, 13 (parallel Random Walk, RMSE 0.0107 against a bound of
0.006), is not caused by P1: RenderPark cpp built from HEAD without P1 gives
the same image (AE = 0), and the cpp, java and turboc outputs are equal to
each other (AE = 0). The cpp golden of scene 13 (from `dda9386b`), which java
shares, was older than the current behaviour; by the owner's decision it
was replaced by the current output (cpp `etc/goldenImagesForTests`, and the
java local reference), and both gates then pass 18/18.

The C++ example can not read `cubemap.ray` and `object.ray` ("could not
read the cubemap faces") with or without P1; Java and Turbo C++ can.

The TypeScript port of P1 and P1b was done ahead of main step 4 (see below).

### Phase P1b (Java, C++, Turbo C++; 2026-11-29)

`doExtraInformation` uses the primitive of the first-hit query instead of
searching again:

- `SimpleRaytracer::selectNearestThingInRayDirection` keeps the mesh and
  triangle of the nearest body's hit, and `prepareSurfaceHit` (which resets
  the shading `RayHit`) copies them after the reset. `SimpleBody` copies them
  from its local hit in the affine placement path.
- `TriangleMesh::doExtraInformation`: with a triangle index in range, only
  that triangle is tested (`TriangleAccelerationStructure::testTriangle`, the
  `Triangle::intersectRay` of brute force, grid and BVH alike) and the hit is
  filled by `fillTriangleHit`, the code `doIntersectionInternal` now shares;
  if the index is unusable or the ray misses that triangle (the local
  distance is `worldT * length`, which may round below the hit) the full
  query runs as before.
- `TriangleMeshGroup::doExtraInformation`: with a mesh index in range, only
  that mesh is asked, as the closest hit visitor would fill it; otherwise the
  group query runs.

Why the data stay bit-identical: the extra call rebuilds the local ray with
the same expressions as the first-hit call, so the stored triangle is the
one the repeated search would find (ties are resolved the same way), and the
triangle test gives the same t, u and v.

Gates: new test `RayHit.KnownPrimitiveGivesTheSameSurfaceData` (group of 60
meshes, 2000 rays: with the known primitive, with an unusable one and with
none, the same mesh, triangle, distance, point, normal, tangent, u, v and
material). C++ ctest 756/756, Java 133 test classes without failures, Turbo
C++ 427 cases without failures and `checkTurboCpp.py` clean. Raytracing
example against HEAD: C++ 87 images (29 scenes x 3 methods, parallel), Java
93 and Turbo C++ 93, all byte-identical. C++ render times (one run, 72
threads): cow 0.153 to 0.103 s, heightfield_terrain 0.154 to 0.104 s,
balls_cowobj 0.404 to 0.354 s. RenderPark: the mesh files synced to the
three subsets; cpp, java and turboc compile, cpp gate 18/18.

### P1 and P1b in TypeScript (2026-11-29)

The same changes in `RayHit.ts`, `TriangleMesh.ts`, `TriangleMeshGroup.ts`,
`SimpleRaytracer.ts` and `SimpleBody.ts`; `TriangleMeshIntersectionIndex.ts`
removed with its export in `index.ts`, its `tsconfig.json` entry and its
registration in `SimpleSceneSnapshotTransfer.ts`; the tests
`RayHit.CarriesTheHitPrimitive` and `RayHit.KnownPrimitiveGivesTheSameSurfaceData`
in `TriangleAcceleration.spec.ts`. Gates: build, prettier, eslint,
check:names, `npm test` (base 1313 tests, fs 42), `compile.sh`; raytracing
example, 31 scenes x 3 methods in parallel, 93 images byte-identical to the
previous build. The VITRAL docs `portParityPlan.md` and
`raytracingMigrationsPlan.md` were updated for the removed class. RenderPark:
the file removed from `typescript/scripts/vitralSubset.txt`, the subset
refreshed, `compile.sh` passes and scenes 01_cubeJacobi and
11_floorRayCasting match. The TypeScript subset keeps four pre-existing
differences from VITRAL (`java/lang/JavaArray.ts`, `java/lang/String.ts`,
`io/image/ImageNotRecognizedException.ts`, `io/image/ImagePersistence.ts`,
from VITRAL `47eadf22`), not taken here because the `%e` formatting change
may alter RenderPark's output.

### Phase P2 (Java, C++, Turbo C++; 2026-11-29)

New classes in `vsdk.toolkit.environment.geometry`:

- `boundingVolumeHierarchy/BinnedSahTraversalWorkspace`: a node stack and a
  distance stack of `STACK_SIZE` per nesting level (`INSTANCE_LEVEL`,
  `MESH_LEVEL`, `TRIANGLE_LEVEL`).
- `boundingVolumeHierarchy/GridTraversalWorkspace`: the
  `SpatialIndexWorkspace` (without mailbox) of the grid query.
- `RayQueryWorkspace`: aggregates both. The statistics counters of P4 will
  be added here.

Query overloads that take the workspace:

- `Geometry` and `SceneSolid`: `doIntersectionFirstHit(ray, hit, workspace)`.
  The default ignores the workspace. `CsgBody` overrides it and forwards to
  its own query.
- `TriangleMesh`, `TriangleMeshGroup`, `SimpleBody` (every placement path)
  and `SurfaceRayIntersection`.
- `TriangleAccelerationStructure.firstHit(..., workspace)`, now the abstract
  one. The old signature remains and passes null.
- `BinnedSahHierarchy.traverseClosest/traverse(..., workspace, level)` and
  `BinnedSahInstanceHierarchy.traverseClosest(..., workspace)`.
- `SpatialIndexWorkspace.getTraversal()`, used by `BinnedSahSpatialIndex` at
  the instance level. RenderPark's `SceneQuery` already owns one
  `SpatialIndexWorkspace` per worker, so its scene queries use the
  caller-owned stacks with no API change.

Wiring:

- `TraceWorkspace` holds the thread's `RayQueryWorkspace`.
- `SimpleRaytracer.selectNearestThingInRayDirection` and
  `ShadowTransmittance` pass it down.
- A null workspace means temporary scratch (cold callers).

Java only: the workspace also keeps what used to be allocated per query:

- the ray slabs per level and the counter holders;
- the never-stopping visitor adapter;
- the instance adapter;
- `_GridTriangleRayTest` (moved out of `GridTriangleHierarchy`, with `reset`);
- `TriangleMeshGroupClosestHit`, which replaces `_TriangleMeshGroupClosestHit`
  and is reused, together with its `RayHit`.

C++: these are stack locals. `RayQueryWorkspace` copies as new scratch, so
`TraceWorkspace` stays copyable.

Turbo C++:

- Temporary workspaces are allocated in the heap. A full workspace is about
  2 KB, and the DOS programs have a 32 KB stack.
- `TraceWorkspace::rayQuery` is a heap pointer with copy constructor,
  assignment and destructor. A copy gets new scratch.
- The include guard is `__BINNED_SAH_TRAVERSAL_WS__` (31-character limit).
- Build files: `base/CMakeLists.txt`, `base/Makefile`, and the 8.3 names
  `BINSAHTW`, `GRTRAVWO` and `RAYQUEWO` in `scripts/mappings_83.csv`.

Gates:

| Port | Tests | Raytracing example, P2 against HEAD |
| --- | --- | --- |
| C++ | `compile.sh`, ctest 756/756 | 93 images byte-identical (31 scenes x 3 methods, parallel) |
| Java | `compile.sh`, `:base:test -PtestForks=72`: 133 classes, 1296 tests, 0 failures | 93 images byte-identical |
| Turbo C++ | `compile.sh`, 54 test programs (run in parallel) without failures; `checkTurboCpp.py` and `checkIncludeGuards.py` clean on the changed files; `map_to_83.py --strict` maps the new files | 93 images byte-identical |

Times are the sum of the "generated in" times of the 93 images, 72 threads.
C++ and Turbo C++ are the mean of two alternating runs; Java is one run.

| Port | HEAD | P2 | Mesh scenes (cow, balls_cowobj, heightfield_terrain, performanceTest) |
| --- | --- | --- | --- |
| C++ | 34.76 s | 35.57 s (+2.3%) | 8.59 to 8.85 s (+3%) |
| Turbo C++ | 27.42 s | 27.79 s (+1.4%) | 8.20 to 8.47 s (+3%) |
| Java | 146.26 s | 146.72 s (+0.3%, within the JIT/GC noise of one run) | 45.15 to 42.45 s (-6%) |

The C++ cost, measured with `perf stat`:

- balls_cowobj: instructions +0.03% (brute force) and +0.7% (Wald 2007);
  cycles +2% and +3%.
- This is the price of reaching the stacks through pointers into the
  workspace instead of local arrays, plus the extra forwarding layer.

The CSG scenes are an exception in C++ (csg_union_pov: 0.36 to 0.42-0.47 s
in all three methods):

- The instruction count is equal (69.71e9 against 69.73e9).
- Cycles grow by 37%, and `machine_clears.memory_ordering` doubles.
- HITM loads fall on the cache lines of the scene's CSG bodies (the
  `Matrix4x4d` reads of `SimpleBody::queryPlacementStatus`).
- No user-space store reaches those lines while rendering; store sampling
  finds only stores at load time.
- Pinning to one NUMA node reduces the gap but does not remove it.
- HEAD shows the same contention (half the clears). This points to the
  placement of the shared scene data, which P5 (frozen flat snapshot) is
  meant to fix, rather than to work done by P2.
- `perf c2c` could not be used (`perf_event_paranoid` is 2).

RenderPark:

- Subset lists:
  - cpp and turboc gain the six workspace files;
  - java gains `RayQueryWorkspace`, `BinnedSahTraversalWorkspace`,
    `GridTraversalWorkspace`, `_BinnedSahNeverStoppingVisitor`,
    `_GridTriangleRayTest`, `TriangleMeshGroupClosestHit`,
    `BinnedSahInstanceHierarchy`, `BinnedSahInstanceVisitor` and
    `_BinnedSahInstanceAdapter` (the Java workspace references the instance
    adapter), and loses `_TriangleMeshGroupClosestHit`.
- `turboc/mappings.csv` gains `GERAYQWS`, `BINSAHTW` and `GRTRAVWS`.
- cpp and java were refreshed; turboc was copied file by file, keeping its
  `KDTree` difference.
- The java refresh also brought VITRAL's committed `PipeOutputStream` change
  (48b4491b: closing the pipe no longer destroys the process).
- The three ports compile.

RenderPark golden gates, all in parallel:

- cpp: `runAllParallel.sh`, 72 threads, 18/18. Corridor 28.64 s.
- java: `runAllParallel.sh`, 18/18. Corridor 128.66 s.
- turboc: it has no threaded mode, so the 18 scenes ran at the same time;
  18/18. Corridor 258.62 s with that load.
- Outside the corpus:
  - cpp `08_soda` differs from its golden by AE = 2 (RMSE 0.0004). A
    RenderPark cpp built with the HEAD subset (without P2) gives the same
    image (AE = 0 against P2), so the difference predates P2.
  - java has no golden for `08_soda`.

Not part of P2, found by `validateDos83.py`: the VITRAL turboc folders
`polygonScanConverter` and `convexPolygonClipper` have no 8.3 entries.

### Phase P3 gates (Java, C++, Turbo C++; 2026-11-29)

- Java: 1296 tests in 72 forks, 0 failures; 93/93 images identical to HEAD.
- C++: ctest 756/756; 93/93 images identical.
- Turbo C++: 54/54 test programs (in parallel); 93/93 images identical;
  `checkTurboCpp.py` reports 0 findings in the 86 changed files.
- `compile.sh` passes in cpp, java and turboc.
- RenderPark: subsets refreshed (turboc file by file; its `KDTree` difference
  disappeared, as RenderPark's `KDTree` and `PhotonMap.cpp` were updated
  meanwhile outside this work); the three ports compile; golden gates in
  parallel: cpp 18/18 (corridor 27.32 s), java 18/18 (127.40 s), turboc
  18/18 (247.24 s with the 18 scenes at once). cpp `08_soda` keeps its
  pre-existing AE = 2.

### P2 in TypeScript (2026-11-29)

The Java design, file by file:

- New: `RayQueryWorkspace.ts`, `BinnedSahTraversalWorkspace.ts`,
  `GridTraversalWorkspace.ts`, `_BinnedSahNeverStoppingVisitor.ts`,
  `_GridTriangleRayTest.ts` (was the exported `GridTriangleRayTest` of
  `GridTriangleHierarchy.ts`) and `TriangleMeshGroupClosestHit.ts`
  (replaces `_TriangleMeshGroupClosestHit.ts`, removed).
- `BinnedSahHierarchy.ts`: the stacks per nesting level that the hierarchy
  kept in its own fields (`nodeStacks`, `distanceStacks`, `traversalDepth`,
  written by every query: shared mutable state) move to the workspace; the
  closures per traversal give way to the reused `_BinnedSahNeverStoppingVisitor`;
  `RaySlab` gains `set(ray)`. The slab of the ray stays in locals in the
  instance traversal (TypeScript only, as before).
- Java overloads with a workspace become a last optional parameter
  (`workspace?: RayQueryWorkspace | null`) of `Geometry`, `SceneSolid`,
  `SimpleBody`, `CsgBody`, `TriangleMesh`, `TriangleMeshGroup`,
  `SurfaceRayIntersection`, `TriangleAccelerationStructure.firstHit` and its
  subclasses, and `BinnedSahHierarchy` / `BinnedSahInstanceHierarchy`
  traversals (with the level); a geometry that does not declare it ignores
  it, as the Java default. `TriangleMesh` tells its package private
  triangle holder from a workspace by type.
- `TraceWorkspace.rayQuery`, passed down by `SimpleRaytracer` and
  `ShadowTransmittance`; `SpatialIndexWorkspace.getTraversal()` used by
  `BinnedSahSpatialIndex`.
- `index.ts` exports the new classes; `tsconfig.json` lists the two new
  files outside the globbed folders.
- Gates now: `npm run build`, `npm run lint` (prettier, eslint,
  check:names). Tests and images wait for main step 4, by the owner's order.
- RenderPark: `typescript/scripts/vitralSubset.txt` gains the nine files of
  the Java list and loses `_TriangleMeshGroupClosestHit.ts`; subset
  refreshed (240 files identical); `compile.sh` passes.
- Left for the TypeScript port of P3: `BinnedSahHierarchy.traverseNodes`
  still calls `pack()` when the packed arrays are stale, a lazy completion
  inside a query (Java and C++ have no packed copy).

### Phase P4 (Java, C++, Turbo C++; 2026-11-29)

Design:

- `RaytraceCounters` (new, `common/statistics`): the counters of one thread,
  plain fields (no atomics, no adders), each `record` call one test of the
  enabled flag when the statistics are off. It counts primary, shadow and
  reflection rays, scene traversals, object tests, and the instance and
  primitive level traversals.
- `RayQueryWorkspace` owns one (`getStatistics()`) and gives it to its
  `BinnedSahTraversalWorkspace`, whose traversals report there. A
  `BinnedSahTraversalWorkspace` without counters (temporary, or the one of a
  `SpatialIndexWorkspace`) reports to `RaytraceStatistics`, as before.
- `RaytraceStatistics` gains `recordInstanceLevelTraversal(counters, ...)`
  and `recordPrimitiveLevelTraversal(counters, ...)` (to the counters, or to
  the totals when they are null) and `merge(counters)`, which adds them to
  the totals and clears them.
- Writers: `BinnedSahHierarchy.traverseClosest`, `BinnedSahTriangleHierarchy`,
  `GridTriangleHierarchy`, `TriangleAccelerationStructure.firstHitBruteForce`
  (a new overload with the workspace, used by `TriangleMesh` and by the
  overflow fallback of the triangle hierarchy), `SimpleRaytracer` (primary
  and reflection rays, scene traversals, object tests) and
  `ShadowTransmittance` (shadow rays).
- Merge points: `SimpleRaytracer.execute` merges the counters of its thread
  at the end of every call, so a `ParallelRaytracer` thread merges once per
  band (one atomic add per counter and band, instead of several per ray);
  a `TriangleMeshGroup` query that had to create a temporary workspace
  merges it before returning (found by the gate: `QuadMesh` queries a
  temporary group without workspace, and its counts were lost).
- Still static, as they have no workspace at hand: `Ray.withT`, `RayHit`
  instances and clones, `Sphere` detail computations. They only count when
  the statistics are enabled.

Gates:

- Java: 1296 tests in 72 forks, 0 failures; 93/93 images identical to HEAD.
- C++: ctest 756/756 (`-j72`); 93/93 images identical.
- Turbo C++: 54/54 test programs in parallel; 93/93 images identical;
  `checkTurboCpp.py` 0 findings in the 37 changed files; `RaytraceCounters`
  mapped to `RAYTCNTR` in `scripts/mappings_83.csv`.
- Statistics: the 31 scenes x 3 methods with `--parallel --stats` against
  the HEAD builds give the same counts in the three ports. The only
  difference is the Java `RayHit instances` line, an allocation counter:
  P2 removed the per-ray `RayHit`s (9.6 million to 139 thousand in
  `balls_cowobj`), and each of the 72 thread workspaces adds two.
- RenderPark: `RaytraceCounters` added to the cpp, java and turboc subset
  lists (`RAYTRCNT` in `turboc/mappings.csv`); subsets refreshed; the three
  ports compile. RenderPark only calls `RaytraceStatistics.isEnabled()`.
  Golden gates: cpp 18/18 and java 18/18 (`runAllParallel.sh`, threaded
  Galerkin); turboc 18/18 with the 18 scenes at once (its rpk has no
  threads; corridor 246.91 s). cpp `08_soda` keeps its pre-existing AE = 2.
- Merge point: the plan asked for one merge per thread at the join, in
  thread order. The counts are integers, so the order does not change the
  sums; merging at the end of every `SimpleRaytracer.execute` also covers
  the serial callers, at one merge per band.
- Review of P1 to P4 (2026-11-29): Java lacked the `TriangleMesh.isPrepared()`
  of P3 that C++ and Turbo C++ have; added (unused by the queries, as in
  C++).

Note: `cpp/scripts/compile.sh` ends with a plain `ctest`, which runs the
tests serially; the gates above build with `cmake --build` and run
`ctest -j72`.

### Phase P5, parts 1 and 2 (Java, C++, Turbo C++; 2026-11-29)

- Frozen snapshot: `ParallelRaytracer` already called
  `SimpleRaytracer.prepareAccelerationStructures` before starting its
  threads in every port (and `SimpleRaytracer.execute` only checks, writing
  nothing when prepared). The contract is now written in the class comment
  of `SimpleSceneSnapshot`: frozen once prepared, read by any number of
  threads until the pass ends.
- Flat storage of `BinnedSahHierarchy`: `nodeBounds` (six doubles per node),
  `nodeLinks` (`leftOrFirst`, `count`) and `primitiveOrder` as primitive
  arrays (`double[]`/`int[]` in Java, `java::ArrayList<double>`/`<int>` in
  C++ and Turbo C++), with `getNodeBounds()`, `getNodeLinks()`,
  `getLeftOrFirst(node)`, `getCount(node)`; `RaySlab::entry(bounds, node,
  tMax)`. `BinnedSahHierarchyNode` is removed in the three ports (it stays in
  TypeScript until main step 4, which then drops its packed duplicate and
  keeps only this layout). Java builds into arrays of 2N - 1 nodes and trims
  them; C++ appends. Java's `BinnedSahTriangleHierarchy.leafVertices` (read
  in the leaf loop) is a `double[]` too. Turbo C++ computes the flat indices
  in `long` (16-bit `int` on DOS). `doc/flatBinaryTreeContract.md` documents
  the CPU arrays.
- Grids: `GridSpatialIndex` grows its twelve lists in a
  `_GridSpatialIndexBuild` passed to the build methods, and freezes them
  into primitive arrays at the end of the constructor; the queries only read
  the arrays (Java: no boxing in the cell walk). C++ and Turbo C++ have the
  same structure. `GridTriangleHierarchy` keeps only its padded triangle
  boxes as a list, read by build and copy, never by a query.
- Gates: Java 1296 tests (72 forks), C++ ctest 756/756 (`-j72`), Turbo C++
  54/54 programs in parallel; 93/93 images and the `--stats` counts equal to
  HEAD in the three ports; `checkTurboCpp.py` 0 findings. RenderPark:
  subsets refreshed (`BinnedSahHierarchyNode.java` removed from the java
  list), the three ports compile; golden gates cpp 18/18 (corridor
  28.86 s) and java 18/18 (129.51 s), `runAllParallel.sh`; cpp `08_soda`
  keeps its pre-existing AE = 2. The turboc golden gate (its rpk has no
  threads) is deferred to the end of the work.
- Decisions for part 3 (2026-11-29): every bulk-data object has an
  `ArrayAllocator` field (heap by default) with `setArrayAllocator` /
  `getArrayAllocator`; its init and build methods allocate through it, and
  the structures a mesh builds inherit the mesh's allocator. Scope: all the
  classes of this phase (`TriangleMesh`, `TriangleMeshGroup`, images, with
  the Java direct `ByteBuffer` handed out by the allocator, `NormalMap`,
  `ZBuffer`, the hierarchies, `GridSpatialIndex`, `HeightFieldSolid`,
  `VoxelVolume`).
- Note: the Turbo C++ examples must be built with `WITH_JPEG=1 WITH_PNG=1`
  (as `scripts/compileWithMake.sh` does); otherwise the cubemap scenes cannot
  read their faces.

### Phase P5, part 3: `ArrayAllocator` (Java, C++, Turbo C++; 2026-11-29)

- Interface `vsdk.toolkit.common.memoryManagement.ArrayAllocator` with
  `allocateFloat64`, `allocateFloat32`, `allocateInt32`, `allocateUint8`,
  `allocateUint32` and `allocateUint8Buffer` (the Java direct `ByteBuffer` of
  the images; in C++ the same list as `allocateUint8`); arrays come filled
  with zeros. `HeapArrayAllocator` (a stateless singleton) is the default
  everywhere. Java returns the new array; C++ and Turbo C++ fill the caller's
  `java::ArrayList<T>` / `ArrayList<T>` (an output parameter, so no array is
  copied); the objects do not own their allocator. The Turbo C++ heap
  allocator leaves the list empty when `new` returns `NULL` (no exceptions
  in Borland C++ 3.0), and the callers keep returning `FALSE` then.
- Wave A, meshes and structures: `TriangleMesh` (vertex and triangle
  arrays, copies, appended arrays; Java field `transient`, its getter falls
  back to the heap), `TriangleMeshGroup` (the mesh hierarchy),
  `TriangleAccelerationStructure` (given the mesh's allocator by
  `prepareAccelerationStructure`), `BinnedSahHierarchy` (built in heap
  scratch, then frozen into arrays of the allocator of the exact size),
  `BinnedSahTriangleHierarchy.leafVertices`, `BinnedSahInstanceHierarchy`,
  `BinnedSahSpatialIndex` and `GridSpatialIndex` (constructor parameter; its
  `groupBounded` flags are bytes now, `byte[]` in Java as `char` in C++).
- Wave B, images: `Image` holds the allocator for
  `RGBImageUncompressed`, `RGBAImageUncompressed`,
  `IndexedColorImageUncompressed` and `RGBImageFloatUncompressed`; their
  C++ and Turbo C++ pixels moved from raw `new[]` arrays to `ArrayList`s
  (`getRawImageDirectBuffer` returns `data()`, null when empty). `ZBuffer`
  has its own allocator. Left out: `RGBAImageCompressed` (an encoded
  stream, not pixels), `RGBAImageHDRUncompressed` (16-bit `char[]` in Java,
  `RGBAPixelHDR` records in C++: no common layout, no 16-bit kind) and the
  `IndexedColorImageHDRUncompressed` helper (no `Image` base). Under DOS the
  Turbo C++ `RGBImageUncompressed` keeps its XMS / 286 storage; the allocator
  serves the gcc branch.
- Wave C, flattened data: `NormalMap` keeps three doubles per texel in one
  array (it was one `Vector3Dd` object per texel; `getNormal` already
  returned copies, so the API is unchanged), `HeightFieldSolid.heights` is a
  `float[]` in Java, and `VoxelVolume` gives its allocator to each slice.
  `HeightFieldSolid` and `ZBuffer` allocate in their constructors, so their
  `setArrayAllocator` moves the existing array into the new allocator. The
  `HeightFieldBlock` traversal blocks (derived and much smaller) stay as
  they are.
- Gates after each wave: Java 1296 tests (72 forks), C++ ctest 756/756
  (`-j72`), Turbo C++ 54/54 programs in parallel; 93/93 images and the
  `--stats` counts equal to HEAD in the three ports; `checkTurboCpp.py`
  0 findings in 114 files, and every `catch` of the touched Turbo C++ files
  inside `#ifndef VSDK_WITHOUT_EXCEPTIONS`. RenderPark: the allocator files
  added to the cpp, java and turboc subset lists and to `turboc/mappings.csv`
  (`ARRALLOC`, `HEAPALLO`); the three ports compile; golden gates after
  wave A cpp 18/18 (corridor 28.36 s) and java 18/18 (120.05 s), after
  waves B and C cpp 18/18 (28.30 s) and java 18/18 (129.19 s); cpp
  `08_soda` keeps its pre-existing AE = 2.

### Phase P6. Concurrency gates (Java, C++, Turbo C++; 2026-11-29)

- Stress test `ParallelRaytracerStressTest` (Java
  `vsdk.toolkit.render`, cpp `parallel_raytracer_stress_tests.cpp`, Turbo
  C++ the same file): the meshes of `cow.ray` (a `RaytracingOfflineExample`
  scene), alone and as one `TriangleMeshGroup`, under BVH
  (`WALD2007_BINNED_SAH`) and grid (`VOXEL_GRID`) acceleration; one prepared
  snapshot traced serially and by 1, 2, N and 4 N threads (N processors;
  4 N gives many more threads than cores), twice per raytracer, AE = 0
  against the serial image. Java and cpp 4/4 (about 3 s each). The group
  is a new scene in Java; cpp and Turbo C++ build it in place, since their
  scene owns its elements.
- Turbo C++ had no `parallel_raytracer_tests`: it is ported with the stress
  test (both in `base/src/test/Makefile` and `scripts/mappings_83.csv`,
  `PARAYTTE` and `PARAYSTR`). Both pass 2/2 and 4/4 in the regular build
  (one thread, the pool runs each task in the caller) and in a copy built
  with `WITH_POSIX_THREADS=1` (real threads). `raytracer_depth_buffer_tests`
  is still missing in Turbo C++.
- ThreadSanitizer: `cpp/base` configured alone with
  `-DVITRAL_BASE_ISOLATED_OUTPUT=ON` and `-fsanitize=thread` into a scratch
  directory (the IEEE flags `-fno-fast-math -ffp-contract=off` kept, as
  `base/CMakeLists.txt` adds them); `ParallelRaytracer*` and
  `RaytracerDepthBuffer*`, 12 tests, no report. RenderPark cpp under
  ThreadSanitizer with `-gr-iteration-method parallel-jacobi -gr-threads 8`:
  `cube.mgf` (Jacobi, 11 iterations) no report, and its image equal to the
  one of the regular parallel run (AE = 0), and `floor_gloss.mgf`
  (`RayCasting`, 9 iterations, 256 s under the sanitizer) no report, its
  image equal too. Note: the RenderPark cpp
  CMake writes its libraries and `rpk` into fixed directories of the source
  tree (`RPK_*_BINARY_DIR`), so a sanitizer build with another `-B` replaces
  them; pass those cache variables to a scratch directory, or rebuild with
  `scripts/compile.sh` afterwards.
- Gates with the new tests: Java 1300 tests (72 forks), C++ ctest 760/760
  (`-j72`), Turbo C++ 56/56 programs in parallel; 93/93 images and the
  `--stats` counts equal to HEAD in the three ports; `checkTurboCpp.py`
  0 findings.

### Main steps 3 and 4 in TypeScript (2026-11-29)

Not tested yet, by the owner's order: `tsc --noEmit`, `npm run build`
(base, fs, webgl) and `npm run lint` pass, and the RenderPark TypeScript
workspaces build against the refreshed subset.

Step 4, the TypeScript port of P2 to P6, 1:1 with Java:

- P2 and P3 (P2 was already in place): no lazy completion left in a
  query. The `pack()` that `BinnedSahHierarchy` ran on its first traversal
  is gone, and `ParametricBiCubicPatch` builds its intersector with the
  patch matrices. `TriangleMesh.isPrepared()` and the brute force
  `firstHitBruteForce(..., workspace)` are as in Java, and `Arrow` loses
  `lastElement`.
- P4: `RaytraceCounters` per `RayQueryWorkspace`. `RaytraceStatistics`
  gains the overloads that take the counters and `merge(counters)`.
  `SimpleRaytracer` merges at the end of `execute`, `TriangleMeshGroup`
  merges when it used a temporary workspace, and
  `BinnedSahTraversalWorkspace` takes the counters.
- P5:
  - The snapshot contract is documented in `SimpleSceneSnapshot`.
  - `BinnedSahHierarchy` keeps its flat storage (`nodeBounds`,
    `nodeLinks`, `primitiveOrder`) built in heap scratch and frozen into
    allocator arrays (`BinnedSahHierarchyNode` is deleted).
  - `GridSpatialIndex` builds into lists and freezes into typed arrays;
    the TS-only `gridBoxArray`/`groupBoxArray` are gone.
  - `ArrayAllocator` and `HeapArrayAllocator` hold the arrays of
    `TriangleMesh`, `TriangleMeshGroup`, the acceleration structures, the
    images, `ZBuffer`, `NormalMap`, `HeightFieldSolid` and `VoxelVolume`.
- P6: `fs/src/test/vsdk/toolkit/render/ParallelRaytracerStress.spec.ts`,
  the port of `ParallelRaytracerStressTest`. For now its workers run in
  the test's realm over the one prepared snapshot; main steps 5 and 6 run
  it over `node:worker_threads` and a shared snapshot.
- Transfer: the transient set of `SimpleSceneSnapshotTransfer` is
  `entityListeners`, `controlSpecifications`, `rayIntersector` and
  `arrayAllocator`.
  - A transient field comes back as `null`; the allocator getters fall
    back to the heap.
  - `ObjectGraphTransfer` has a third decode pass that calls `readObject()`
    when the prototype defines it, the analog of Java's `readObject`.
    `ParametricBiCubicPatch` uses it to rebuild its intersector.

Step 3:

- `common/memoryManagement/SharedRegion.ts`: a list of `SharedArrayBuffer`
  chunks (64 MiB by default; growable through `maxByteLength` when the
  platform has it, so memory is committed as it is used).
  - Bump allocation with 8-byte alignment; zero-filled ranges, never
    handed out twice.
  - `describe()` gives the buffers and their used sizes, and
    `attach(descriptor)` gives a worker the same bytes. An attached region
    neither allocates nor clears.
  - `getUsedBytes`, `getCommittedBytes`, `contains(view)` and `clear()`.
  - Throws `UnsupportedOperationException` where shared memory is missing;
    callers check `SharedMemorySupport.isAvailable()` and keep the heap.
- `SharedArrayAllocator.ts` implements `ArrayAllocator` with views over
  ranges of a region.
- `getSizeInBytes()` per scene, in the four ports (Java first, then C++,
  Turbo C++ and TypeScript, with the `Entity` size constants):
  - Each formula counts the arrays and the fixed fields.
  - Entity classes: `TriangleMesh` (with its acceleration structure),
    `TriangleMeshGroup` (meshes and hierarchy), `IndexedColorImageUncompressed`
    (Java and TS take the C++ formula), `NormalMap`, `ZBuffer`,
    `HeightFieldSolid` and `VoxelVolume` (its slices).
  - Acceleration structures: `TriangleAccelerationStructure`,
    `BinnedSahTriangleHierarchy`, `GridTriangleHierarchy`,
    `BinnedSahHierarchy`, `BinnedSahInstanceHierarchy` and
    `GridSpatialIndex`.
- Gates after the sizes: Java 1300 tests (72 forks), C++ ctest 760/760
  (`-j72`), Turbo C++ 56/56 programs in parallel; 93/93 images and the
  `--stats` counts equal to HEAD in the three ports; `checkTurboCpp.py`
  0 findings on the 24 changed Turbo C++ files.
- RenderPark TypeScript subset (`typescript/scripts/vitralSubset.txt`):
  - `BinnedSahHierarchyNode.ts` is removed.
  - `ArrayAllocator.ts`, `HeapArrayAllocator.ts` and `RaytraceCounters.ts`
    are added.
  - The refresh leaves 242 files identical to VITRAL, and no listed file
    imports an unlisted one. `SharedRegion` and `SharedArrayAllocator` are
    not listed yet; they join with main step 10.

### Main step 5 in TypeScript (2026-11-29)

Not tested yet, by the owner's order (the TypeScript tests run with main
step 6). `tsc --noEmit` of the new spec, `npm run build` (base, fs, webgl)
and `npm run lint` pass; the RenderPark TypeScript subset is refreshed
(242 files identical) and builds.

- Strict mode: `ObjectGraphTransfer.encode(root, requireSharedFromBytes)`.
  - When the threshold is given, a typed array, array buffer or data view
    of at least that many bytes that is not over a `SharedArrayBuffer`
    fails the encoding, naming its path, its size and the threshold.
  - Null, the default, keeps the previous behavior.
  - A bare `SharedArrayBuffer` in a graph is now carried as a buffer;
    before it fell through to the object branch and failed as an unlisted
    class.
  - `WorkerTransferValue` lists `SharedArrayBuffer`.
- `encodeSimpleSceneSnapshot(snapshot, requireSharedFromBytes)` passes the
  threshold on.
- Note in `SimpleSceneSnapshotTransfer`:
  - Expected to be shared: the arrays that go through `ArrayAllocator`
    (mesh vertex and triangle arrays, BVH nodes and `primitiveOrder`,
    `leafVertices`, the frozen grid arrays, images, `ZBuffer`, `NormalMap`,
    the heights of `HeightFieldSolid` and the slices of `VoxelVolume`).
  - Copied, being small or not typed arrays: vertex selections (a `boolean[]`),
    `vertexBounds`, `preparedBounds`, the triangle boxes of
    `GridTriangleHierarchy`, the half-edge graph, matrices, materials, lights
    and the camera.
  - Workers read the shared arrays and do not write them.
- Test `fs/src/test/java/concurrent/SharedSceneTransferWorkers.spec.ts`
  (real `node:worker_threads` that load the compiled `@vitral/base`, as
  `SharedSynchronizationWorkers.spec.ts`).
  - A 16 x 16 quad mesh (289 vertices, 512 triangles) is built with a
    `SharedArrayAllocator` over a `SharedRegion`; the BVH is prepared
    (`WALD2007_BINNED_SAH`) and the snapshot is encoded in strict mode from
    1 KiB.
  - One worker decodes it and writes vertex 0; another decodes the same
    descriptor, waits on an `Atomics` word and reads the value. The owner
    reads it too.
  - Platform check (Node 24.21): a view over a growable `SharedArrayBuffer`
    in `workerData` arrives shared and growable, and a write in the worker
    is seen by the main thread.

### Main step 6 in TypeScript (2026-11-29)

- `ParallelRaytracer` shared memory mode (`SharedMemorySupport.isAvailable()`
  and `setSharedMemoryEnabled(true)`, the default; `isSharedMemoryUsed()`):
  - One request per worker per `execute`; the bands are a table
    (`PARALLEL_RAYTRACER_BAND_FIELDS` = 4 integers: startX, startY, width,
    height), taken through a `SharedCounter` (`ParallelRaytracerBandControl`
    `NEXT_BAND`); progress is the `ROWS_DONE` word, read by the owner with
    `Atomics.waitAsync` or by polling every 50 ms.
  - The image and the depth buffer are written in place: the caller's when
    already shared, otherwise internal shared ones copied back at the end.
    They reach the workers as a small `ObjectGraphTransfer`
    (`ParallelRaytracerSharedOutput.ts`, strict from 1 byte).
  - The scene version changes only when the descriptor (`!==`) or the image
    size changes; scene and output versions are tracked per worker.
  - The band per message mode stays as the fallback.
- Tests (all in parallel): base 1313 passed (10 skipped, the explicit skips of
  the polyhedral boolean specs), fs 47. The stress test now runs on real
  workers (`NodeWorkerExecutor` over a `data:` worker module, structures in
  a `SharedArrayAllocator`): 4/4 in 145 s, peak RSS 12.6 GiB.
- Fallback check (cow, 80 x 60): both modes give the serial image and depth
  exactly; 48 requests in band mode, 6 in shared mode.
- Images: 15 scenes with `--parallel` identical to Java HEAD before the gate
  was stopped (by the owner's order, simple scenes only); RSS 5.5 to 9 GiB,
  dominated by the 72 workers, each holding its own scene read from the file
  and its isolate.
- The web app had no COOP/COEP yet: the browser used the fallback (step 8).

### Main step 7 (2026-11-29)

- `setArrayAllocator` now moves the arrays an object already holds, in the
  four ports, as `ZBuffer` and `HeightFieldSolid` already did:
  `TriangleMesh` (vertex positions, normals, binormals, tangents, colors,
  uvs, triangle normals and indexes; vertex selections stay),
  `NormalMap`, `VoxelVolume` (each slice), and the image subclasses
  `RGBImageUncompressed`, `RGBAImageUncompressed`,
  `IndexedColorImageUncompressed`, `RGBImageFloatUncompressed` (an override
  after `Image::setArrayAllocator`, which becomes `virtual` in C++ and Turbo
  C++). A built acceleration structure keeps its arrays: set the allocator
  before preparing.
- TypeScript only:
  - `allocateSimpleSceneSnapshotIn(snapshot, allocator)`
    (`SimpleSceneSnapshotTransfer`): moves the geometries of the bodies
    (meshes, also inside groups, height fields, voxel volumes), their
    textures and normal maps and the background images; objects already on
    the allocator are left as they are.
  - `NormalMapTexture` keeps its float samples through the allocator of the
    image (`getFloatSamples()`; Java keeps a direct `FloatBuffer`); before,
    the 12 MiB of `bumpMapping` failed the strict encoding.
  - Statistics: a request with `statistics: true` makes the worker return
    what it counted (`RaytraceStatistics.exportTotals` difference), and the
    owner adds it (`addTotals`) unless the worker is its own realm
    (`getRealmId`).
  - `RaytracerSimple --parallel`: after the import, the scene goes to a
    `SharedArrayAllocator`, the structures are built once into it, and the
    snapshot is encoded in strict mode from 64 KiB (on failure it warns and
    copies). `RaytracerTileWorker` decodes it instead of reading the file.
- Four-port gate, all in parallel: TypeScript base 1313 and fs 47; Java 1300
  tests, 0 failures; C++ ctest 760/760; Turbo C++ 56/56, `checkTurboCpp.py`
  0 findings in the 15 changed files; 18 images (balls, cow, bezier_patches,
  bumpMapping, heightfield_terrain, cubemap x 3 methods) with `--parallel`
  identical to HEAD in Java, C++ and Turbo C++, with `--stats` equal to HEAD
  (the comparison left out the `RayHit instances` line).
- TypeScript, 72 workers, `--parallel --stats`, one run at a time, images
  against Java HEAD:

  | Scene, method | Image | Wall | Peak RSS |
  | --- | --- | --- | --- |
  | balls, wald2007 | identical | 12.2 s | 5.7 GiB |
  | cow, wald2007 | identical | 8.4 s | 6.7 GiB |
  | cow, voxel | identical | 8.7 s | 7.1 GiB |
  | cow, bruteforce | identical | 19.9 s | 6.3 GiB |
  | bezier_patches, wald2007 | identical | 16.8 s | 6.0 GiB |
  | heightfield_terrain, wald2007 | identical | 8.6 s | 6.0 GiB |
  | cubemap, wald2007 | identical | 7.6 s | 5.8 GiB |
  | bumpMapping, wald2007 | identical | 8.4 s | 5.9 GiB |
  | quadmesh_test, voxel | identical | 18.5 s | 6.7 GiB |
  | csg_lens, wald2007 | identical | 17.7 s | 6.2 GiB |
  | balls_cowobj, wald2007 | identical | 14.9 s | 6.7 GiB |
  | balls_cowobj, voxel | identical | 15.8 s | 7.4 GiB |

  `runEfficiencyTest.sh --parallel` (balls): 10.2 s, 5.6 GiB. With such small
  scenes the RSS is the 72 isolates (about 80 MiB each), so sharing saves
  little here (step 6: 5.5 to 9 GiB); the gain is expected in RenderPark.
- Statistics against Java: rays, traversals, object tests and both
  traversal levels are equal. `Ray.withT calls` and `RayHit instances`
  differ from Java already in the serial TypeScript run, and the parallel run
  adds 1633 `RayHit instances` to the serial one in every scene (a constant,
  not explained yet).

### Main step 8 in TypeScript (2026-11-29)

- `run.sh` and the `serve` options of `angular.json` send
  `Cross-Origin-Opener-Policy: same-origin`,
  `Cross-Origin-Embedder-Policy: require-corp` and
  `Cross-Origin-Resource-Policy: cross-origin`. Every resource of the page is
  same-origin (no other deployment configuration exists in the repository).
- `WebSceneRaytracingBackend`, when `SharedMemorySupport.isAvailable()`:
  - before a frame, `allocateSimpleSceneSnapshotIn` moves the scene to the
    current `SharedRegion`; objects already there are reused by reference
    (a frame renders a frozen scene);
  - the structures are built on the page, once, into the same region, and
    the workers decode a small graph (strict from 64 KiB, with a copying
    fallback);
  - what the editor creates later in those objects goes to the same region,
    which only grows; above twice what the last compaction left (and at
    least 64 MiB) the next frame moves its scene to a new region and rebuilds
    its structures there;
  - a region is released as a whole by the garbage collector, never per
    object, and is not cleared for reuse: the objects belong to the editable
    scene, and a body left out of one frame keeps its arrays in the older
    region (a deviation from "releasing is a region-level `clear`").
  - Otherwise every frame copies the snapshot, as before.
- Check: the Chrome extension available is on another computer, where the
  page is not a secure context (no isolation possible), so a local headless
  Chrome is driven through the DevTools protocol and the editor's
  `window.vitralEditorMCP` (`render.raytrace_png`, 640 x 480, default
  scene). The copy mode is the same page with COOP/COEP removed from the
  document response.

  | Mode | `crossOriginIsolated` | Frames (ms) | Chrome PSS after the frames |
  | --- | --- | --- | --- |
  | shared | true | 436, 147, 161 | 679 to 688 MiB |
  | copy | false | 550, 150, 152 | 697 to 709 MiB |

  The PNGs of the two modes are identical, also when a sphere and a cube are
  created between frames (`gui.command`). `measureUserAgentSpecificMemory`
  in shared mode: 73 MiB (workers 40, page 35). No strict mode warning. The
  compaction path was not exercised (the default scene does not reach
  64 MiB). Step 0 recorded no editor numbers; the copy mode is the
  baseline.

### Main step 9 in TypeScript (2026-11-29)

New in `common/memoryManagement`, over an `ArrayAllocator` (shared with a
`SharedArrayAllocator`, ordinary arrays with the heap allocator, the
fallback):

- `SharedTable`: schema of `f64`/`f32`/`i32`/`u8` columns with an arity;
  header words (`ROW_COUNT`, `CAPACITY`, `FREE_HEAD`, `LAYOUT_VERSION`);
  `allocate`, `free`, `clear`, `expand` as `MemoryPool` (the last freed row
  first, rows zero-filled) and `allocateRows(count)` for the serial commit of
  staged records; `describe()` / `attach()` (attached tables read and write
  cells and can not allocate; `isCurrent()` turns false after `expand`).
  References, polymorphic references, lists and strings are conventions over
  the columns (documented in the class).
- `SharedStringTable`: UTF-8 bytes plus offsets, `add`, `intern`, `get`
  (copies to the heap before decoding), `describe()` / `attach()`.
- `SharedKindRegistry`: kind tags by position in an agreed class list.
- `SharedTableHandles`: per-thread handles created on first use and cached
  by row.
- Tests: `base/src/test/vsdk/toolkit/common/memoryManagement/SharedTable.spec.ts`
  (10) and `fs/src/test/java/concurrent/SharedTableWorkers.spec.ts` (4
  `worker_threads` attach a 1000 row table and its strings, each writes its
  rows, the owner reads every write). Full suites in parallel: base 1323
  passed (10 skipped), fs 48; lint, the web app build and the example build
  pass.
- No Java or C++ counterpart: section 3 asks for the tables in every port,
  but no VITRAL code uses them yet (the `PolyhedralBoundedSolid` candidate
  is only for when measurements show it matters, and the step 7 runs show the
  bulk arrays dominate). Their first user is RenderPark (step 10), whose data
  layout changes follow the C++-first rule.

### Main steps 10 to 12: work breakdown (2026-11-29)

By the owner's order the gates (golden images, RenderPark corpus, image
comparisons) run only at the end of the plan; until then every change is
checked by compilation only. Step 10 alone does not remove the replica
import: a TypeScript replica runs the program to hold the Galerkin state
(elements and links), so the scene can stop being imported in the workers
only once that state is shared (step 11). The order is therefore step 11.1
in C++ first (governing plan rule: data layout changes are cross-port and
start in C++), then the other ports 1:1, then steps 10, 11.2, 11.3 and 12 in
TypeScript.

1. **11.1a** Encapsulate `Interaction`: private fields with getters and
   setters (`getReceiverElement`, `getSourceElement`, `getK`,
   `setCoefficients(K, owns)`, `getDeltaK`, the basis and cubature counts,
   `getVisibility`). No change of behavior; the callers stop depending on the
   storage.
2. **11.1b** Encapsulate the solver fields of `Element` and `GalerkinElement`
   (radiance arrays, hierarchy links, interaction list, potentials, basis
   sizes) the same way.
3. **11.1c** Links in a flat table (`GalerkinLinkTable`): receiver and source
   element numbers, coefficient offset, `deltaK`, visibility and counts as
   columns over VITRAL's `ArrayAllocator`; `Interaction` becomes a handle of
   one row; element interaction lists hold row numbers.
4. **11.1d** Elements in a flat table (`GalerkinElementTable`), the layout of
   `doc/gpuPlanResidentSolver.md`; `GalerkinElement` becomes a handle.
5. Java, Turbo C++ and TypeScript 1:1 for 11.1a to 11.1d (TypeScript tables
   in a `SharedRegion`).
6. Step 10 (scene input shared), 11.2 (parallel Jacobi over the shared
   state, serial-order commit), 11.3 (Random Walk final tracing over the
   shared solution), 12 (remove the replicas), then all the gates and the
   soda exit criterion.

### Step 11.1a and 11.1b in C++ (2026-11-29)

- `Interaction`: the fields are private; accessors `getReceiverElement`,
  `setReceiverElement`, `getSourceElement`, `setSourceElement`, `getK`
  (const and non-const), `setCoefficients(coefficients, owns)` (replaces
  the direct writes of `K` and `ownsK` by the users of a coefficients
  pool), `getDeltaK`, `setDeltaK`, the basis and cubature counts and
  `getVisibility` / `setVisibility`.
- `Element`: every field is private, with a getter and a setter of the same
  name (`getEd` and `getRd` return a const reference; the radiance arrays,
  the hierarchy links and `getTransformToParent` return the pointers).
- `GalerkinElement`: every field is private, with a getter and a setter.
- The callers (101 files touched in `cpp/`, together with the subset
  refresh) were rewritten by a compiler-driven script: each private access
  became a getter, `x = v` a setter, `x op= v` `setX(getX() op (v))` (the same
  IEEE operation); the chained assignment of the patch constructor, the
  multi-line assignments and the coefficient pools were rewritten by hand.
- Check: `cmake --build` of `cpp/` (rpkBase, rpkOpenGL1, rpk) without errors.
  Gates at the end of the plan.
- `StochasticRadiosityElement` keeps its own public fields: it is not part of
  the Galerkin state of step 11.

### Step 11.1c in C++ (2026-11-29)

Owner decision: rows plus handle.

- `galerkin/GalerkinElementRegistry`: the elements of a solve by number. Each
  `GalerkinElement` registers itself in the registry of its state when it is
  created (`getNumber()`) and leaves it when destroyed. Fixed-size chunks
  that never move; `add` takes a lock (the workers of a parallel Jacobi
  iteration subdivide elements), `get` does not.
- `galerkin/GalerkinLinkTable`: one row per link, with columns over
  `ArrayAllocator` (receiver and source element numbers, coupling
  coefficients with a fixed count per row, the square of the largest basis
  size of the basis type of the solve, `deltaK`, visibility, basis and
  cubature counts). Chunks of 16384 rows that never move, so handles and
  coefficient pointers stay valid while rows are allocated; `allocate` (a
  cleared row, the last released first) and `release` take a lock.
- `Interaction` is the handle of a row: the table keeps one handle per row,
  so `Interaction *` stays valid while its row is allocated, and the lists of
  links (`GalerkinElement::getInteractions`, the items and transports of the
  parallel Jacobi iteration, the debug tools) keep `Interaction *`; they move
  to row numbers with the element table (11.1d). Handles are not copyable.
  `create` replaces the counted constructor, `createWork` / `releaseWork` the
  links under construction that lived on the stack with coefficients from a
  pool, `release` the deletes of the hierarchy destruction.
- `GalerkinState::prepareLinks()` creates the table when the method is
  initialized (`GalerkinRadianceMethod::initialize`, after
  `initializeBasis`); a table of the same basis type is kept.
- Removed: the static coefficient pools of `LinkingSimpleStrategy` and
  `HierarchicalRefinementStrategy`, the per-worker pool of the parallel
  Jacobi iteration and `RefinementWorkspace::getCoefficientsPool`.
- The rows given to the workers of a parallel iteration, and the element
  numbers of the elements they subdivide, depend on thread timing; neither is
  observable (no code iterates the table by row, and the element ids of the
  output are still given in serial order at the commit).
- Check: `cmake --build` of `cpp/` without errors. Not run yet (gates at the
  end of the plan).

### Step 11.1d in C++ (2026-11-29)

- `galerkin/GalerkinElementTable` replaces `GalerkinElementRegistry`: one row
  per element number, chunks of 16384 rows that never move, columns over
  `ArrayAllocator`: `radiance` and `receivedRadiance` (a fixed number of
  colours per row, the largest basis size of the basis type: 1, 3, 6 or 10),
  `unShotRadiance` (allocated per chunk on first use, with a
  `hasUnShotRadiance` flag column), `ed`, `rd`, `area`, `minimumArea`,
  `blockerSize`, the four potentials, `flags`, `basisSize`, `basisUsed`,
  `childNumber`, `numberOfPatches`, `parent` and `firstRegularChild`
  (numbers, -1 for none), and the handle of each number. `reserve(count)`
  gives consecutive cleared rows (the four regular children are `reserve(4)`,
  so they are consecutive as in `doc/gpuPlanResidentSolver.md`); `attach`,
  `release`; numbers are never reused. The colour columns are `double`
  arrays with `ColorRgb` objects built over them, so `getRadiance()` still
  returns a `ColorRgb *`.
- `GalerkinElement` is the handle of a row: it overrides the `Element`
  accessors (now virtual; the `Element` fields remain the storage of
  `StochasticRadiosityElement`) with final ones that read the table; the
  Galerkin getters and setters keep their names. `setRadiance`,
  `setReceivedRadiance` and `setUnShotRadiance` are fatal (the coefficients
  live in the table). `reAllocCoefficients` works in place with the same
  result as the old reallocate and copy. Handles are still created with `new`
  (stable pointers; the generic `delete Element *` paths are unchanged).
  Stay as handle fields: `patch`, `geometry`, `galerkinState`, the generic
  `Element` hierarchy pointers and lists, `id` (given in serial order at the
  parallel commit), `transformToParent`, `className`.
- The links of an element are link row numbers: `getInteractions()` gives way
  to `getNumberOfInteractions`, `getInteraction(index)`, `addInteraction`,
  `setInteraction`, `truncateInteractions`, with the same order and
  compaction.
- `GalerkinState`: `prepareElements()` (lazy, from the public element
  constructors; replaced only when no element is alive), `getElements()`,
  `basisSizeOf(type)`; `prepareLinks()` keyed on coefficients and element
  table; `GalerkinLinkTable` takes the element table.
- Fixed on the way: `GalerkinRadianceMethod::terminate` deleted the top
  cluster twice (once inside `galerkinDestroyClusterHierarchy`).
- Not built: `testsuite/ContractCases/ClusterColorContract.cpp` uses the old
  public fields since 11.1b; it is outside the build and is left for the
  gate phase.
- Check: `cmake --build cpp/build` without errors or warnings. Not run.

### Step 11.1 in Java, Turbo C++ and TypeScript (2026-11-29)

Done by one agent per port, following the C++ design with the same names
(`GalerkinLinkTable`, `GalerkinElementTable`, `Interaction` and
`GalerkinElement` as row handles, `prepareLinks`, `prepareElements`,
`basisSizeOf`, `coefficientsPerLink`, the five link list methods,
`reserve(4)` for the regular children, in-place `reAllocCoefficients`, the
coefficient pools removed). Every port compiles; nothing was run.

- Java (`gradle :rpkBase:classes`, `:rpkOpenGL1:classes`, the RenderPark
  app, `:rpkBase:testClasses`; `classAudit.py`). Differences:
  - the radiance columns are object columns, one `ColorRgb[]` per row
    (Java has no view of `ColorRgb` over a `double[]`); Ed and Rd are three
    doubles each, and `getEd`/`getRd` build an immutable `ColorRgb`;
  - `Interaction.getK(index)` / `setK(index, value)` instead of a pointer;
  - `GalerkinElement.destroy()` stands in for the destructor (releases the
    link rows, the children and the element row; idempotent);
  - visibility and counts stay `byte`; growable `int[]` lists instead of
    boxed lists;
  - Java's previous initial values (minimum area, number of patches, child
    number, `basisUsed`) and its un-shot radiance on every element are kept,
    as before this step.
- Turbo C++ (Linux build of `vitral-turboc`, `rpkBase-turboc`, `rpk`;
  `checkTurboCpp.py` and `checkIncludeGuards.py` without new findings). New
  8.3 names `GAELTABL` and `GALITABL` in `turboc/mappings.csv`. Differences:
  - accessor names shortened to 31 characters (`getNumOBasisFnctnORecv`,
    `getNumOBasisFnctnOSrc`, `getNumORecvCbtrPstns`);
  - no parallel Jacobi in the port, so no `uncountedDuplicate`;
  - C++98 dialect (`NULL`, `static const`, private copy constructors, no
    `final`, `initializeCommon` instead of delegating constructors);
  - `ColorRgbMutable` colours (the port's radiance type); placement new
    except under `__TURBOC__`;
  - smaller chunks under `__TURBOC__` (64 link rows, 256 element rows, at
    most 64 KB per allocation, numbers in a 16-bit `int`); the Linux build
    keeps 16384;
  - the top cluster double delete in `terminate` fixed as in C++.
- TypeScript (`npx tsc -p tsconfig.check.json`, `npm run build`).
  Differences:
  - the colour columns are object columns (`ColorRgbMutable[]` per row, and
    one object per row for Ed and Rd): the TypeScript solver mutates them in
    place and children share their parent's Ed and Rd objects, so fresh
    objects from a `Float64Array` would change results;
  - `getK()` returns a `Float64Array` view cached per handle;
  - `GalerkinElement.destroy()` as in Java; previous TypeScript initial
    values and un-shot radiance kept;
  - the replay of the parallel Jacobi records takes a work row of the
    replica's own table.
- The TypeScript VITRAL subset lacked the shared memory classes:
  `SharedArrayAllocator`, `SharedRegion`, `SharedTable`, `SharedStringTable`
  and `SharedTableHandles` were added to `typescript/scripts/vitralSubset.txt`
  and copied (247 files identical); the RenderPark TypeScript build passes.

Before step 11.2, the TypeScript colour columns must become `Float64Array`
cells: about 101 call sites in 14 Galerkin files (in-place colour mutations
through a view, slot assignments as copies, `GalerkinBasis` and the
transport loops taking a column and an offset, Ed and Rd shared between
parent and children turned into value copies, the un-shot length checks of
`ShootingStrategy` turned into `hasUnShotRadiance`).

### TypeScript colour columns as `Float64Array` cells (2026-11-29)

- `GalerkinElementTable` (TypeScript): radiance, received and un-shot
  radiance are `Float64Array` columns (three doubles per coefficient,
  `coefficientsPerElement` per row; the un-shot column of a chunk is
  allocated on first use, gated by `hasUnShotRadiance`); Ed and Rd are
  three-double columns; all through the `ArrayAllocator`. The object columns
  are gone; `setEd` and `setRd` copy values.
- New `common/color/ColorRgbCell.ts`: a `ColorRgbMutable` over
  `(Float64Array, offset)` (prototype accessors for r, g, b), so the colour
  arithmetic of `GalerkinBasis`, gathering, transport, `ClusterTraversal`,
  form factors, shooting and the visitors runs unchanged on the cells.
  `ColorRgbMutable` declares its components (`declare public`) and accepts
  `ColorRgbMutable.NO_COMPONENTS` for subclasses.
- `GalerkinElement` builds its views once (Ed, Rd, and one view per
  coefficient, resized by `reAllocCoefficients`): no allocation per access.
- Ed and Rd given to the regular children are value copies. Audit of the
  whole TypeScript tree: no Ed or Rd of a `GalerkinElement` is mutated after
  its children exist (the mutations are in the element constructor, on
  clusters, which are never regularly subdivided, or on
  `StochasticRadiosityElement`, which keeps its own fields).
- `GalerkinBasis.pull` (non-regular branch, which logs an error and is not
  reached by Galerkin) copies the child's colour instead of sharing it.
- `ShootingStrategy` tests `hasUnShotRadiance()`.
- Risk to measure at the gates: the colour call sites see two shapes
  (`ColorRgbMutable` and `ColorRgbCell`), polymorphic for V8.
- Check: `npx tsc -p tsconfig.check.json` and `npm run build` pass. Not run.

Remaining JavaScript-only state of the tables before step 11.2: the handle
objects, the per-element lists of link rows, and the `Element` object
references (patch, geometry, parent and children, `transformToParent`).

### TypeScript aligned to C++ (2026-11-29)

Owner's rule: C++ is the reference; Java and TypeScript mirror it 1:1 as far
as the language allows (Turbo C++ keeps its accepted deviations). The
TypeScript Galerkin code was aligned to C++ (builds, not run; output changes
against the old TypeScript images are expected and judged against the C++
goldens at the gates):

- element constructors as in C++ (childNumber `NOT_A_REGULAR_SUB_ELEMENT`,
  numberOfPatches 1, minimumArea `Double.MAX_VALUE`, ids, order of the
  cluster Rd); `basisUsed` starts at 0 and is only lowered in
  `reAllocCoefficients`; an unknown basis type is fatal;
- un-shot radiance only for South-well, with the C++ initialisation;
- `coefficientsPerElement` views per element; `radianceAtPoint` and `push`
  loop over `basisSize`; push and pull skip filter terms with
  |f| <= `EPSILON`; the zero-area guards C++ does not have are removed;
- Ed and Rd copied to the regular children; subdividing a cluster is fatal;
- `patchInit` with constant radiance, `constantRadiance` and
  `ambientRadiance` copied from the statistics, and
  `clusterRadianceToSamplePoint` returning a copy, all as in C++;
- `ShootingStrategy` reads the un-shot radiance without the TypeScript
  guards; `destroy()` decrements the element counters; `countCreated` and
  `interactionDestroy` without the TypeScript null checks.

Remaining deviations: colour views (`ColorRgbCell`) instead of placement
objects, `getK()` as a cached `Float64Array` view, `destroy()` for the
destructor, the unused `Element` colour fields, a few entry null guards in
`GalerkinBasis` and `GalerkinRadianceMethod`, and the replica architecture
(no locks, replay of work rows), which step 11.2 removes.

### Java aligned to C++ (2026-11-29)

Same rule as for TypeScript. Java compiles (gradle classes and test classes,
`classAudit.py`); not run; output changes against the old Java images are
expected and judged against the C++ goldens.

- Colours as in C++: radiance, received and un-shot radiance are `double`
  columns of `GalerkinElementTable` (un-shot allocated per chunk on first
  use), Ed and Rd three-double columns; new
  `common/color/ColorRgbCell.java`, a view over `(double[], offset)` with the
  `ColorRgb` arithmetic in the same order; `GalerkinElement` builds its views
  once; `GalerkinBasis` and `ColorRgbMath` work on `ColorRgbCell[]`.
- Aligned to C++: un-shot radiance only for South-well; `basisUsed` from 0;
  `radianceAtPoint`, `push`, `pull` and the push-pull recursion looping over
  basis sizes without length caps and with the C++ guards only; element
  constructors and their order; `reAllocCoefficients` line by line (unknown
  basis fatal); cluster subdivision fatal; Ed and Rd copied to children;
  `destroy()` decrements the element counters; `clusterInit`,
  `patchAddClusterChild`, `patchInit` (constant radiance), `initialize`
  (colours copied), `clusterRadianceToSamplePoint` (copies; ORIENTED without
  the area guard) and `sourceClusterRadiance` as in C++.
- Remaining deviations (language): `ColorRgbCell` as a class of its own (the
  VITRAL Java `ColorRgb` is final and immutable), so writes are `.set(...)`
  and value copies `.toColorRgb()`; the colour fields and accessors of
  `Element` moved to `StochasticRadiosityElement` (Java cannot override the
  return type); `int[]` link lists; `getK(index)`; `destroy()` (idempotent);
  `byte` types. `freeClusterElements` (called at application exit) only
  clears its list where C++ deletes the elements; not observable.

### Step 11.1e: element link lists in a table (design, 2026-11-29)

The last JavaScript-only part of the Galerkin state that 11.2 must share is
the list of links of each element (today a growable list of link rows per
handle). It becomes a table with the same index based operations, so the
callers (append, read and write by index, truncate after compaction) and the
order of the links stay as they are.

- `galerkin/GalerkinLinkListTable`, owned by `GalerkinState`
  (`getLinkLists()`, created by `prepareElements` together with the element
  table, over the same `ArrayAllocator`).
- Per element number (chunks of `1 << 14` rows that never move, as the
  element table): `segmentClass` (uint8, `NO_SEGMENT` = 255),
  `segment` (int32) and `size` (int32).
- Segments: class `k` holds `1 << k` link rows, from `MINIMUM_CLASS` = 2 to
  `MAXIMUM_CLASS` = 30; the segments of class `k` live in chunks of
  `max(1, SEGMENT_CHUNK_CELLS >> k)` segments, `SEGMENT_CHUNK_CELLS` =
  `1 << 16` int32 cells, with a directory of `MAXIMUM_SEGMENT_CHUNKS` =
  `1 << 14` chunk pointers per class allocated upfront. Free segments of a
  class are reused last released first.
- Operations: `getSize(element)`, `get(element, index)`,
  `set(element, index, linkRow)`, `add(element, linkRow)` (when full, a
  segment of the next class, the rows copied, the old segment freed),
  `truncate(element, size)` (keeps the segment), `release(element)` (frees
  the segment); a reserved element row starts with no segment. Segment
  allocation and freeing take the lock of the table; reads take none. Two
  threads never change the list of the same element at the same time.
- `GalerkinElement` keeps its five methods (`getNumberOfInteractions`,
  `getInteraction`, `addInteraction`, `setInteraction`,
  `truncateInteractions`) delegating to the table; its own list field goes
  away; the destructor (Java and TypeScript `destroy()`) releases the link
  rows and then the list.
- Turbo C++: the same classes, smaller chunks under `__TURBOC__` (64 KB per
  allocation), and the largest class bounded by what a 16-bit `int` indexes.

### Step 11.1e in C++ (2026-11-29)

- `galerkin/GalerkinLinkListTable.h/.cpp` as designed above (constants
  `CHUNK_BITS` 14, `MAXIMUM_CHUNKS` `1 << 16`, `NO_SEGMENT` 255, classes 2 to
  30, `SEGMENT_CHUNK_CELLS` `1 << 16`, `MAXIMUM_SEGMENT_CHUNKS` `1 << 14`;
  past class 30 is fatal). Deviations from the design, mirrored by the other
  ports: `prepare(element)` gives an element an empty list and allocates its
  chunk of columns (under the lock) from the private `GalerkinElement`
  constructor, since reads take no lock; `truncate` only shrinks; the handle
  keeps a `linkLists` pointer. `GalerkinState::prepareElements` creates and
  replaces the table with the element table.
- Thread safety in parallel Jacobi, checked and written in the class
  comment: workers never change a list (in the parallel path
  `hierarchicRefinementStoreInteraction` only records a new link event; the
  destruction of refined links is left to the commit); they only subdivide,
  under `subdivisionLock`, and the children start with empty lists;
  `addInteraction` and the compaction run only at the serial commit; light
  transport never touches the lists.
- No caller changed. Check: `cmake --build cpp/build` without errors or
  warnings. Not run.

### Step 11.1e in Turbo C++ (2026-11-29)

`GalerkinLinkListTable` (8.3 name `GALLTABL`) rewritten from the C++ files,
with `prepare`, the shrinking `truncate` and the `linkLists` pointer of the
handle (set in `initializeCommon`, `prepare` before `attach`). Under
`__TURBOC__` the constants are smaller (element chunks of 256 rows and 127
chunks, `SEGMENT_CHUNK_CELLS` `1 << 14`, `MAXIMUM_CLASS` 14, 7 segment chunks
per class: 64 KB per allocation and 16-bit `int` indexes); the Linux build
keeps the C++ values. Check: Linux build, `checkTurboCpp.py`,
`checkIncludeGuards.py`, `classAudit.py` without new findings. Not run.
Turbo C++ is done with step 11 (it has no parallel Jacobi, so 11.2 and 11.3
do not apply).

### Step 11.1e and Galerkin parity audit in Java (2026-11-29)

- `GalerkinLinkListTable.java` as in C++ (same constants, `prepare`,
  shrinking `truncate`, the `linkLists` field of the handle); `destroy()`
  releases the link rows and then the list.
- Line by line audit of `java/rpkBase/.../galerkin/**` against C++, with every
  divergence that is not a language limit aligned. The ones that may change
  Java images: the South-well importance term of
  `hierarchicRefinementApproximationError` (missing in Java); the
  multi-resolution visibility of `FormFactorClusteredStrategy` (a stub that
  returned 1 in Java, now ported); `computeAreaToAreaFormFactorVisibility` in
  the C++ order; the C++ form of `hierarchicRefinementEvaluateInteraction`
  (NaN errors); the Java-only branch of the two regular subdivision
  functions (no children: transport and return, skipping the uncull and the
  candidate list restore) removed; the Java cycle guard of the refinement
  recursion removed; `initPolygon` sets the dominant axis index;
  `freeClusterElements` destroys the hierarchy elements; Java-only null and
  zero guards removed across the solver, `Shaft` and `ShadowCache`; the
  default cases of the switches fatal as in C++.
- Remaining deviations (language or text output): `getK(index)`,
  `destroy()`, `byte` types, `ColorRgbCell`, the `Element` colour fields in
  `StochasticRadiosityElement`, `int[]` stacks, try/finally locks,
  one-element arrays for out parameters, `ownerOf` hashing the element id
  instead of the pointer (owner thread only, not the order of the sums),
  `%g` of `String.format` in the VRML text, "static context" in Logger
  messages.
- Check: gradle classes and test classes, `classAudit.py`. Not run.

C++ bug found by the audit and fixed in C++ and Turbo C++:
`LinkingSimpleStrategy::createInitialLink` culled the shaft into the list it
was iterating (`doCulling(oldCandidateList, *candidateList, ...)` with both
the same list, from a952f7191): the scene's clustered geometry list grew
while being traversed, and the link was then tested against the new empty
list. It now culls into `arr`, as `createInitialLinks` and the Java and
TypeScript ports do. The path runs only without clustering
(`-gr-no-clustering`, `GatheringSimpleStrategy`), which no golden scene uses,
so the goldens are not affected. Check: both builds pass.

### Step 11.1e and step 11.2 in TypeScript (2026-11-29)

- 11.1e: `GalerkinLinkListTable.ts` as in C++ (same constants, `prepare`,
  shrinking `truncate`, `linkLists` of the handle), plus the attach methods
  the workers need.
- 11.2, coded, builds (`npx tsc -p tsconfig.check.json`, `npm run build`),
  not run:
  - `RefinementWorkers.prepareAllocator(state)` (from `createPatchData` and
    `ClusterCreationStrategy`, before the first element) puts the element,
    link and link list tables on a `SharedArrayAllocator(new SharedRegion())`
    in parallel Jacobi with more than one thread, a worker factory and
    shared memory; otherwise heap tables and one thread.
  - New `processing/RefinementWorkers.ts` and app
    `RefinementWorkerMain.ts`, independent of `RefinementReplicas`: a worker
    still imports the scene and initialises Galerkin as main (step 10 will
    remove this), checks that its element count equals main's, rebinds its
    initial handles to the attached tables and then serves refinement
    phases.
  - Every iteration main posts the chunks that are new on a Node
    `BroadcastChannel` (SharedArrayBuffer views, so nothing is copied); a
    sequence word tells the workers how many layouts to drain
    (`receiveMessageOnPort`). Workers make transient handles on demand for
    rows they have not seen (`ATTACHED` mode, built from the columns) and
    forget them after each phase.
  - Refinement phase: items as link rows in serial post-order; all threads
    take items through the `SharedCounter` (forks through the locked
    stack); a thread subdivides into its own scratch element table (numbers
    from `1 << 30`, `UNCOMMITTED` mode) and takes work links from a scratch
    link table, writing only its record (elements named by nearest shared
    number, depth and child path). After the barrier the main thread alone
    commits in serial order (real `regularSubDivide`, `reserve(4)`, link
    rows, list appends, group compaction, light transport); the replay in
    every replica is gone. Element numbers, ids, list order and every
    floating point sum follow the serial order.
  - Node only (`BroadcastChannel`, `receiveMessageOnPort`); browsers fall
    back to one thread.
  - Known limits: chunks are published once (a later lazy un-shot column of
    a published chunk is not re-sent; only South-well uses it, and it does
    not run parallel Jacobi); `ATTACHED` handle id = number + 1; handle
    arrays of about 128 KB per attached element chunk per worker.
- 11.3 not done: Random Walk final tracing still uses `RefinementReplicas`;
  it needs `StochasticRadiosityElement` in flat shared tables, rebinding
  handles and a tracing worker over the finished solution, and the shared
  scene of step 10.
- Memory per worker after 11.2: a private scene import and the initial
  elements (dominant), about 8 bytes per shared element row of handle
  arrays, one phase of transient handles, scratch tables (a few MB), the
  young generation. The golden suite at 72 threads is expected to fit; soda
  needs step 10.

### First run of steps 11.2 and 10 in TypeScript (2026-11-29, owner's order)

Step 10 (workers rebuild the scene from shared flat arrays sent by main, no
MGF import nor Galerkin initialisation in the workers; the acceleration
structure is rebuilt in each worker from the same face boxes) is active in
the tree. Cube, Jacobi, 11 iterations, peak RSS and PSS summed over the
process tree (sampled every 0.25 s):

| Run | Wall | Peak RSS | Peak PSS | Image against the C++ golden |
| --- | --- | --- | --- | --- |
| `-gr-iteration-method jacobi` (serial) | 10.0 s | 0.78 GB | 0.72 GB | AE = 0 |
| `-gr-iteration-method parallel-jacobi -gr-threads 72` | 27.8 s | 4.39 GB | 4.19 GB | AE = 0 |

The parallel run gives the serial image bit for bit. On the cube the
memory is the fixed cost of 72 Node workers (about 49 MB each over the
serial run) and the start-up of the workers dominates the wall time; the
sharing pays off only on larger scenes (corridor, classroom, soda), not
measured yet.

### Soda in TypeScript, parallel Jacobi with 72 threads (2026-11-30, owner's order)

`08_soda` (11 iterations, `-gr-iteration-method parallel-jacobi -gr-threads
72`), with steps 11.1, 11.2 and 10 as in the tree: exit 0, wall 811 s (CPU
time reported 790 s), peak RSS 51.9 GB, peak PSS 51.7 GB summed over the
process tree (the workers are threads of one process). The memory grew with
the refinement, from 31 GB after the first minute to the peak in the last
iterations. Image against the C++ golden: AE = 2, the same pre-existing
AE = 2 of the C++ output against its golden (recorded at P2 to P5).

This meets the exit criterion of section 10 (soda in TypeScript, in
parallel with 72 threads, under the 192 GB of the host at peak RSS, with a
result comparable to C++). Before this plan the replicas needed about
5.8 GB per thread (169 GB at 24 threads); now the whole run takes 51.9 GB at
72 threads. During the run another process of the host (`llenador_ram`,
not part of the test) took up to about 65 GB; the run was not affected.
