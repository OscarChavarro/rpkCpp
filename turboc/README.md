# Turbo C++ Notes for rpkCpp

This is a legacy C++ port aimed to build on Borland Turbo C 3.0 so
project can build for DOS.

## File Renaming Workflow (Long Names vs 8.3)

Development in this repository is done with long, descriptive file names.
The Git repository keeps those long names, and CMake builds are expected to
run with those long names.

For DOS/Turbo C builds, 8.3 names are required for every file and every
folder (DOS cannot use the source tree directly: its folder depth and long
names exceed the limits of the DOS file system and tools). The tools are
adapted from VITRAL's Turbo C++ port (`turboc/scripts` of a VITRAL checkout):

- `mappings.csv`: one row per file of the DOS payload, from its long path
  (`old_path`) to its full 8.3 path (`new_path_8_3`: every folder and the file
  name, in upper case). The rows of `base/` (the VITRAL subset,
  `scripts/vitralSubset.txt`) are exactly VITRAL's rows of
  `turboc/scripts/mappings_83.csv`, so `base/` and its includes map as in
  VITRAL. The folders of `rpkBase/src/main` take the names of the same
  folders of `base/src/main` (`vsdk/toolkit` is `V/T`). The `../etc` rows map
  the scenes, which `java/io/File::toPlatformName` finds on DOS through the
  generated `NAMES83.H`.
- `scripts/map_to_83.py`: renames in place from long names to 8.3 names
  (phases: class names over 32 characters, from VITRAL's
  `class_renames_32.csv`; `#include` directives, including the ones of
  `rpkBase/` and `testsuite/` that name headers of `base/`; CRLF line ends of
  the sources; files; folders; and the generated
  `base/src/main/java/io/NAMES83.H`). Everything is planned and checked
  before the first change.
- `scripts/map_from_83.py`: restores the long names; on a tree mapped by
  `map_to_83.py` and not changed since, the result is byte for byte the tree
  before the mapping.
- `scripts/checkMappings83.py`: checks `mappings.csv` against the files of the
  port that git tracks (and the new ones it does not ignore) and of `../etc`:
  files without a row, rows of removed files, names that are not 8.3,
  collisions in any case, object name collisions among the sources linked into
  one program (`base/src/main` and `rpkBase/src/main`, and each program of
  `testsuite/` with them), folders over the DOS limit of 63 characters under
  `C:\RPKCPP\TURBOC`, and rows of `base/` that differ from VITRAL's. With
  `--add` it appends a proposed row for each missing file; check the names it
  makes.
- `scripts/validateDos83.py <mapped turboc>`: checks a mapped tree: 8.3 names,
  collisions, the DOS path limit, exactly the files of the table plus
  `NAMES83.H`, and that every quoted `#include` resolves (in any case, as on
  DOS) from the folder of the includer or the include folders of the build.

Host only files have no rows and keep their long names when mapped:
`scripts/` (shell and Python host scripts; the mapping tools among them, so
`scripts/map_from_83.py` is there to undo a mapping), `mappings.csv` itself,
and the build and output folders. `map_to_83.py` does not make VITRAL's DOS
build files (`BASE.MAK`, `BASE.BAT`, ...): this port has no DOS build batches
yet.

Recommended flow:

1. Normal development and CMake builds: keep long names.
2. After adding, removing or renaming files: `python3 scripts/checkMappings83.py`
   (and `--add`, then review the new rows) until it reports 0 findings.
3. Before DOS/Turbo C compilation: apply 8.3 renaming. It also renames
   `../etc`, which the other ports share: do not run them while the tree is
   mapped. The build folders inside renamed folders must be empty
   (`scripts/clean.sh`, or `--keep-build-folders` to move them along).
4. After DOS/Turbo C work: restore long names before committing.

Examples:

```bash
# Check the table (0 findings expected)
python3 scripts/checkMappings83.py

# Preview changes only
python3 scripts/map_to_83.py --dry-run

# Apply 8.3 renaming for DOS build (class renames from a VITRAL checkout:
# --vitral, else $VITRAL_CHECKOUT, else ~/VITRAL/vitral; needs clang)
python3 scripts/map_to_83.py --vitral ~/VITRAL/vitral
python3 scripts/validateDos83.py .

# Restore long names for regular development (same VITRAL checkout)
python3 scripts/map_from_83.py --vitral ~/VITRAL/vitral
```

To try the mapping without touching the working tree, copy the files that git
lists (`git ls-files -co --exclude-standard`) of `turboc/` and `etc/` to a
scratch folder with the same layout, and run the scripts of that copy.

## C++ Feature Changes (cpp -> turboc)

Changes actually applied in this port are listed here. C++98/C++11 differences.

1. `enum class` (scoped enums) -> traditional `enum`
2. `nullptr` -> `NULL`
3. `override`/`final` removed from class hierarchies
4. `constexpr` replaced with C++98 alternatives (`static const` or macros)
5. C++ casts (`static_cast`, `reinterpret_cast`) -> C-style casts
6. Simplified C++11 initialization -> explicit C++98 forms
   - Uniform initialization: `Type obj{}` -> `Type obj = Type()`
   - Deleted copy members (`= delete`) are declared and left undefined
7. Template usage simplified in `HashMap`
   - Removed member-template hash overloads (`hashKeyValue<T>(...)`)
   - Kept a single class-template-aware helper: `hashKeyValue(const K&)`
   - Goal: reduce template complexity for older compilers
8. `try/catch` removed from binary model deserialization path
   - Replaced exception wrapper with explicit checks + `goto fail` cleanup flow
   - Goal: keep deterministic C++98-compatible control flow
   - Binary scene persistence was removed entirely on 2026-12-06
9. Remove all uses of namespaces. Those were not still invented in early 1990s.
10. Variadic `java::String::format(...)` -> `LoggerFormat::format(...)`
   - The VITRAL turboc `String` only offers `formatCStringToJavaString(format, va_list)`;
     `vsdk/toolkit/common/logging/LoggerFormat` wraps it for `Logger::reportMessage` messages
11. `explicit operator ColorRgb()` in `ColorRgbMutable` -> implicit conversion operator
   - C++98 has no explicit conversion operators
12. RenderPark's ray class `RpkRay` was removed, as in the cpp port
   - Visibility and tracing use VITRAL's `Ray` (`environment/geometry/element/Ray.h`)
     through `setOrigin`/`setDirection` and `getOrigin`/`getDirection`
   - RenderPark classes whose names collide with VITRAL's without namespaces carry
     the cpp port's names: `RpkGeometry`, `RpkRayHit` and `RpkVertex`
13. Spatial index support code of the cpp port in the C++98 subset
   - It is VITRAL's turboc port's (`base/`): `SpatialQueryMode` is a plain enum nested
     in a class (`SpatialQueryMode::ANY_HIT`, of type `SpatialQueryMode::Value`), and
     `GridSpatialIndex::queryWith` is `query` (no member templates)
14. Ray capture was removed, as in the cpp port: `VisibilityQueryRecorder`,
    `scripts/captureRays.sh`, `WITH_RAY_CAPTURE`/`RAY_CAPTURE` and every
    `RPK_RAY_CAPTURE` block are gone
15. Galerkin refinement stays serial: no parallel Jacobi
   - The cpp port's `--galerkin-iteration-method parallel-jacobi` (`PARALLEL_JACOBI`)
     and `--threads` are not offered: Turbo C++ 3.0 under DOS has no threads
   - The serial structure of the cpp port is kept: light transport split into
     `receiverLightTransport` and `sourceLightTransport`, the four subdivisions calling
     `refineSubInteraction`, `RefinementWorkspace` passed down the refinement,
     `FormFactorWorkspace` telling where shadow rays are counted,
     `FormFactorStrategy::reportNodesTooClose`, `Interaction::countCreated` and
     `GalerkinState::isJacobi` (true for `JACOBI` only)
   - `RefinementWorkspace` keeps only the query, form factor and scratch visibility
     workspaces (the coefficient pools went with step 11, item 23).
     The parts used only by parallel Jacobi workers are left out, being null for the
     cpp serial solver: the record of events committed later in the serial order
     (`RefinementRecord`, `RefinementEvent`), the subdivision lock and the task
     scheduler (`RefinementTask`, `RefinementScheduler`), and with them
     `regularSubDivide`, `refineOrForkSubInteraction` and the store and light
     transport branches taken when a record is present,
     `Interaction::uncountedDuplicate`, the deferred "nodes too close" warnings of
     `FormFactorWorkspace` and the parallel refinement and commit functions

16. Lineal algebra from VITRAL's turboc port, in double precision
   - RenderPark's mutable `Vector2D`, `Vector3D`, `Vector4D` and `Matrix4x4` were removed,
     as in the cpp port: the port uses VITRAL's immutable `Vector2Dd`, `Vector3Dd`,
     `Vector4Dd`, `Matrix4x4d` and `Matrix2x2`, and `ScratchVisibilityStrategy::lookAtMatrix`
     and `Numeric::vectorsEqual` hold what RenderPark keeps of its own
   - As in the cpp port (68cdbb93), every `float` of `rpkBase` and the program is a
     `double`, except `PersistenceElement` (the 4-byte binary model format);
     `Numeric::EPSILON_FLOAT` became `Numeric::EPSILON` and `Float::MAX_VALUE`
     became `Double::MAX_VALUE`
   - Kept, unlike the cpp port, because this port has not taken the steps that retired
     them there: `Patch` keeps its own face data (`normal`, `midPoint`, the `Jacobian`
     class) since it does not hold a VITRAL `PlanarFace` yet, and `MinMaxBox` stays
     for the legacy voxel grid (`scene/VoxelGrid`), which this port still offers;
     both now sit on VITRAL's `AxisAlignedBoundingBox` (item 24)

17. The MGF reader is VITRAL's turboc port's (`io/geometry/mgf`, plan
    `doc/mgfPortsPlan.md` step P-C2), as in the cpp port: RenderPark's own
    `io/mgf`, `io/context` and `io/mgfBuilder` were removed and only
    `scene/builder/MgfRpkSceneBuilder` (a VITRAL `MgfSceneBuilder` that converts
    the materials through its `MgfMaterialConverter`) is left. The reader builds
    sphere, cone, cylinder, ring, torus and prism patches from VITRAL primitives.
    `--quarter-circle-divisions-lights` and `--quarter-circle-divisions-reflectors`
    replaced `--quarter-circle-divisions`; `GeneralOptions` reads them through
    `getLightQuarterCircleDivs` and `getReflectorQuarterCircleDivs`, the names
    of every port (shortened in all of them, 2026-12-16, so that Turbo C++
    keeps them within 31 characters and 1:1). The trace program
    `testsuite/MgfReaderTrace` (`scripts/mgfTrace.sh`) writes the reader's scene
    builder calls as the cpp one does; Turbo C++ 3.0 has no `%a`, so it formats
    the doubles itself, with the text of glibc's `%a`
18. `Cie` is VITRAL's immutable color space (`common/color/Cie`), owned by
    `ToneMappingContext` and copied into `ToneMap` (`init` takes it, then calls
    `initParameters`) and into the `MgfMaterialConverter` of `MgfRpkSceneBuilder`,
    as in the cpp port
19. RenderPark's software rasterizer (`render/sgl`) was removed, as in the cpp port
    (c2e31d2a): the convex polygon clipper of [SUTH1974b] and the polygon scan
    converter and visibility buffer of [HECK1990] and [BEKA1997] are VITRAL's
    turboc port's (`environment/geometry/geometricProcessing/convexPolygonClipper`,
    `render/raster/polygonScanConverter`)
   - ID rendering draws face indices into a `FaceVisibilityBuffer`
     (`PolygonVisibilityBuffer<FaceIndexSample>`), and the Z-visibility clustering
     strategy draws elements into the `ScratchVisibilityBuffer` of a
     `ScratchVisibilityWorkspace` passed down the refinement, as in the cpp port;
     each is instantiated once, in its own `.cpp` (C++98 has no `extern template`)
   - `PolygonScanConverter` is a class template on the sample payload, and its
     `MAXIMUM_DEPTH` is `PolygonScanConverterDepth::MAXIMUM_DEPTH` (VITRAL's turboc
     port: no member templates)
   - The cpp port's `ClusterTransportPlan`, with which parallel Jacobi workers
     render ahead what Z-visibility light transport needs, is left out (item 15)
   - `--galerkin-clustering-strategy isotropic|oriented|z-visibility` selects the clustering
     strategy, and `scripts/runZVisibility.sh` runs the Galerkin scenes with
     Z-visibility (serially: no `--serial` or `--threads`)
20. Per-face solver and display data live in tables the scene owns, as in the cpp
    port (93cdd50e, a952f719): `DirectPotentialTable`, `FaceVisibilityTable`,
    `RadianceElementTable` (`scene/`) and `FaceColorTable`
    (`environment/geometry/elements/`), indexed by `Patch::getFaceIndex()` and
    built by `Scene::buildFaceTable`
   - `Patch` no longer holds `radianceData`, `directPotential`, `color` or the
     visibility flag; `Radiance::setRadianceMethod` binds the elements that
     `RadianceMethod::createPatchData` returns, and the Galerkin and stochastic
     solvers read them through `GalerkinState::topLevelElement`/`boundElement`
     and `ElementHierarchyState::getRadianceElements`
   - The binary model format is unchanged: the direct potential, flags byte and
     display color of a patch are written as zero and discarded when read
   - `RadianceMethod::getRadiance`, `SoftIdsWrapper::getPatchAtPixel`, `RpkRayHit`
     and the ray tracing helpers take `const Patch *`, as in the cpp port
   - Still unlike the cpp port, because this port has not taken the cpp
     alignment line that brought them (f14cfb91 and after): `Patch` keeps public
     fields (`normal`, `area`, `vertex`, `material`, `omit`, ...) instead of a
     VITRAL `PlanarFace`, shafts take their bounds from `Patch::computeAndGetBoundingBox`
     rather than the scene's `FaceBoundsTable`, and radiance arithmetic keeps
     `ColorRgbMutable` where the cpp port has the immutable `ColorRgb` (item 11)
21. Lineal algebra and persistence support moved into VITRAL, as in the cpp port
    (19b6fc7b): `CoordinateAxis` and `CoordinateSystem` are VITRAL's turboc port's
    (`common/linealAlgebra`), with the epsilon of `setFromZAxis` and
    `rectangularToSphericalCoord` a parameter (`VSDK::EPSILON` and
    `Numeric::EPSILON`, the values they used), and so is `PersistenceElement`
    (`io/`, no longer `io/wrapper/`); RenderPark's `Numeric` is in
    `environment/geometry/elements/`, as in the cpp port (3f7ecaff)
22. Images are written by VITRAL's turboc port, as in the cpp port (dda9386b):
    `render/ImageOutputTarget` chooses the format from the file name and
    `ScreenBuffer::writeFile` fills a VITRAL image, exported by
    `ImagePersistence` (`exportPPM`, `exportPNG` and `exportRGBE` on a stream);
    RenderPark's `Dkcolor`, `ImageOutputHandle`, `PPMOutputHandle` and
    `PicOutputHandle` were removed
   - `.pic` files are Radiance RGBE images of the raw radiances
     (`RGBImageFloatUncompressed`, `ImagePersistenceRgbe`), now also on a pipe
   - PNG output needs libpng: the 32-bit CMake build links the i386 runtime
     (`libpng16-16:i386`) with the headers of the native `libpng-dev`, and the
     `Makefile` builds with `WITH_PNG=1` by default (`make WITH_PNG=` for PPM
     and PIC only); Turbo C++ under DOS has no libpng, so there only the PPM and
     PIC formats are available
   - Gzip-compressed MGF scenes are read through VITRAL's
     `GzipPersistenceElement`, which needs zlib: the 32-bit CMake build links the
     i386 zlib runtime (`zlib1g:i386`) with the header of the native `zlib1g-dev` and the `Makefile` builds with
     `WITH_ZLIB=1` by default; without zlib only plain MGF files are read
   - The PPM header carries VITRAL's comment line
23. The Galerkin solver state lives in flat tables, as in the cpp port (step 11.1
    of `doc/typeScriptSharedMemoryAllocationPlan.md`)
   - `Element`, `GalerkinElement` and `Interaction` have private fields with
     getters and setters; the accessors of `Element` whose data a
     `GalerkinElement` keeps in its table are virtual
   - `GalerkinLinkTable`: one row per link over VITRAL's `ArrayAllocator`;
     `Interaction` is the handle of a row (`create`, `createWork`/`releaseWork`,
     `release`), so the coefficient pools of `LinkingSimpleStrategy` and
     `HierarchicalRefinementStrategy` were removed
   - `GalerkinElementTable`: one row per element number; `GalerkinElement` is the
     handle of a row, the four regular children are consecutive (`reserve(4)`),
     and the links of an element are link row numbers (`getNumberOfInteractions`,
     `getInteraction`, `addInteraction`, `setInteraction`, `truncateInteractions`)
   - `GalerkinLinkListTable` (step 11.1e, owned by `GalerkinState`, created by
     `prepareElements`): the link rows of each element in segments of
     power-of-two classes, to which those five methods delegate
   - Unlike the cpp port: the colors of the table are `ColorRgbMutable` (item 11);
     the accessors of the basis and cubature counts carry 31 character names
     (`getNumOBasisFnctnORecv`, `getNumOBasisFnctnOSrc`, `getNumORecvCbtrPstns`)
     and `uncountedDuplicate` is left out (item 15); under `__TURBOC__` the chunks
     are smaller (64 link rows, 256 element rows, link list segments of 16384
     cells, 7 segment chunks per class and classes up to `1 << 14` rows) so that
     each column stays below the 64 KB of one allocation of the large model and
     every row, segment and list index fits a 16 bit `int`; Turbo C++ 3.0 is not given placement new, so there the color
     columns are only cast (zero doubles are the default `ColorRgbMutable`)
24. The cpp port's architecture revision of 3f7ecaff to aed1c7b4, taken as in the
    cpp port
   - Bounding boxes are VITRAL's `AxisAlignedBoundingBox` (with
     `RaySlabReciprocals`, `environment/geometry/boundingVolumeHierarchy`):
     RenderPark's `RpkAxisAlignedBoundingBox` and `BoundingBoxCoordinateIndex` were
     removed (7c251f28). `MinMaxBox` and `VoxelGrid` (item 16) use it too:
     `MinMaxBox::intersectingSegment` is `clipRaySegment` with `Numeric::EPSILON`, and
     `enlargeByFactor` became `expandedByRelativeMargin(fraction, Numeric::EPSILON)`
   - The geometric tolerance is a parameter (8c083427): `Main` passes
     `VSDK::EPSILON` to `RpkApplication` and down to the solvers, ray hits
     (`RpkRayHit::shadingContext(ok, epsilon)`), shafts and patches.
     `PatchRadiometry` and the legacy voxel grid, which the cpp port no longer has in
     that form, keep `VSDK::EPSILON` and `Numeric::EPSILON` (the same value)
   - VRML output is decoupled from rendering (73ab46fd): `Batch` turns the Galerkin
     element hierarchy (`GalerkinElement::vertices` and `vertexRadiances`) into a
     `RadianceModelWrl`, and the radiance methods lost their VRML writers. As in
     the cpp port (plan `doc/wrlWriterAlignmentPlan.md`, V11), that adapter of the
     program builds a VRML 97 document of VITRAL's `io/geometry/vrml` package, which
     `WriterWrl` writes; RenderPark's own `io/wrl` writer was removed
   - The data structures are VITRAL's `ArrayList` (aed1c7b4): RenderPark's
     `CircularList` and `LookUpTable` families (`common/dataStructures`) were
     removed, `PatchSet` moved to `skin/` and `RayExclusionSet` became header
     only
   - Unlike the cpp port: shafts keep the `Polygon` class and build plain
     `PatchSet`s (no pool) and `SparList::handlePath` keeps its output parameters
25. The tone mapping operators are VITRAL's, as in the cpp port (695a55e1,
    3faa725e): `ToneMap`, `ToneMappingContext`, `ToneMapAdaptationMethod` and the
    Ward, TumblinRushmeier, RevisedTumblinRushmeier, Ferwerda and Lightness
    operators come from VITRAL's turboc port (`common/color/toneMapping`) and
    RenderPark's `tonemap/` package was removed
   - The context fields follow VITRAL's names (`brightnessAdjust`,
     `powBrightnessAdjust`), `ToneMap::radianceToRgb` and
     `toneMappingGammaCorrection` return the colour, and the Lightness reference
     luminance is `ToneMappingContext::referenceLuminance` (set by `SceneBuilder`),
     no longer a field of `RadianceStatistics`
   - Unlike the cpp port: VITRAL's turboc `ToneMappingContext` keeps its gamma
     tables in the heap (96 KB exceed a DOS segment), with a copy constructor and
     assignment
   - `--tone-map-adaptation none` keeps the world adaptation luminance given with
     `--tone-map-world-adaptation-luminance`;
     `scripts/23a..23d_tonemap_Ferwerda*.sh` (through `tonemapFerwerdaLevel.sh`,
     the Macbeth chart of `etc/macbeth.mgf`) and
     `scripts/24_tonemap_RevisedTumblinRushmeier.sh` join the corpus, without the
     cpp port's `--galerkin-iteration-method parallel-jacobi --threads` (item 15)
26. The display options are `options/RpkConfiguration`, as in the cpp port
    (2e1ccfd0): RenderPark's `RenderOptions` (`render/RendererConfiguration`)
    was removed, and `RpkConfiguration` holds VITRAL's turboc
    `RendererConfiguration` (`environment/material`, with `ShadingType`) for the
    shading type (`--flat-shading` is `SHADING_TYPE_FLAT`), surfaces, outlines
    (wires) and bounding boxes (bounding volumes)
   - The radiance methods, raytracers, `RadianceImageExporter` and `SoftIds`
     take the smooth shading and backface culling values from their
     caller instead of the options object; the parameters that were only passed
     on were removed, and so were `Element::traverseQuadTreeLeafs` and the
     `trace` flag (the old `-raycast`, which did nothing, left with the old
     command line, item 29)
   - Unlike the cpp port, which has an OpenGL viewer: this port's
     `GalerkinElement::renderMode`, which nothing called (the cpp port has it in
     its OpenGL renderer), and the never read `frustumCulling` flag were removed
27. The cubature rules and low-discrepancy sequences are VITRAL's, as in the cpp
    port (4ddc8846): `numericalAnalysis/cubatureRules` and
    `numericalAnalysis/lowDiscrepancySequences` come from VITRAL's turboc port,
    immutable instances with getters, and RenderPark's `numericalAnalysis/`
    package was removed; `PatchVisitor` (now `PatchRadiometry`) moved to
    `environment/geometry/elements/`
   - `GalerkinState` owns its five cubature rules (getters, no public pointers)
     and checks them against `FormFactorWorkspace::MAXIMUM_CUBATURE_NODES`;
     `StochasticRelaxation` owns an immutable `Sample4d`
     (`getSampler4D`/`setSampler4D`), replaced at initialization
   - Unlike the cpp port: VITRAL's turboc port has no `Niederreiter63` (no 64 bit
     integer), so `StochasticJacobi` and `StochasticRadiosityElement` keep the
     31-bit `Niederreiter31` (their overflow error says "a 31-bit sequence");
     `Sample4d::sample4D` takes an `unsigned long` index (the cpp `unsigned`)
28. Materials and the camera are VITRAL's, as in the cpp port
   - RenderPark's material layer (`material/`: `RpkMaterial`, the Phong BSDF and
     EDF, `RefractionIndex`, `BsdfComponentInfo`) was removed: patches and ray
     hits hold a VITRAL `PhongMaterial` (`environment/material`), whose
     `ScatteringComponent` masks replace `BsdfComponentInfo`. A face read before
     any MGF material has no material (a null pointer, checked by the callers);
     `RpkApplication` only keeps the name and sidedness of the MGF initial
     material context
   - RenderPark's `scene/Camera` and its clipping `Plane` were removed: the scene
     holds a VITRAL `Camera` (`environment/camera`), changes are tracked with
     `Scene::isCameraChanged`/`acceptCameraChange`, and the image code takes a
     `CameraRaySampler` built from it at each entry point;
     `Scene::fitCameraClippingPlanes` sets the near and far planes, called by
     `Batch` before and after each step as in the cpp port (no longer by
     `RadianceImageExporter`). `CameraOptions::applyTo` turns the
     RenderPark field of view (half the angle on the smaller image side) into the
     camera's full vertical angle
29. The command line is VITRAL's `common/commandLineOptions` framework, as in the
    cpp port (`doc/optionsManagementPlan.md` step P1; `doc/man.txt` has the
    options, GNU style: `--radiance-method galerkin`, `--camera-position X Y Z`)
   - RenderPark's own parser (`rpkBase` `common/commandLineOptions`: `OptionParser`,
     `OptionGroup`, `TypedOption`, `DefaultParser`), the `app/options/OptionsGroup*`
     classes, `BatchOptions`, `EnumDesc`, `EnumAppOptions`, `EnumBackgroundMode`
     and `RadianceMethod::parseOptions` were removed. The groups are the cpp port's,
     in `app/options/`: `GeneralOptions`, `CameraOptions`, `RenderOptions`,
     `ToneMapOptions`, `BatchOutputOptions`, `GalerkinOptions`,
     `StochasticJacobiOptions`, `RandomWalkOptions`, `PhotonMapOptions`,
     `RayMattingOptions`, `StochasticRaytracingOptions`,
     `BidirectionalPathTracingOptions`, put together by `RpkCommandLine`;
     `RpkApplication::applyOptions` hands their values to the states
   - The framework comes from VITRAL's turboc port with the shared subset
     (`scripts/vitralSubset.txt`); its window system options
     (`gui/WindowSystemOptions`) are not taken: this port has no window
   - Unlike the cpp port: no `--threads` and no `parallel-jacobi` (item 15), no
     `--visual-debugger` and no window options (`-display`, `-geometry`, `-title`,
     `-iconic`: no OpenGL viewer); they are unknown options (exit status 2).
     `--scene-acceleration` offers `legacy` too, the voxel grid this port keeps
     (item 16). The corpus scripts are the cpp port's, without those options

## Library layout

The build (`CMakeLists.txt` of this folder; `Makefile` compiles the same three
source trees into one program) stacks three targets:

| Folder | Target | Contents |
| --- | --- | --- |
| `base/` | `libvitral-turboc.so` | Only the VITRAL files RenderPark takes, byte-identical to `turboc/base/src/main` of a VITRAL checkout (list in `scripts/vitralSubset.txt`) |
| `rpkBase/` | `librpkBase-turboc.so` | RenderPark's own classes: Galerkin, stochastic relaxation and random walk radiosity, raytracers and raycasters, scene model, the MGF scene builder `MgfRpkSceneBuilder` (the reader is VITRAL's, item 17), support classes (the tone mapping operators are VITRAL's, item 25) |
| `testsuite/ApplicationCases/RenderparkApplication/` | `rpk` | The program: command line, options and the rendering driver |

`rpkBase` keeps the `vsdk/toolkit/...` include paths its files had inside `base/`.
This port has no OpenGL viewer, so there is no `rpkOpenGL1/` (the cpp port's third
library).

## VITRAL turboc shared subset

`base/src/main` holds exactly the files listed in `scripts/vitralSubset.txt`
(pin in that list), byte-identical to VITRAL's own turboc port
(`turboc/base/src/main` of a VITRAL checkout):
`scripts/vitralSubset.sh --check <VITRAL checkout>` compares them byte for byte
and fails on any file of `base/src/main` that is not in the list, and `--refresh`
copies them. A VITRAL file changes in VITRAL first and comes in with `--refresh`.
The spatial index files (`environment/geometry/spatialIndex`) and
`io/wrapper/FileUncompressWrapper.cpp`, which this port used to keep as its own
translations, now come from VITRAL's turboc port like the rest.
`scripts/vitralClosure.py <VITRAL checkout> [seeds]` lists the closure of VITRAL
headers a slice needs and the class names it would collide with (in `base/` or
`rpkBase/`), and `scripts/classAudit.py` (build target `classAudit`, known debt in
`scripts/classAudit.allow`) fails the build on a class or include guard name
defined twice in the link closure.

## Golden image test and the 4 GB limit

This port is built as 32-bit code (`-m32`), as Turbo C targets do, so a process
can address at most 4 GB. Scene `08_soda` needs more than that for its
radiosity hierarchy: the render still finishes and writes an image, but the
solution is not the one the 64-bit ports converge to, so it does not match
the golden `cpp/etc/goldenImagesForTests/08_soda.png`. For that reason the
corpus (`scripts/corpus.sh`) leaves `08_soda` out, and `scripts/08_runSoda.sh`
is kept so the scene can still be rendered by hand.

`scripts/runAll.sh` (in the background) and `scripts/runCorpus.sh` (waits) build
the program first (`scripts/corpusPrepare.sh`), so they can be used right after
`scripts/clean.sh`; a failed build is reported and no scene is run.

`scripts/testReviewResults.sh` checks that every output equals the cpp port's
golden image `../cpp/etc/goldenImagesForTests/<image>.png` (`compare -metric
AE` = 0). This port has no golden images of its own: they were removed on
2026-12-16, when every image of the corpus matched the cpp ones, and golden
images are captured only in the cpp port.
