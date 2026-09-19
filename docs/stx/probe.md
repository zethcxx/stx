# probe.hpp

> **Namespace:** `lbyte::stx::seq` (`seq::probe`)
>
> `probe` enumerates the bucket order of an open-addressing (linear probing)
> table over a **power-of-two** capacity.  Nothing in C++23 provides this, which
> is why it lives in `seq`.  Usage pattern: alias the namespace with
> `namespace seq = lbyte::stx::seq;` or `using namespace lbyte::stx::seq;`.

## Overview

Models the index sequence of linear probing on a hash table.  Given a table of
`cap` slots (a power of two, so `mask = cap-1`), starting at `seed`, it yields:

```
seed&m, (seed+1)&m, (seed+2)&m, ...   (m = cap-1)
```

wrapping around the ring forever.  The `break`/`return` on an empty slot is the
caller's job — the view only provides the bucket order, with zero-per-probe
cost (a single add + and).

## Public API

### `probe(seed, cap)` - infinite

```cpp
template<std::integral T> constexpr auto probe( T seed, T cap ) noexcept;
```

Yields masked indices forever, cycling the ring.  Stop with `break`/`return`
inside the loop:

```cpp
for (auto idx : seq::probe(hash, table_cap))
{
    auto& slot = table[idx];
    if (slot.hash == 0)
        return nullptr;          // empty slot -> miss
    if (slot.hash == hash and slot.key == needle)
        return &slot;            // found
}
```

### `probe(seed, cap, limit)` - bounded

```cpp
template<std::integral T> constexpr auto probe( T seed, T cap, usize limit ) noexcept;
```

Yields at most `limit` indices.  The standard guard against a full (or
corrupt) table is a full rotation: `probe(hash, cap, cap)` — every slot is
visited exactly once, so the loop provably ends a miss:

```cpp
for (auto idx : seq::probe(hash, table_cap, table_cap))
{
    auto& slot = table[idx];
    if (slot.hash == 0)
        return nullptr;
    if (slot.hash == hash and slot.key == needle)
        return &slot;
}
return nullptr;                  // full table, no match
```

## Notes

- `cap` must be a power of two; asserted in debug builds.
- `seed` may be any value, it is masked to `cap` internally (usable directly
  with a 64-bit hash).
- `T` must be an integral type (`usize`, `size_t`, ...); for enumerations or
  `newtype` indices widen/converting cast beforehand.
- Models `std::ranges::input_range` / `view`; composes with `std::views`
  adaptors like the other `seq` views.

