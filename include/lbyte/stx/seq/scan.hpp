#pragma once

#include "../core.hpp"

#include <functional>
#include <iterator>
#include <ranges>
#include <utility>

// `scan(r, init, op)` runs a left fold and yields every intermediate result -
// Haskell's `scanl`, inclusive form:
//
//     scan([1 2 3], 0, +)   ->   1 3 6          ( f(0,1); f(1,2); f(3,3) )
//
// Unlike std::accumulate / std::ranges::fold_left, every prefix is observable
// while the range is traversed: running checksums, CRCs, cursor offsets,
// watermarks, cumulative byte budgets.  `init` seeds the accumulator, `op` is
// a copy-constructible callable stored by value; each *prefix* is returned as
// a prvalue copy, so nothing dangles over temporary sources.  Requires an
// input_range.

namespace lbyte::stx::seq
{
    namespace details
    {
        struct scan_sentinel
        {
        };

        template<typename It, typename S, typename F, typename A>
        struct scan_iter
        {
            using difference_type = ::std::iter_difference_t<It>;
            using value_type      = A;
            using reference       = A;   // prvalue accumulator copies

            using iterator_concept  = ::std::input_iterator_tag;
            using iterator_category = ::std::input_iterator_tag;

            It in_ ;
            S  end_;
            F  f_  ;
            A  cur_;

            [[nodiscard]] constexpr A operator*() const noexcept
            {
                return cur_;
            }

            constexpr scan_iter& operator++() noexcept
            {
                ++in_;

                if ( in_ != end_ )
                    cur_ = std::invoke( f_, cur_, *in_ );

                return *this;
            }

            [[nodiscard]] constexpr scan_iter operator++( int ) noexcept
            {
                auto copy = *this;
                ++*this;
                return copy;
            }

            [[nodiscard]] friend constexpr bool operator==( scan_iter const& i, scan_sentinel ) noexcept
            {
                return i.in_ == i.end_;
            }

            [[nodiscard]] friend constexpr bool operator==( scan_sentinel, scan_iter const& i ) noexcept
            {
                return i.in_ == i.end_;
            }

            [[nodiscard]] friend constexpr bool operator!=( scan_iter const& i, scan_sentinel ) noexcept
            {
                return i.in_ != i.end_;
            }

            [[nodiscard]] friend constexpr bool operator!=( scan_sentinel, scan_iter const& i ) noexcept
            {
                return i.in_ != i.end_;
            }
        };

        template<typename It, typename S, typename F, typename A>
        struct scan_view
        {
            using iter_t = scan_iter<It, S, F, A>;

            It first_;
            S  end_  ;
            F  f_    ;
            A  init_ ;

            [[nodiscard]] constexpr iter_t begin() noexcept
            {
                if ( first_ == end_ )
                    return { first_, end_, f_, init_ };
                return { first_, end_, f_, std::invoke( f_, init_, *first_ ) };
            }

            [[nodiscard]] constexpr scan_sentinel end() const noexcept
            {
                return {};
            }
        };
    }

    // FACTORIES ---------------------------------------------------------------
    // `scan(r, init, op)` - inclusive scanl: op(init, r[0]), op(_, r[1]), ...
    // `init` seeds the accumulator (type A = decay_t<init>), `op` is stored by
    // value and must be copyable; both A& (const or not) and the element
    // reference must be acceptable to it.  Requires input_range.

    template<std::ranges::input_range R,
             typename Init,
             std::copy_constructible F,
             typename A = std::decay_t<Init>>
    requires ( std::constructible_from<A, Init>
               && std::invocable<F&, A&, std::ranges::range_reference_t<R>>
               && std::assignable_from<A&,
                     std::invoke_result_t<F&, A&, std::ranges::range_reference_t<R>>> )
    [[nodiscard]]
    constexpr auto scan( R&& r, Init init, F f ) noexcept
    {
        auto first = r.begin();
        auto end   = r.end();
        using iter_t = decltype( first );
        return details::scan_view<iter_t, decltype( end ), F, A>{ first, end, std::move( f ), A( init ) };
    }
}

// std::ranges conformance ---------------------------------------------------
// `scan_view` is a `view`: it copies the underlying iterators and the callable
// at construction and owns no elements, so it is safe to pass as a prvalue to
// range adaptors.  It is intentionally NOT a `borrowed_range` - an rvalue view
// is only valid while its copied iterators are (same lifetime contract as the
// other seq views).

template<typename It, typename S, typename F, typename A>
inline constexpr bool std::ranges::enable_view<::lbyte::stx::seq::details::scan_view<It, S, F, A>> = true;

