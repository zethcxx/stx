# seq — pre-standard range facilities

> Everything in `seq` lives in `namespace lbyte::stx::seq`.  It groups the
> range facilities that standard C++23 does not provide yet (the canonical
> example is `cycle`, whose standard proposal is beamed to C++29), keeping
> them out of `lbyte::stx` so that unqualified names never collide with `std`
> when both `using namespace` directives are active at once.
>
> Access via namespace alias or using-directive at the top of the file:
>
> ```cpp
> namespace seq = lbyte::stx::seq;      // alias (or)
> using namespace lbyte::stx::seq;      // import the whole group
> ```

## Parts

| Header             | Name              | Models                                                      | C++23 std?                       |
| ------------------ | ----------------- | ----------------------------------------------------------- | -------------------------------- |
| `seq/range.hpp`    | `range`, `irange` | Integer iteration with bounds/step, forward or backward     | ≈ `views::iota`, but no `irange` |
| `seq/cycle.hpp`    | `cycle`           | Infinite / bounded repetition `(r, n)`                      | C++29 (proposal)                 |
| `seq/probe.hpp`    | `probe`           | Open-addressing linear-probing bucket order over a 2ⁱ ring  | —                                |
| `seq/collapse.hpp` | `collapse`        | Runs of equal adjacent elements -> first member             | —                                |
| `seq/scan.hpp`     | `scan`            | Left fold with every prefix observable (`scanl`)            | proposal                         |
| `seq/through.hpp`  | `through`         | Take-while including the terminator                         | —                                |

## Generic examples

### range / irange — iterate integers

```cpp
using namespace lbyte::stx::seq;

for (auto i : range(5))                 // 0 1 2 3 4   (exclusive, forward)
    process(i);

for (auto i : irange(1, 4))             // 1 2 3 4     (inclusive)
    process(i);

for (auto i : range(5, 0))              // 5 4 3 2 1   (backward)
    process(i);

for (auto i : range(0, 10, 3))          // 0 3 6 9     (custom step)
    process(i);

for (auto off : range<off_s>(0, 0x100, 0x10))   // strong-typed offsets
    write(off);
```

### cycle — repeat a range

```cpp
using namespace lbyte::stx::seq;

for (auto c : cycle(palette))           // infinite: a b c a b c ...
{
    if (no_more_frames())
        break;
    draw(c);
}

for (auto i : cycle(range(0, 3), 2))    // bounded: 0 1 2 0 1 2
    accumulate(i);
```

### probe — open addressing

```cpp
using namespace lbyte::stx::seq;

// Infinite bucket order over a power-of-two table; terminate on the data
// (an empty slot, or a match).
for (auto idx : probe(hash_of(key), table_cap))
{
    auto& slot = table[idx];
    if (slot.hash == 0)
        return nullptr;                // miss: linear chain ends
    if (slot.hash == hash_of(key))
        return &slot;                  // collision resolved
}

// Bounded form: exactly `cap` indices -> provably visits every slot once,
// the full-table defense.  `seed` is any value; it is masked to cap inside.
for (auto idx : probe(hash_of(key), table_cap, table_cap))
{
    // ... as above, and the loop ends a miss even on a full table
}
```

### collapse — compress adjacent equals

```cpp
using namespace lbyte::stx::seq;

// read a compressed stream, skipping repeated page-break markers
for (auto page : collapse(pages))       // [A A B B A] -> [A B A]
    render(page);

// read-side unique over an lvalue vector (std::ranges::unique mutates)
for (auto tag : collapse(tags))
    hash(tag);
```

### scan — observable fold prefixes

```cpp
using namespace lbyte::stx::seq;

// running offsets for a sequence of records
for (auto off : scan(records, 0uz, std::plus<>{}))
    map(off);

// incremental 8-bit checksum over a byte stream
for (auto c : scan(bytes, 0u8, [](u8 s, u8 b) { return u8(s ^ b); }))
    stamp(c);
```

### through — consume the terminator

```cpp
using namespace lbyte::stx::seq;

// NUL-terminated byte field, terminator included
for (auto c : through(bytes, [](u8 b) { return b == 0; }))
    utf8.push(c);

// command line up to and including the first space
for (auto c : through(line, [](char c) { return c == ' '; }))
    token.push(c);
```

