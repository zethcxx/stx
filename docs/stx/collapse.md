# collapse.hpp

> **Namespace:** `lbyte::stx::seq` (`seq::collapse`)
>
> `collapse` compresses runs of equal adjacent elements into their first
> member — a **read-only** `unique`: std only provides `ranges::unique`, which
> mutates.  Nothing in C++23 offers this as a view, which is why it lives in
> `seq`.  Usage pattern: alias the namespace with
> `namespace seq = lbyte::stx::seq;` or `using namespace lbyte::stx::seq;`.

## Overview

Lazily drops every element equal to its predecessor, keeping one element per
run:

```
collapse([1 1 2 2 1])   ->   [1 2 1]
```

Only **adjacent** equality counts; a global dedup is *not* performed.  Runs are
materialized in the iterator, so yielded values never dangle (even over
temporary sources).

## Public API

### `collapse(r)`

```cpp
template<std::ranges::forward_range R> constexpr auto collapse( R&& r ) noexcept;
```

Requires a `forward_range` so the collapsed iterators keep the multi-pass
guarantee of the source:

```cpp
// read a compressed stream of page-level results, skipping page breaks
for (auto page : seq::collapse(pages))
    render(page);
```

## Notes

- Values must be equality-comparable and copyable (they are cached per run);
  yielded as prvalue copies.
- Adjacent-only semantics: `[1 2 1]` keeps both `1`s.
- Models `std::ranges::forward_range` / `view` when the source is forward;
  composes with `std::views` adaptors like the other `seq` views.

