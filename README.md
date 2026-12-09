# Copy_Tool_IPC

A C++20 inter-process file copy utility for Windows that transfers file data between two separate processes (a **reader** and a **writer**) using a cache-line-aligned ring buffer in Windows shared memory (`Boost.Interprocess`).

## Features

- **Single Binary, Dual Role**: Launch the same executable twice with identical source and destination paths. The first process initializes shared memory and acts as the **reader**; the second attaches and acts as the **writer**.
- **Shared Memory Ring Buffer**: Uses `boost::interprocess::windows_shared_memory`, `mapped_region`, placement `new`, and 64-byte (`alignas(64)`) alignment on `Header` and `Chunk` to avoid false sharing.
- **Semaphore-Based Producer/Consumer Sync**: Coordinates buffer slots via `interprocess_semaphore` (`empty_slots` / `filled_slots`) with configurable timeouts.
- **Safety & Validation**: Validates source/destination paths, prevents overwriting without `-f`, checks `path_hash` to reject mismatched process pairs, and propagates aborts cleanly across processes.

## Prerequisites

- **OS**: Windows (uses `boost::interprocess::windows_shared_memory`)
- **Compiler**: C++20-compatible compiler (MSVC / MinGW / Clang)
- **CMake**: 4.3+
- **vcpkg**: For dependency management (`boost-interprocess`, `boost-program-options`)

## Build Instructions

```bash
cmake -B build -DCMAKE_TOOLCHAIN_FILE=<path-to-vcpkg>/scripts/buildsystems/vcpkg.cmake
cmake --build build --config Release
```

## Usage

Run the executable in two separate terminals with the same `<src>` and `<dst>` arguments:

**Terminal 1 (Reader):**
```bash
Copy_Tool_IPC.exe input.bin output.bin
```

**Terminal 2 (Writer):**
```bash
Copy_Tool_IPC.exe input.bin output.bin
```

### CLI Options

| Option | Short | Default | Description |
| --- | --- | --- | --- |
| `--help` | `-h` | — | Display the help message |
| `--chunk_count` | `-c` | `12` | Number of chunks in the shared memory ring buffer |
| `--timeout` | `-t` | `10` | Timeout in seconds for IPC synchronization |
| `--force` | `-f` | `false` | Overwrite destination file if it already exists |

## Project Structure

```text
Copy_Tool_IPC/
├── CMakeLists.txt
├── Copy_Tool_IPC.h
├── main.cpp
├── vcpkg.json
├── README.md
└── src/
    ├── parser.cpp
    ├── reader.cpp
    ├── shared_mem.cpp
    ├── utils.cpp
    ├── validator.cpp
    └── writer.cpp
```
