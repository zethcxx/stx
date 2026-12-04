#pragma once
#include "core.hpp"

#include <array>
#include <tuple>

namespace lbyte::stx::fn
{
    template<class Sig>
    struct caller_t;

    #define LBYTE_SPEC_CALLER(CC) \
    template<class Ret, class... Args> \
    struct caller_t<Ret CC(Args...)> \
    { \
        using fn_t = Ret (CC *)(Args...); \
        fn_t fn = nullptr; \
        \
        template<address_like Addr> \
        constexpr caller_t(Addr addr) noexcept \
            : fn(reinterpret_cast<fn_t>(normalize_addr(addr))) \
        {} \
        \
        constexpr caller_t(std::nullptr_t) noexcept \
            : fn(nullptr) \
        {} \
        \
        constexpr operator fn_t      ()             const noexcept { return fn; }; \
        constexpr Ret      operator()(Args... args) const \
            noexcept(std::is_nothrow_invocable_v<fn_t, Args...>) \
            { return fn(args...); } \
        [[nodiscard]] constexpr explicit operator bool() const noexcept { return fn != nullptr; } \
    };


    LBYTE_SPEC_CALLER()

    #if defined(_MSC_VER)
        #if defined(__i386__) || defined(_M_IX86)
            LBYTE_SPEC_CALLER(__stdcall)
            LBYTE_SPEC_CALLER(__fastcall)
            LBYTE_SPEC_CALLER(__thiscall)
        #endif
        #if !defined(_M_CEE)
            LBYTE_SPEC_CALLER(__vectorcall)
        #endif
    #elif defined(__vectorcall__)
        LBYTE_SPEC_CALLER(__vectorcall)
    #endif

    #undef LBYTE_SPEC_CALLER

    template<class Sig> [[nodiscard]]
    inline constexpr auto caller( address_like auto addr ) noexcept
    {
        return caller_t<Sig>( addr );
    }

    // ─────────────────────────────────────────────────────────────────────────
    // bind — partial application with a named `self` placeholder.
    //
    //   CT: bind<F, self, constant...>()   -> stateless, NTTP-usable
    //   RT: bind<F>(runtime..., self, ...) -> stores runtime arguments
    // ─────────────────────────────────────────────────────────────────────────

    inline constexpr struct self_t {} self{};

    namespace detail
    {
        inline constexpr usize npos = static_cast<usize>( -1 );

        template<class T>
        inline constexpr bool is_self_v = std::same_as<std::remove_cvref_t<T>, self_t>;

        // --- function signature introspection --------------------------------

        template<class F>
        struct signature_args {};

        #define LBYTE_SPEC_BIND_SIG(CC) \
        template<class R, class... A> \
        struct signature_args<R CC(A...)> { using tuple = std::tuple<A...>; }; \
        template<class R, class... A> \
        struct signature_args<R CC(A...) noexcept> { using tuple = std::tuple<A...>; };

        LBYTE_SPEC_BIND_SIG()

        #if defined(_MSC_VER)
            #if defined(__i386__) || defined(_M_IX86)
                LBYTE_SPEC_BIND_SIG(__stdcall)
                LBYTE_SPEC_BIND_SIG(__fastcall)
                LBYTE_SPEC_BIND_SIG(__thiscall)
            #endif
            #if !defined(_M_CEE)
                LBYTE_SPEC_BIND_SIG(__vectorcall)
            #endif
        #elif defined(__vectorcall__)
            LBYTE_SPEC_BIND_SIG(__vectorcall)
        #endif

        #undef LBYTE_SPEC_BIND_SIG

        template<class F, class = void>
        struct function_args
        {
            static constexpr bool valid = false;
        };

        template<class F>
        struct function_args<F, std::void_t<typename signature_args<F>::tuple>>
        {
            static constexpr bool valid = true;
            using tuple = typename signature_args<F>::tuple;
        };

        // --- compile-time bind -----------------------------------------------

        template<auto F, auto... Bound>
        struct ct_bind
        {
        private:
            static constexpr usize count = sizeof...( Bound );
            static constexpr std::array<bool, count> self_mask{ is_self_v<decltype( Bound )>... };

            static consteval usize self_count() noexcept
            {
                usize n = 0;
                for ( bool is_self : self_mask )
                    n += is_self ? 1 : 0;
                return n;
            }

            template<usize I>
            static consteval usize self_slot() noexcept
            {
                usize n = 0;
                for ( usize i = 0; i < I; ++i )
                    n += self_mask[i] ? 1 : 0;
                return n;
            }

            template<usize I>
            static constexpr auto fixed_at() noexcept
            {
                return std::get<I>( std::tuple<decltype( Bound )...>{ Bound... } );
            }

            template<usize I, class ArgTuple, bool IsSelf>
            struct bound_arg_type
            {
                using type = std::tuple_element_t<I, std::tuple<decltype( Bound )...>>;
            };

            template<usize I, class ArgTuple>
            struct bound_arg_type<I, ArgTuple, true>
            {
                using type = std::tuple_element_t<self_slot<I>(), ArgTuple>;
            };

            template<usize I, class Tuple>
            static constexpr decltype(auto) select( Tuple&& args ) noexcept
            {
                if constexpr ( self_mask[I] )
                    return std::get<self_slot<I>()>( std::forward<Tuple>( args ) );
                else
                    return fixed_at<I>();
            }

            template<class ArgTuple, usize... Is>
            static consteval bool nothrow_call( std::index_sequence<Is...> ) noexcept
            {
                return std::is_nothrow_invocable_v<
                    decltype( F ),
                    typename bound_arg_type<Is, ArgTuple, self_mask[Is]>::type...
                >;
            }

        public:
            template<class... Args>
                requires ( sizeof...( Args ) == self_count() )
            constexpr decltype(auto) operator()( Args&&... args ) const
                noexcept( nothrow_call<std::tuple<Args...>>(
                    std::make_index_sequence<count>{} ) )
            {
                auto packed = std::forward_as_tuple( std::forward<Args>( args )... );
                return [&]<usize... Is>( std::index_sequence<Is...> ) -> decltype(auto)
                {
                    return std::invoke( F, select<Is>( std::move( packed ) )... );
                }( std::make_index_sequence<count>{} );
            }
        };

        // --- runtime bind -----------------------------------------------------

        template<class... Args>
        using stored_tuple_t = decltype( std::tuple_cat(
            std::conditional_t<
                is_self_v<Args>,
                std::tuple<>,
                std::tuple<std::decay_t<Args>>>{}...
        ) );

        template<auto F, class Stored, bool... IsSelf>
        struct rt_bind
        {
        private:
            Stored stored_;

            static constexpr usize count = sizeof...( IsSelf );
            static constexpr std::array<bool, count> self_mask{ IsSelf... };

            static consteval usize self_count() noexcept
            {
                usize n = 0;
                for ( bool is_self : self_mask )
                    n += is_self ? 1 : 0;
                return n;
            }

            template<usize I>
            static consteval usize self_slot() noexcept
            {
                usize n = 0;
                for ( usize i = 0; i < I; ++i )
                    n += self_mask[i] ? 1 : 0;
                return n;
            }

            template<usize I>
            static consteval usize stored_slot() noexcept
            {
                usize n = 0;
                for ( usize i = 0; i < I; ++i )
                    n += self_mask[i] ? 0 : 1;
                return n;
            }

            template<class Arg>
            static constexpr auto wrap( Arg&& arg )
            {
                if constexpr ( is_self_v<Arg> )
                    return std::tuple<>{};
                else
                    return std::tuple<std::decay_t<Arg>>{ std::forward<Arg>( arg ) };
            }

            template<usize I, class ArgTuple, bool SelfHere>
            struct bound_arg_type
            {
                using type = const std::tuple_element_t<stored_slot<I>(), Stored>&;
            };

            template<usize I, class ArgTuple>
            struct bound_arg_type<I, ArgTuple, true>
            {
                using type = std::tuple_element_t<self_slot<I>(), ArgTuple>;
            };

            template<usize I, class Tuple>
            constexpr decltype(auto) select( Tuple&& args ) const noexcept
            {
                if constexpr ( self_mask[I] )
                    return std::get<self_slot<I>()>( std::forward<Tuple>( args ) );
                else
                    return std::get<stored_slot<I>()>( stored_ );
            }

            template<class Tuple, usize... Is>
            constexpr decltype(auto) invoke( Tuple&& args, std::index_sequence<Is...> ) const
            {
                return std::invoke( F, select<Is>( std::forward<Tuple>( args ) )... );
            }

            template<class ArgTuple, usize... Is>
            static consteval bool nothrow_call( std::index_sequence<Is...> ) noexcept
            {
                return std::is_nothrow_invocable_v<
                    decltype( F ),
                    typename bound_arg_type<Is, ArgTuple, self_mask[Is]>::type...
                >;
            }

        public:
            constexpr rt_bind( const rt_bind& ) = default;
            constexpr rt_bind( rt_bind&& )
                noexcept( std::is_nothrow_move_constructible_v<Stored> ) = default;
            constexpr rt_bind& operator=( const rt_bind& ) = default;
            constexpr rt_bind& operator=( rt_bind&& )
                noexcept( std::is_nothrow_move_assignable_v<Stored> ) = default;

            template<class... Args>
                requires ( sizeof...( Args ) == count )
            constexpr explicit rt_bind( Args&&... args )
                : stored_( std::tuple_cat( wrap( std::forward<Args>( args ) )... ) )
            {}

            template<class... Args>
                requires ( sizeof...( Args ) == self_count() )
            constexpr decltype(auto) operator()( Args&&... args ) const
                noexcept( nothrow_call<std::tuple<Args...>>(
                    std::make_index_sequence<count>{} ) )
            {
                auto packed = std::forward_as_tuple( std::forward<Args>( args )... );
                return invoke( std::move( packed ),
                               std::make_index_sequence<count>{} );
            }
        };

        // --- traits -----------------------------------------------------------

        template<class T>
        struct is_bind : std::false_type {};

        template<auto F, auto... Bound>
        struct is_bind<ct_bind<F, Bound...>> : std::true_type {};

        template<auto F, class Stored, bool... IsSelf>
        struct is_bind<rt_bind<F, Stored, IsSelf...>> : std::true_type {};

        template<auto... Bound>
        consteval usize first_self_index() noexcept
        {
            constexpr std::array<bool, sizeof...( Bound )> mask{ is_self_v<decltype( Bound )>... };
            for ( usize i = 0; i < mask.size(); ++i )
                if ( mask[i] ) return i;
            return npos;
        }

        template<class F, usize Idx, bool HasSelf, bool HasSignature>
        struct self_in_range : std::false_type {};

        template<class F, usize Idx>
        struct self_in_range<F, Idx, true, true>
            : std::bool_constant<( Idx < std::tuple_size_v<typename function_args<F>::tuple> )> {};

        template<auto F, usize Idx, bool Valid>
        struct self_element_impl
        {
            static constexpr bool valid = false;
            using element_t = void;
        };

        template<auto F, usize Idx>
        struct self_element_impl<F, Idx, true>
        {
            using fn_t     = std::remove_pointer_t<std::decay_t<decltype( F )>>;
            using args_t   = typename function_args<fn_t>::tuple;
            using param_t  = std::tuple_element_t<Idx, args_t>;
            using raw_t    = std::remove_cvref_t<param_t>;

            static constexpr bool valid = std::is_pointer_v<raw_t>;
            using element_t = std::conditional_t<valid, std::remove_pointer_t<raw_t>, void>;
        };

        template<class T>
        struct bind_self_info
        {
            static constexpr bool valid = false;
            using element_t = void;
        };

        template<auto F, auto... Bound>
        struct bind_self_info<ct_bind<F, Bound...>>
        {
            using fn_t = std::remove_pointer_t<std::decay_t<decltype( F )>>;

            static constexpr usize index = first_self_index<Bound...>();
            static constexpr bool in_range =
                self_in_range<fn_t, index, index != npos, function_args<fn_t>::valid>::value;

            using impl = self_element_impl<F, index, in_range>;

            static constexpr bool valid = impl::valid;
            using element_t = typename impl::element_t;
        };
    }

    template<class T>
    inline constexpr bool is_bind_v = detail::is_bind<std::remove_cvref_t<T>>::value;

    template<class T>
    inline constexpr bool bind_has_typed_self_v =
        detail::bind_self_info<std::remove_cvref_t<T>>::valid;

    template<class T>
    using bind_self_element_t =
        typename detail::bind_self_info<std::remove_cvref_t<T>>::element_t;

    // CT: no call arguments -> stateless, structural, usable as an NTTP.
    template<auto F, auto... Bound>
    [[nodiscard]] constexpr auto bind() noexcept
    {
        return detail::ct_bind<F, Bound...>{};
    }

    // RT: at least one argument -> captures runtime state.
    template<auto F, class... Args>
        requires ( sizeof...( Args ) > 0 )
    [[nodiscard]] constexpr auto bind( Args&&... args )
    {
        using stored_t = detail::stored_tuple_t<Args...>;
        return detail::rt_bind<F, stored_t, detail::is_self_v<Args>...>{
            std::forward<Args>( args )...
        };
    }
}
