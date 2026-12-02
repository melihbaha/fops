# fops

A native Linux CLI utility written in **ISO C23**, designed around strict compilation, defensive POSIX file I/O, and
zero external dependencies.

## Features

- Create files at relative or absolute Linux paths (`PATH_MAX` / `NAME_MAX` boundary checks)
- Copy contents from an existing `.txt` file (`-f` / `--file`) using binary-safe 4 KiB buffered streaming
- Same-file protection via POSIX `st_dev` / `st_ino` checks and directory input rejection (`S_ISDIR`)
- Stream interactive terminal or piped `stdin` content into the target file (`-i` / `--input`)
- Deterministic execution order (`-f` then `-i`) regardless of CLI argument order

## Architecture

Arguments are processed through four isolated stages:

1. **Lexing:** Maps raw `argv` inputs to typed tokens and handles early exits (`-h`, `-v`).
2. **Parsing:** Enforces per-option rules, validates Linux paths, and records state into a `uint32_t` bitmask.
3. **Semantic Validation:** Performs order-independent cross-parameter checks using bitwise masks.
4. **Execution:** Executes POSIX file operations with unified `goto cleanup` resource teardown.

## Installation

### Prebuilt Static Binary (All x86_64 Linux Distros)

Download the latest static `musl` archive from [Releases](https://github.com/melihbaha/fops/releases):

```bash
curl -fL https://github.com/melihbaha/fops/releases/latest/download/fops-linux-x86_64.tar.gz -o /tmp/fops-linux-x86_64.tar.gz
tar -xzf /tmp/fops-linux-x86_64.tar.gz -C /tmp
sudo install -m 755 /tmp/fops /usr/local/bin/fops
rm -f /tmp/fops-linux-x86_64.tar.gz /tmp/fops
fops --version
```

### Build from Source

Requires **CMake 3.25+** and a **C23-capable compiler** (**GCC 14+** or **Clang 19+**).

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
sudo cmake --install build
```

For a user-local install without `sudo` (`~/.local/bin`):

```bash
cmake --install build --prefix ~/.local
```

## Usage

```bash
fops --help
fops --version
fops create output.txt
fops create ../output.txt -f template.txt
fops create notes.txt -i
printf "appended line\n" | fops create output.txt -f template.txt -i
```

## License

MIT License — see [LICENSE](LICENSE) for details.
