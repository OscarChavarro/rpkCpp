# Command line options: one framework in VITRAL, one style everywhere

Status: approved, 2026-12-10: the owner took decisions D1 to D9 (§8). No
step started. Two phases. Phase 1 (§7): C++ only (`rpkCpp/cpp` and
VITRAL `cpp/`). Phase 2 (§11): once the owner has verified and committed
the C++ port, three agents, one per port, carry it to Turbo C++, Java and
TypeScript in both projects. The design is chosen so that each class has a
direct counterpart in those ports.

**Goal.** RenderPark's command line framework (DGA group
`18_command_line_options`, `rpkBase/src/main/vsdk/toolkit/common/commandLineOptions`)
moves into VITRAL, where DGA project `vitralCpp` already has an empty group
`18_command_line_options` for it. Before the move it is redesigned, because
neither RenderPark's version nor the hand-written parsers of VITRAL's
testsuite meet the rules below. After the move:

1. Every program of VITRAL `cpp/testsuite` that takes options, and
   RenderPark, declares its options with the framework. No program walks
   `argv` by hand.
2. All of them follow one command line style (§4), so that the same concept
   has the same spelling everywhere. Existing option names change where they
   break the style (Appendix A and B).
3. The style, the API and the recipes are documented for people and AI
   agents (§5.4, step O8), and the help text of every program is generated
   from its declarations, so the documentation cannot drift from the code.

**Design constraints (owner).**

- C1. Pure implementation: C++ without the STL and without external
  libraries. Only the C headers that the minimal kernel's
  `vitralStdC++/include` provides (`<cstdlib>`, `<cstring>`, `<cstdio>`...).
- C2. Built on VITRAL's abstraction layers: `java::String`,
  `java::StringBuilder`, `java::ArrayList`, `java::System`, `Logger`, and
  the common value types (`Vector2Dd`, `Vector3Dd`, `ColorRgb`).
- C3. Easy to port, above all to Turbo C++: no exceptions; templates only
  when they are simple. Borland Turbo C++ 3.0 compiles class and function
  templates; VITRAL's `turboc/README.md` lists what its DOS builds (Turbo
  C++ 3.0 and gcc 2.7.2) do not take: member templates, `template <>`
  specializations, the `typename` keyword and static data members in class
  templates. Also `BOOLEAN` for `bool`, integral class constants as
  enumerators, identifiers distinct within 32 characters, and 8.3 file
  names through `turboc/mappings.csv` and VITRAL's `map_to_83.py`.

Inherited rules: `doc/vitralAlignmentPlan.md` ground rules (private
attributes, no `friend`, no class-level mutable statics, one role per
class, Turbo C++ counterparts), VITRAL `AGENTS.md` (the kernel must keep
building), private static class constants with getters, and the image gate.

## 1. Current state in RenderPark

### 1.1 Size and structure

| Part | Files | Lines |
|---|---|---|
| Framework, `rpkBase/.../common/commandLineOptions` (DGA 18) | 7 | 485 |
| Application groups, `RenderparkApplication/src/options` (DGA 71) | 37 | 2164 |

The framework is header-only: `TypedOption<T>` (a target pointer, a value
count, and function pointers `onSet`, `parseArgs`, `validate`,
`transform`), `OptionBase` (an option and its abbreviation length),
`OptionGroupT<TOptionBase>`, `OptionParser<TOptionBase>` and
`DefaultParser<T>` with `template <>` specializations for `int`, `long`,
`double`, `bool`, `char *` and `const char *`.

The application declares 121 options in 14 groups (Appendix A) plus a
hand-written pre-pass for `-background solid r g b`.
`RpkApplication::mainParseOptions` runs 15 passes over `argv`: each group
builds its table on the stack, scans the whole `argv`, consumes what it
recognizes and compacts `argv`. What is left must be the scene file
(`SceneBuilder::sceneBuilderCreateModel`).

### 1.2 Findings

- R1. **Errors are ignored.** No caller looks at the result of
  `OptionParser::parse`. On a value that does not parse
  (`-iterations abc`) the pass stops; the rest of that group's options stay
  in `argv` and nothing is reported.
- R2. **Unknown options are mostly ignored.** Only `argv[1]` is checked,
  and an unknown option there is a logged error, not a failure. A typo
  after the scene file is silently ignored.
- R3. **Prefix abbreviations are order-dependent.** An argument matches an
  option when it is a prefix of the name not longer than the abbreviation
  length. The first registered option wins: `-rts-s` selects
  `-rts-samples-per-pixel` and not `-rts-scatter-samples`,
  `-rts-separate-specular` or `-rts-s-mode`; `-ray` selects the render
  group's `-raycast` because that group runs before the raytracing group;
  `-it` is `-iterations`. Values of enumerations are matched in the same
  way with `strncasecmp` on 2 to 4 characters.
- R4. **Several passes over `argv`.** Each group scans arguments that
  belong to later groups. A value of a later option that looks like an
  option of an earlier group (a file name starting with `-`) is taken by the
  earlier group.
- R5. **Dead and wrong options.** `-raycast` does nothing (it is kept "for
  the existing scripts", and 21 corpus scripts pass it).
  `-monochromatic` writes the quarter circle divisions, which are
  overwritten right afterwards, so it does nothing either; the monochrome
  setting is the constant `RpkApplication::DEFAULT_MONOCHROME`.
  `-pmap-recon-iphotons` sets `reconCPhotons` and `-pmap-recon-photons`
  sets `reconIPhotons`; `doc/man.txt` is confused in the same place.
- R6. **Hidden couplings between modules.** `-gr-threads` also sets the
  random walk's final image threads (`RpkApplication::executeRendering`).
  `-srr-*` and `-rwr-*` write the same `StochasticRelaxation` fields
  (`ray-units`, `control-variate`, `indirect-only`, `sampling-sequence`,
  `approximation`): the last one given wins.
- R7. **Options of a module that is not selected are accepted silently.**
  `cpp/scripts/12_floorBidirectionalPathTracing.sh` passes
  `-rts-samples-per-pixel 100` (stochastic raytracer) to the bidirectional
  path tracer.
- R8. **Mutable global state.** Every `OptionsGroup*` keeps its values in
  static members, and the Galerkin options write the static
  `GalerkinRadianceMethod::galerkinState` (ground rule 2).
- R9. **Portability: works in RenderPark's ports, outside VITRAL's Turbo C++
  rules.** RenderPark's `turboc/` port has the framework and builds it with
  gcc in C++98 mode and `-m32` (`turboc/CMakeLists.txt`); no record of a
  Borland build of it was found. Three constructs of that port are outside
  the rule set VITRAL's `turboc/` follows for its DOS builds, which the
  package must follow once it lives in VITRAL: the `template <>`
  specializations and `typename` of `DefaultParser`, and the member
  templates `parseEnumBinding<T>` of four application option groups
  (`OptionsGroupRandomWalkRadiosity` and others). `strcasecmp` and
  `strncasecmp` are only allowed behind `#ifdef __TURBOC__` alternatives.
  In Java and TypeScript, the target pointers and function pointers are
  emulated; options that own their values (P1) need no emulation.
- R10. **Mixed styles.** Single-dash long names; negations spelled `-no-`,
  `-not-`, `-dont-` and `-NO` (`-rts-NOdirect-background-rad`); camel case
  (`-glutDebug`); booleans as flags (`-gr-lazy-linking`) or as values
  (`-rwr-continuous yes`); enumeration values in camel case
  (`GaussSeidel`, `TumblinRushmeier`) or with spaces (`"gaussian 1/sqrt2"`);
  cryptic module prefixes (`gr`, `srr`, `rwr`, `rts`, `rm`, `pmap`,
  `bidir`).
- R11. **No `-help`.** `doc/man.txt` is stale: it lists `-mgf`, `-seed`,
  `-help`, `-display-lists`, `-aeyepoint` and others that no longer exist.

## 2. Current state in VITRAL's testsuite

### 2.1 Inventory

| Program | Parser | Options today | Style |
|---|---|---|---|
| `ApplicationCases/SceneEditorApplication` | by hand, per variant (§2.2) | `-s`, `-tangibleServer`, `-display`, `-geometry`/`-g`, `-fn`/`-font`, `-noshm`, positional language, VGA mode names | X11 single dash, camel case, positional |
| `OfflineExamples/RaytracingOfflineExample` | `CommandOptionsProcessor` | `--scene`/`-s`, `--output`/`-o`, `--nosave`/`-n`/`nosave`, `--parallel`/`-parallel`, `--mesh-acceleration`/`-m`, `--stats`, `--help`/`-h` | GNU, legacy duplicates |
| `OfflineExamples/PolygonTriangulation` | `CommandLineParser` (throws, catches `NumberFormatException`) | `--input`/`-i`, `--output`/`-o`, `--output-dir`/`-d`, `--zone-width`, `--zone-height`, `--algorithm`/`-a`, `--triangles`/`-t`, `--edge-length`/`-e`, `--help`/`-h` | GNU |
| `OfflineExamples/Rasterizer2DExample` | positional | `mode output width height` | positional |
| `OfflineExamples/ImageOfflineExample`, `WireframeOfflineExample` | positional | `[output]` | positional |
| `OfflineExamples/AlgebraicExpressionExample` | positional | the expression, all arguments joined | positional |
| `OpenGL4Examples/ShadersExample` | `CommandLineOptions` (throws `VSDKFatalException`, `atof`) | `--offline`, `--method`, `--rotation`, `--light-rotation`, `--with`, `--without`, `--shading`, `--texture-filter`, `--width`, `--height`, `--meridians`, `--parallels`, `--hud`, `--geometry`, `--cpu-texture-offset-u/v`, each also `--x=value` | GNU |
| `OpenGL4Examples/PolygonClippingExample` | `CommandLineOptions` (`strtol`) | `--offline`/`-offline`, `--fixture`, `--fixture-index`, `--wires`, `--surfaces`, `--points`, `--tessellation-mode`, `--polygon-surface-tessellation-mode`, `--help`/`-h` | GNU, legacy duplicate |
| `OpenGL4Examples/PolyhedralBoundedSolidExample` | `CommandLineOptions` (throws `IllegalArgumentException`) and `-D` system properties (`poly.offline`, `poly.output`, ...) | `--offline`, `--motifSweep`, `--screenshot`, `--solidModel`, `--csgSample`, `--points`, `--wires`, `--surfaces`, `--shading`, `--appelDump`, `--edgeIndex`, `--faceId`, `--motifIndex`, `--normalThresholdDeg` | GNU in camel case, two ways for the same setting |
| `OpenGL4Examples/DoomExample` | by hand | `[file.wad]`, `--map`, `--sky`, `--sky-texture` | GNU |
| `OpenGL4Examples/MD2Example` | by hand (`exit(1)` on errors) | `[model.md2]`, `--events`, `--commands`, `--connect host:port`, `--select name type` | GNU |
| `OpenGL4Examples/MeshExample`, `SolidTextureExample` | `CommandLineOptions` | `-tangibleServer` | single dash, camel case |
| `Tools/TangibleInterfaceLabelsCreator` | `CommandLineOptions` (`atof`) | `-size`, `-circleHoleRadius` | single dash, camel case |
| `Tools/TangibleInterfaceMarkersCreator` | `CommandLineOptions` (`atoi`, `atof`) | `-start`, `-size` (`40` or `40mm`) | single dash |
| `Tools/TangibleInterfaceMarkersDetectorServer` | `CommandLineOptions` (`atoi`, `atof`) | `-h`/`--help`, `-list`, `-preview`, `--debug`, `-p`/`--port`, `-cam`/`--camera`, `--marker-size`, `--calib`, `--margin`, `--view-cos`, `--hz`, `--debug-dir` | mixed |
| `VGAExamples/vga`, `vitralRasterizer`, `vitralRaytracer` | `VgaModes::select`, positional | VGA mode names, a `.ray` scene | positional |
| `_APITests/_occtPolyhedralBoundedSolidBooleansTool` | positional | `inputA inputB opcode output` | positional |

`base/src/main/vsdk/toolkit/common/SystemProperties::setFromArguments`
reads `-Dkey=value` (Java convention) and leaves the arguments in place;
only `PolyhedralBoundedSolidExample` calls it.

Findings:

- V1. Seven hand-written parsers and three conventions (GNU `--name`,
  single-dash X11 style, positional), sometimes mixed in one program.
- V2. Errors are handled in four ways: exceptions (`ShadersExample`,
  `PolyhedralBoundedSolidExample`, `PolygonTriangulation`), `exit(1)`
  (`MD2Example`), a message and a default value (`PolygonClippingExample`),
  or nothing (`atoi`/`atof` accept anything; a missing value is skipped by
  the `i + 1 < argc` guards of the Tangible tools, the detector server,
  `MeshExample` and the Scene Editor).
- V3. Duplicate spellings kept for compatibility (`-offline`/`--offline`,
  `-parallel`/`--parallel`, `nosave`/`--nosave`), and two ways to set the
  same thing (`--offline` and `-Dpoly.offline=true`).
- V4. Positional settings with no names: `Rasterizer2DExample` takes four,
  and the output file of the offline examples is positional.
- V5. Few programs have `--help`, and each writes its own.

### 2.2 SceneEditorApplication

The Scene Editor has six entry points with four different command lines:

| Variant | Entry point | Command line today |
|---|---|---|
| `xm_opengl1`, `xm_opengl4`, `xaw_opengl1`, `xaw_opengl4` | `SceneEditorApplication.cpp` `main` → `run` | `-s` (MCP automation service on TCP port 1234) and `-tangibleServer URL`, scanned by hand and left in `argv`; then `XtOpenDisplay` with no application option table takes the Xt standard options (`-display`, `-geometry`, `-xrm`, ...); anything else is silently ignored. GUI language from `SCENE_EDITOR_GUI_LANGUAGE`, locale from `SCENE_EDITOR_GUI_LOCALE`, Xaw resources from `SCENE_EDITOR_XRESOURCES` |
| `gtk4_opengl4` | `Gtk4OpenGL4SceneEditorApplication.cpp` | `-tangibleServer URL` is split off by hand; everything else goes to `GApplication`, which rejects options it does not know. No `-s`. Language from the environment |
| `x11_framebuffer` | `XlibFramebufferSceneEditorApplication.cpp` | `-display`, `-geometry`/`-g`, `-fn`/`-font`, `-noshm`, a positional language; any other option prints the usage (exit 0 for `-h...`, 1 otherwise). No `-s`, no `-tangibleServer` |
| kernel (`VGAExamples/sceneEditor`) | `SceneEditor.cpp`, through the kernel's `ArgList` (8 arguments, 256 bytes) | positional VGA mode names and language; any `-x` prints the usage |

The same feature has a different command line in each variant, and some
variants lack features others have. Two technical facts shape the design:

- Xt and GTK take their own options from `argv`. Xt also accepts unique
  abbreviations of its options, so the editor's own options must be removed
  from `argv` before `XtOpenDisplay` sees them; GTK fails on any option it
  does not know, so the editor's options must be removed before
  `g_application_run`.
- The kernel variant receives its arguments from the kernel shell through
  `ArgList`, whose buffer is 256 bytes for at most 8 arguments.

### 2.3 What the framework has to offer

From §1 and §2: typed values (integer, long, double, string, file,
choice, list of choices, `Vector2Dd`, `Vector3Dd`, `ColorRgb`), ranges,
options with several values (`--camera-position x y z`,
`--select name type`), negative numbers as values, `--name=value`,
positional operands, `--` as the end of the options, a pass-through mode
for the arguments of a GUI toolkit, input from `int argc, char **argv` and
from `java::ArrayList<java::String>`, generated help, and errors that are
reported, not thrown.

## 3. Target design

### 3.1 Principles

- P1. **An option owns its value**, like a Java object: it has a default,
  the parsed value, and `isGiven()`. No target pointers, no `onSet`
  callbacks. After the parse the program reads the options and builds or
  fills its configuration objects (`applyTo(...)`). This removes the
  function pointers and the static state (R8, R9) and maps one to one to
  Java and TypeScript.
- P2. **Polymorphism for the value types.** Each value type is parsed and
  printed differently, which a template could only do through
  specializations. So there is one subclass per value type, dispatched
  through virtual functions. Simple templates stay available where they
  help (the `java::` containers, a class template without specializations
  or member templates).
- P3. **No exceptions.** Parsing returns a status and collects diagnostics;
  the program decides what to do with them (§3.4).
- P4. **One registry, one pass.** All groups are registered with one
  parser, which checks that names are unique and walks `argv` once (R3, R4).
- P5. **Exact names.** No abbreviations of option names or of choice
  values (R3).
- P6. **Help and documentation come from the declarations.** Each option
  has a description, value names and a default; help text and the Markdown
  reference are generated (R11, V5).

### 3.2 Classes

Package `vsdk/toolkit/common/commandLineOptions` in VITRAL
`cpp/base/src/main` (the same path as in RenderPark, so RenderPark's
includes do not change when it takes the package through its VITRAL subset).
The file names below are proposals; final names are settled in O1.

| Class | Role |
|---|---|
| `CommandLineOption` | Abstract option: long name, optional one-letter short name, number of values, value names for the help (`X Y Z`), description, `isGiven()`. Virtual `parseValues(const java::String *values, int count, CommandLineDiagnostics &diagnostics)`, `appendDefaultValue(java::StringBuilder &)`, `appendCurrentValue(java::StringBuilder &)` |
| `FlagOption` | `BOOLEAN` value. A negatable flag also answers to `--no-<name>` (§4, S4) |
| `IntegerOption`, `LongOption`, `DoubleOption` | Number with optional inclusive range |
| `StringOption` | Text; `FileOption` adds nothing but the value name `FILE` for the help |
| `ChoiceOption` | One value from a table of `CommandLineChoice {name, value, description}` (a private static table of the declaring class); the value is an `int` that the declaring class turns into its `enum class` |
| `ChoiceListOption` | Comma-separated list of choices (`ShadersExample --with a,b`) |
| `Vector2DdOption`, `Vector3DdOption`, `ColorRgbOption` | Two or three numbers, optional range per component (`ColorRgb` in [0, 1]) |
| `CommandLineOptionGroup` | Named, titled list of options (not owned: the options are members of the group's subclass). Optional applicability: `setRequirement(const ChoiceOption &selector, int value)` makes the group apply only when the selector has that value (R7) |
| `CommandLineParser` | Registry of groups and operands; parses `int argc, char **argv` or a `java::ArrayList<java::String>`; policy for unknown options (`REJECT` or `KEEP` for a toolkit); writes the kept arguments back to `argc`/`argv` |
| `CommandLineParseResult` | Status (`OK`, `HELP_REQUESTED`, `ERROR`), diagnostics, operands, kept arguments |
| `CommandLineDiagnostics` | List of messages with severity (error, warning) and the option they belong to |
| `CommandLineValueParser` | Non-throwing conversions with full-text checks: `parseInteger`, `parseLong`, `parseDouble`, returning `BOOLEAN` and writing to an out parameter. It uses `strtol`/`strtod`, like the current code, so the parsed doubles stay bit-identical (§6, G3); `java::Integer::parseInt` and `java::Double::parseDouble` throw, and the `java::` layer only takes JDK API |
| `CommandLineHelpFormatter` | Writes the help text (usage line, groups, options, value names, defaults, choices) wrapped at 79 columns, the Markdown reference, and the `--print-configuration` text. Its output is deterministic and shared by all ports: help texts are golden files in the unit tests |

A program, or a module of a program, declares one subclass of
`CommandLineOptionGroup` per group, with its options as private members,
getters, and an `applyTo(...)` that writes a configuration object.
Example (C++, illustrative: final spelling and values settled in O1):

```cpp
class GalerkinOptions : public CommandLineOptionGroup {
  private:
    static const CommandLineChoice ITERATION_METHODS[];
    ChoiceOption iterationMethod;
    FlagOption hierarchical;
    DoubleOption linkErrorThreshold;

  public:
    explicit GalerkinOptions(const ChoiceOption &radianceMethod);
    void applyTo(GalerkinState &state) const;
};

GalerkinOptions::GalerkinOptions(const ChoiceOption &radianceMethod):
    CommandLineOptionGroup("galerkin", "Galerkin radiosity"),
    iterationMethod("galerkin-iteration-method", "METHOD",
        "Iteration method", ITERATION_METHODS, GalerkinIterationMethod::JACOBI),
    hierarchical("galerkin-hierarchical", "Hierarchical refinement", true),
    linkErrorThreshold("galerkin-link-error-threshold", "ERROR",
        "Relative link error threshold", 1e-5, 0.0, 1.0)
{
    addOption(iterationMethod);
    addOption(hierarchical);
    addOption(linkErrorThreshold);
    setRequirement(radianceMethod, RadianceMethodAlgorithm::GALERKIN);
}
```

and the program:

```cpp
CommandLineParser parser("rpk", "[options] SCENE.mgf");
parser.addGroup(generalOptions);
parser.addGroup(galerkinOptions);
CommandLineParseResult result = parser.parse(argc, argv);
int exitCode;
if ( CommandLineParser::reportOutcome(parser, result, &exitCode) ) {
    return exitCode;    // help printed (0) or errors reported (2)
}
galerkinOptions.applyTo(galerkinState);
```

### 3.3 Toolkits and other argument sources

- Toolkit pass-through: the program parses with policy `KEEP`, removes its
  own options, and hands the kept arguments to Xt or GTK
  (`writeRemainingArguments(&argc, argv)`). With Xt, the program then calls
  `XtOpenDisplay` and checks that nothing is left; an argument still left is
  reported as an unknown option. With GTK, GTK reports what it does not
  know.
- Toolkit-native options (§5.7): an option can be declared with the
  single-dash spelling of the X Toolkit and marked as native to the
  toolkit. The parser validates it, records its value, and, when the
  program says the toolkit reads it itself (Xt, GLUT), writes it back to the
  arguments the toolkit receives. Only the window system group of §5.7
  declares such options.
- `java::ArrayList<java::String>` input for programs that already build
  one (`RaytracingOfflineExample`).
- The kernel's `ArgList` already turns into `argc`/`argv`.
- `-Dkey=value` stays the one way to set a system property
  (`SystemProperties`). The parser takes `-D` arguments only when the
  program enables it, and a program does not offer the same setting both as
  an option and as a property (V3).

### 3.4 Errors, help and exit codes

- An unknown option, a missing value, a value that does not parse, is out
  of range or is not a choice, a missing or extra operand: an error. The
  message names the option and the problem, lists the choices when there
  are any, and suggests the nearest option name for an unknown one.
- An option of a group whose requirement is not met (R7): a warning by
  (D4).
- An option given twice: the last one wins, as today.
- `reportOutcome` prints the help to standard output and returns exit code
  0 for `--help`; prints the diagnostics and `Try '<program> --help'.` to
  standard error and returns 2 for errors; prints warnings and lets the
  program continue otherwise.
- Programming errors (two options with the same name, a default outside
  its range) are reported through `Logger` at `FATAL_ERROR` when the group
  is registered, and the unit tests of each program register its groups.

## 4. Command line style (standard)

The rules follow the owner's decisions D1 to D9 (§8).

- S1. **Long options** are `--` plus lower-case ASCII words joined by `-`
  (`--camera-position`). No camel case, no upper case, no underscores.
- S2. **Short options** are a single letter after `-`, only for the
  standard options of the table below. No clustering (`-ab`), no attached
  values (`-o2`).
- S3. **Values** follow as separate arguments (`--width 640`) or after `=`
  (`--width=640`). An option with several values takes exactly that many
  (`--camera-position 8.16 1.99 0.81`); after `=` they are separated by
  commas (`--camera-position=8.16,1.99,0.81`). Values are consumed by
  count, so a negative number is a value, not an option.
- S4. **Booleans** are flags: `--name` sets true and, where the default is
  true or a script may need to say so, `--no-name` sets false. No `yes`/`no`
  values, no `-dont-`, `-not-` or `NO` forms.
- S5. **Choice values** are lower-case words joined by `-`
  (`gauss-seidel`, `tumblin-rushmeier`), matched exactly. The help lists
  them.
- S6. **No abbreviations** of names or values.
- S7. **Operands** (positional arguments) are reserved for input files,
  with their names in the usage line (`[options] SCENE.mgf`). Outputs and
  settings are options. `--` ends the options.
- S8. **Module options** start with the value that selects the module:
  `--radiance-method galerkin` → `--galerkin-*`,
  `--raytracing-method stochastic-raytracing` → `--stochastic-raytracing-*`.
  Options shared by all modules have no prefix (`--threads`).
- S9. **Units** are part of a name when the value has a physical unit that
  is not obvious (`--marker-size-mm`), as in the MGF reader's unit-bearing
  names.
- S10. **Environment variables** only give defaults; each one has an option
  with the same meaning (`SCENE_EDITOR_GUI_LANGUAGE` → `--gui-language`).
- S11. **Window system options keep the X Toolkit spelling** (D8): every
  program that opens a window accepts the standard set of §5.7
  (`-display`, `-geometry`, `-title`, `-iconic`, and `-fn` where the program
  draws text with window system fonts), with Xt's single dash and meaning,
  whatever library makes its windows. They are the only single-dash long
  names. Because the programs' own options always start with `--`, they
  never collide with them, nor with the rest of Xt's options (`-xrm`,
  `-bg`...), which the Xt programs keep through Xt itself.
- S12. **Window size** comes from `-geometry`. `--width` and `--height` are
  the size of an image written to a file (offline rendering).

Standard names: one concept, one spelling in every program.

| Option | Meaning |
|---|---|
| `--help`, `-h` | Print the help and exit 0 (every program) |
| `--print-configuration` | Print the resolved value of every option, as a command line that reproduces it, and exit 0 (every program with more than a few options) |
| `--output FILE`, `-o` | Main output file |
| `--output-dir DIR` | Output folder |
| `--width N`, `--height N` | Size of the output image, in pixels (S12) |
| `--threads N` | Worker threads (`0`: one per processor) |
| `--parallel` | Use the parallel executor (programs whose parallelism is on/off) |
| `--offline` | Render without a window |
| `--scene FILE` | Scene to load, when it is not the operand |
| `--tangible-server URL` | Tangible interface server |
| `--gui-language NAME` | GUI definition of `etc/gui` |
| `--automation-service` | Start the MCP automation service |
| `--verbose` | More messages on standard error |
| `-display NAME` | X display (every windowed program, §5.7) |
| `-geometry WxH+X+Y` | Window size and place, X11 geometry syntax (every windowed program) |
| `-title TEXT` | Window title (every windowed program) |
| `-iconic` | Start minimized (every windowed program) |
| `-fn FONT` | Window system font (programs that draw text with window system fonts) |

## 5. Target per program

### 5.1 RenderPark

- One `RpkCommandLine` object, owned by `RpkApplication`, holds the groups
  (`GeneralOptions`, `CameraOptions`, `RenderOptions`, `ToneMapOptions`,
  `BatchOptions`, `GalerkinOptions`, `StochasticJacobiOptions`,
  `RandomWalkOptions`, `PhotonMapOptions`, `RayMattingOptions`,
  `StochasticRaytracingOptions`, `BidirectionalPathTracingOptions`). The
  `OptionsGroup*` classes with static members, `EnumDesc`, `EnumAppOptions`
  and the `-background` pre-pass go away. `RpkConfiguration` stays (it is
  the display configuration, not an option group).
- One parse; then `applyTo` per group, in the order that today's passes
  produce, so the resolved state is the same (§6, G3).
- The latent bugs of §5.5 are fixed.
- The coupling of R6 becomes explicit: `--threads` is a general option
  read by Galerkin and the random walk final pass; the stochastic
  relaxation fields are written only by the options of the selected method.
- Builds without raytracing (`WITH_RAYTRACING=OFF`) do not register the
  raytracing groups, so their options are reported as unknown, which
  replaces `RpkApplication::failIfUnsupportedRaytracingOptionRequested`.
  The same holds for `--visual-debugger` without OpenGL. With OpenGL,
  the visual debugger's window takes the window system options of §5.7.
- `--help` exists, and the manual is rewritten (§5.6).
- The scene file is the only operand.

New names: Appendix A.

### 5.2 SceneEditorApplication

One group, `SceneEditorOptions`, shared by all variants, so that every
variant has the same command line for the same features:

| Option | Replaces | Variants |
|---|---|---|
| `--help`, `-h` | `-h` (framebuffer, kernel) | all |
| `--gui-language NAME` | positional language (framebuffer, kernel); `SCENE_EDITOR_GUI_LANGUAGE` stays as the default | all |
| `--gui-locale NAME` | `SCENE_EDITOR_GUI_LOCALE` stays as the default | Xt, GTK |
| `--tangible-server URL` | `-tangibleServer` | all with network |
| `--automation-service` | `-s` | Xt today; GTK and framebuffer when they get the service |
| `--automation-port N` | fixed 1234 | as above |
| `-display`, `-geometry`, `-title`, `-iconic`, `-fn` | Xt: through Xt; framebuffer: hand-parsed `-display`, `-geometry`/`-g`, `-fn`/`-font`; GTK: none | all except the kernel (§5.7) |

Variant-specific groups, registered only in their variant:

- `x11_framebuffer`: `--no-shared-memory` (replaces `-noshm`). Its
  `-display`, `-geometry`, `-fn` (and `-g`, `-font` aliases, which go) come
  from the window system group of §5.7, like in every other variant.
- kernel: `--video-mode NAME` (replaces the positional mode names). The
  longest likely command line,
  `--gui-language spanish --video-mode 1024x768x16`, fits the 256 bytes of
  `ArgList`.
- Xt variants: parse with `KEEP`, hand the rest (with the window system
  options written back) to `XtOpenDisplay`, then reject what is left
  (§3.3). GTK: parse with `KEEP`, apply the window system options through
  the GTK adapter of §5.7, hand the rest to `g_application_run`.

The same group serves the Turbo C++ BGI editor in the port plan.

### 5.3 Other VITRAL testsuite programs

Appendix B gives the new command line of each. In short:
`RaytracingOfflineExample`, `PolygonTriangulation`, `ShadersExample`,
`PolygonClippingExample`, `DoomExample` and `MD2Example` keep their GNU
names, lose the legacy duplicates and get the framework's errors and help;
`PolyhedralBoundedSolidExample` moves from camel case to S1 and drops the
`-Dpoly.*` duplicates; the Tangible tools and `MeshExample`/
`SolidTextureExample` move from single-dash camel case to S1 with units in
the names; `Rasterizer2DExample` and the offline examples get named
options for their settings and outputs. The callers in VITRAL change with
them: the `runAll.sh` and `run.sh` scripts of the testsuite folders, the
Scene Editor's `run.sh` and README, and the documents that quote command
lines (`doc/polyhedralBoundedSolidDevelopment`, `etc/solids` notes).

`_APITests` and `UnitTests` are out of scope (§9).

### 5.4 Documentation

- VITRAL `doc/commandLineOptions.md`: the style (§4), the standard names,
  the API with a complete example, how to add an option or a group, how to
  pass arguments through to a toolkit, how to test (§6), and the notes for
  the Java, TypeScript and Turbo C++ ports. This is the document agents are
  pointed to.
- One line in VITRAL `AGENTS.md` and in RenderPark's `AGENTS.md`: programs
  declare their options with `vsdk/toolkit/common/commandLineOptions` and
  follow `doc/commandLineOptions.md`; no program walks `argv` by hand.
- Each program's usage section in its README, and RenderPark's
  `doc/man.txt`, are generated from `--help` by a script
  (`scripts/usageDocs.sh --refresh` / `--check`), which the gates run.
- Every document that gives a command line is updated with the new names
  in the step that changes them (D2: no old spelling stays in a document
  that tells how to run something). Found on 2026-12-10:
  - VITRAL: `doc/portability.md`, `doc/bvhPlan.md`,
    `doc/flatBinaryTreeContract.md`, `doc/polyhedralBoundedSolidDevelopment/plan-stage0{1..5,9}*.md`,
    `etc/solids/kurlanderBowlHiddenLines.txt`, the READMEs of
    `SceneEditorApplication`, `cpp/x86_64_smp_kernel` (kernel shell
    commands with VGA mode names) and of each testsuite program, and the
    `run*.sh`/`runAll.sh` scripts beside them.
  - RenderPark: `README.md`, `cpp/README.md`, `doc/man.txt` (§5.6),
    `doc/rayCorpus/manifest.txt`, the plans that are still followed
    (`gpuPlan.md`, `performanceImprovementPlan.md`), `cpp/scripts/*.sh`,
    and `AGENTS.md`.
  - The original RenderPark web pages (`doc/html`) are a historical record
    and stay as they are.
  O0 repeats the search, and `scripts/usageDocs.sh --check` greps the
  documents for old option names from Appendices A and B.

### 5.5 Latent bugs (all fixed by this plan)

Fixing them is in scope, not a decision. Only the way to fix B5 is the
owner's (D5). No fix may change a corpus image (G2); a fix that changes the
resolved configuration of a corpus script (G3) is listed with the script.

| Bug | Finding | Fix | Step |
|---|---|---|---|
| B1 | A value that does not parse stops the group's pass silently (R1) | The framework reports it; exit code 2 | O5 |
| B2 | Unknown options are ignored, except in `argv[1]`, where they are only logged (R2) | Error with the nearest option name; exit code 2 | O5 |
| B3 | Order-dependent prefix abbreviations of names and choice values (R3) | Exact names and values; a corpus script that relies on an abbreviation is corrected | O5 |
| B4 | A later group's value can be taken by an earlier pass (R4) | One registry, one pass | O5 |
| B5 | `-raycast` does nothing (R5) | Removed (D5), with the 21 corpus scripts that pass it | O6 |
| B6 | `-monochromatic` writes the quarter circle divisions and does nothing (R5) | `--monochrome` sets `MgfMaterialConverter::setMonochrome`, as the manual and the original user guide describe; unit test and one smoke image outside the corpus | O5 |
| B7 | `-pmap-recon-iphotons` sets `reconCPhotons`, `-pmap-recon-photons` sets `reconIPhotons` (R5) | One option per field (`global`, `caustic`, `importance`), checked in O0 against `PhotonMapRadianceMethod` | O6 |
| B8 | `-gr-threads` also sets the random walk final threads (R6) | `--threads` as a general option, documented for both | O6 |
| B9 | `-srr-*` and `-rwr-*` write the same `StochasticRelaxation` fields; the last given wins (R6) | Only the group of the selected method is applied | O5 |
| B10 | Options of a module that is not selected are accepted silently (R7); `12_floorBidirectionalPathTracing.sh` passes `-rts-samples-per-pixel` | Warning (D4); the script line goes if O0 shows it has no effect | O5, O6 |
| B11 | Option values in static members, Galerkin options write a static (R8) | Group objects owned by `RpkApplication`; `applyTo(state)` | O5 |
| B12 | `-background solid` errors are printed and parsing goes on | `--background-color` as a `ColorRgbOption` with range [0, 1] | O5 |
| B13 | Coincident eye and focus, or up parallel to the view, are logged and the camera silently falls back to the defaults | Command line error | O5 |
| B14 | `doc/man.txt` lists options that do not exist and misses others (R11) | §5.6 | O8 |
| B15 | VITRAL testsuite: `atoi`/`atof` accept garbage, missing values are skipped, help texts drift (V2, V5) | Framework values, errors and generated help | O2–O4 |

### 5.6 RenderPark's manual

`doc/man.txt` is RenderPark's manual of the command line. It is rewritten,
not patched:

- Its option sections are generated from `rpk --help` by
  `scripts/usageDocs.sh --refresh` and checked by `--check` (G6), so every
  option of Appendix A appears with its value names, default, choices and
  the module it belongs to, and nothing that does not exist appears.
- A short hand-written part stays at the top: what an operand is, how
  modules are selected (`--radiance-method`, `--raytracing-method`) and
  which option groups apply to each, the exit codes, and two or three
  complete examples taken from the corpus scripts.
- `cpp/README.md` points to it instead of repeating options.
- The original RenderPark web pages in `doc/html` are a historical record
  and are not changed.

### 5.7 Window system options (D8)

Every program that opens a window accepts the same X Toolkit style options,
with the same meaning, whatever library makes its window. This needs a
group in VITRAL's base and one adapter per window library.

**Standard set.**

| Option | Meaning | Programs |
|---|---|---|
| `-display NAME` | X display to connect to | all windowed |
| `-geometry WxH+X+Y` | Size and place, X11 syntax: any part may be missing, negative offsets count from the right or bottom edge | all windowed |
| `-title TEXT` | Window title | all windowed |
| `-iconic` | Start minimized | all windowed |
| `-fn FONT` | Window system font | Xt variants, `x11_framebuffer` |

The other Xt options (`-xrm`, `-bg`, `-fg`, `-name`, `-synchronous`...)
stay available in the Xt programs, through Xt; they are not offered where
Xt is not used.

**Base (VITRAL `cpp/base/src/main`, builds in the kernel).**

- `WindowGeometry`: width, height, x, y, which of them were given and the
  sign of the offsets; parsing and writing of the X11 geometry syntax
  (`XParseGeometry` semantics) without Xlib.
- `WindowGeometryOption`: a `CommandLineOption` with a `WindowGeometry`
  value.
- `WindowSystemOptions`: the group of the standard set, built with or
  without `-fn`, with the toolkit-native spelling of §3.3, and getters.
  Package `vsdk/toolkit/gui` (above `18_command_line_options` in DGA
  `vitralCpp`).

**Adapters (one per window library), each a function of the library's
`*System` class that takes the default size and title of the program and
the `WindowSystemOptions`:**

| Library | Programs | How the options are applied |
|---|---|---|
| `xt` (Motif, Xaw) | Scene Editor, 4 variants | Written back to `argv` for `XtOpenDisplay`: Xt applies them itself, resources included |
| `glut` | RenderPark's visual debugger (`--visual-debugger`) | Written back to `argv` for `glutInit`, which reads `-display`, `-geometry`, `-iconic`; the title through `glutCreateWindow` |
| `glfw` | the nine `OpenGL4Examples` | Size, place, title and iconified state through `glfwCreateWindow`, `glfwSetWindowPos`, `glfwIconifyWindow`; `-display` sets `DISPLAY` before `glfwInit` on X11, and is reported as not supported on other platforms |
| `gtk4` | Scene Editor `gtk4_opengl4` | `gdk_display_open`, default size, title, minimize; GTK 4 cannot place a window, so `+X+Y` is reported as ignored |
| `xlib` framebuffer | Scene Editor `x11_framebuffer` | `XOpenDisplay`, size and place as today's `-geometry`, title, iconic hint, font |
| OpenCV `highgui` | `TangibleInterfaceMarkersDetectorServer --preview` | Size, place and title of the preview window; `-display` and `-iconic` reported as not supported |

An option a library cannot honor is a warning, never silently ignored. The
full-screen programs of the minimal kernel (VGA examples, kernel Scene
Editor) and of DOS have no window system: they keep `--video-mode` and do
not register the group. Offline rendering paths that create hidden GLFW
windows or pbuffers (`--offline`) do not apply it either.

### 5.8 Dependency groups (dependencyGraphAnalyzer)

The layering is kept in `/paradigmas/master/VSDK/dependencyGraphAnalyzer`,
one group file per layer, `etc/<folder>/NN_name.txt`, one node per line
(a path relative to the input folders for C++ and TypeScript, a class name
for Java). The group files are updated in the same step that adds, moves,
renames or deletes the files, never later, because the analyzer reports
the old nodes as stale and the new ones as orphans as soon as the sources
change. The owner often has uncommitted edits in these folders: a step
touches only the lines of its own files.

| Step | Project (folder) | Change |
|---|---|---|
| O1 | `vitralCpp` (`etc/vitralCpp`) | The framework files in `18_command_line_options.txt`, empty today |
| O1b | `vitralCpp` | `WindowGeometry`, `WindowGeometryOption`, `WindowSystemOptions` (package `vsdk/toolkit/gui`) in `61_gui.txt` |
| O5 | `renderpark` (`etc/renderpark`) | The VITRAL framework files and the two window classes of the subset in `12_vitral.txt`; `18_command_line_options.txt` deleted with the RenderPark copy; in `71_app_options.txt`, the `OptionsGroup*`, `EnumDesc`, `EnumAppOptions` and `BatchOptions` lines replaced by the new group classes |
| O6 | `renderpark` | The group classes that rename or split (Appendix A) |
| O7 | `renderpark`, `vitralCpp` | Check of both projects; no file of the plan in `999_orphans.txt` |

Not covered by any project, so nothing to update and no layering check:
VITRAL's window libraries (`xt`, `xm`, `xaw`, `glfw`, `glut`, `gtk4`,
`xlib`: `vitralCpp` reads only `base` and `opengl4`) and VITRAL's testsuite
programs, the Scene Editor included. `vulkanSimple` reads its own copy of
VITRAL's base (`/paradigmas/master/vulkan/simpleRaytracer/base`); it
changes only when that copy is refreshed from VITRAL, and then its group
files follow `vitralCpp`.

The check is the analyzer's MCP service (`analyze_grouping` per project,
JSON-RPC through curl at `localhost:8080/mcp`): 0 backward edges, 0
orphans, 0 stale nodes. The agents do not start the backend; when it does
not answer, they ask the owner to start it.

## 6. Gates

- G1. **VITRAL build.** `cpp/scripts/compile.sh` passes, including the
  x86_64 kernel (the package is in `base/src/main`, so it must build
  without the STL); the package's unit tests pass. Every local VITRAL change
  is synced to `~/VITRAL/vitral/cpp` before the gate.
- G2. **RenderPark image gate.** The corpus through
  `cpp/scripts/runAllParallel.sh --threads 72` (23 images), compared with
  the goldens: identical. No step of this plan may change an image.
- G3. **Configuration equivalence.** O0 adds a dump of the resolved
  configuration to the current program (every value the options can reach:
  Galerkin, stochastic relaxation, element hierarchy, photon map, ray
  matting, bidirectional and stochastic raytracing states, tone mapping
  context, camera, batch options, MGF reader configuration, scene
  acceleration, display configuration). For each corpus script, the dump
  of the new program (with the names of Appendix A) equals the dump of the
  old one. In O6 `--print-configuration` takes over and the temporary dump
  is removed.
- G4. **Subset and layering.** `scripts/vitralSubset.sh --check` passes.
  DGA (§5.8): the projects the step touches (`renderpark`, `vitralCpp`;
  in phase 2 the port projects of §11) have 0 backward edges, 0 orphans
  and 0 stale nodes.
- G5. **Testsuite programs.** Each changed program builds in all its
  variants (`SceneEditorApplication/compileAllVariants.sh` for the editor);
  `--help` exits 0, an unknown option exits 2; the offline examples write
  byte-identical outputs with the new command lines; the Scene Editor
  starts in each X11 variant (the xdotool recipe) and in the kernel under
  QEMU (headless recipe, serial console). Each windowed program is started
  once with `-geometry 400x300+50+60 -title test`, and `xwininfo` checks
  size, place and title (place excepted under GTK 4).
- G6. **Documentation.** `scripts/usageDocs.sh --check` passes in both
  repositories.

Tests are run one at a time, never several corpora at once; Turbo C++ tests
only at the end of the port plan.

## 7. Steps

### Progress

| Step | State |
|---|---|
| O0 Baseline | done 2026-12-11: G3 dumps of the 24 corpus scripts and 7 extended cases; B7 and B10 checked; pilot outputs recorded |
| O1 Framework in VITRAL | done 2026-12-11: package `commandLineOptions`, golden texts in `etc/commandLineOptions`, G1 (kernel included, 2081 tests; 2088 after the later additions) |
| O1b Window system options | done 2026-12-11: base classes and the xt, glut, glfw, gtk4 and xlib adapters (OpenCV preview in O4) |
| O2 Pilot programs | done 2026-12-11: G5 byte-identical (31 scenes, 590 triangulations); API additions `setMinimum`, wrapped choice tables; `PolygonTriangulation` drops `--input` (the input is the operand, D9) and its algorithm names come from a private table of `TriangulatorFactory` |
| O3 Scene Editor | done 2026-12-11: `SceneEditorOptions` shared by the six variants and the kernel `sceneEditor` (`--video-mode`); G5 on all six variants (window check 400x300+50+60 except GTK 4: place ignored, width raised to the editor's minimum) and the kernel under QEMU; Xt application name fixed to `sceneEditor` (`-geometry` and `-title` never reached the Athena shells) |
| O4 Other testsuite programs | done 2026-12-11: OpenGL4Examples, OfflineExamples, Tools, kernel `vga`, `vitralRasterizer`, `vitralRaytracer`; G5 byte-identical outputs and window checks; OpenCV preview adapter; deviations: ShadersExample `--offline` flag plus `--output`, creators' output as `--output` (S7), `--fixture-index` dropped |
| O5+O6 RenderPark on the framework, new names (merged, see O5) | done 2026-12-11: G2 23/23 MATCH (13 within its parallel random walk bound); `--monochrome` smoke image all gray (unit test `MgfReaderSpecification.MonochromeOption`); G3 equal but the documented cases (script 12; extended cases B3, B9, B10), `--print-configuration` feed-back equal in all 31 cases; G4 subset and DGA `renderpark` clean; builds without raytracing and without OpenGL checked; API additions `setRequired`, `ColorRgbOption` without default |
| O7 Layering check | done 2026-12-11 (after O3/O4): `renderpark` and `vitralCpp` 0 backward, 0 orphans, 0 stale (the `vitralCpp` mutual pair GUI_GIZMO/GUI_VIEWPORT predates this plan) |
| O8 Documentation | done 2026-12-11: VITRAL `doc/commandLineOptions.md`, `AGENTS.md` line, `scripts/usageDocs.sh` (19 README usage sections generated from `--help`, old-name grep); RenderPark `scripts/usageDocs.sh`, `doc/man.txt`, `AGENTS.md` line; G6 passes in both; framework follow-ups: enum `ParseStatus` (Xlib `Status` macro), `isPresent` (no "missing required" after a bad value), choice descriptions under very long names; G1 again 2088 tests, kernel included |
| O9 Owner verifies and commits the C++ port | done 2026-12-11 (VITRAL 7115cb80e) |
| P1 Three port agents (Turbo C++, Java, TypeScript) | done 2026-12-12: the three ports build with 0 warnings, framework tests equal the C++ goldens, `--print-configuration` equal to C++ for every corpus script (GP3, ports' missing options excepted), DGA clean but the pre-existing RayCrossing→SceneSolid edge in Java/TS |
| P2 Integration and gates, one port at a time | Java done 2026-12-12 (GP2 23/23 MATCH); TypeScript: every gate but GP2, whose corpus run brings the machine down (owner: skipped until the port's memory use is analyzed); Turbo C++: gates by its agent, tests at the end of the plan |
| P3 Owner verifies and commits each port | VITRAL committed 2026-12-11 (cpp 35e3f403d, Java e8f9bab9e, Turbo C++ d9601c6c9, TypeScript cb05716fe); RenderPark pending |

### O0. Baseline

- Record the option inventory of Appendix A with each option's type,
  values, default and target field, from the code (not from
  `doc/man.txt`).
- Add the temporary configuration dump of G3 to the current RenderPark and
  store the dump of every corpus script.
- Check B5 to B10 (§5.5) against the code: what `-rts-samples-per-pixel` does under
  `BidirectionalPathTracing` (if nothing, the script line goes away in O6
  without changing the image), and which photon map field each
  reconstruction option is meant to set.
- Record the current outputs of the VITRAL offline examples for G5.

### O1. Framework in VITRAL

- Write the package of §3.2 in VITRAL `cpp/base/src/main/vsdk/toolkit/common/commandLineOptions`
  with unit tests in `cpp/base/src/test`: values by count, negative
  numbers, `--name=value` and comma lists, `--`, `--no-` flags, ranges,
  choices, unknown option and the suggested name, missing and extra
  operands, `KEEP` and write-back to `argv`, duplicate registration, group
  requirements, help text, Markdown reference and `--print-configuration`
  text as golden files.
- Settle the final class and file names, and their 8.3 mappings.
- DGA `vitralCpp`: the package in `18_command_line_options` (§5.8).
- Gate: G1, G4 (`vitralCpp`).

### O1b. Window system options

§5.7: `WindowGeometry`, `WindowGeometryOption` and `WindowSystemOptions` in
VITRAL base with unit tests (the geometry syntax against `XParseGeometry`
cases), DGA `vitralCpp` `61_gui` (§5.8), and the adapters of the `xt`,
`glut`, `glfw`, `gtk4` and `xlib` libraries. The programs start using them in O3 (Scene Editor), O4
(`OpenGL4Examples`, detector server) and O5 (RenderPark's visual debugger).
Gate: G1, G4 (`vitralCpp`).

### O2. Pilot programs

`RaytracingOfflineExample` (input from `java::ArrayList<java::String>`)
and `PolygonTriangulation` (operands and an output folder) move to the
framework, with the names of Appendix B and their `runAll.sh` scripts. The
API is corrected here if the pilots need it, before more programs use it.
Gate: G1, G5 for both.

### O3. Scene Editor

`SceneEditorOptions` and the variant groups of §5.2 in all six entry
points; `TangibleInterfaceConnection::processArguments` takes the parsed
value instead of `argv`; `run.sh`, the README and the MCP automation
documentation use the new names. Gate: G1 (the framebuffer sources are
shared with the kernel), G5.

### O4. Other testsuite programs

The remaining programs of Appendix B, with their scripts and documents.
Gate: G1, G5.

### O5. RenderPark on the framework, old names

The groups of §5.1 are written with the framework, still taking today's
names and value spellings, so that the corpus scripts are unchanged. The
framework is taken from VITRAL through the subset already
(`scripts/vitralSubset.sh --refresh`) and the RenderPark copy of the
package is deleted; the subset also takes `WindowGeometry`,
`WindowGeometryOption` and `WindowSystemOptions` for the visual debugger,
whose GLUT window reads the window options that the group writes back to
`argv` (RenderPark does not take VITRAL's `glut` library). DGA `renderpark`
is updated in this step (§5.8). The bugs of §5.5 marked O5 are fixed: bad values and
unknown options become errors, abbreviations are no longer accepted, one
pass, no static state, `--monochrome` works. If a corpus script relies on
an abbreviation, the script is corrected. Gate: G2, G3, G4.

Done merged with O6 (2026-12-11): RenderPark went to the framework with
the names of Appendix A directly, as two passes over the same files would
have rewritten every group twice. G3 compares the old program with the old
names against the new program with the new names (the translation of the
names is mechanical, `scratchpad g3/translate.py`); the old names were
never accepted by the new program. Notes of the implementation:

- The batch group is `BatchOutputOptions` (the name `BatchOptions` was the
  value class read by `Batch`, which is gone: `Batch` reads the group's
  getters, no static state).
- The radiance method's options are applied after the method is created
  (the stochastic relaxation methods set their defaults in their
  constructors), and Galerkin's `setStrategy` after the Galerkin options
  (it reads `--galerkin-clustering`). `--threads` is applied for every
  method, as `-gr-threads` was.
- `RadianceMethod::parseOptions(argc, argv)`, empty in the four methods,
  is removed; `SceneBuilder` takes the scene file and the background
  instead of `argv`.
- The visual debugger's GLUT window takes `WindowSystemOptions` and builds
  the arguments of `glutInit` itself (`-display`, `-iconic`), as VITRAL's
  `GlutSystem` does, and sets size, place and title from the options;
  nothing is written back to `argv`.
- Camera checks (B13) and the length of the bidirectional path tracing
  expressions are command line errors, added after the parse.
- G3 differences, all expected: script 12 loses
  `-rts-samples-per-pixel 100`, which bidirectional path tracing never
  read (B10); extended case c3 `-rwr-score Last-N` was taken as
  `Last-but-N` by the old prefix match (B3); c4 to c7 pass options of
  methods that are not selected, now warnings without effect (B9, B10).

### O6. RenderPark names

The names and values of Appendix A; `cpp/scripts`, `README.md`,
`doc/rayCorpus/manifest.txt` and the RenderPark documents that are not
historical records follow; the bugs of §5.5 marked O6 are fixed
(`-raycast` removed, the photon map reconstruction options,
`--threads`, the inapplicable option of script 12);
`--print-configuration` replaces the temporary dump. The Java, TypeScript
and Turbo C++ ports keep their own scripts with the old names until their
port plan. Gate: G2, G3, G4.

### O7. Layering check

Both DGA projects of phase 1 (`renderpark`, `vitralCpp`) are analyzed
after the last code change: 0 backward edges, 0 orphans, 0 stale nodes,
and every file of the plan in the group §5.8 gives it. `vitralSubset.sh
--check` passes. Gate: G4.

### O8. Documentation

§5.4: VITRAL `doc/commandLineOptions.md`, the `AGENTS.md` lines, the
generated usage sections and `scripts/usageDocs.sh`; RenderPark's manual
as §5.6. Gate: G6.

### O9. Owner verifies and commits the C++ port

The C++ phase ends with a report to the owner: steps done, gate results,
the list of renamed options and changed documents. The owner verifies and
commits RenderPark's `cpp/` and VITRAL's `cpp/` (with the documents). That
commit is the reference of phase 2: no port agent starts before it exists.

## 8. Decisions of the owner

Taken on 2026-12-10:

- D1. **Style: GNU** long options `--name` in RenderPark and VITRAL (§4).
- D2. **Old names: clean break**, with the migration tables of Appendix A
  and B, and the documentation updated (§5.4).
- D3. **Module prefixes: the selector value in full** (`--galerkin-`,
  `--stochastic-raytracing-`, `--bidirectional-path-tracing-`).
- D4. **Options of a module that is not selected: warning.**
- D5. **`-raycast` is removed** (B5).
- D6. **Booleans only as `--name`/`--no-name`.**
- D7. **Positional settings and outputs become options**; input files
  stay operands.
- D8. **Window system options keep the X Toolkit spelling, and they become
  standard**: every program with a window accepts them, through a group in
  VITRAL's base and one adapter per window library (§5.7, S11, O1b).
- D9. **`-D` stays only as the general Java-style mechanism**; no program
  offers a setting both as an option and as a property:
  `PolyhedralBoundedSolidExample` loses its `poly.*` properties, keeping
  only its options.

- D10. **The standard window set of §5.7** (`-display`, `-geometry`,
  `-title`, `-iconic`, and `-fn` where fonts come from the window system).
  Taken as proposed in O1b (2026-12-11).

## 9. Risks

- Xt abbreviations: if an editor option reaches `XtOpenDisplay`, Xt may
  take it as an abbreviation of one of its own. The editor parses first
  and removes its options (§3.3); G5 starts each Xt variant with every
  editor option.
- `GApplication` has options of its own (`--gapplication-service`); the
  editor's names must not reuse them.
- Window systems differ (§5.7): GTK 4 cannot place windows, GLFW reaches
  the X display only through `DISPLAY`, and Wayland, macOS and Windows have
  no `-display`. Each case is a reported warning, and G5 checks the X11
  behavior.
- Parsing doubles: a parser other than `strtod` could change the last bit
  of a camera coordinate and an image. `CommandLineValueParser` keeps
  `strtod`; G2 and G3 catch any difference.
- RenderPark's corpus scripts exist once per port. Only `cpp/scripts`
  changes in O6; the other copies change with their port.
- Help texts are golden files in four ports: the formatter has to be
  written so that Java's and TypeScript's string handling gives the same
  text (no locale-dependent number formatting: values are written with
  `java::Double::toString`).
- The kernel's `ArgList` limits (8 arguments, 256 bytes) are enough for the
  editor but not for long command lines in other kernel programs; raising
  them is a kernel change, outside this plan.

## 10. Out of scope

- The static `GalerkinRadianceMethod::galerkinState`: the Galerkin options
  write an object passed to `applyTo`; removing the static is part of the
  parallel Galerkin direction.
- Option files (`@file`), shell completion and translated help texts; the
  declarations make them possible later.
- `_APITests` and `UnitTests`.

## 11. Phase 2: the ports (three agents)

After O9, three agents are launched at the same time, one per port. Each
carries the committed C++ work to its port, in VITRAL and in RenderPark.
The C++ commit is the reference: same class names, same package layout,
same option names, same help texts, same initial values (RenderPark's
`cpp` is the reference of its ports).

### 11.1 Rules for the three agents

- **Folders.** Each agent changes only its port: VITRAL `<port>/`,
  RenderPark `<port>/`, and the DGA group folders of its two projects
  (§11.3). Nothing in either `cpp/`, nothing of another port. Shared
  documents (VITRAL `doc/commandLineOptions.md`, both `AGENTS.md`) are
  not edited by the agents: each agent reports its port notes, and they
  are merged into the documents in P2.
- **VITRAL first.** A change to a file of RenderPark's VITRAL subset is
  made in VITRAL `<port>/` and copied with
  `<port>/scripts/vitralSubset.sh --refresh`; `--check` must pass.
- **Edit and build only.** The agents build and run unit tests and
  `--help` checks; they do not run image corpora. The corpora run in P2,
  one port at a time.
- **Help texts.** The golden help texts and `--print-configuration`
  texts of the C++ unit tests are the goldens of the ports, byte for byte.
- **No commits.** The owner commits each port in P3.
- **Report.** Files changed, build and unit test results, programs
  migrated, options a port cannot offer (with the reason), port notes for
  `doc/commandLineOptions.md`, DGA results.

### 11.2 Scope of each agent

| | Turbo C++ | Java | TypeScript |
|---|---|---|---|
| Framework | VITRAL `turboc/base`, C++98 subset of VITRAL `turboc/README.md` (`BOOLEAN`, enumerator constants, no member templates, no `template <>`, no `typename`, C headers, `strcasecmp` only behind `__TURBOC__` alternatives), 8.3 names (`turboc/mappings.csv`, `map_to_83.py`) | VITRAL `java/base`, package `vsdk.toolkit.common.commandLineOptions`, Java 17, warning-free build | VITRAL `typescript/base`, same package path |
| Window system options (§5.7) | Xt, Xaw, Motif and GLUT libraries of VITRAL `turboc`; DOS BGI programs are full-screen and keep their mode option | AWT/JOGL adapter: bounds, title, iconified state; `-display` reported as not supported (AWT reads `DISPLAY` when the JVM starts) | Node programs have no windows; browser programs have no command line (their URL parameters are out of scope) |
| VITRAL testsuite | every program of `turboc/testsuite` that takes options (Scene Editor Xt and BGI variants included) | every program of `java/testsuite` that takes options (Jogl4, Offline, Tools, Distributed, Scene Editor) | every Node program of `typescript/testsuite` that takes options |
| RenderPark | `turboc/` application groups (Appendix A), scripts, `doc` of the port; options the port lacks (`--threads`: no threads under DOS) are not registered, so they are reported as unknown | `java/` groups, scripts (`runAll` detaches: wait for `output/*.status`) | `typescript/` groups, scripts, worker configuration transfer |
| DGA projects | `renderparkTurboC`, `vitralTurboC` | `rpk` (folder `renderparkJava`), `vitral` (folder `vitralJava`) | `renderpark-typescript`, `vitralTypescript` |

The first step of each agent is the inventory of its port's programs that
take options, which it adds to its report; programs with no C++
counterpart follow §4 and Appendix B by analogy.

### 11.3 Dependency groups of the ports

As §5.8, in the same step as the file changes. RenderPark's ports: the
`18_command_line_options.txt` of each port project is deleted, the VITRAL
framework files and window classes of the port's subset go to its
`12_vitral.txt`, and `71_app_options.txt` lists the
new group classes. VITRAL's ports: the framework in
`18_command_line_options.txt` (it exists, empty, in `vitralJava`; it is
created in `vitralTypescript` and `vitralTurboC`), the window classes in
`61_gui.txt`, as in `vitralCpp`. Each of the six projects ends with 0
backward edges, 0 orphans and 0 stale nodes.

### 11.4 P2: integration and gates, one port at a time

When the three agents have reported, their work is reviewed and checked
port by port: Java, then TypeScript, then Turbo C++ (Turbo C++ tests come
last). For each port:

- GP1. The port builds in VITRAL and RenderPark; unit tests pass; help
  texts equal the C++ goldens.
- GP2. RenderPark's image corpus of the port (`runAllParallel.sh
  --threads 72`, never two corpora at once) matches the port's goldens.
- GP3. For every corpus script, the port's `--print-configuration` equals
  the C++ one: the same command line resolves to the same configuration in
  every port.
- GP4. `<port>/scripts/vitralSubset.sh --check`; DGA as §11.3.
- GP5. The port's testsuite programs: `--help` exits 0, an unknown option
  exits 2; offline outputs unchanged; windowed programs start with the
  window options.
- GP6. The port's documents use the new names (`usageDocs.sh --check`
  where the port has it); the port notes are merged into VITRAL
  `doc/commandLineOptions.md`.

Turbo C++ is checked with the port's build (gcc, C++98, `-m32`); a build
on the DOS nodes follows the deployment procedure of VITRAL
`doc/portability.md` only when the owner asks for it.

### 11.5 P3: commits

The owner verifies and commits each port, in the order of P2, as one
commit per port in each repository.

## Appendix A. RenderPark options

Old name → new name (S1 to S8, D3). `[no-]` marks a
negatable flag. Values are listed where they change.

**General** (no prefix)

| Old | New |
|---|---|
| `-width N`, `-height N` | `--width N`, `--height N` |
| `-nqcdivs N` | `--quarter-circle-divisions-lights N --quarter-circle-divisions-reflectors N` (until 2026-12-16 one option, `--quarter-circle-divisions N`) |
| `-force-onesided`, `-dont-force-onesided` | `--[no-]force-one-sided` |
| `-monochromatic` | `--monochrome` (D5) |
| `-glutDebug` | `--visual-debugger` |
| `-scene-acceleration M` | `--scene-acceleration {wald2007,voxel,bruteforce}` |
| `-background solid R G B` | `--background-color R G B` |
| `-gr-threads N` | `--threads N` (also the random walk final pass, R6) |
| `-radiance-method M` | `--radiance-method {galerkin,stochastic-jacobi,random-walk,photon-map}` |
| `-raytracing-method M` | `--raytracing-method {none,ray-casting,ray-matting,stochastic-raytracing,bidirectional-path-tracing}` |
| `-iterations N` | `--iterations N` |
| `-radiance-image-savefile F` | `--radiance-image-output FORMAT` |
| `-radiance-model-savefile F` | `--radiance-model-output FORMAT` |
| `-raytracing-image-savefile F` | `--raytracing-image-output FILE` |
| `-save-modulo N` | `--save-every N` |
| `-save-last-only` | `--save-last-only` |
| `-timings` | `--timings` |

**Camera** (`camera-`)

| Old | New |
|---|---|
| `-eyepoint X Y Z` | `--camera-position X Y Z` |
| `-center X Y Z` | `--camera-focus X Y Z` |
| `-updir X Y Z` | `--camera-up X Y Z` |
| `-fov DEGREES` | `--camera-fov DEGREES` |

**Render**

| Old | New |
|---|---|
| `-flat-shading` | `--flat-shading` |
| `-no-culling` | `--no-backface-culling` |
| `-outlines` | `--wires` |
| `-outline-color R G B` | `--wire-color R G B` |
| `-raycast` | removed (D5) |

**Tone mapping** (`tone-map-`, `color-space-`)

| Old | New |
|---|---|
| `-tonemapping M` | `--tone-map {lightness,tumblin-rushmeier,ward,revised-tumblin-rushmeier,ferwerda}` |
| `-brightness-adjust F` | `--tone-map-brightness F` |
| `-adapt M` | `--tone-map-adaptation {none,average,median}` |
| `-lwa F` | `--tone-map-world-adaptation-luminance F` |
| `-ldmax F` | `--tone-map-max-display-luminance F` |
| `-cmax F` | `--tone-map-max-display-contrast F` |
| `-gamma G` | `--tone-map-gamma G` |
| `-rgbgamma R G B` | `--tone-map-gamma-rgb R G B` |
| `-red X Y`, `-green`, `-blue`, `-white` | `--color-space-red X Y`, `--color-space-green`, `--color-space-blue`, `--color-space-white` |

**Galerkin** (`galerkin-`)

| Old | New |
|---|---|
| `-gr-iteration-method M` | `--galerkin-iteration-method {jacobi,gauss-seidel,southwell,parallel-jacobi}` |
| `-gr-shaft-culling M` | `--galerkin-shaft-culling {never,refinement,always}` |
| `-gr-clustering-strategy M` | `--galerkin-clustering-strategy {isotropic,oriented,z-visibility}` |
| `-gr-hierarchical`, `-gr-not-hierarchical` | `--[no-]galerkin-hierarchical` |
| `-gr-lazy-linking`, `-gr-no-lazy-linking` | `--[no-]galerkin-lazy-linking` |
| `-gr-clustering`, `-gr-no-clustering` | `--[no-]galerkin-clustering` |
| `-gr-importance`, `-gr-no-importance` | `--[no-]galerkin-importance` |
| `-gr-ambient`, `-gr-no-ambient` | `--[no-]galerkin-ambient` |
| `-gr-link-error-threshold F` | `--galerkin-link-error-threshold F` |
| `-gr-min-elem-area F` | `--galerkin-min-element-area F` |

**Stochastic Jacobi** (`stochastic-jacobi-`, old `-srr-`)

| Old | New |
|---|---|
| `-srr-ray-units N` | `--stochastic-jacobi-ray-units N` |
| `-srr-bidirectional yes/no` | `--[no-]stochastic-jacobi-bidirectional` |
| `-srr-control-variate yes/no` | `--[no-]stochastic-jacobi-control-variate` |
| `-srr-indirect-only yes/no` | `--[no-]stochastic-jacobi-indirect-only` |
| `-srr-importance-driven yes/no` | `--[no-]stochastic-jacobi-importance-driven` |
| `-srr-sampling-sequence S` | `--stochastic-jacobi-sampling-sequence {pseudo-random,halton,niederreiter}` |
| `-srr-approximation A` | `--stochastic-jacobi-approximation {constant,linear,bilinear,quadratic,cubic}` |
| `-srr-hierarchical yes/no` | `--[no-]stochastic-jacobi-hierarchical` |
| `-srr-clustering M` | `--stochastic-jacobi-clustering {none,isotropic,oriented}` |
| `-srr-epsilon F` | `--stochastic-jacobi-hierarchy-epsilon F` |
| `-srr-minarea F` | `--stochastic-jacobi-min-element-area F` |
| `-srr-display W` | `--stochastic-jacobi-display {total-radiance,indirect-radiance,importance}` |
| `-srr-discard-incremental yes/no` | `--[no-]stochastic-jacobi-discard-incremental` |
| `-srr-incremental-uses-importance yes/no` | `--[no-]stochastic-jacobi-incremental-uses-importance` |
| `-srr-naive-merging yes/no` | `--[no-]stochastic-jacobi-naive-merging` |
| `-srr-nondiffuse-first-shot yes/no` | `--[no-]stochastic-jacobi-non-diffuse-first-shot` |
| `-srr-initial-ls-samples N` | `--stochastic-jacobi-initial-light-source-samples N` |

**Random walk** (`random-walk-`, old `-rwr-`)

| Old | New |
|---|---|
| `-rwr-ray-units N` | `--random-walk-ray-units N` |
| `-rwr-continuous yes/no` | `--[no-]random-walk-continuous` |
| `-rwr-control-variate yes/no` | `--[no-]random-walk-control-variate` |
| `-rwr-indirect-only yes/no` | `--[no-]random-walk-indirect-only` |
| `-rwr-sampling-sequence S` | `--random-walk-sampling-sequence {pseudo-random,halton,niederreiter}` |
| `-rwr-approximation A` | `--random-walk-approximation {constant,linear,bilinear,quadratic,cubic}` |
| `-rwr-estimator E` | `--random-walk-estimator {shooting,gathering}` |
| `-rwr-score K` | `--random-walk-estimator-kind {collision,absorption,survival,last-but-n,last-n}` |
| `-rwr-numlast N` | `--random-walk-last-n N` |

**Photon map** (`photon-map-`, old `-pmap-`)

| Old | New |
|---|---|
| `-pmap-do-global yes/no` | `--[no-]photon-map-global` |
| `-pmap-global-paths N` | `--photon-map-global-paths N` |
| `-pmap-g-preirradiance yes/no` | `--[no-]photon-map-global-preirradiance` |
| `-pmap-do-caustic yes/no` | `--[no-]photon-map-caustic` |
| `-pmap-caustic-paths N` | `--photon-map-caustic-paths N` |
| `-pmap-render-hits` | `--photon-map-render-hits` |
| `-pmap-recon-gphotons N` | `--photon-map-global-reconstruction-photons N` |
| `-pmap-recon-iphotons N`, `-pmap-recon-photons N` | `--photon-map-caustic-reconstruction-photons N`, `--photon-map-importance-reconstruction-photons N` (by field, D5) |
| `-pmap-balancing yes/no` | `--[no-]photon-map-kd-tree-balancing` |

**Ray matting** (`ray-matting-`, old `-rm-`)

| Old | New |
|---|---|
| `-rm-samples-per-pixel N` | `--ray-matting-samples-per-pixel N` |
| `-rm-pixel-filter F` | `--ray-matting-pixel-filter {box,tent,gaussian-sqrt2,gaussian-half}` |

**Stochastic raytracing** (`stochastic-raytracing-`, old `-rts-`)

| Old | New |
|---|---|
| `-rts-samples-per-pixel N` | `--stochastic-raytracing-samples-per-pixel N` |
| `-rts-no-progressive` | `--no-stochastic-raytracing-progressive` |
| `-rts-rad-mode M` | `--stochastic-raytracing-radiance-mode {none,direct,indirect,photon-map}` |
| `-rts-no-lightsampling` | `--no-stochastic-raytracing-light-sampling` |
| `-rts-l-mode M` | `--stochastic-raytracing-light-mode {power,important,all}` |
| `-rts-l-samples N` | `--stochastic-raytracing-light-samples N` |
| `-rts-scatter-samples N` | `--stochastic-raytracing-scatter-samples N` |
| `-rts-do-fdg` | `--stochastic-raytracing-first-diffuse-glossy` |
| `-rts-fdg-samples N` | `--stochastic-raytracing-first-diffuse-glossy-samples N` |
| `-rts-separate-specular` | `--stochastic-raytracing-separate-specular` |
| `-rts-s-mode M` | `--stochastic-raytracing-reflection-sampling {bsdf,classical}` |
| `-rts-min-path-length N`, `-rts-max-path-length N` | `--stochastic-raytracing-min-path-length N`, `--stochastic-raytracing-max-path-length N` |
| `-rts-NOdirect-background-rad` | `--no-stochastic-raytracing-direct-background` |
| `-rts-NOindirect-background-rad` | `--no-stochastic-raytracing-indirect-background` |

**Bidirectional path tracing** (`bidirectional-path-tracing-`, old `-bidir-`)

| Old | New |
|---|---|
| `-bidir-samples-per-pixel N` | `--bidirectional-path-tracing-samples-per-pixel N` |
| `-bidir-no-progressive` | `--no-bidirectional-path-tracing-progressive` |
| `-bidir-max-eye-path-length N`, `-bidir-max-light-path-length N`, `-bidir-max-path-length N`, `-bidir-min-path-length N` | `--bidirectional-path-tracing-max-eye-path-length N`, `-max-light-path-length`, `-max-path-length`, `-min-path-length` |
| `-bidir-no-light-importance` | `--no-bidirectional-path-tracing-light-importance` |
| `-bidir-use-regexp` | `--bidirectional-path-tracing-regular-expressions` |
| `-bidir-use-emitted yes/no`, `-bidir-rexp-emitted E` | `--[no-]bidirectional-path-tracing-emitted`, `--bidirectional-path-tracing-emitted-expression E` |
| `-bidir-reg-direct yes/no`, `-bidir-rexp-direct E` | `--[no-]bidirectional-path-tracing-direct`, `--bidirectional-path-tracing-direct-expression E` |
| `-bidir-reg-indirect yes/no`, `-bidir-rexp-indirect E` | `--[no-]bidirectional-path-tracing-indirect`, `--bidirectional-path-tracing-indirect-expression E` |

## Appendix B. VITRAL testsuite programs

| Program | New command line (changes only) |
|---|---|
| Scene Editor | §5.2 |
| `RaytracingOfflineExample` | `[options] [SCENE.ray]`: the scene is the operand, `--scene`/`-s` go (V3); `--output`/`-o`; `--no-save` (drops `nosave`, `-n`, `--nosave`); `--parallel` (drops `-parallel`); `--mesh-acceleration {bruteforce,wald2007,voxel}` (drops `-m`); `--statistics` (was `--stats`) |
| `PolygonTriangulation` | operands `[INPUT [OUTPUT]]` become `INPUT` and `--output`; other names unchanged; drops the one-letter aliases except `-h` and `-o` |
| `Rasterizer2DExample` | `--mode {line,...} --output FILE --width N --height N` instead of four positional values |
| `ImageOfflineExample`, `WireframeOfflineExample` | `--output FILE` instead of the positional output |
| `AlgebraicExpressionExample` | operands as today; an expression starting with `-` needs `--` before it |
| `ShadersExample` | `--geometry` (the shape fixture) becomes `--shape`, so it is not confused with `-geometry` (S11); `--width`/`--height` stay for the offline image (S12); `--hud` and `--hud=off` become `--[no-]hud`; `--with`/`--without` become `ChoiceListOption`s; errors through the framework instead of exceptions |
| `PolygonClippingExample` | drops `-offline`; `--wires`, `--surfaces`, `--points` become `--[no-]` flags; `--polygon-surface-tessellation-mode` dropped in favour of `--tessellation-mode` |
| `PolyhedralBoundedSolidExample` | `--motif-sweep`, `--solid-model`, `--csg-sample`, `--appel-dump`, `--edge-index`, `--face-id`, `--motif-index`, `--normal-threshold-degrees`; `--screenshot` becomes `--output`; the `poly.*` properties (`poly.offline`, `poly.output`, `poly.normalThresholdDeg`...) and the reading of them go, so each setting has one way (D9) |
| `DoomExample` | unchanged names, framework errors and help |
| `MD2Example` | unchanged names (`--select NAME TYPE` takes two values), framework errors and help |
| `MeshExample`, `SolidTextureExample` | `--tangible-server URL` |
| `TangibleInterfaceLabelsCreator` | `--label-size-mm F`, `--circle-hole-radius-mm F` |
| `TangibleInterfaceMarkersCreator` | `--first-marker-id N`, `--marker-size-mm F` (no more `40mm` values) |
| `TangibleInterfaceMarkersDetectorServer` | `--list-cameras`, `--preview`, `--debug`, `--port N`, `--camera N`, `--marker-size-mm F`, `--calibration FILE`, `--decision-margin F`, `--view-angle-cosine F`, `--stream-rate-hz N`, `--debug-dir DIR`; drops `-list`, `-preview`, `-p`, `-cam` |
| `vga`, `vitralRasterizer`, `vitralRaytracer` (kernel) | `--video-mode NAME`; the scene stays an operand |
| All `OpenGL4Examples` | the window system options of §5.7 (`-display`, `-geometry`, `-title`, `-iconic`); fixed window sizes become the defaults of `-geometry` |
| `CameraExample`, `ImageExample` | today no options: the window system options and `--help` |
