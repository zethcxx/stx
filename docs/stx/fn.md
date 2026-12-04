# fn.hpp

## Overview

`fn.hpp` provides a lightweight, zero-overhead abstraction for invoking functions located at arbitrary memory addresses. It builds on `core.hpp`, leveraging:

- `address_like`
- `normalize_addr`
- Strong typing discipline for addresses

The primary goal is to safely reinterpret a normalized address as a function pointer with a specific signature and invoke it through a strongly-typed wrapper.

---

## Namespace: `stx::fn`

---

## Template: `caller_t<Sig>`

Primary template declaration:

```cpp
template<class Sig>
struct caller_t;
```

Specialization for function types:

```cpp
template<class Ret, class... Args>
struct caller_t<Ret(Args...)>
{
    using fn_t = Ret (*)(Args...);
    fn_t fn = nullptr;

    template<address_like Addr>
    inline constexpr caller_t(Addr addr) noexcept;

    inline constexpr Ret operator()(Args... args) const noexcept(std::is_nothrow_invocable_v<fn_t, Args...>);
    [[nodiscard]] constexpr explicit operator bool() const noexcept;

    inline constexpr operator fn_t() const noexcept;
};
```

---

## Design Characteristics

| Property                  | Description                                                        |
| ------------------------- | ------------------------------------------------------------------ |
| Zero abstraction overhead | Wraps raw function pointer                                         |
| Strong signature binding  | Signature enforced at compile time                                 |
| Explicit validity check   | `operator bool()` verifies non-null                                |
| `constexpr` friendly      | Fully usable in constant evaluation contexts (if address is valid) |
| Conditional `noexcept`    | Inherited from target function                                     |

---

## Member: `fn`

| Member | Type               | Description          |
| ------ | ------------------ | -------------------- |
| `fn`   | `Ret (*)(Args...)` | Raw function pointer |

No ownership semantics. No lifetime guarantees. No validation beyond null check.

---

## Invocation Operator

```cpp
inline constexpr Ret operator()(Args... args) const noexcept(std::is_nothrow_invocable_v<fn_t, Args...>);
```

Directly forwards arguments to the stored function pointer.

Precondition:
- `fn != nullptr`
- The address is valid and correctly aligned for the specified signature.

Undefined behavior occurs if the signature does not match the actual function at the address.

---

## Conversion to bool

```cpp
explicit operator bool() const noexcept;
```

Returns `true` if `fn != nullptr`.

Example:

```cpp
stx::fn::caller_t<int(int)> c{nullptr};

if (!c) {
    // safe null check
}
```

---

## Direct Construction

`caller_t<Sig>` can be constructed directly from any `address_like` value:

```cpp
stx::fn::caller_t<int(int)> c{some_addr};
```

The constructor normalizes the address via `normalize_addr` and reinterpret-casts to the function pointer type. Default member initializer sets `fn = nullptr`, so default-constructed `caller_t` is safe to check via `operator bool`.

## Implicit Conversion to Raw Function Pointer

```cpp
inline constexpr operator fn_t() const noexcept;
```

Allows a `caller_t<Sig>` to be used directly wherever a function pointer is expected:

```cpp
auto callable = stx::fn::caller<int(int)>(some_addr);
int (*fp)(int) = callable;  // implicit conversion
```

---

## Factory Function: `stx::fn::caller<Sig>`

```cpp
template<class Sig>
inline constexpr auto caller(address_like auto addr) noexcept;
```

Convenience factory - equivalent to `caller_t<Sig>(addr)`. Creates a `caller_t<Sig>` from any `address_like` value without naming the template parameter twice.

Implementation:

```cpp
return caller_t<Sig>( addr );
```

---

## Partial Application: `fn::bind`

`fn::bind` fixes some arguments of a function and leaves the rest to the call
site. A placeholder, `fn::self`, marks each argument that is supplied when the
result is invoked. Placeholders may appear in any position and more than once.

There are two forms with the same mental model:

| Form | State | Usable as NTTP | Pairs with |
| ---- | ----- | -------------- | ---------- |
| `bind<F, Bound...>()` | Empty, stateless | Yes | `own::owned<T, bind<...>()>`, `own::adopt<bind<...>()>` |
| `bind<F>(args...)` | Stores runtime arguments | No | `own::adopt_with(p, bind<F>(...))` |

### Compile-time form

```cpp
template<auto F, auto... Bound>
[[nodiscard]] constexpr auto bind() noexcept;
```

`Bound...` are non-type template parameters. They must be compile-time values
(integers, enums, function pointers, `nullptr`, small structural objects, ...).
The result is an empty callable. The `()` constructs the callable; it does not
invoke the target function.

```cpp
int add3(int a, int b, int c) noexcept { return a + b + c; }

constexpr auto add_17 = stx::fn::bind<&add3, 10, stx::fn::self, 7>();
static_assert(sizeof(add_17) == 1);

int result = add_17(5);   // add3(10, 5, 7) == 22
```

`noexcept` and the return type are propagated from the invocation of `F`:

```cpp
static_assert(noexcept(add_17(1)));
```

### Runtime form

```cpp
template<auto F, class... Args>
    requires (sizeof...(Args) > 0)
[[nodiscard]] constexpr auto bind(Args&&... args);
```

Non-`self` arguments are stored by value inside the returned callable. This is
the form for handles, allocators, lengths, and other values only known at
runtime.

```cpp
void destroy_buffer(VkDevice device, VkBuffer buffer, const VkAllocationCallbacks* alloc);

auto destroy = stx::fn::bind<&destroy_buffer>(device, stx::fn::self, alloc);
destroy(raw_buffer);   // destroy_buffer(device, raw_buffer, alloc)
```

Because it carries state, a runtime `bind` is not an NTTP. Use it with
`own::adopt_with`, or as a normal callable.

### With `own`

`own::owned` does not need to know about `bind`; it receives the resulting
callable as its `Destroy` NTTP and invokes it when the owner is destroyed.

When `Destroy` is a compile-time bind with a typed `self` parameter,
`own::adopt` and `own::make` deduce the owner element type from that parameter
instead of from the raw pointer. This keeps the owner aligned with the deleter
contract:

```cpp
inline constexpr auto release_mem =
    stx::fn::bind<&VirtualFree, stx::fn::self, 0, MEM_RELEASE>();

// VirtualFree takes LPVOID (void*), so T is deduced as void.
auto exec_mem = stx::own::adopt<release_mem>(
    VirtualAlloc(nullptr, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));

// Same deduction through a factory:
auto other = stx::own::make<release_mem>(alloc_exec_memory, size);
```

The equivalent inline spelling is also valid:

```cpp
auto mem = stx::own::adopt<
    stx::fn::bind<&VirtualFree, stx::fn::self, 0, MEM_RELEASE>()
>(VirtualAlloc(nullptr, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
```

For runtime state:

```cpp
auto unmap = stx::fn::bind<&munmap>(stx::fn::self, mapped_len);
auto memory = stx::own::adopt_with(mapped, std::move(unmap));
```

### Traits

| Trait | Meaning |
| ----- | ------- |
| `fn::is_bind_v<T>` | `T` is a compile-time or runtime bind result |
| `fn::bind_has_typed_self_v<T>` | A compile-time bind has a `self` whose target parameter is a pointer |
| `fn::bind_self_element_t<T>` | Pointee type of that `self` parameter (`void` for `void*`, `FILE` for `FILE*`) |

### Notes

- Arity is checked at compile time: the number of call arguments must equal the
  number of `self` placeholders.
- Fixed arguments are passed to `F` in their original positions.
- The compile-time form is structural and empty, so `sizeof(owned<T, bind<...>()>)`
  is still `sizeof(T*)`.
- A runtime bind cannot be stored in `owned<T, Destroy>` because `Destroy` is an
  NTTP; use `own::adopt_with` with the bind object instead.

---

## Accepted Address Types

Because it uses `address_like`, the following are valid inputs:

| Type             | Accepted |
| ---------------- | -------- |
| Raw pointer      | Yes      |
| `std::uintptr_t` | Yes      |
| `std::intptr_t`  | Yes      |
| `stx::va_s`      | Yes      |
| `stx::rva_s`     | No       |
| `stx::off_s`     | No       |

---

# Usage Examples

---

## 1. Calling a Known Function

```cpp
int add(int a, int b)
{
    return a + b;
}

auto c = stx::fn::caller<int(int, int)>(&add);

int result = c(10, 20);  // 30
```

---

## 2. Using `va_s`

```cpp
stx::va_s address{ reinterpret_cast<stx::uptr>(&add) };

auto c = stx::fn::caller<int(int, int)>(address);

int result = c(3, 4);
```

---

## 3. Using `std::uintptr_t`

```cpp
std::uintptr_t raw = reinterpret_cast<std::uintptr_t>(&add);

auto c = stx::fn::caller<int(int, int)>(raw);

int result = c(5, 6);
```

---

## 4. Null Check

```cpp
auto c = stx::fn::caller<int(int, int)>(std::uintptr_t{0});

if (!c)
{
    // function pointer is null
}
```

---

## 5. Calling an External Symbol by Address

Example scenario: resolved symbol from dynamic loader.

```cpp
stx::uptr symbol_addr = resolve_symbol("some_function");

auto fn = stx::fn::caller<void(int)>(symbol_addr);

if (fn)
{
    fn(42);
}
```

---

## 6. Member Function Not Supported

Only free functions with C-style function pointers are supported.

Invalid:

```cpp
struct X {
    int method(int);
};

// auto invalid = stx::fn::caller<int(int)>(&X::method); // ill-formed
```

Reason:
- Pointer-to-member function types are incompatible with `Ret (*)(Args...)`.

---

## Safety Considerations

| Risk                        | Explanation                 |
| --------------------------- | --------------------------- |
| Signature mismatch          | Leads to undefined behavior |
| Invalid memory address      | Undefined behavior          |
| Calling convention mismatch | Undefined behavior          |
| Incorrect alignment         | Undefined behavior          |
| Non-static member functions | Not supported               |

This utility performs no runtime validation.

---

## Intended Use Cases

- Manual symbol resolution
- Runtime patching
- Hooking systems
- Loader implementations
- Low-level tooling
- JIT integration layers

---

## Why caller_t\<Sig\>?

| Aspect        | Vanilla C++                                            | stx                                                           |
| ------------- | ------------------------------------------------------ | ------------------------------------------------------------- |
| Safety        | `auto fn = (int(*)(int))addr;` - no signature safety   | `auto fn = fn::caller<int(int)>(addr);` - signature in type       |
| Null check    | `if (fn) fn(42);` - manual                             | `if (fn) fn(42);` - same, via `operator bool`                 |
| Address types | `uintptr_t` only - manual cast                         | Any `address_like` (`va_s`, `uptr`, `ptr<T>`)                 |
| Intent        | `reinterpret_cast` - says "cast override"              | `stx::fn::caller<Sig>` - says "this is a function at address"          |
| Debugging     | No way to grep for function pointer casts by signature | `stx::fn::caller<int(int)>` - signature is part of the type, greppable |

```cpp
// Vanilla C++: addr is a magic number
using Fn = int(*)(int, int);
auto fn = reinterpret_cast<Fn>(0x140001000);
int r = fn(10, 20);

// stx: signature is part of the type
auto fn = fn::caller<int(int, int)>(va_s{0x140001000});
int r = fn(10, 20);
```

## Summary

`fn.hpp` provides:

- A strongly-typed wrapper over raw function addresses
- Signature-safe invocation
- Uniform address normalization via `core.hpp`
- Zero-cost abstraction

It assumes the caller guarantees that:

- The address is valid.
- The function signature matches exactly.
- The calling convention is correct.
- The lifetime of the function remains valid.

No additional safety layer is introduced beyond null detection.

