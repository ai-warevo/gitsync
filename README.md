# aw::gitsync

[![C++23](https://img.shields.io/badge/C++-%2300599C.svg?logo=c%2B%2B&logoColor=white)](https://cppreference.com)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)
[![Coverage](https://raw.githubusercontent.com/ai-warevo/gitsync/badges/coverage.svg)](https://github.com/ai-warevo/gitsync)
<br />
[![PR Build](https://github.com/ai-warevo/gitsync/actions/workflows/pr-build.yml/badge.svg)](https://github.com/ai-warevo/gitsync/actions/workflows/pr-build.yml)
[![Main CI](https://github.com/ai-warevo/gitsync/actions/workflows/on_push__main.yml/badge.svg)](https://github.com/ai-warevo/gitsync/actions/workflows/on_push__main.yml)
[![Weekly Deep](https://github.com/ai-warevo/gitsync/actions/workflows/weekly-deep.yml/badge.svg)](https://github.com/ai-warevo/gitsync/actions/workflows/weekly-deep.yml)
[![Release](https://github.com/ai-warevo/gitsync/actions/workflows/release.yml/badge.svg)](https://github.com/ai-warevo/gitsync/actions/workflows/release.yml)

A modern C++23 utility for synchronizing Git repositories across multiple remotes.

## Features

- **Multi-layer configuration**: Global → Organization → Repository config hierarchy
- **SSH known_hosts management**: Automatic warm-up of target remote hosts
- **Flexible mirroring**: Template-based branch naming with `%owner%/%reponame%/%branchname%`
- **Cross-platform**: Linux and Windows support

## Requirements

- C++23 compiler with named module support
  - GCC 15+ (with `-fmodules-ts`)
  - Clang 22+ (with libc++ or libstdc++)
  - MSVC 2026 (with `/std:c++latest`)
- CMake 4.1.2+ (required for C++23 `import std;` support)
- Git

## Building

```bash
# Configure and build
cmake --preset gcc-15-debug
cmake --build --preset gcc-15-debug

# Run tests
ctest --preset gcc-15-debug --output-on-failure

# Build release binary
cmake --build --preset gcc-15-release
```

Available presets: `gcc-15-debug`, `gcc-15-release`, `gcc-15-asan`, `gcc-15-tsan`, `gcc-15-coverage`, `clang22-libcxx-debug`, `clang22-libcxx-release`, `clang22-libstdcxx-debug`, `clang22-libstdcxx-release`, `msvc-debug`, `msvc-release`

### Makefile Targets

```bash
make build PRESET=<name>  # Configure, build, and install
make test PRESET=<name>   # Run all tests
make lint                 # Run clang-format and clang-tidy checks
make clean                # Remove build artifacts

# Sanitizer testing
make asan                 # AddressSanitizer build and tests
make tsan                 # ThreadSanitizer build and tests
make coverage             # Generate coverage.xml and htmlcov/

# CI targets
make pr-fast              # Fast PR checks: lint + build + tests
make weekly-deep          # Deep checks: ASan, TSan, coverage
```

## Usage

```bash
# Run sync (reads config from .gitsync/config.json or config.yaml)
gitsync

# Use custom config file
gitsync --config /path/to/config.yaml

# Skip SSH known_hosts warm-up
gitsync --skip-host

# Filter branches (sync only matching branches)
gitsync --filter "feature/*" --filter "hotfix/*"

# Show version
gitsync --version

# Show help
gitsync --help

# Check for and apply updates
gitsync --update

# Output results as JSON
gitsync --json
```

## Configuration

Configuration can be provided in JSON or YAML format. See [docs/README.md](docs/README.md) for detailed configuration documentation.

### File Format Support

- `config.json` — JSON format (nlohmann/json)
- `config.yaml` — YAML format (optional, with YAML parser)

Auto-detection based on file extension; use `--config` to specify a custom path.

### Quick Start

Create `~/.gitsync/config.json`:

```json
{
  "LogLevel": "info",
  "SourceRemoteName": "origin",
  "RemoteBranchTemplate": "%owner%/%reponame%/%branchname%",
  "RemoteUrls": {
    "gitlab": "git@gitlab.com:username/mirror.git",
    "backup": "git@github.com:username/backup.git"
  }
}
```

### Configuration Hierarchy

1. **Global** (`~/.gitsync/config.json`): Base settings for all repositories
2. **Organization** (`../.gitsync/config.json`): Shared settings for project group
3. **Repository** (`./.gitsync/config.json`): Project-specific overrides

Each level supplements or overrides the previous one.

### Environment Override

```bash
GITSYNC_CONFIG_PATH=/path/to/custom/config.json gitsync
```

## Configuration Fields

| Field | Type | Default | Description |
|-------|------|---------|-------------|
| `LogLevel` | string | `"info"` | Logging verbosity (`trace`, `debug`, `info`, `warn`, `error`) |
| `SourceRemoteName` | string | `"origin"` | Source git remote name |
| `RemoteBranchTemplate` | string | `"%owner%/%reponame%/%branchname%"` | Branch naming template |
| `RemoteUrls` | object | `{}` | Target mirror URLs (name → URL mapping) |
| `SshKeyTypes` | string | `""` | Comma-separated SSH key types for `ssh-keyscan` (e.g., `"ed25519,rsa"`) |
| `BranchFilters` | array | `[]` | Branch patterns to include (glob patterns, empty = all) |
| `JsonOutput` | bool | `false` | Output sync results as JSON |

## Development

### Building Locally

**Linux (default: GCC 15 Debug):**
```bash
cmake --preset gcc-15-debug
cmake --build --preset gcc-15-debug
ctest --preset gcc-15-debug --output-on-failure
```

**macOS/Linux (Clang 18 with libc++):**
```bash
cmake --preset clang18-libcxx-debug
cmake --build --preset clang18-libcxx-debug
```

**Windows (MSVC):**
```bash
cmake --preset msvc-debug
cmake --build --preset msvc-debug
ctest --preset msvc-debug
```

**Release builds:**
```bash
cmake --preset gcc-15-release
cmake --build --preset gcc-15-release
```

### Testing

```bash
# Run all tests
ctest --preset gcc-15-debug --output-on-failure

# Run with AddressSanitizer
ctest --preset gcc-15-asan --output-on-failure

# Run with ThreadSanitizer (slower)
ctest --preset gcc-15-tsan --output-on-failure

# Generate coverage report
make coverage
# Output: coverage.xml, htmlcov/index.html
```

### Linting and Code Style

```bash
# Check code style and static analysis
make lint

# Auto-format staged files
make format-staged

# Format all C++ files
make format
```

### Project Structure

```
gitsync/
├── CMakeLists.txt              # CMake configuration
├── CMakePresets.json           # Build presets (gcc-15, clang18, msvc)
├── Makefile                    # CI contract targets
├── include/aw/gitsync/         # Public headers
│   ├── cli_args.hpp            # CLI argument parsing
│   ├── config_*.hpp            # Config parser interfaces and implementations
│   ├── config_schema.hpp       # Configuration schema definition
│   ├── config_settings.hpp     # Settings storage
│   ├── filter_matcher.hpp      # Branch filter matching
│   ├── git_sync_service.hpp    # Core sync logic
│   ├── json_output.hpp         # JSON output formatting
│   ├── known_hosts_service.hpp # SSH known_hosts management
│   ├── process_runner.hpp      # Process execution wrapper
│   ├── self_update.hpp         # Self-update mechanism
│   └── utils.hpp               # Utility functions
├── src/                        # Implementation (.cpp files)
├── tests/                      # Catch2 tests
│   ├── gitsync_tests.cpp       # Main test suite
│   └── utils_tests.cpp         # Utility function tests
├── .rust-archive/              # Original Rust implementation (reference)
├── docs/                       # Detailed documentation
└── cmake/                      # CMake modules
```

### Dependencies

- [nlohmann/json](https://github.com/nlohmann/json) v3.11.3 — JSON parsing
- [spdlog](https://github.com/gabime/spdlog) v1.14.1 — Logging
- [Catch2](https://github.com/catchorg/Catch2) v3.7.1 — Unit testing
- [yaml-cpp](https://github.com/jbeder/yaml-cpp) — YAML parsing (optional)

All dependencies are managed via CMake `FetchContent`; no manual installation required.

### CI/CD

- **PR checks**: C++23 matrix lint, build, tests, and coverage via shared `ai-warevo/.github` workflows
- **Main branch**: Build, tests, and coverage badge/Pages deployment after pushes to `main`
- **Weekly deep**: GCC 15 ASan/TSan and coverage checks
- **Release**: Manual version resolution, multi-platform builds (Linux + Windows), sanitizer gate, and GitHub Release creation

### Releases

Run the release workflow from GitHub Actions. Leave the version override empty to resolve the next version from `VERSION`, or provide an explicit `X.Y.Z` value. The workflow updates `VERSION`/`CHANGELOG.md`, creates the `vX.Y.Z` tag, and publishes the release.

Release artifacts:
- `gitsync` (Linux binary)
- `gitsync.exe` (Windows binary)

## Migration from Rust

This is a C++23 rewrite of the original Rust implementation. The Rust source is preserved in `.rust-archive/` for reference.

### Key Changes

- **Language**: Rust → C++23
- **Build system**: Cargo → CMake with presets
- **Dependencies**: Managed via CMake FetchContent instead of Cargo.toml
- **Async**: Tokio async/await → synchronous C++ with optional future async support
- **Configuration**: JSON parsing via nlohmann/json (same PascalCase format)
- **Logging**: env_logger → spdlog

### Compatibility

Configuration files are fully compatible. The JSON format and three-layer merge logic are preserved.

## License

MIT

## Contributing

1. Fork the repository to your account
2. Create a feature branch: `git checkout -b feat/my-feature`
3. Make changes and commit: `git commit -m "feat: add my feature"`
4. Push to your fork: `git push origin feat/my-feature`
5. Create a Pull Request to `ai-warevo/gitsync:main`

PRs require:
- ✅ All tests passing
- ✅ Lint checks passing (clang-format + clang-tidy)
- ✅ Code review approval
