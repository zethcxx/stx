#pragma once
#include "core.hpp"

#include <bit>
#include <compare>
#include <functional>
#include <iosfwd>
#include <type_traits>

namespace lbyte::stx::endian
{
    // --- order ------------------------------------------------------------------

    enum class order : u8 { little, big };

    // --- endian_compatible concept ----------------------------------------------

    template<typename T>
    concept compatible = byte_swappable<T>;

    // --- endian_value<T, Order> -------------------------------------------------

    template<compatible T, order Order>
    struct endian_value
    {
        static constexpr bool is_native_little = std::endian::native == std::endian::little;
        static constexpr bool needs_swap = (Order == order::little) != is_native_little;

        T store{};

        constexpr endian_value() noexcept = default;

        constexpr endian_value(T v) noexcept
            : store(swap_if(v))
        {}

        template<compatible U> requires std::convertible_to<U, T>
        constexpr explicit endian_value(endian_value<U, Order> other) noexcept
            : store(swap_if(static_cast<T>(static_cast<U>(other))))
        {}

        [[nodiscard]] constexpr T get() const noexcept {
            return swap_if(store);
        }

        [[nodiscard]] constexpr explicit operator T() const noexcept {
            return get();
        }

        constexpr endian_value& operator=(T v) noexcept {
            store = swap_if(v);
            return *this;
        }

        [[nodiscard]] constexpr T* data() noexcept {
            return &store;
        }

        [[nodiscard]] constexpr const T* data() const noexcept {
            return &store;
        }

        static constexpr T swap_if(T v) noexcept {
            if constexpr (needs_swap) {
                if constexpr (std::is_enum_v<T>) {
                    using UT = std::underlying_type_t<T>;
                    return static_cast<T>(std::byteswap(static_cast<UT>(v)));
                } else {
                    return std::byteswap(v);
                }
            } else {
                return v;
            }
        }

        // --- compound assignment -----------------------------------------------

        #define LBYTE_ENDIAN_COMPOUND(OP) \
        constexpr endian_value& operator OP##=(T v) noexcept requires std::integral<T> { \
            store = swap_if(static_cast<T>(swap_if(store) OP v)); \
            return *this; \
        }

        LBYTE_ENDIAN_COMPOUND(+)
        LBYTE_ENDIAN_COMPOUND(-)
        LBYTE_ENDIAN_COMPOUND(*)
        LBYTE_ENDIAN_COMPOUND(/)
        LBYTE_ENDIAN_COMPOUND(%)
        LBYTE_ENDIAN_COMPOUND(&)
        LBYTE_ENDIAN_COMPOUND(|)
        LBYTE_ENDIAN_COMPOUND(^)

        #undef LBYTE_ENDIAN_COMPOUND

        constexpr endian_value& operator<<=(T v) noexcept requires std::integral<T> {
            store = swap_if(static_cast<T>(swap_if(store) << v));
            return *this;
        }

        constexpr endian_value& operator>>=(T v) noexcept requires std::integral<T> {
            store = swap_if(static_cast<T>(swap_if(store) >> v));
            return *this;
        }

        // --- increment / decrement ---------------------------------------------

        constexpr endian_value& operator++() noexcept requires std::integral<T> {
            store = swap_if(static_cast<T>(swap_if(store) + 1));
            return *this;
        }

        constexpr endian_value operator++(int) noexcept requires std::integral<T> {
            auto tmp = *this;
            ++*this;
            return tmp;
        }

        constexpr endian_value& operator--() noexcept requires std::integral<T> {
            store = swap_if(static_cast<T>(swap_if(store) - 1));
            return *this;
        }

        constexpr endian_value operator--(int) noexcept requires std::integral<T> {
            auto tmp = *this;
            --*this;
            return tmp;
        }

        // --- unary -------------------------------------------------------------

        [[nodiscard]] friend constexpr endian_value operator+(endian_value v) noexcept requires std::integral<T> {
            return endian_value{ +v.get() };
        }

        [[nodiscard]] friend constexpr endian_value operator-(endian_value v) noexcept requires std::integral<T> {
            return endian_value{ -v.get() };
        }

        [[nodiscard]] friend constexpr endian_value operator~(endian_value v) noexcept requires std::integral<T> {
            return endian_value{ ~v.get() };
        }

        // --- binary arithmetic -------------------------------------------------

        #define LBYTE_ENDIAN_BINARY(OP) \
        [[nodiscard]] friend constexpr endian_value operator OP(endian_value lhs, T rhs) noexcept requires std::integral<T> { \
            return endian_value{ static_cast<T>(lhs.get() OP rhs) }; \
        } \
        [[nodiscard]] friend constexpr endian_value operator OP(T lhs, endian_value rhs) noexcept requires std::integral<T> { \
            return endian_value{ static_cast<T>(lhs OP rhs.get()) }; \
        } \
        [[nodiscard]] friend constexpr endian_value operator OP(endian_value lhs, endian_value rhs) noexcept requires std::integral<T> { \
            return endian_value{ static_cast<T>(lhs.get() OP rhs.get()) }; \
        }

        LBYTE_ENDIAN_BINARY(+)
        LBYTE_ENDIAN_BINARY(-)
        LBYTE_ENDIAN_BINARY(*)
        LBYTE_ENDIAN_BINARY(/)
        LBYTE_ENDIAN_BINARY(%)
        LBYTE_ENDIAN_BINARY(&)
        LBYTE_ENDIAN_BINARY(|)
        LBYTE_ENDIAN_BINARY(^)

        #undef LBYTE_ENDIAN_BINARY

        // --- shift -------------------------------------------------------------

        [[nodiscard]] friend constexpr endian_value operator<<(endian_value lhs, T rhs) noexcept requires std::integral<T> {
            return endian_value{ static_cast<T>(lhs.get() << rhs) };
        }

        [[nodiscard]] friend constexpr endian_value operator>>(endian_value lhs, T rhs) noexcept requires std::integral<T> {
            return endian_value{ static_cast<T>(lhs.get() >> rhs) };
        }

        // --- comparison --------------------------------------------------------

        [[nodiscard]] friend constexpr auto operator<=>(endian_value lhs, endian_value rhs) noexcept {
            return lhs.get() <=> rhs.get();
        }

        [[nodiscard]] friend constexpr bool operator==(endian_value lhs, endian_value rhs) noexcept {
            return lhs.get() == rhs.get();
        }

        // --- I/O ---------------------------------------------------------------

        template<typename Char, typename Traits>
        friend std::basic_ostream<Char, Traits>&
        operator<<(std::basic_ostream<Char, Traits>& os, endian_value v) {
            return os << v.get();
        }

        template<typename Char, typename Traits>
        friend std::basic_istream<Char, Traits>&
        operator>>(std::basic_istream<Char, Traits>& is, endian_value& v) {
            T tmp;
            is >> tmp;
            if (is) v = tmp;
            return is;
        }

        // --- swap --------------------------------------------------------------

        friend constexpr void swap(endian_value& a, endian_value& b) noexcept {
            auto tmp = a.store;
            a.store = b.store;
            b.store = tmp;
        }
    };

    // --- le<T>, be<T> aliases -------------------------------------------------

    template<compatible T>
    using le = endian_value<T, order::little>;

    template<compatible T>
    using be = endian_value<T, order::big>;

    // --- is_endian_value trait ------------------------------------------------

    namespace details
    {
        template<typename T>
        struct is_endian_value_impl : std::false_type {};

        template<compatible T, order O>
        struct is_endian_value_impl<endian_value<T, O>> : std::true_type {};
    }

    template<typename T>
    constexpr bool is_endian_value_v = details::is_endian_value_impl<std::remove_cvref_t<T>>::value;

} // namespace lbyte::stx::endian

namespace lbyte::stx::literals
{
    namespace details
    {
        [[nodiscard]] constexpr auto endian_hex_val(const char c) noexcept -> unsigned long long {
            if (c >= '0' && c <= '9') return static_cast<unsigned long long>(c - '0');
            if (c >= 'a' && c <= 'f') return 10ULL + static_cast<unsigned long long>(c - 'a');
            if (c >= 'A' && c <= 'F') return 10ULL + static_cast<unsigned long long>(c - 'A');
            return 0ULL;
        }

        [[nodiscard]] constexpr auto endian_pow10(unsigned long long n) noexcept -> unsigned long long {
            auto r = 1ULL;
            for (; n; --n) r *= 10ULL;
            return r;
        }

        template<char...> struct endian_hex_parse
            { static constexpr unsigned long long value = 0ULL; };
        template<char F, char... R> struct endian_hex_parse<F, R...> {
            static constexpr unsigned long long value =
                (endian_hex_val(F) << (4ULL * sizeof...(R))) | endian_hex_parse<R...>::value;
        };

        template<char...> struct endian_dec_parse
            { static constexpr unsigned long long value = 0ULL; };
        template<char F, char... R> struct endian_dec_parse<F, R...> {
            static constexpr unsigned long long value =
                static_cast<unsigned long long>(F - '0') * endian_pow10(sizeof...(R))
                + endian_dec_parse<R...>::value;
        };

        template<char...> struct endian_uint_value
            { static constexpr unsigned long long value = 0ULL; };
        template<char... R> struct endian_uint_value<'0', 'x', R...> : endian_hex_parse<R...> {};
        template<char... R> struct endian_uint_value<'0', 'X', R...> : endian_hex_parse<R...> {};
        template<char F, char... R> struct endian_uint_value<F, R...> : endian_dec_parse<F, R...> {};

        template<unsigned long long V>
        [[nodiscard]] constexpr auto deduce_le() noexcept {
            if constexpr (V <= 0xFFull)
                return ::lbyte::stx::endian::le<u8>{static_cast<u8>(V)};
            else if constexpr (V <= 0xFFFFull)
                return ::lbyte::stx::endian::le<u16>{static_cast<u16>(V)};
            else if constexpr (V <= 0xFFFFFFFFull)
                return ::lbyte::stx::endian::le<u32>{static_cast<u32>(V)};
            else
                return ::lbyte::stx::endian::le<u64>{static_cast<u64>(V)};
        }

        template<unsigned long long V>
        [[nodiscard]] constexpr auto deduce_be() noexcept {
            if constexpr (V <= 0xFFull)
                return ::lbyte::stx::endian::be<u8>{static_cast<u8>(V)};
            else if constexpr (V <= 0xFFFFull)
                return ::lbyte::stx::endian::be<u16>{static_cast<u16>(V)};
            else if constexpr (V <= 0xFFFFFFFFull)
                return ::lbyte::stx::endian::be<u32>{static_cast<u32>(V)};
            else
                return ::lbyte::stx::endian::be<u64>{static_cast<u64>(V)};
        }
    }

    // --- ENDIAN TYPES (auto-sized) -----------------------------------------
    template<char... Cs>
    constexpr auto operator""_le() noexcept {
        return details::deduce_le<details::endian_uint_value<Cs...>::value>();
    }

    template<char... Cs>
    constexpr auto operator""_be() noexcept {
        return details::deduce_be<details::endian_uint_value<Cs...>::value>();
    }

    // --- ENDIAN TYPES (fixed-width) -----------------------------------------
    constexpr ::lbyte::stx::endian::le<u16> operator""_le16( unsigned long long v ) noexcept {
        return ::lbyte::stx::endian::le<u16>{ static_cast<u16>(v) };
    }

    constexpr ::lbyte::stx::endian::le<u32> operator""_le32( unsigned long long v ) noexcept {
        return ::lbyte::stx::endian::le<u32>{ static_cast<u32>(v) };
    }

    constexpr ::lbyte::stx::endian::le<u64> operator""_le64( unsigned long long v ) noexcept {
        return ::lbyte::stx::endian::le<u64>{ static_cast<u64>(v) };
    }

    constexpr ::lbyte::stx::endian::be<u16> operator""_be16( unsigned long long v ) noexcept {
        return ::lbyte::stx::endian::be<u16>{ static_cast<u16>(v) };
    }

    constexpr ::lbyte::stx::endian::be<u32> operator""_be32( unsigned long long v ) noexcept {
        return ::lbyte::stx::endian::be<u32>{ static_cast<u32>(v) };
    }

    constexpr ::lbyte::stx::endian::be<u64> operator""_be64( unsigned long long v ) noexcept {
        return ::lbyte::stx::endian::be<u64>{ static_cast<u64>(v) };
    }
}

#ifndef STX_MODULE_BUILD

// --- std::hash --------------------------------------------------------------------

template<lbyte::stx::endian::compatible T, lbyte::stx::endian::order O>
struct std::hash<lbyte::stx::endian::endian_value<T, O>>
{
    [[nodiscard]] constexpr std::size_t operator()(const lbyte::stx::endian::endian_value<T, O>& v) const noexcept {
        return std::hash<T>{}( static_cast<T>(v) );
    }
};

// --- std::formatter ---------------------------------------------------------------

#if __has_include(<format>)
    #include <format>

    template<lbyte::stx::endian::compatible T, lbyte::stx::endian::order O>
    struct std::formatter<lbyte::stx::endian::endian_value<T, O>> : std::formatter<T>
    {
        auto format(const lbyte::stx::endian::endian_value<T, O>& v, auto& ctx) const {
            return std::formatter<T>::format(static_cast<T>(v), ctx);
        }
    };
#endif

#endif

