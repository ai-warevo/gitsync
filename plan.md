# gitsync — Module-First Rewrite Plan

## Goal

Build a new C++23 module-based GitSync implementation from a clean target while preserving the current implementation as a `legacy` reference. Port functionality one vertical slice at a time, and test each slice against documented legacy behavior before adding the next one.

This is a **rewrite with a compatibility oracle**, not an in-place conversion of every old header. The legacy code is kept out of the new target and is used only to capture and compare behavior.

## Done condition

The rewrite is complete when:

- the new executable builds from the module-based target without depending on `legacy/`;
- every supported feature has focused tests that pass for the new implementation;
- characterization cases captured from legacy either match exactly or have an explicitly approved behavior change;
- the full regression and end-to-end suites pass on the supported toolchains;
- public API and compatibility-header behavior are documented and tested;
- no legacy source is accidentally included by the new target;
- install, version metadata, platform branches, exit codes, and Windows packaging behavior remain covered.

Do not stage, commit, or push without explicit user approval.

---

The first two slices are implemented as a minimal working application: `aw.gitsync.config` and `aw.gitsync.cli`. Future slices must preserve this root-only new target and keep legacy out of the default build.


1. **Legacy is frozen.** Do not refactor legacy while it is serving as the behavior reference.
2. **New code does not include legacy headers.** The new target has its own module interfaces and implementation units.
3. **One functional slice at a time.** A slice is complete only after its focused tests pass and the regression suite remains green.
4. **Tests come before implementation for each slice.** First capture legacy behavior, then implement the new module, then run the same cases against the new target.
5. **No speculative redesign.** Preserve names, defaults, exit codes, error categories, platform behavior, and observable output unless a change is explicitly approved.
6. **No duplicate implementation in one target.** A migrated function/type is removed from the new target’s legacy source list only after the module consumer links successfully.
7. **Use existing dependencies.** Do not add a YAML library or another framework; current YAML parsing is a local flat parser built on nlohmann/json.
8. **Keep the new target buildable after every slice.** Do not batch all module interfaces and defer the build until the end.

---

## 2. Target layout

```text
legacy/
├── include/aw/gitsync/        # frozen original headers
├── src/                       # frozen original .cpp implementation
└── tests/                     # legacy characterization cases/reference tests

include/aw/gitsync/
├── cli.ixx
├── config.ixx
├── config_parser_common.ixx
├── config_parser_json.ixx
├── config_parser_yaml.ixx
├── config_reader.ixx
├── exit_codes.hpp             # normal header retained
├── filter.ixx
├── git_sync.ixx
├── json_output.ixx
├── known_hosts.ixx
├── process.ixx
├── public_api.hpp             # explicit compatibility boundary
├── self_update.ixx
└── utils.ixx

src/
├── cli.cpp
├── config.cpp
├── config_parser_common.cpp
├── config_parser_json.cpp
├── config_parser_yaml.cpp
├── config_reader.cpp
├── filter.cpp
├── git_sync.cpp
├── json_output.cpp
├── known_hosts.cpp
├── main.cpp
├── process.cpp
├── self_update.cpp
└── utils.cpp

tests/
├── CMakeLists.txt
├── unit/                       # one focused test file per feature slice
├── integration/
└── e2e/
```

### 2.1 Naming rule

Use one consistent module name/file stem per feature. The proposed names are:

| Module | Interface | Implementation |
|---|---|---|
| `aw.gitsync.config` | `config.ixx` | `config.cpp` |
| `aw.gitsync.config_parser_common` | `config_parser_common.ixx` | `config_parser_common.cpp` |
| `aw.gitsync.config_parser_json` | `config_parser_json.ixx` | `config_parser_json.cpp` |
| `aw.gitsync.config_parser_yaml` | `config_parser_yaml.ixx` | `config_parser_yaml.cpp` |
| `aw.gitsync.config_reader` | `config_reader.ixx` | `config_reader.cpp` |
| `aw.gitsync.cli` | `cli.ixx` | `cli.cpp` |
| `aw.gitsync.filter` | `filter.ixx` | `filter.cpp` |
| `aw.gitsync.process` | `process.ixx` | `process.cpp` |
| `aw.gitsync.known_hosts` | `known_hosts.ixx` | `known_hosts.cpp` |
| `aw.gitsync.git_sync` | `git_sync.ixx` | `git_sync.cpp` |
| `aw.gitsync.json_output` | `json_output.ixx` | `json_output.cpp` |
| `aw.gitsync.utils` | `utils.ixx` | `utils.cpp` |
| `aw.gitsync.self_update` | `self_update.ixx` | `self_update.cpp` |

Implementation units defining members of a named module must use:

```cpp
module aw.gitsync.config;
```

They must not be ordinary importing translation units that merely `import aw.gitsync.config;` and then define the module’s members. Validate this rule with the actual GCC and Clang presets before porting all slices.

---

## 3. Build architecture

### 3.1 Legacy target

Create an opt-in `gitsync_legacy` target from the frozen files under `legacy/`.

- It exists to run characterization tests and to provide a behavior oracle.
- It is not linked by the new executable.
- It is disabled by default only after the initial baseline has been captured; keep a documented option such as `GITSYNC_BUILD_LEGACY` while parity work is active.
- It receives the same external dependencies and relevant compile definitions as the current target.
- The legacy target must remain independently buildable until the rewrite is accepted.

### 3.2 New module target

Create `gitsync_core` for the new modules and use it from both the new executable and new unit/integration tests.

- Register interfaces with the CMake 3.31-supported `FILE_SET CXX_MODULES` mechanism, or the exact existing `aw_cmake_modules` helper that expands to it.
- Do not assume that `.ixx`/`.cpp` file extensions alone establish module dependency ordering.
- Link nlohmann/json and spdlog through the shared target with correct propagation to tests and executable.
- Preserve `GITSYNC_VERSION="${PROJECT_VERSION}"` and the `$PRESET`-derived `GITSYNC_BUILD_PRESET` definitions.
- Keep `GITSYNC_WARNINGS_AS_ERRORS` behavior for core, executable, and tests.
- Keep `src/main.cpp` as a normal translation unit importing the modules it uses; include `exit_codes.hpp` directly.
- Preserve install rules and Windows resources. Make signing conditions configuration-aware for multi-config generators.

### 3.3 Compiler smoke test

Before moving a real feature, verify a minimal interface + named-module implementation + consumer with:

- CMake 3.31;
- GCC 15;
- Clang 22 with libc++ and libstdc++ where available.

Record the working file-set syntax and flags. Do not add an unverified option such as `--precompile-modules-generate=interface`.

---

## 4. Baseline and legacy preparation

### Phase 0 — Freeze and measure the current implementation

1. Confirm the current source and test inventory with `git ls-files` and a caller search.
2. Configure, build, and run the current implementation on the primary available preset.
3. Record:
   - CLI commands and exit codes;
   - configuration defaults and merge precedence;
   - JSON/YAML accepted forms and parse errors;
   - filter semantics;
   - branch/remote naming;
   - known-host validation;
   - dry-run and sync results;
   - JSON output fields and formatting;
   - version comparison and self-update validation;
   - Windows-specific behavior when available.
4. Copy the old headers, sources, and existing tests into `legacy/` only after the baseline passes. Keep the original tree buildable until the new executable is ready to replace it; do not create duplicate implementations in any one target.
5. Update CMake to build `gitsync_legacy` from `legacy/` and prove the snapshot preserves behavior.

**Gate:** the legacy target and its tests produce the same results as the pre-snapshot build.

No new module code is written before this gate passes.

---

## 5. Feature-by-feature migration

For **every** slice below, follow this exact loop:

1. Add or refine focused characterization tests and run them against `gitsync_legacy`.
2. Create the new `.ixx` interface and `.cpp` implementation.
3. Add the module to `gitsync_core`.
4. Run the same focused cases against the new module.
5. Compare observable results with legacy.
6. Add the slice to the new target’s regression test list.
7. Verify the new target contains no legacy source, include directory, or implementation of the migrated symbol; legacy remains available only through `gitsync_legacy`.
8. Build the new executable and run the accumulated regression suite.

Each slice must have at least two meaningful assertions, including one edge/error case where applicable. Do not weaken existing tests to make parity pass.

### Slice 1 — Configuration values and defaults

**Module:** `aw.gitsync.config`

**Inputs:** `config_settings.hpp/.cpp` behavior.

**Focused tests:** `tests/unit/config_tests.cpp`

Cover:

- `PartialConfigSettings::merge` replacement semantics;
- remote URL extension/override semantics;
- `into_final_settings()` defaults;
- all filter and retry defaults;
- explicit values overriding defaults.

**Gate:** config tests pass against legacy and new module; no parser/service code is required yet.

### Slice 2 — Configuration schema and common parser helper

**Module:** `aw.gitsync.config_parser_common`

**Focused tests:** `tests/unit/config_parser_common_tests.cpp`

Cover:

- snake_case and PascalCase lookup;
- precedence rules as currently implemented;
- missing keys;
- wrong JSON types;
- schema field/default metadata.

**Gate:** helper tests pass against both targets and the module is consumable by a standalone test translation unit.

### Slice 3 — CLI parsing

**Module:** `aw.gitsync.cli`

**Focused tests:** `tests/unit/cli_tests.cpp`

Cover:

- defaults;
- supported flags and values;
- dry-run/JSON/update modes;
- invalid and missing arguments;
- help/version behavior and exit handling where represented by the parser.

**Gate:** CLI tests pass and a minimal new `main.cpp` consumer can parse arguments through the module.

### Slice 4 — Branch and remote filters

**Module:** `aw.gitsync.filter`

**Focused tests:** `tests/unit/filter_tests.cpp`

Cover:

- exact matches;
- `*` and `?` glob behavior;
- empty include list;
- exclude precedence;
- branch and remote filter combinations.

**Gate:** filter tests pass for legacy and new module.

### Slice 5 — Process execution contract

**Module:** `aw.gitsync.process`

**Focused tests:** `tests/unit/process_tests.cpp`

Cover:

- successful command output;
- stderr and diagnostic selection;
- non-zero exit status;
- missing/invalid command handling;
- platform-specific process/environment behavior where testable.

Keep `IProcessRunner` as the service seam. Use fakes for service tests instead of invoking real network operations.

**Gate:** process tests pass and the new module links into a consumer with no duplicate implementation.

### Slice 6 — JSON and YAML configuration files

**Modules:** `aw.gitsync.config_parser_json`, `aw.gitsync.config_parser_yaml`

**Focused tests:** `tests/unit/config_parser_json_tests.cpp` and `tests/unit/config_parser_yaml_tests.cpp`

Cover separately:

- valid files;
- PascalCase and snake_case forms;
- arrays, maps, scalar values, and defaults;
- missing files;
- malformed/unsupported values;
- the deliberately limited flat YAML behavior.

The YAML parser remains local and nlohmann/json-based; do not add yaml-cpp.

**Gate:** JSON and YAML tests pass independently before `config_reader` is migrated.

### Slice 7 — Configuration hierarchy and reader

**Module:** `aw.gitsync.config_reader`

**Focused tests:** `tests/unit/config_reader_tests.cpp`

Cover:

- config path discovery;
- hierarchy ordering and merge precedence;
- explicit path loading;
- extension selection;
- missing/invalid configuration behavior.

**Gate:** reader tests pass against both targets and consume only module APIs in the new target.

### Slice 8 — Git branch/remote naming

**Module:** `aw.gitsync.git_sync` (pure/static behavior first)

**Focused tests:** `tests/unit/git_naming_tests.cpp`

Cover:

- SSH URL parsing;
- HTTPS URL parsing;
- branch sanitization;
- remote branch template substitution;
- malformed URLs and unsafe branch characters.

Keep network/process sync methods for the next slice within the same module.

**Gate:** pure naming behavior matches legacy before testing side effects.

### Slice 9 — Known-hosts service

**Module:** `aw.gitsync.known_hosts`

**Focused tests:** `tests/unit/known_hosts_tests.cpp`

Cover:

- host extraction from SSH and HTTPS remotes;
- valid, invalid, comment, blank, and multi-host known-host lines;
- file/path behavior;
- process-runner interaction through a fake.

**Gate:** known-host tests pass without network access.

### Slice 10 — Git synchronization service

**Module:** remaining `aw.gitsync.git_sync`

**Focused tests:** `tests/unit/git_sync_tests.cpp`

Cover:

- dry-run behavior;
- include/exclude filters;
- remote selection;
- retry count and failure handling;
- process-runner calls and sync result classification;
- exit/result behavior on partial failure.

Use deterministic fake process runners and temporary repositories only where a real repository is required.

**Gate:** service tests pass against legacy and new implementations without real network dependency.

### Slice 11 — JSON output

**Module:** `aw.gitsync.json_output`

**Focused tests:** `tests/unit/json_output_tests.cpp`

Cover:

- success, partial, and error outputs;
- dry-run flag;
- exit code;
- timestamps/duration formatting contract;
- remote results, warnings, errors, and JSON serialization.

**Gate:** serialized fields and values match the documented legacy contract.

### Slice 12 — Version utilities

**Module:** `aw.gitsync.utils`

**Focused tests:** `tests/unit/utils_tests.cpp`

Cover:

- JSON and plain-text version parsing;
- `v` prefix handling;
- equal/newer/older versions;
- malformed and different-length versions;
- platform-specific update filename;
- build preset and release asset naming.

**Gate:** tests pass with `GITSYNC_BUILD_PRESET` defined and undefined where the current behavior supports both.

### Slice 13 — Self-update

**Module:** `aw.gitsync.self_update`

**Focused tests:** `tests/unit/self_update_tests.cpp`

Cover:

- executable path resolution;
- invalid downloaded executable rejection;
- old-binary cleanup;
- update failure preserves the current binary;
- platform-specific file names and errors.

Avoid real downloads. Test filesystem and process boundaries through existing seams or temporary files.

**Gate:** self-update tests pass without modifying the developer’s real executable.

### Slice 14 — New application entry point

**Consumer:** new `src/main.cpp`

**Focused tests:** `tests/e2e/cli_flow_tests.cpp`

Import the completed modules and reproduce the supported command-line flows:

- normal config load;
- dry-run;
- JSON output;
- update check path;
- invalid configuration and fatal error exit codes;
- help/version output.

**Gate:** new executable behavior matches the baseline cases while linking only `gitsync_core`.

---

## 6. Public API and compatibility boundary

After the feature modules are stable:

1. Decide which APIs are supported for external consumers: configuration, config reader, and Git sync service at minimum.
2. Rewrite `public_api.hpp` so it does not textually include `.ixx` files containing `export module`.
3. Choose and document one supported consumer form:
   - module imports; or
   - separate thin compatibility headers whose declarations match the exported module API.
4. Add `tests/integration/public_api_consumer.cpp` and compile it as an external-style consumer of the new target.
5. Keep `exit_codes.hpp` as a normal header.
6. Remove old headers only after the compatibility consumer and all in-repository callers pass.

A compatibility header that merely remains in the tree but cannot be compiled is not acceptable.

---

## 7. CMake and test registration changes

- Keep one target for the new module implementation and link both executable and tests to it.
- Keep the legacy target opt-in while parity work is active.
- Avoid defining tests both in root `CMakeLists.txt` and `tests/CMakeLists.txt`.
- Preserve Catch2 discovery, `GITSYNC_BUILD_TESTS`, warning settings, sanitizer/coverage options, compile definitions, and CTest presets.
- Add focused test sources as slices are completed; do not create a monolithic test file.
- Ensure module interfaces are registered through `FILE_SET CXX_MODULES` or the verified project helper.
- Do not use legacy include directories on new targets.
- Keep nlohmann/json and spdlog in module preambles only where needed.

---

## 8. Final cleanup

Only after all slices and compatibility tests pass:

- disable or remove the opt-in legacy target according to the release decision;
- remove `legacy/` only if the user explicitly approves losing the behavior oracle;
- remove transition-only wrappers and smoke-test files;
- delete the verified unused `gitsync.hpp`/`gitsync.cpp` stub and stale generated module artifacts if they are no longer needed;
- run a repository-wide search for accidental imports/includes from `legacy/`;
- confirm no old implementation is linked by `gitsync`.

Keeping `legacy/` until the rewrite is accepted is preferred; it makes later regression investigation possible.

---

## 9. Verification matrix

Run the focused gate after each slice, then the accumulated suite:

```bash
cmake --preset clang22-libcxx-debug
cmake --build --preset clang22-libcxx-debug
ctest --preset clang22-libcxx-debug --output-on-failure

cmake --preset gcc-15-debug
cmake --build --preset gcc-15-debug
ctest --preset gcc-15-debug --output-on-failure
```

When toolchains are available, also run:

- GCC coverage, ASAN, and TSAN presets;
- Clang libc++ and libstdc++ presets;
- MSVC Debug and Release configurations;
- install checks for the new executable;
- legacy and new characterization suites side by side;
- compatibility-header/module consumer tests;
- end-to-end CLI tests with exit-code and output comparisons.

Each reported result must state which target was tested: `gitsync_legacy`, `gitsync_core`, `gitsync`, or the corresponding test target.

---

## 10. Risks and mitigations

| Risk | Mitigation |
|---|---|
| Rewrite silently changes behavior | Capture legacy characterization cases before implementing each slice and run the same cases against the new module. |
| Legacy move breaks the baseline | Move only after a passing baseline; build the legacy target from the new location before writing module code. |
| CMake/compiler module support differs | Prove one minimal module consumer on each toolchain before the first real slice. |
| Tests accidentally exercise legacy code | Keep legacy and new include paths/targets separate and inspect compile commands. |
| Service tests require network or real Git state | Use `IProcessRunner` fakes, temporary files, and deterministic fixtures. |
| Compatibility headers become unusable | Compile an external-style consumer before removing or deprecating any header. |
| Scope grows during rewrite | Preserve observable behavior first; defer redesign and optimization until parity is complete. |
| Legacy is deleted too early | Keep the opt-in legacy target and tests until acceptance is explicitly declared. |
