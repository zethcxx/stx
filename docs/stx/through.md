# through.hpp

> **Namespace:** `lbyte::stx::seq` (`seq::through`)
>
> `through` yields elements while a predicate is false, then one more — the
> first element for which the predicate is true (the terminator is
> **included**).  std's `views::take_while` also stops at the first true
> element but *excludes* it, so today a delimited-stream read needs
> `take_while + transform + chain` glued together.  Nothing in C++23 provides
> this directly, which is why it lives in `seq`.  Usage pattern: alias the
> namespace with `namespace seq = lbyte::stx::seq;` or
> `using namespace lbyte::stx::seq;`.

## Overview

The read-side counterpart of `take_while`, pushed one step further:

```
through([1 2 3 0 9], n == 0)   ->   [1 2 3 0]
```

`0` terminates *and* is delivered.  Perfect for NUL-terminated strings, binary
sections delimited by a byte, or any `while`-loop boundary you must consume.

## Public API

### `through(r, pred)`

```cpp
template<std::ranges::input_range R, std::copy_constructible F>
requires std::predicate<F&, std::ranges::range_reference_t<R>>
constexpr auto through( R&& r, F pred ) noexcept;
```

`pred` is stored by value.  Elements are yielded as the underlying references;
the range ends the moment the terminator has been emitted:

```cpp
// read a length-prefixed UTF-8 string field, NUL included
for (auto c : seq::through(bytes, [](u8 b) { return b == 0; }))
    utf8.push(c);

// everything up to and including the first space in a command line
for (auto c : seq::through(line, [](char c) { return c == ' '; }))
    token.push(c);
```

## Notes

- Requires an `input_range`; the predicate is `std::predicate` on the element
  reference.
- A predicate that never matches consumes the whole range; a match on the
  first element yields exactly that one.
- Models `std::ranges::input_range` / `view`; composes with `std::views`
  adaptors like the other `seq` views.