#pragma once

#include "core.hpp"
#include "fn.hpp"

#include <concepts>
#include <functional>
#include <memory>
#include <type_traits>
#include <utility>

// lbyte.stx.own — owning pointers for C-style resources.
//
// The C pattern is always the same: a factory returns T*, a destroy function
// takes T*, and null must be handled. This header reduces that boilerplate to
// one type and two entry points:
//
//   using FontPtr = stx::own::owned<TTF_Font, &TTF_CloseFont>;
//   auto font = stx::own::make<&TTF_CloseFont>(TTF_OpenFont, path, 12);
//
// `owned` is a thin std::unique_ptr subclass with an empty (stateless) deleter, so
// it is exactly one pointer wide and interoperates with every std API that
// accepts a unique_ptr. No helper functions per resource, no stored function
// pointer, no manual null checks.

namespace lbyte::stx::own
{
    // POLICY FLAGS -----------------------------------------------------------
    // Types, not values - same style as ct::fmt. Passed after Destroy in
    // `owned`, `adopt` and `make`.
    //
    //   check_null (default)  skip the destroy call when the pointer is null
    //   no_check              always call destroy (only for APIs where f(nullptr)
    //                         is documented safe, e.g. std::free)

    namespace flags
    {
        struct check_null {};
        struct no_check   {};
    }

    // STATELESS DELETER ------------------------------------------------------
    // Holds no data: the Empty Base Optimization keeps sizeof(owned) == sizeof(T*).
    // `Destroy` is an NTTP, so it works with plain C functions declared with or
    // without noexcept, and with stateless lambdas. Any return type is ignored
    // (void for TTF_CloseFont, int for std::fclose, ...).

    template<auto Destroy, class... Flags>
    struct fn_deleter
    {
        static constexpr bool checks_null =
            not ( std::same_as<Flags, flags::no_check> || ... );

        template<typename T>
            requires std::invocable<decltype(Destroy), T*>
        constexpr void operator()( T* p ) const noexcept
        {
            if constexpr ( checks_null )
            {
                if ( p )
                    std::invoke( Destroy, p );
            }
            else
                std::invoke( Destroy, p );
        }
    };

    // THE OWNING TYPE --------------------------------------------------------
    // Thin std::unique_ptr subclass: same one-pointer layout and full standard
    // API, plus the ability to honor `no_check` at destruction time (std::unique_ptr
    // itself skips the deleter when its pointer is null). Because the deleter is
    // user-provided (not default_delete), T may be an incomplete opaque C type.

    template<class T, auto Destroy, class... Flags>
    class owned : public std::unique_ptr<T, fn_deleter<Destroy, Flags...>>
    {
        using base = std::unique_ptr<T, fn_deleter<Destroy, Flags...>>;

    public:
        using element_type = typename base::element_type;
        using pointer      = typename base::pointer     ;
        using deleter_type = typename base::deleter_type;

        using base::base    ;
        using base::operator=;

        constexpr owned() noexcept = default;
        constexpr owned( std::nullptr_t ) noexcept : base( nullptr ) {}

        constexpr owned( const owned& ) = delete;
        constexpr owned& operator=( const owned& ) = delete;
        constexpr owned( owned&& ) noexcept = default;
        constexpr owned& operator=( owned&& ) noexcept = default;

        constexpr ~owned() noexcept
        {
            if constexpr ( not fn_deleter<Destroy, Flags...>::checks_null )
            {
                // std::unique_ptr already called the deleter for a non-null
                // pointer; only the null case needs an explicit call here.
                if ( this->get() == nullptr )
                    this->get_deleter()( static_cast<pointer>( nullptr ) );
            }
        }
    };

    // ADOPT ------------------------------------------------------------------
    // Wrap an existing raw pointer. T is deduced from the argument; Flags are
    // captured by the pack before deduction, so they can be passed explicitly:
    //
    //   auto p = own::adopt<&free, own::flags::no_check>(std::malloc(64));
    //
    // If Destroy is a compile-time fn::bind with a typed `self` parameter, T is
    // taken from that parameter instead. This keeps the owner aligned with the
    // deleter's actual contract (e.g. VirtualFree takes void*, not u8*).

    namespace detail
    {
        template<auto Destroy, class T,
                 bool TypedSelf = fn::bind_has_typed_self_v<decltype( Destroy )>>
        struct adopt_element
        {
            using type = T;
        };

        template<auto Destroy, class T>
        struct adopt_element<Destroy, T, true>
        {
            using type = fn::bind_self_element_t<decltype( Destroy )>;
        };

        template<auto Destroy, class T>
        using adopt_element_t = typename adopt_element<Destroy, T>::type;
    }

    template<auto Destroy, class... Flags, class T>
    [[nodiscard]] constexpr auto adopt( T* p ) noexcept
        -> owned<detail::adopt_element_t<Destroy, T>, Destroy, Flags...>
    {
        using element_t = detail::adopt_element_t<Destroy, T>;
        static_assert( requires ( T* source ) { static_cast<element_t*>( source ); },
                       "stx::own::adopt: the bound self parameter is not pointer-compatible "
                       "with the adopted pointer" );

        return owned<element_t, Destroy, Flags...>{ static_cast<element_t*>( p ) };
    }

    // MAKE -------------------------------------------------------------------
    // Call a C factory and adopt its result in one expression. T is deduced
    // from the factory's return type (or from a typed fn::bind `self` parameter);
    // arguments are perfectly forwarded.

    template<auto Destroy, class... Flags, class Create, class... Args>
    [[nodiscard]] constexpr auto make( Create&& create, Args&&... args )
        noexcept( std::is_nothrow_invocable_v<Create, Args...> )
        -> owned<
            detail::adopt_element_t<
                Destroy,
                std::remove_pointer_t<std::invoke_result_t<Create, Args...>>>,
            Destroy, Flags...>
    {
        using result_t  = std::invoke_result_t<Create, Args...>;
        static_assert( std::is_pointer_v<result_t>,
                       "stx::own::make requires a factory returning a raw pointer; "
                       "use adopt() for out-parameter APIs" );

        using source_t  = std::remove_pointer_t<result_t>;
        using element_t = detail::adopt_element_t<Destroy, source_t>;
        static_assert( requires ( result_t source ) { static_cast<element_t*>( source ); },
                       "stx::own::make: the bound self parameter is not pointer-compatible "
                       "with the factory result" );

        return owned<element_t, Destroy, Flags...>{
            static_cast<element_t*>(
                std::invoke( std::forward<Create>(create), std::forward<Args>(args)... ) )
        };
    }

    // STATEFUL DELETER -------------------------------------------------------
    // Escape hatch for resources whose release needs a handle/allocator. The
    // deleter is stored in the unique_ptr, so sizeof includes it.

    template<class Deleter, class T>
    [[nodiscard]] constexpr auto adopt_with( T* p, Deleter deleter )
        noexcept( std::is_nothrow_move_constructible_v<Deleter> )
        -> std::unique_ptr<T, Deleter>
    {
        return std::unique_ptr<T, Deleter>{ p, std::move( deleter ) };
    }

    // CONST-CAST, NAMED ------------------------------------------------------
    // Many C APIs are not const-correct. as_mut makes the cast explicit and
    // greppable. Undefined behaviour if the object itself is truly const.

    template<class T>
    [[nodiscard]] constexpr auto as_mut( const T* p ) noexcept -> T*
    {
        return const_cast<T*>( p );
    }
}
