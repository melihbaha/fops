# melih-tools

A native Linux CLI utility written in **ISO C23**, designed around strict compilation, explicit error handling, and zero
external dependencies.

> **Status:** Active development (`v0.1.0`). Core parsing and validation layers are complete; file I/O execution
> features are currently being implemented.

## Architecture

Arguments are processed through four isolated stages:

1. **Lexing:** Maps raw `argv` inputs to typed tokens and handles early exits (`-h`, `-v`).
2. **Parsing:** Enforces per-option rules, validates Linux filenames, and records state into a bitmask.
3. **Semantic Validation:** Performs order-independent cross-parameter checks using bitwise masks.
4. **Execution:** Runs file operations in a deterministic order independent of argument placement.

## Implementation Status

**Completed**

- Layered tokenizer, parser, and bitmask-based cross-parameter validation
- Linux filename boundary and character validation (`NAME_MAX`, path separators, `.`/`..`)
- `--help` / `-h` and `--version` / `-v` flags driven from CMake metadata
- Strict `stderr` error routing with `perror` diagnostics
- Base file creation (`create <filename>`)
- Copying source file contents via `-f` / `--file`

**In Progress**

- Appending terminal input via `-i` / `--input`

## Build

Requires **CMake** and a **C23-capable GCC** toolchain on Linux.

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

For development builds with debug token table output:

```bash
cmake -B build-debug -DCMAKE_BUILD_TYPE=Debug
cmake --build build-debug
```

## Usage

```bash
./build/melih-tools --help
./build/melih-tools --version
./build/melih-tools create output.txt
```
