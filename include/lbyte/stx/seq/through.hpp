#pragma once

#include "../core.hpp"

#include <functional>
#include <iterator>
#include <ranges>
#include <utility>

// `through(r, pred)` yields elements while `pred` is false and then exactly one
// more: the first element for which `pred` is true (the terminator is
// INCLUDED), and stops:
//
//     through([1 2 3 0 9], n == 0)   ->   1 2 3 0
//
// It is the read-side counterpart of std::views::take_while pushed one step
// further: take_while also stops at the first true element but EXCLUDES it, so
// consuming a delimited stream (a NUL-terminated string, a binary section, the
// last chunk of a `while` boundary) today needs take_while + transform + chain
// glued together.  Requires an input_range; elements are yielded as the
// underlying references.

namespace lbyte::stx::seq
{
    namespace details
    {
        struct through_sentinel
        {
        };

        template<typename It, typename S, typename F>
        struct through_iter
        {
            using difference_type = ::std::iter_difference_t<It>;
            using value_type      = ::std::iter_value_t<It>;
            using reference       = ::std::iter_reference_t<It>;

            using iterator_concept  = ::std::input_iterator_tag;
            using iterator_category = ::std::input_iterator_tag;

            It   in_  ;
            S    end_ ;
            F    pred_;
            bool done_;

            [[nodiscard]] constexpr decltype(auto) operator*() const noexcept
            {
                return *in_;
            }

            constexpr through_iter& operator++() noexcept
            {
                if ( done_ )
                    return *this;

                if ( std::invoke( pred_, *in_ ) )
                    done_ = true;      // this element WAS the terminator
                else
                    ++in_;

                return *this;
            }

            [[nodiscard]] constexpr through_iter operator++( int ) noexcept
            {
                auto copy = *this;
                ++*this;
                return copy;
            }

            [[nodiscard]] friend constexpr bool operator==( through_iter const& i, through_sentinel ) noexcept
            {
                return i.done_ || i.in_ == i.end_;
            }

            [[nodiscard]] friend constexpr bool operator==( through_sentinel, through_iter const& i ) noexcept
            {
                return i.done_ || i.in_ == i.end_;
            }

            [[nodiscard]] friend constexpr bool operator!=( through_iter const& i, through_sentinel ) noexcept
            {
                return !( i.done_ || i.in_ == i.end_ );
            }

            [[nodiscard]] friend constexpr bool operator!=( through_sentinel, through_iter const& i ) noexcept
            {
                return !( i.done_ || i.in_ == i.end_ );
            }
        };

        template<typename It, typename S, typename F>
        struct through_view
        {
            using iter_t = through_iter<It, S, F>;

            It first_;
            S  end_  ;
            F  pred_ ;

            [[nodiscard]] constexpr iter_t begin() const noexcept
            {
                if ( first_ == end_ )
                    return { first_, end_, pred_, true };
                return { first_, end_, pred_, false };
            }

            [[nodiscard]] constexpr through_sentinel end() const noexcept
            {
                return {};
            }
        };
    }

    // FACTORIES ---------------------------------------------------------------
    // `through(r, pred)` - yield while `pred` is false, then yield (and stop
    // with) the first element for which `pred` is true.  `pred` is stored by
    // value and must be copyable.  Requires input_range.

    template<std::ranges::input_range R, std::copy_constructible F>
    requires std::predicate<F&, std::ranges::range_reference_t<R>>
    [[nodiscard]]
    constexpr auto through( R&& r, F pred ) noexcept
    {
        auto first = r.begin();
        auto end   = r.end();
        using iter_t = decltype( first );
        return details::through_view<iter_t, decltype( end ), F>{ first, end, std::move( pred ) };
    }
}

// std::ranges conformance ---------------------------------------------------
// `through_view` is a `view`: it copies the underlying iterators and the
// predicate at construction and owns no elements, so it is safe to pass as a
// prvalue to range adaptors.  It is intentionally NOT a `borrowed_range` - an
// rvalue view is only valid while its copied iterators are (same lifetime
// contract as the other seq views).

template<typename It, typename S, typename F>
inline constexpr bool std::ranges::enable_view<::lbyte::stx::seq::details::through_view<It, S, F>> = true;

