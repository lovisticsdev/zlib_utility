# ZLIB Utility

ZLIB Utility is a C command-line project that implements gzip-style compression and decompression. It includes gzip member parsing, LZ77 token generation, Huffman encoding and decoding, CRC calculation, and interoperability checks against the system `gzip` tool.

## Features

- Parse gzip headers and print member summaries.
- Compress files into gzip-compatible output.
- Decompress gzip payloads into raw output files.
- Generate LZ77 length-distance tokens.
- Encode and decode Huffman-compressed token streams.
- Validate output with CRC and gzip interoperability tests.
- Run automated tests with Criterion and binary reference fixtures.

## Requirements

- GCC with GNU11 support
- Make
- Criterion test framework
- `gzip` available on the command line for interoperability tests
- A Unix-like shell environment for the provided Makefile and tests

## Build

```bash
make
```

This creates:

```text
bin/zlib
bin/zlib_tests
```

Build with debug flags and diagnostic output:

```bash
make debug
```

Clean generated files:

```bash
make clean
```

## Usage

Show help:

```bash
bin/zlib -h
```

Print gzip member metadata:

```bash
bin/zlib -i input.gz -m
```

Compress a file:

```bash
bin/zlib -i input.txt -c -o output.gz
```

Decompress a gzip file:

```bash
bin/zlib -i output.gz -d -o restored.txt
```

Exactly one mode is required: `-m`, `-c`, or `-d`. Compression and decompression require `-o`.

## Tests

After building, run:

```bash
bin/zlib_tests
```

The test suite covers gzip parsing, inflate/deflate behavior, LZ token generation, Huffman encoding and decoding, CRC checks, system `gzip` compatibility, and end-to-end round trips.

## Project Structure

```text
include/      Public headers
src/          Compression, decompression, CRC, LZ, Huffman, and CLI code
tests/        Criterion tests and reference binary fixtures
bin/          Generated executables, ignored by Git
build/        Generated object and dependency files, ignored by Git
Makefile      Build, debug, and clean targets
```

## Git Notes

Generated binaries, object files, dependency files, local compressed outputs, logs, editor state, and OS files are intentionally ignored. Source files, headers, tests, reference fixtures, and the Makefile should remain tracked.