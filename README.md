# dupfind

**Find duplicate files by content.**

A POSIX-compliant command-line utility that detects duplicate files using SHA-256 hashing. Follows Unix philosophy: do one thing well, use text as the interface, be composable.

## Features

- **Content-based detection** — SHA-256 hashing identifies true duplicates
- **Efficient** — Groups by size first, only hashes when necessary  
- **Composable** — Reads from stdin, outputs to stdout
- **Safe** — Never follows symlinks, handles errors gracefully
- **Portable** — Pure C99, no external dependencies

## Installation

```bash
make
sudo make install    # Installs to /usr/local/bin
```

### Requirements

- C99 compiler (gcc, clang, mingw)
- POSIX system (Linux, macOS, Windows/MinGW)

## Usage

```bash
dupfind -r /path/to/directory     # Recursive scan
dupfind file1.txt file2.txt       # Compare specific files
find . -name "*.jpg" | dupfind    # Pipe from find
```

### Options

| Flag | Description |
|------|-------------|
| `-r` | Recursive directory traversal |
| `-s` | Size-only comparison (no hashing) |
| `-q` | Quiet mode (only exit code) |
| `-h, --help` | Display help |
| `-V, --version` | Display version |

### Output Format

Duplicate groups are printed one file per line, separated by blank lines:

```
/path/to/original.jpg
/path/to/copy.jpg

/path/to/doc.pdf
/path/to/doc_backup.pdf
```

### Exit Codes

| Code | Meaning |
|------|---------|
| 0 | Success |
| 1 | Runtime error |
| 2 | Usage error |

## Examples

```bash
# Find duplicate images
find ~/Photos -type f \( -name "*.jpg" -o -name "*.png" \) | dupfind

# Delete duplicates (keep first)
dupfind -r ~/Downloads | awk 'NR > 1 && !/^$/' | xargs rm

# Check if two files are identical
dupfind -q file1 file2 && echo "Identical"
```

## How It Works

1. Collect file paths from arguments or stdin
2. Group files by size (fast pre-filter)
3. Compute SHA-256 hash for same-size files
4. Group by hash — identical hashes = duplicates
5. Output duplicate groups

## Building

```bash
make            # Release build
make debug      # Debug build with sanitizers
make clean      # Clean build artifacts
make test       # Run test suite
```

## Testing

```bash
# Windows
cmd /c tests\test_dup.bat

# Unix
bash tests/test_dup.sh
```

## License

MIT License — see [LICENSE](LICENSE) file.
