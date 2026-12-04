# own.hpp

> Owning pointers for C-style resources. Everything lives in
> `namespace lbyte::stx::own`.
>
> Include `<lbyte/stx/own.hpp>` directly or `<lbyte/stx.hpp>` for all modules.

C libraries follow one pattern everywhere: a factory returns `T*`, a destroy
function takes `T*`, and `nullptr` must be handled before calling it. Written by
hand it becomes one helper function and one alias **per resource**:

```cpp
inline void close_font(TTF_Font* p) noexcept { if (p) TTF_CloseFont(p); }

template<class T, void (*Fn)(T*) noexcept>
using Ptr = std::unique_ptr<T, decltype(&Fn)>;   // stores &Fn -> two pointers wide

using FontPtr = Ptr<TTF_Font, close_font>;
```

`own.hpp` removes all of it:

```cpp
using FontPtr = stx::own::owned<TTF_Font, &TTF_CloseFont>;  // one pointer wide

auto font = stx::own::make<&TTF_CloseFont>(TTF_OpenFont, path, 12);
```

## Overview

| Component | Purpose |
| --------- | ------- |
| `own::owned<T, Destroy, Flags...>` | The owning type (thin `std::unique_ptr` subclass, stateless deleter) |
| `own::adopt<Destroy, Flags...>(p)` | Take ownership of an existing raw pointer |
| `own::make<Destroy, Flags...>(f, args...)` | Call a factory and adopt its result |
| `own::adopt_with(p, deleter)` | Take ownership with a stateful deleter object |
| `own::as_mut(p)` | Named `const_cast` for C APIs that are not const-correct |
| `own::flags::check_null` / `no_check` | Policy flags (types, like `ct::fmt`) |

## `owned<T, Destroy, Flags...>`

A thin subclass, not a new owning implementation:

```cpp
template<class T, auto Destroy, class... Flags>
class owned : public std::unique_ptr<T, fn_deleter<Destroy, Flags...>> {
    // inherits the constructors and the whole standard API
    // adds one destructor branch for the no_check policy
};
```

It stays exactly one pointer wide: the base has no extra state and the deleter
is empty. The subclass exists only because `std::unique_ptr` itself skips the
deleter when its pointer is null; `no_check` needs that one null call at
destruction time.

The full standard API is available unchanged: `get()`, `reset()`, `release()`,
`operator bool`, move semantics, comparison with `nullptr`, and interoperability
with any function taking a `std::unique_ptr` (the owner converts to its base).

```cpp
using FontPtr = stx::own::owned<TTF_Font, &TTF_CloseFont>;

static_assert( sizeof(FontPtr) == sizeof(void*) );  // empty deleter -> EBO

FontPtr font{ TTF_OpenFont(path, 12) };
if ( font )
    TTF_DrawText(font.get(), ...);                  // native TTF_Font*

font.reset();                                       // destroys now
```

Key properties:

- **No function pointer stored.** `Destroy` is a non-type template parameter,
  so the deleter is an empty type and the optimizer sees the call directly.
  `sizeof(owned<...>) == sizeof(T*)` instead of two pointers.
- **No `noexcept` in the signature.** `template<auto>` accepts normal C functions
  regardless of how they are declared.
- **Any return type.** `std::invoke(Destroy, p)` discards the result, so `void`
  (`TTF_CloseFont`) and `int` (`std::fclose`) deleters both work.
- **Incomplete types are fine.** The custom deleter does not require `sizeof(T)`,
  so opaque C structs (`TTF_Font`, `SDL_Window`, `sqlite3`, ...) work with only a
  forward declaration.

### Flags (`own::flags`)

Flags are **types**, not enum values, and travel with the deleter type.

| Flag | Effect |
| ---- | ------ |
| *(none)* / `flags::check_null` | Skip the destroy call when the pointer is null (default) |
| `flags::no_check` | Always call destroy, even with null |

```cpp
using FontPtr = stx::own::owned<TTF_Font, &TTF_CloseFont>;                    // check_null
using BufPtr  = stx::own::owned<void, &std::free, stx::own::flags::no_check>; // always free(nullptr)
```

> [!CAUTION]
> Use `no_check` only when the destroy function documents `f(nullptr)` as safe
> (for example `std::free`). Calling `TTF_CloseFont(nullptr)` is undefined
> behaviour; keep the default for those APIs. With `no_check`, a released or
> reset-to-null owner also calls `destroy(nullptr)` at scope exit; that is a
> no-op for the APIs where this flag is valid.

## `adopt<Destroy, Flags...>(p)`

Takes ownership of a raw pointer you already have. `T` is deduced from the
argument, so you never repeat the type:

```cpp
auto font = stx::own::adopt<&TTF_CloseFont>(TTF_OpenFont(path, 12));
auto file = stx::own::adopt<&std::fclose>(std::fopen("data.bin", "rb"));
auto buf  = stx::own::adopt<&std::free>(std::malloc(64));             // T = void

// Explicit flag: the Flags pack is consumed before T is deduced
auto raw = stx::own::adopt<&std::free, stx::own::flags::no_check>(std::malloc(8));
```

It is equivalent to constructing `owned<T, Destroy, Flags...>` directly, but
keeps the RAII boundary on the same line as the factory call.

Limitations:

- `adopt<&free>(nullptr)` cannot deduce `T`. Use
  `own::owned<void, &free> p{nullptr};` instead.
- APIs that return the handle through an out-parameter (`int f(T** out)`) need a
  plain call followed by `adopt(out)`.

### Compile-time `fn::bind` and `self` inference

`Destroy` may be the callable produced by `fn::bind<F, Bound...>()`. When the
bind has a `self` placeholder, `adopt` deduces `T` from the target parameter at
that position instead of from the raw pointer. The owner then matches the
deleter's real contract, even when the factory returns a different pointer type:

```cpp
// VirtualFree(LPVOID, SIZE_T, DWORD); VirtualAlloc returns LPVOID -> T = void
inline constexpr auto release_mem =
    stx::fn::bind<&VirtualFree, stx::fn::self, 0, MEM_RELEASE>();

auto exec_mem = stx::own::adopt<release_mem>(
    VirtualAlloc(nullptr, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
```

The inline form works the same way:

```cpp
auto mem = stx::own::adopt<
    stx::fn::bind<&VirtualFree, stx::fn::self, 0, MEM_RELEASE>()
>(VirtualAlloc(nullptr, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
```

If `Destroy` is not a bind with a typed `self` parameter, `adopt` keeps the
normal deduction from the pointer argument. The pointer must be convertible to
the inferred element type; otherwise compilation fails with a diagnostic.

## `make<Destroy, Flags...>(factory, args...)`

Calls the factory and adopts its result in one expression. `T` is deduced from
the factory's return type; arguments are perfectly forwarded.

```cpp
auto font = stx::own::make<&TTF_CloseFont>(TTF_OpenFont, path, 12);
auto win  = stx::own::make<&SDL_DestroyWindow>(SDL_CreateWindow,
                                               title, x, y, w, h, flags);
auto buf  = stx::own::make<&std::free>(std::malloc, 64);              // T = void

// Factories may be lambdas too
auto tex = stx::own::make<&SDL_DestroyTexture>([&] { return SDL_CreateTextureFromSurface(r, s); });
```

If the factory returns `nullptr`, the owner is empty and the deleter is not
called under `check_null`. If the factory throws, there is no resource to
release.

When `Destroy` is a compile-time `fn::bind` with a typed `self`, `make` uses the
same deduction as `adopt`: the owner element type comes from the `self`
parameter, not from the factory's pointer type.

```cpp
auto mem = stx::own::make<release_mem>(alloc_exec_memory, size);
```

Limitations:

- Requires a factory returning a **raw pointer** (enforced with `static_assert`).
  For `new`-created C++ objects, use `std::make_unique`.
- If the C API exposes the factory as a macro, pass a lambda wrapper instead of
  the macro name.

## `adopt_with(p, deleter)`

For resources whose release needs state (a pool, allocator, or context handle).
The deleter is stored inside the `unique_ptr`, so the size includes it.

```cpp
struct pool_deleter {
    pool& p;
    void operator()(Block* b) const noexcept { p.release(b); }
};

auto block = stx::own::adopt_with(pool_alloc(pool), pool_deleter{pool});
```

A runtime `fn::bind` is also a stateful deleter and fits here:

```cpp
auto unmap = stx::fn::bind<&munmap>(stx::fn::self, mapped_len);
auto memory = stx::own::adopt_with(mapped, std::move(unmap));
```

Unlike the compile-time bind, this stores `mapped_len` in the deleter, so
`sizeof(memory)` includes that state.

## `as_mut(p)`

A named, auditable `const_cast<T*>` for C APIs that are not const-correct.
It mirrors `std::as_const` in the opposite direction.

```cpp
const TTF_Font* lookup_font(id);       // getter exposes const
TTF_SetFontOutline(stx::own::as_mut(lookup_font(id)), 2);
```

> [!CAUTION]
> This is safe only when the referenced object is not genuinely `const`.
> Mutating a truly const object through the returned pointer is undefined
> behaviour. The name exists so the operation is explicit and easy to grep.

## Complete example

```cpp
#include <lbyte/stx.hpp>

using namespace lbyte::stx;

using FontPtr    = own::owned<TTF_Font,    &TTF_CloseFont>;
using SurfacePtr = own::owned<SDL_Surface, &SDL_FreeSurface>;

FontPtr load_font(const char* path, int pt) {
    return own::make<&TTF_CloseFont>(TTF_OpenFont, path, pt);
}

void render(const FontPtr& font, SurfacePtr surface) {
    if ( !surface )
        return;
    TTF_DrawText(own::as_mut(font.get()), ...);
    // surface releases automatically at scope exit
}
```

## Why not `std::unique_ptr<T, decltype(&Fn)>`?

| Aspect | `decltype(&Fn)` | `own::owned<T, &Fn>` |
| ------ | --------------- | -------------------- |
| Size | `sizeof(T*) + sizeof(fn ptr)` (16 bytes on x86-64) | `sizeof(T*)` (8 bytes) |
| Per-resource helper | Required (`close_font`, `destroy_window`, ...) | None |
| Null check | Manual inside each helper | Policy flag, compile-time |
| `noexcept` deleter signature | Required in the alias | Irrelevant (`template<auto>`) |
| Return type of destroy | Must be `void` | Ignored (`void`/`int`/...) |
| Incomplete `T` | OK with custom deleter | OK |
