# STX Documentation

> API Reference for STX - Systems Toolbelt for C++23

---

## Module Index

| Module   | Header             | Description                                                                     |
| -------- | ------------------ | ------------------------------------------------------------------------------- |
| Core     | `core.hpp`         | Fundamental types, strong types, concepts, `array_of`                           |
| Memory   | `mem.hpp`          | Low-level memory access, `ptr<T>`, `xref<T>`                                    |
| Function | `fn.hpp`           | Function pointers, `fn::bind` partial application ([docs](./stx/fn.md))          |
| Own      | `own.hpp`          | Owning pointers for C resources: `owned`, `adopt`, `make` ([docs](./stx/own.md)) |
| File     | `io.hpp`           | Binary file stream utilities                                                    |
| Time     | `time.hpp`         | UNIX time and stopwatch utilities                                               |
| Range    | `seq/range.hpp`    | Integer range iteration                                                         |
| Cycle    | `seq/cycle.hpp`    | Infinite / bounded range cycling ([docs](./stx/cycle.md))                       |
| Probe    | `seq/probe.hpp`    | Open-addressing linear-probing bucket order ([docs](./stx/probe.md))            |
| Collapse | `seq/collapse.hpp` | Collapse runs of equal adjacent elements ([docs](./stx/collapse.md))            |
| Scan     | `seq/scan.hpp`     | Left-fold with every prefix observable ([docs](./stx/scan.md))                  |
| Through  | `seq/through.hpp`  | Take-while including the terminator ([docs](./stx/through.md))                  |
| Literals | `literals.hpp`     | Umbrella for per-module literal suffixes ([docs](./stx/literals.md))            |
| String   | `ct/str.hpp`       | Compile-time string transforms ([docs](./stx/ct.md))                            |
| Array    | `arr.hpp`          | Fixed-size typed arrays (`stx::arr`, `arr_of`) ([docs](./stx/arr.md))           |
| Record   | `ct/record.hpp`    | Compile-time key->type map with struct-like layout ([docs](./stx/ct_record.md)) |

---

## Key Types

### Strong Types

| Type    | Underlying  | Purpose                                 |
| ------- | ----------- | --------------------------------------- |
| `off_s` | `ptrdiff_t` | Strong offset (replaces legacy `off_t`) |
| `rva_s` | `u32`       | Relative virtual address                |
| `va_s`  | `uptr`      | Absolute virtual address                |

### Pointer Wrappers

| Type                               | Description                                                                                                   |
| ---------------------------------- | ------------------------------------------------------------------------------------------------------------- |
| `ptr<T>`                           | Typed non-owning pointer: `->`, `raw()` -> `T*`, `addr()` -> `uptr`, `read<T>()`, `write<T>()`, `call<Sig>()` |
| `ptr<T>`                           | Typed pointer with walk/chase: `walk()`, `operator>>`, `read/write<T>`, `align_up/down`                       |
| `xref<T>`                          | Non-nullable cross-reference: inherits all of `ptr<T>`, binds to lvalues only, reference-like rebind          |
| `own::owned<T, Destroy, Flags...>` | Owning `unique_ptr` with a stateless C deleter ([docs](./stx/own.md))                                          |

### Fundamental Aliases

Width-defined integers: `u8`, `u16`, `u32`, `u64`, `i8`, `i16`, `i32`, `i64`
Pointer-sized: `uptr`, `iptr`, `usize`, `isize`
Floating: `f32`, `f64`

---

## Concepts

| Concept           | Description                                                              |
| ----------------- | ------------------------------------------------------------------------ |
| `address_like`    | Types usable as memory addresses                                         |
| `binary_readable` | Types safe for raw binary deserialization (excluding pointers)           |
| `byte_swappable`  | Types suitable for byte swapping (integral + enum, excluding char types) |

---

## Quick Start

```cpp
#include <lbyte/stx.hpp>

using namespace lbyte::stx;
using namespace lbyte::stx::seq;

auto main() -> int
{
    off_s offset{128};

    for (auto i : range<int>(10))
    {
        // iteration
    }

    return EXIT_SUCCESS;
}
```

---

## Additional Resources

- [Main README](../README.md) - Project overview and integration guides
 - [Core API](./stx/core.md) - Detailed core documentation
- [Memory API](./stx/mem.md) - Memory access, ptr
- [Function API](./stx/fn.md) - Function pointer invocations and `fn::bind`
- [Own API](./stx/own.md) - Owning pointers for C-style resources
- [File API](./stx/io.md) - Binary file stream utilities
- [Time API](./stx/time.md) - UNIX time and stopwatch
- [Range API](./stx/range.md) - Integer range iteration
- [Cycle API](./stx/cycle.md) - Infinite / bounded range cycling
- [Probe API](./stx/probe.md) - Open-addressing probing bucket order
- [Collapse API](./stx/collapse.md) - Collapse runs of equal adjacent elements
- [Scan API](./stx/scan.md) - Left-fold with every prefix observable
- [Through API](./stx/through.md) - Take-while including the terminator
- [seq quick examples](./stx/seq.md) - Generic usage of range / irange / cycle / probe / collapse / scan / through
- [Literals API](./stx/literals.md) - Literal suffixes for core types
- [String API](./stx/ct.md) - Compile-time string literals
- [Array API](./stx/arr.md) - Fixed-size typed arrays
- [Record API](./stx/ct_record.md) - Compile-time key->type maps

