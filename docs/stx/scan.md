# scan.hpp

> **Namespace:** `lbyte::stx::seq` (`seq::scan`)
>
> `scan` runs a left fold and yields **every intermediate result** (Haskell's
> `scanl`, inclusive form).  std only gives you the final `accumulate` /
> `ranges::fold_left`; a standard view is still a proposal, so this lives in
> `seq`.  Usage pattern: alias the namespace with
> `namespace seq = lbyte::stx::seq;` or `using namespace lbyte::stx::seq;`.

## Overview

Every *prefix* of the reduction is observable while the range is traversed:

```
scan([1 2 3], 0, +)   ->   [1 3 6]     ( f(0,1); f(1,2); f(3,3) )
```

That makes it the natural tool for running checksums, CRCs, cursor offsets,
byte budgets, and watermarks — anything where the intermediate value matters,
not just the final one.

## Public API

### `scan(r, init, op)`

```cpp
template<std::ranges::input_range R, typename Init, std::copy_constructible F>
constexpr auto scan( R&& r, Init init, F f ) noexcept;
```

`init` seeds the accumulator (its decayed type `A`), `op` is stored by value
and must accept `A&` and the element reference.  Increments the accumulator
with `std::invoke` and yields each result as a prvalue copy:

```cpp
// build a running table of record offsets as you walk a buffer
for (auto off : seq::scan(records, 0uz, std::plus<>{}))
    map(off);

// incremental 8-bit checksum over a byte stream
for (auto c : seq::scan(bytes, 0u8, [](u8 sum, u8 b) { return u8(sum ^ b); }))
    stamp(c);
```

## Notes

- Requires an `input_range`; the accumulator type `A` is `decay_t<init>`, so
  a weak element type can widen into a strong accumulator (`u8 ^ u8 -> u8`).
- Inclusive `scanl` form: `r[0]` triggers `f(init, r[0])`, not `init` itself.
- Models `std::ranges::input_range` / `view`; composes with `std::views`
  adaptors like the other `seq` views.

