# FAST64 C++23 Port

Modern C++23 port of the FAST (Fast Architecture Sensitive Tree) data structure.

## Overview

This is a complete port of the Rust implementation to C++23, leveraging modern C++ features:

- **C++23 Features**: Concepts, ranges, and other modern C++ idioms
- **Google Highway SIMD**: Portable SIMD library for cross-platform performance
- **Cache-aligned allocators**: Custom allocators for optimal memory layout
- **Header-only option**: Can be used as header-only library
- **C API**: Compatible with original C interface

## Key Modernizations

### From Rust to C++23

| Rust Feature | C++23 Equivalent |
|--------------|------------------|
| Trait `FastKey` | Concept `template<typename T> concept FastKey` |
| Generic `FAST<T>` | Template class `template<FastKey T> class FAST` |
| `Vec<T>` with alignment | `std::vector<T, AlignedAllocator<T>>` |
| AVX512 intrinsics | Google Highway portable SIMD |
| `std::slice` | `std::span<T>` |
| Pattern matching | Structured bindings + conditionals |

### SIMD Performance

The original implementation used raw AVX512 intrinsics, which are:
- Platform-specific
- Not portable to ARM or other architectures
- Require manual fallback code

This C++23 port uses **Google Highway**, which:
- Automatically selects the best SIMD instruction set at runtime
- Supports x86 (SSE, AVX2, AVX512), ARM (NEON, SVE), WebAssembly, etc.
- Provides a single API for all platforms
- Includes dynamic dispatch for optimal performance

## Building

### Requirements

- CMake 3.25+
- C++23 compatible compiler (GCC 13+, Clang 16+, MSVC 2022+)
- Dependencies are fetched automatically via CMake FetchContent:
  - Google Highway (SIMD library)
  - Catch2 (testing framework)

### Build Steps

```bash
# Create build directory
mkdir build && cd build

# Configure
cmake .. -DCMAKE_BUILD_TYPE=Release

# Build
cmake --build .

# Run tests
ctest --output-on-failure
```

## Usage

### C++ API

```cpp
#include "fast64.hpp"

// Create vectors of keys and values
std::vector<std::uint64_t> keys = {2, 4, 6, 8, 10};
std::vector<std::uint64_t> values = {20, 40, 60, 80, 100};

// Construct the tree
fast64::FAST<std::uint64_t> tree(std::move(keys), std::move(values));

// Perform lookups
auto [lower, upper] = tree.fast_lookup(5);  // Returns (40, 60)
auto [l2, u2] = tree.slow_lookup(7);        // Returns (60, 80)

// Metadata
std::size_t depth = tree.depth();
std::size_t size_bytes = tree.size();
```

### C API (for compatibility)

```c
#include "fast64.hpp"

// Create tree
uint64_t keys[] = {2, 4, 6, 8};
uint64_t values[] = {10, 20, 30, 40};
void* tree = create_fast64(keys, 4, values, 4);

// Lookup
uint64_t lower, upper;
lookup_fast64(tree, 5, &lower, &upper);

// Cleanup
destroy_fast64(tree);
```

## Architecture

### Memory Layout

The FAST tree uses cache-line-aligned pages (128 bytes) for optimal cache performance:

```
Page layout (128 bytes):
[64 bytes: keys] [64 bytes: values]
```

Each page stores:
- **u64**: 8 keys + 8 values
- **u32**: 16 keys + 16 values

### Tree Structure

```
     Root (internal layer 0)
         |
    +----+----+
    |         |
  Internal   Internal (layer 1)
    |         |
  +--+--+  +--+--+
  |     |  |     |
Leaf  Leaf Leaf  Leaf
```

### SIMD Optimization

The `fast_lookup` functions use Google Highway to perform vectorized comparisons:

```cpp
// Count how many elements are less than query
const auto page = hn::LoadU(d, ptr);
const auto key = hn::Set(d, query);
const auto mask = hn::Gt(key, page);
int count = hn::CountTrue(d, mask);
```

Highway automatically compiles this to:
- AVX512 on Intel Xeon (Skylake+)
- AVX2 on older Intel/AMD
- NEON on ARM
- Scalar fallback otherwise

## Testing

All original Rust tests have been ported to Catch2:

```bash
# Run all tests
./fast64_tests

# Run specific test suite
./fast64_tests "[uint64_t]"

# Run with verbose output
./fast64_tests -s
```

Test coverage:
- Small trees (4 elements)
- Precise lookups (4096 sequential keys)
- Imprecise lookups (sparse keys)
- Both u32 and u64 types
- Both slow and fast lookup methods
- C API compatibility

## Performance

Expected performance characteristics:
- **Lookup time**: O(log_k n) where k = cache line size / sizeof(T)
- **Space overhead**: ~25-30% for internal layers
- **Cache efficiency**: One cache line per tree level

The Google Highway SIMD implementation should provide comparable or better performance than the original AVX512 code while being portable.

## License

GPL-3.0 (same as original Rust implementation)

Copyright Ryan Marcus 2020
C++23 port by Claude
