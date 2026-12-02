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

- C++23 compiler with named module support and `import std;`
  - GCC 15+ (with `-fmodules-ts`)
  - Clang 22+ (with libc++ or libstdc++)
  - MSVC 2026 (with `/std:c++latest`)
- CMake 4.5+ (required for `import std;` support with proper UUID)
- Conan 2.x (for dependency management)
- Git
- Ninja (optional but recommended for faster builds)

## Building

```bash
# Install dependencies (Conan)
make deps PRESET=gcc-15-debug

# Configure, build, and install
make build PRESET=gcc-15-debug

# Run tests
make test PRESET=gcc-15-debug
```

Available presets: `gcc-15-debug`, `gcc-15-release`, `gcc-15-asan`, `gcc-15-tsan`, `gcc-15-coverage`, `clang-22-libcxx-debug`, `clang-22-libcxx-release`, `clang-22-libstdcxx-debug`, `clang-22-libstdcxx-release`, `msvc-debug`, `msvc-release`

### Makefile Targets

```bash
make build PRESET=<name>  # Install deps, configure, build, and install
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
├── CMakeLists.txt              # CMake configuration with import std; support
├── CMakePresets.json           # Build presets (gcc-15, clang-22, msvc)
├── Makefile                    # CI contract targets + Conan integration
├── VERSION                     # Project version (auto-read by CMake)
├── conanfile.txt               # Conan dependencies
├── conanprofiles/              # Conan profiles per compiler/OS
├── include/aw/gitsync/         # C++23 module interface (.ixx files)
│   ├── config.ixx              # Configuration parsing
│   ├── cli.ixx                 # CLI argument parsing
│   ├── config_reader.ixx       # Config file reader
│   ├── process.ixx             # Process execution wrapper
│   ├── git_sync.ixx            # Core sync logic
│   ├── filter.ixx              # Branch filter matching
│   ├── known_hosts.ixx         # SSH known_hosts management
│   ├── utils.ixx               # Utility functions
│   ├── json_output.ixx         # JSON output formatting
│   └── self_update.ixx         # Self-update mechanism
├── src/                        # Implementation (.cpp files)
├── tests/                      # Catch2 unit tests
├── .rust-archive/              # Original Rust implementation (reference)
├── docs/                       # Detailed documentation
├── cmake/                      # CMake modules and Windows resources
│   ├── gitsync.rc.in           # Windows version resource template
│   └── Windows/                # Windows-specific CMake modules
├── product.ico                 # Application icon (Windows)
└── docker/                     # (removed - use template_cpp images)
```

### Dependencies

- [nlohmann/json](https://github.com/nlohmann/json) v3.11.3 — JSON parsing
- [spdlog](https://github.com/gabime/spdlog) v1.14.1 — Logging
- [fmt](https://github.com/fmtlib/fmt) v10.2.1 — String formatting
- [Catch2](https://github.com/catchorg/Catch2) v3.5.0 — Unit testing

All dependencies are managed via Conan; no manual installation required.

### CI/CD

- **PR checks**: C++23 matrix (GCC 15, Clang 22, MSVC) with lint, build, tests via shared workflows
- **Main branch**: Build, tests, and coverage badge/Pages deployment
- **Weekly deep**: GCC 15 ASan/TSan sanitizer checks and coverage reports (Ubuntu 26.04)
- **Release**: Manual version resolution, multi-platform builds (Linux + Windows), sanitizer gate, Windows code signing, and GitHub Release creation

### Releases

Run the release workflow from GitHub Actions. Leave the version override empty to auto-resolve the next version from `VERSION`, or provide an explicit `X.Y.Z` value. The workflow:
1. Updates `VERSION` and `CHANGELOG.md`
2. Creates and signs Windows binary (if certificate available)
3. Generates SHA256 checksums
4. Creates the `vX.Y.Z` tag and GitHub Release
5. Uploads all artifacts

Release artifacts:
- `gitsync-vX.Y.Z-<preset>` (Linux binary with preset suffix)
- `gitsync.exe` (Windows binary, optionally code-signed)
- `SHA256SUMS.txt` (checksums for verification)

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
