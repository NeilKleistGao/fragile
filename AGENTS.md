# AGENTS.md — fragile GDExtension

Guidance for agents (and humans) working on this repository: what the project is,
how to build and verify it, and the pitfalls already discovered on the way.
Read this before changing build scripts or running engine tests.

## Project overview

A bare GDExtension plugin named `fragile` for **Godot 4.7** (C++ via
**godot-cpp v10**). Layout:

```
SConstruct              # build script, pins api_version="4.7"
godot-cpp/              # C++ bindings (see "godot-cpp provenance" below)
src/                    # ALL C++ sources (.cpp) of the extension live here
include/                # ALL headers (.h), mirroring the src/ subtree paths
project/                # Godot test project (project.godot, main.tscn)
project/empty_test/     # minimal test game (C#); gdscript/ has the GDScript variant
project/top_down_test/  # top-down sample game (C#)
project/addons/fragile/bin/  # fragile.gdextension + built shared libraries
```

Repo rule: every C++ source (`.cpp`) of the extension goes into `src/`,
every header (`.h`) into `include/` with the same relative path (e.g.
`src/fragile/framework/actor.h` -> `include/fragile/framework/actor.h`).
Includes are written root-relative against `include/`, e.g.
`#include "fragile/framework/actor.h"`. Nothing else.

## Build & test workflow

```sh
# Build (template_debug; output lands in project/addons/fragile/bin/)
scons

# Release build
scons target=template_release

# compile_commands.json for CLion / clangd (built into godot-cpp v10)
scons compiledb=yes                     # build + emit DB
scons compiledb=yes compile_commands.json   # emit DB only

# One-time import (see pitfall #1), then smoke test
"C:\Program Files\Godot\Godot_v4.7-stable_mono_win64_console.exe" --headless --editor --quit-after 60 --path project
"C:\Program Files\Godot\Godot_v4.7-stable_mono_win64_console.exe" --headless --path project --quit-after 60

# Scene smoke tests (the C# variant must run on the custom-Api editor —
# see "C# / .NET bindings pipeline" below)
"C:\Program Files\Godot\Godot_v4.7-stable_mono_win64_console.exe" --headless --path project --quit-after 60 --scene res://empty_test/gdscript/empty_game.tscn
<editor-with-custom-Api> --headless --path project --quit-after 60 --scene res://empty_test/empty_game.tscn
```

A clean smoke test exits **0** with only benign noise (see "Environment
pitfalls"). Anything resembling the failure signatures in the checklist below
means the extension did not load.

## C# / .NET bindings pipeline (limboai-style)

Goal: the fragile classes (`FInfo`, `FActor`, `FLevel`, `FWorld`) are real
types in C# — `GetNode<FWorld>(...)`, `class MyLevel : FLevel`, IntelliSense —
both when editing C# code and at runtime. GodotSharp's types are generated
from ClassDB, and the hidden `--generate-mono-glue` tool generates them
**with the loaded GDExtension's classes included** (`api_type: extension`).
The pipeline mirrors the limboai packages (`Godot.NET.Sdk/4.7.2-limboai-*.gha`):

1. `scripts/build_dotnet_bindings.ps1` does the whole run:
   - patches `version.py` of a matching Godot **source** tree to pin a custom
     package version (default `4.7.0-fragile-v0.1.0.local`);
   - runs `godot --headless --editor --path project --generate-mono-glue
     <godot-src>/modules/mono/glue` (project loaded so fragile is in ClassDB);
   - runs `scripts/patch_bindings_glue.py` on the generated glue (see the
     "extension-class glue gaps" note below);
   - runs `scripts/build_bindings_assemblies.py` (wraps the engine's
     `build_assemblies.py`, skipping the unrelated GodotTools step) with
     `--push-nupkgs-local .deps/nupkgs`, producing the `GodotSharp`,
     `GodotSharpEditor`, `Godot.SourceGenerators` and `Godot.NET.Sdk` nupkgs;
   - runs `scripts/alias_sdk_package.py`, which repacks the custom
     `Godot.NET.Sdk` as version `4.7.0` and evicts the `Godot.*` packages
     from the NuGet caches (see the csproj note below);
   - `-EditorPath <editor dir or exe>` selects the editor used for glue
     generation; its directory is also the default `-InstallApiTo` target
     (`-GodotExe` remains an alias). The built `GodotSharp/Api/{Debug,Release}`
     is copied there — **required for editor-mode runs** — unless
     `-SkipApiInstall` is passed; see below.
2. `nuget.config` (repo root) feeds `.deps/nupkgs` and maps the four `Godot.*`
   package ids to that feed only. `project/fragile.csproj` intentionally uses
   `Sdk="Godot.NET.Sdk/4.7.0"` — the exact value the stock editor insists on
   (see below) — and the alias package resolves it to the custom bindings.
3. Runtime typing is exercised by the C# test scenes under `project/`
   (`project/empty_test/`, `project/top_down_test/`): run
   `res://empty_test/empty_game.tscn` on an editor whose `GodotSharp/Api`
   holds the custom bindings and judge the engine log — no
   `TypeLoadException`, `MissingMethodException` or `Cannot instantiate C#
   script` means the runtime half works. For a positive signal, wrap the
   scene in a temporary probe scene that feeds synthetic input
   (`Input.parse_input_event()` with `InputEventAction`): the bound handlers
   then print for `InputEventType` started/ongoing/completed.

Pipeline pitfalls:

- The engine **source** tree must match the editor binary (4.7-stable =
  commit `5b4e0cb0f`). `scripts/download_godot_source.py` fetches the tag zip
  through the ghproxy mirror and extracts it to `.deps/godot-4.7-stable`
  (the pipeline script runs it automatically). Python's OpenSSL stack can do
  TLS in the sandbox, curl/git/schannel cannot — no elevation needed.
- `--generate-mono-glue` is hidden (not in `--help`) and **requires
  `--editor`**, else: `Cannot generate Mono glue while running a game
  project`. The extension must be loaded first (`extension_list.cfg`,
  pitfall #1) or no `FWorld.cs` is generated — the script checks for it.
- `build_assemblies.py` derives the package version from `version.py`'s
  `status`, inserting a dot before trailing digits (`beta3` -> `beta.3`).
  Pick a `-BindingsVersion` label that does not end in a digit; the script
  refuses otherwise (e.g. `fragile-v0.1.0` would become the invalid
  `4.7.0-fragile-v0.1..0`).
- **Regenerate whenever `_bind_methods()` signatures change**: the generated
  methods carry the engine's method-compatibility hashes; stale hashes fail
  at runtime with a method-bind mismatch.
- **Extension-class glue gaps (why `scripts/patch_bindings_glue.py` exists)**:
  the official glue (a) omits extension classes from `Constructors.cs`
  (`bindings_generator.cpp` filters `api_type != API_CORE`), (b) binds their
  wrappers at the nearest engine base class (`csharp_script.cpp
  setup_csharp_script_binding` skips `classinfo->gdextension` on purpose,
  godotengine/godot#75955), and (c) stores the *ancestor's* creation_func for
  them (`class_db.cpp` extension registration), so `new FLevel()` would build
  a `Node2D`. (d) `GeneratedIncludes.props` lists only API_CORE sources (same
  filter), so the extension-class wrappers would never be compiled and
  `Constructors.cs` fails with `CS0246` on their names. The patcher fixes all
  four on the generated glue. Do not
  "detect" extension classes via ClassDB bindings during `GodotObject` type
  initialization — singleton wrapper creation re-enters binding creation and
  crashes the runtime with 0xC0000005.
- **The stock editor rewrites `project/fragile.csproj`'s `Sdk` attribute**
  (`GodotTools.EnsureGodotSdkIsUpToDate` keeps exactly
  `Godot.NET.Sdk/<engine version>` and rewrites anything else, leaving the old
  file as `fragile.csproj.old`). Fighting the rewrite loses, so the repo
  embraces it: the csproj uses that exact value and
  `scripts/alias_sdk_package.py` repacks the custom `Godot.NET.Sdk` as version
  `4.7.0`, whose `SdkPackageVersions.props` still pulls the custom
  `GodotSharp`. `nuget.config`'s package source mapping keeps the stock
  packages out of the restore; the alias script also evicts a cached stock
  `godot.net.sdk/4.7.0` (the NuGet global cache is keyed by id+version and
  would otherwise win silently — the classic cause of `CS0246: FWorld ...`
  after the editor opened the project).
- **Editor-mode runs load the bindings from `<exe dir>/GodotSharp/Api/<cfg>`**
  (`modules/mono/godotsharp_dirs.cpp`, no override exists). Point
  `-InstallApiTo` at the editor that will run the project — a portable editor
  directory (exe + `GodotSharp/` folder, assembled under `.deps/` by the dev
  machine) or, with elevation, the installed one. Exported games are
  unaffected: they publish `GodotSharp.dll` from the NuGet package.
- The custom `GodotSharp.dll` replaces the stock bindings for the whole C#
  project. Everyone (and CI) needs the same packages: run the script locally
  (populates `.deps/nupkgs`, gitignored) or publish the feed.

## Engine pitfalls (Godot 4.7 / godot-cpp v10)

### 1. `extension_list.cfg` must exist or the engine never sees the extension
The engine loads GDExtensions listed in `project/.godot/extension_list.cfg`,
which is generated **when the editor first imports the project**. Until that
file exists, headless runs fail with a misleading class error even though the
DLL is correct and correctly named:

```
ERROR: Cannot get class 'Fragile'.
WARNING: Node Main of type Fragile cannot be created. A placeholder will be created instead.
```

Fix: run the one-time headless editor import (command above). Afterwards
`project/.godot/extension_list.cfg` contains
`res://addons/fragile/bin/fragile.gdextension` and headless runs work. **When a test reports "Cannot get class", check this
file first — it is the most likely cause, not the C++ code.**

### 2. godot-cpp v10 is versioned independently from Godot
There is no `godot-4.7-stable` tag (tagging stopped after `godot-4.5-stable`;
releases are now `10.0.0-stable`, `10.0.0-rc2`, ...). The target engine is
selected via SCons options instead:

- `api_version` — pinned in this repo's `SConstruct` as
  `SConscript("godot-cpp/SConstruct", {"api_version": "4.7"})`.
  Allowed values in v10: `"4.3"` … `"4.7"`.
- `custom_api_file=extension_api.json` — for an exact engine build, dump with
  `godot --dump-extension-api` (takes precedence over `api_version`).

Bundled API JSONs live in `godot-cpp/gdextension/extension_api-4-7.json` etc.
(note the dash-separated version in the filename); the interface header is
*generated* at build time into `godot-cpp/gen/include/gdextension_interface.h`,
so do not expect it in the source tree before the first build.

### 3. Library naming is a hard contract between SConstruct and .gdextension
The build output name is
`$SHLIBPREFIX + fragile + env["suffix"] + $SHLIBSUFFIX`, e.g.
`fragile.windows.template_debug.x86_64.dll` / `libfragile.linux.template_debug.x86_64.so`.
The `SConstruct` strips `.dev` and `.universal` from the suffix because those
are not part of the `.gdextension` keys. If you rename the library or change
targets, update `project/addons/fragile/bin/fragile.gdextension` in the same
commit or the
engine silently falls back to a placeholder node.

### 4. Entry symbol contract
`entry_symbol = "fragile_library_init"` in `fragile.gdextension` must equal the
`extern "C"` exported function in `src/register_types.cpp`. Verify a suspect
DLL with `dumpbin /exports` — the export list should contain exactly
`fragile_library_init`.

### 5. Version pairing
`compatibility_minimum = "4.7"` pairs with `api_version = "4.7"`. Extensions
built against an older API run on newer Godot, not vice versa — do not raise
`compatibility_minimum` casually; it gates loading on older engines.

### 6. `reloadable = true` is debug-only
Hot reload of a recompiled extension works only for `template_debug` builds.
Release builds require an editor restart. Keep `reloadable = true` while
developing.

### 7. Official docs moved in 4.6/4.7
Old URLs 404. Current locations:
- GDExtension system: `docs.godotengine.org/en/stable/engine_details/engine_api/gdextension/`
  (`what_is_gdextension`, `gdextension_file`, `gdextension_c_example`, ...)
- godot-cpp (C++) docs: `docs.godotengine.org/en/stable/tutorials/scripting/cpp/`
  (`gdextension_cpp_example` = "Getting started", `build_system`, ...)
- The `.gdextension` file reference is authoritative for key names and
  semantics: `compatibility_minimum`, `compatibility_maximum`, `reloadable`,
  `android_aar_plugin`, per-platform `[libraries]` keys.

### 8. Exported enums: `VARIANT_ENUM_CAST` belongs at global scope
The recipe (working example: `include/fragile/framework/enhanced_input.h`'s
`InputEventType`): define the enum inside the class, bind every value with
`BIND_ENUM_CONSTANT` in `_bind_methods()`, and put
`VARIANT_ENUM_CAST(<ns>::<Class>::<Enum>);` at **global scope** after the
class — the macro opens `namespace godot` itself, so writing it inside your
own namespace lands the template specializations in the wrong namespace.
The exposed enum name comes from the stringified qualified name (last two
`::` parts, i.e. `Class.Enum`); without the cast, `BIND_ENUM_CONSTANT` logs
`Missing VARIANT_ENUM_CAST for constant's enum` at registration. Bitfields
use `VARIANT_BITFIELD_CAST` + `BIND_BITFIELD_FLAG` (`BitField<Enum>` in
signatures). In C# glue the constants are PascalCase with the common prefix
stripped (`INPUT_STARTED` -> `Started`), and the nested enum gets an `Enum`
suffix when its name collides with a property/method. Editing enums changes
the glue — regenerate bindings like any `_bind_methods()` change.

## Environment pitfalls (this machine / sandboxed agent runs)

- **GitHub is DNS-poisoned** on this network. `github.com` and
  `raw.githubusercontent.com` are unreachable; `ghproxy.net` mirrors work for
  both raw files and zip downloads
  (`https://ghproxy.net/https://github.com/<org>/<repo>/archive/refs/tags/<tag>.zip`).
- **Sandboxed processes cannot do TLS via schannel** (`SEC_E_NO_CREDENTIALS`;
  curl, git, and `Invoke-WebRequest` all fail). **Exception: Python's OpenSSL
  stack works** — `python scripts/download_godot_source.py` (urllib + ghproxy)
  downloads fine without elevation (verified 2026-11). For non-Python
  downloads a one-time elevated run is still needed. Plain `git clone` through
  the proxy also fails even with `http.sslBackend=openssl` — download and
  extract a zip instead.
- **Godot crashes with signal 11 in the sandbox** if it cannot write
  `user://logs` (which resolves under `%APPDATA%\Godot`). This is a sandbox
  artifact, not a bug. Workaround for headless tests without elevation:
  redirect `APPDATA` at the process level
  (`$env:APPDATA = <workspace>\.godot-appdata` before launching the engine).
  Also redirect `LOCALAPPDATA` (`<workspace>\.godot-appdata\Local`): the
  editor's help-doc cache goes to `%LOCALAPPDATA%\Godot`
  (`platform/windows/os_windows.cpp` `get_cache_path`), and with only
  `APPDATA` redirected the engine logs
  `ERROR: Cannot create file ... editor_doc_cache` /
  `ERROR: Cannot save editor help cache` even though glue generation
  succeeded. Not a glue failure — an environment redirect issue.
- **`ERROR: Failed to read the root certificate store`** is sandbox noise and
  appears on every run; ignore it. `.NET: Failed to load project assembly`
  (with `TypeLoadException: Could not load type 'Godot.FWorld'` on stderr) is
  the stock-vs-custom bindings mismatch, not a broken build: the project
  assembly is compiled against the custom `GodotSharp` and cannot load against
  an editor that still runs stock `GodotSharp/Api`. Harmless for C++/GDScript
  work; for C# work run the `-InstallApiTo` editor (`.deps\godot-4.7-fragile`)
  or copy the built Api into the editor you use (see failure signatures).
- **PowerShell pipeline truncation mimics failure**: piping a native command
  into `Select-Object -First N` closes the pipe early and the process exits 1
  with a broken-pipe error even when the real work succeeded (this made a
  correct `scons -n` dry run look failed). Capture output first
  (`| Out-String`), then slice.
- **The `--quit-after N` flag counts frames, not seconds.**
- **MSBuild dies silently in the sandbox** (exit 1, no output) when it uses
  multi-node IPC — named pipes are blocked. Build with `/m:1 /nr:false`
  (`build_bindings_assemblies.py` does this automatically).
- **Sandboxed `dotnet restore` cannot reach nuget.org** (NU1301/NU1900,
  schannel). The `Godot.*` packages are safe: `nuget.config` maps them to the
  local feed and pins `globalPackagesFolder` to `.deps/nuget-cache` (inside
  the repo), so restores never need `~/.nuget` or network. Remaining
  nuget.org dependencies can be pre-filled with
  `python scripts/fetch_nuget_packages.py --out .deps/nupkgs id:version ...`
  (Python TLS works).
- **Running Godot editor locks extension/Api files**: while the Godot editor is
  open, it holds locks on files such as
  `project/addons/fragile/bin/~fragile.windows.template_debug.x86_64.dll` (the
  `reloadable = true` shadow copy) and `<editor>/GodotSharp/Api/*`, causing
  permission/lock errors when editing or overwriting outputs, running
  `--generate-mono-glue`, or installing updated C# bindings. Whenever blocked
  by a file-lock or permission error caused by an open Godot editor,
  **proactively ask the user for permission to kill the Godot editor process**
  (and run the kill command only after approval, outside the sandbox if needed)
  so work can continue immediately.
- SCons on this machine: `%APPDATA%\Python\Python311\Scripts\scons.exe`
  (v4.4). MSVC is Visual Studio 18 Community, found via vswhere
  (`%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe`).
  The machine has 16 cores; godot-cpp auto-parallelizes to 15.

## CI (.github/workflows/ci.yml)

Two jobs: `lint` (clang-format over all of `src/` and `include/` plus a LF line-ending check)
and `build` (4-way matrix: Windows debug/release, Linux debug, macOS debug),
with a headless engine smoke test on the Windows debug leg.

- **Language standard**: the repo ships `godot-cpp`'s official `.clang-format`
  (copy with local tweaks `LineEnding: LF` and `AccessModifierOffset: -2`, the
  latter keeping access modifiers flush left at column 0 while members stay
  indented; plus `BreakBeforeBraces: Custom` with `BraceWrapping.BeforeElse:
  true` so `else` starts its own line instead of `} else {`). CI pins
  `clang-format==22.1.3` (PyPI)
  to match the local VS 2026 LLVM toolchain exactly — unpinned clang-format
  versions reformat differently and would desync local runs from CI. Check
  locally with
  `<VS>\VC\Tools\Llvm\x64\bin\clang-format.exe --dry-run --Werror (Get-ChildItem src,include -Recurse -Include *.h,*.cpp).FullName`.
  Coverage must span **all** of `src/` and `include/` recursively (the CI
  `lint` step passes an explicit `find`-generated list): clang-format's own
  glob does not recurse and rejects `src\**\*.h` as an invalid argument.
- **MSVC masks incomplete-type errors in templates; clang/GCC do not**:
  member access on a non-dependent expression inside a template (e.g.
  `obj->queue_free()` on a `godot::Node*` in `include/fragile/utils/type_check.h`)
  is checked at template *definition* by clang/GCC but deferred to
  instantiation by MSVC — so a missing class header (such as
  `<godot_cpp/classes/node.hpp>`, while `resource.hpp` only forward-declares
  `Node`) builds fine locally and fails on the macOS/Linux legs
  (`member access into incomplete type`). Include the defining header in the
  header that needs it (include-what-you-use); to reproduce locally, force an
  explicit instantiation of the template in a probe TU compiled with `cl`.
- **YAML pitfall**: a single-line `run:` must not start with `&` — YAML parses
  it as an anchor and the workflow silently compiles to **zero jobs**. Always
  use `run: |` blocks when a command may start with `&` (PowerShell call
  operator). This hit real workflows before (see also the GitHub Actions note
  in the editor-plugin skill notes).
- **godot-cpp in CI**: the dev machine carries `godot-cpp/` as a plain
  downloaded (gitignored) directory; the workflow clones
  `10.0.0-stable` when checkout did not provide it, so the repo works with or
  without a submodule. The two can drift (the dev copy had
  `Wrapped::_notification` as `virtual` while `10.0.0-stable` has it
  non-virtual, so MSVC accepted an `override` GCC rightly rejected). CI is the
  reference: `_notification` is dispatched by the `GDCLASS` macro, not by
  virtual dispatch — never mark it `override`.
- The smoke-test legs replicate AGENTS.md pitfall #1 on purpose (asset import
  first, then the run) and grep the failure signatures from the checklist —
  edit them together. The import step runs `godot --headless --import` (it
  waits for the import to finish; `--quit-after N` counts iterations, so a
  slow runner can quit mid-import) and gates on
  `project/.godot/extension_list.cfg` listing `fragile.gdextension`, **not**
  on the engine's exit code: GitHub's `pwsh` wrapper sets
  `$ErrorActionPreference = 'Stop'` (any native stderr line then aborts the
  step) and Godot 4.7 can crash in its own shutdown path (`0xC0000005`) right
  after a first import completed. Both `pwsh` steps therefore start with
  `$ErrorActionPreference = 'Continue'`, print the captured output, judge the
  artifact — and end with an explicit `exit 0`: the wrapper closes the step
  with `exit $LASTEXITCODE`, which still holds the crash code of the engine
  call above, so without it a passing step still reports exit code 1.
- CI downloads Godot from `godotengine/godot-builds` releases; the Windows
  console exe lives **inside** `Godot_v4.7-stable_win64.exe.zip` (there is no
  separate console zip asset).

## Verification checklist (run after any build-script or registration change)

1. `scons` exits 0 and the expected library appears in
   `project/addons/fragile/bin/` with the
   exact name referenced by `fragile.gdextension`.
2. `dumpbin /exports <dll>` lists `fragile_library_init`.
3. Headless asset import generates `project/.godot/extension_list.cfg` listing
   `res://addons/fragile/bin/fragile.gdextension`. The engine's exit code is
   **not** a usable signal: after a first import Godot 4.7 may crash in its
   shutdown path (`0xC0000005`) even though the import finished. Check the
   file; load failures are caught by step 4.
4. Headless run exits 0 and loads `main.tscn` whose root node is a `FWorld`
   instance — this exercises class registration end to end.
5. After C#-relevant changes: `scripts/build_dotnet_bindings.ps1` succeeds,
   `dotnet build project/fragile.csproj` exits 0 (compile-time typing), and
   a C# test scene runs clean on the custom-Api editor (runtime typing):

   ```sh
   <editor-with-custom-Api> --headless --path project --quit-after 60 --scene res://empty_test/empty_game.tscn
   ```

   The scene must run on an editor whose `GodotSharp/Api` holds the custom
   bindings (the `-InstallApiTo` target, e.g. `.deps\godot-4.7-fragile`);
   the stock Program Files editor loads the stock bindings and wraps
   extension classes at their base type. Judge the engine log and scene
   output, not the exit code: full C# scenes may crash in the engine's
   shutdown path (`0xC00000xx`) after a perfectly good run.

Failure signatures:

| Symptom | Meaning |
|---|---|
| `Cannot get class 'Fragile'` + placeholder warning | Extension not loaded: missing `extension_list.cfg`, wrong lib path/name in `.gdextension`, or missing entry symbol |
| `Can't open dynamic library` | Lib path in `[libraries]` does not match build output |
| Signal 11 right at startup, `Could not create directory: 'user://logs'` | Sandbox blocked `%APPDATA%` writes — use the APPDATA redirect, not a code fix |
| exit 1 from `scons` with broken pipe text | Likely the PowerShell `-First` truncation artifact; re-run capturing full output |
| `NU1101: Unable to find package Godot.NET.Sdk` | Local NuGet feed empty or the `4.7.0` alias is missing — run `scripts/build_dotnet_bindings.ps1` (or just `python scripts/alias_sdk_package.py --feed .deps/nupkgs`); `nuget.config` maps the `Godot.*` ids to the local feed only |
| Glue generation produces no `FWorld.cs` | Extension not loaded during `--generate-mono-glue` — check `extension_list.cfg` (pitfall #1) and `.deps/generate-mono-glue.log` |
| `Failed to open '...~fragile...dll'` / file-lock permission errors on DLL or `GodotSharp/Api` | An open Godot editor holds the lock — proactively ask the user for permission to kill the Godot editor process, then retry |
| `error CS0246` on `FActor`/`FGameMode`/`FInfo`/... in `Constructors.cs` | `GeneratedIncludes.props` missing the extension-class sources (glue gap d) — run `scripts/patch_bindings_glue.py`, then rebuild |
| `error CS0246: The type or namespace name 'FWorld'` in project C# code | The build resolved a stock `Godot.NET.Sdk 4.7.0` cached before the alias existed — run `python scripts/alias_sdk_package.py --feed .deps/nupkgs` to evict it, then restore again |
| C# wrappers come back as base classes (`Node2D` instead of `FWorld`) | Editor is running stock `GodotSharp/Api` — install the custom Api via `-InstallApiTo` and use that editor |
| `TypeLoadException: Could not load type 'Godot.FWorld'` / `.NET: Failed to load project assembly` | Editor runs stock `GodotSharp/Api` while the project assembly needs the custom bindings — use the `-InstallApiTo` editor or copy `.deps/godot-api-output/GodotSharp/Api/*` into `<editor>/GodotSharp/Api/` |
| `MissingMethodException: Method not found: '...Godot.FWorld.Set...'` | The editor's installed `GodotSharp/Api` predates the last bindings build — re-run `build_dotnet_bindings.ps1` with `-InstallApiTo <editor>` (or copy `.deps/godot-api-output/GodotSharp/Api/*` into `<editor>/GodotSharp/Api/`) |
| `Cannot instantiate C# script because the associated class could not be found` | C# class name does not match its `.cs` filename exactly (case-sensitive): class `TmpInputProbe` needs `TmpInputProbe.cs` |
| C# scene crashes at engine exit (`0xC00000xx`) after a successful run | Sandbox shutdown noise; judge the scene output and engine log, not the exit code |
| `Process completed with exit code 1` on a headless import/smoke step that otherwise worked | Native stderr tripped the `pwsh` step's `$ErrorActionPreference = 'Stop'`, or Godot 4.7 crashed in its shutdown path (`0xC0000005`) after the import — check `extension_list.cfg` and the greps, not the exit code |

## Conventions

- All extension C++ sources (`.cpp`) under `src/`, all headers (`.h`) under
  `include/` with the same relative path; registration code in
  `register_types.cpp`; one class per header/source pair; `GDCLASS` macro +
  `_bind_methods()`.
- Keep `SConstruct`, `src/register_types.cpp` (entry symbol) and
  `project/addons/fragile/bin/fragile.gdextension` consistent — they form three
   ends of one
  contract (build name, export name, loader config).
- Build outputs (`project/addons/fragile/bin/*.dll`, `*.os`, `.sconsign.dblite`,
  `compile_commands.json`) and smoke-test residue (`.godot-appdata/`,
  `*.log`) are git-ignored; do not commit them.
- Line endings are pinned to LF: `.gitattributes` (`* text=auto eol=lf`),
  `.editorconfig` (`end_of_line = lf`) and `LineEnding: LF` in `.clang-format`.
  Never commit CRLF; the CI lint job fails on any CR byte in text files.
