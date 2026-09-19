#pragma once

#include "../core.hpp"

#include <cassert>
#include <iterator>
#include <ranges>

// Linear probing order over a power-of-two ring of indices.
//
//     probe(seed, cap)         - infinite: seed&m, (seed+1)&m, (seed+2)&m, ...  (m = cap-1)
//     probe(seed, cap, limit)  - at most `limit` indices; the default defense
//                                against a full table is a full rotation,
//                                e.g. probe(hash, cap, cap)
//
// The caller decides when to stop (an empty slot, a key match, ...): this view
// only enumerates the bucket order.  `cap` must be a power of two (asserted in
// debug builds); break out with `return`/`break`, or use the bounded overload.

namespace lbyte::stx::seq
{
    namespace details
    {
        struct probe_sentinel
        {
        };

        template<typename T>
        struct probe_iter
        {
            using value_type      = T;
            using reference       = T;
            using difference_type = ::std::ptrdiff_t;

            using iterator_concept  = ::std::input_iterator_tag;
            using iterator_category = ::std::input_iterator_tag;

            T     cur_       ;
            T     mask_      ;
            usize remaining_ ;

            static constexpr usize max_pass() noexcept { return usize( -1 ); }

            [[nodiscard]] constexpr T operator*() const noexcept
            {
                return cur_;
            }

            constexpr probe_iter& operator++() noexcept
            {
                cur_ = (cur_ + 1) & mask_;
                if ( remaining_ != 0 and remaining_ != max_pass() )
                    --remaining_;
                return *this;
            }

            [[nodiscard]] constexpr probe_iter operator++( int ) noexcept
            {
                auto copy = *this;
                ++*this;
                return copy;
            }

            [[nodiscard]] friend constexpr bool operator==( probe_iter const& i, probe_sentinel ) noexcept
            {
                return i.remaining_ == 0;
            }

            [[nodiscard]] friend constexpr bool operator==( probe_sentinel, probe_iter const& i ) noexcept
            {
                return i.remaining_ == 0;
            }

            [[nodiscard]] friend constexpr bool operator!=( probe_iter const& i, probe_sentinel ) noexcept
            {
                return i.remaining_ != 0;
            }

            [[nodiscard]] friend constexpr bool operator!=( probe_sentinel, probe_iter const& i ) noexcept
            {
                return i.remaining_ != 0;
            }
        };

        template<typename T>
        struct probe_view
        {
            probe_iter<T> begin_;

            [[nodiscard]] constexpr probe_iter<T> begin() const noexcept { return begin_; }

            [[nodiscard]] constexpr probe_sentinel end() const noexcept { return {}; }
        };
    }

    // FACTORIES ---------------------------------------------------------------
    // `probe(seed, cap)`       - infinite cycling bucket order; break/compose to stop.
    // `probe(seed, cap, limit)`- bounded to `limit` steps (a full-table guard).
    // `cap` must be a power of two; `seed` may be any value (it is masked to cap).

    template<std::integral T> [[nodiscard]]
    constexpr auto probe( T seed, T cap ) noexcept
    {
        assert( cap != 0 and (cap & (cap - 1)) == 0 );
        auto mask = static_cast<T>( cap - 1 );
        return details::probe_view<T>{ { static_cast<T>( seed & mask ), mask, details::probe_iter<T>::max_pass() } };
    }

    template<std::integral T> [[nodiscard]]
    constexpr auto probe( T seed, T cap, usize limit ) noexcept
    {
        assert( cap != 0 and (cap & (cap - 1)) == 0 );
        auto mask = static_cast<T>( cap - 1 );
        return details::probe_view<T>{ { static_cast<T>( seed & mask ), mask, limit } };
    }
}

// std::ranges conformance ---------------------------------------------------
// `probe_view` is a `view` and yields computed, value-returning indices; safe
// to pass as a prvalue to adaptors, same lifetime contract as the other seq
// views.

template<typename T>
inline constexpr bool std::ranges::enable_view<::lbyte::stx::seq::details::probe_view<T>> = true;

