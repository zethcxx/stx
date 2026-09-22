#pragma once

#include <functional>

#include "ptr_support.hpp"

template<typename T>
struct std::hash<lbyte::stx::xref<T>>
{
    [[nodiscard]] constexpr auto operator()( const lbyte::stx::xref<T>& r ) const noexcept {
        return std::hash<lbyte::stx::ptr<T>>{}( static_cast<const lbyte::stx::ptr<T>&>( r ) );
    }
};

#if __has_include(<format>)
    #include <format>

    template<typename T>
    struct std::formatter<lbyte::stx::xref<T>> {
        std::formatter<lbyte::stx::ptr<T>> inner;

        constexpr auto parse(auto& pc) { return inner.parse( pc ); }

        auto format(const lbyte::stx::xref<T>& r, auto& ctx) const {
            return inner.format( static_cast<const lbyte::stx::ptr<T>&>( r ), ctx );
        }
    };
#endif