#pragma once

#include "../core.hpp"

#include <iterator>
#include <ranges>
#include <type_traits>

// `collapse(r)` compresses runs of equal adjacent elements into their first
// member (a read-only sibling of std::ranges::unique - it never mutates the
// underlying range, yields values, and composes with the rest of the seq
// toolbox):
//
//     collapse([1 1 2 2 1])   ->   1 2 1
//
// Only adjacent equality counts; a global dedup is NOT performed.  Requires a
// forward_range so the collapsed iterators keep the multi-pass guarantee of
// the source.  Values are returned as copies (the ring of runs is materialized
// in the iterator), so a view object stays valid even over temporary sources.

namespace lbyte::stx::seq
{
    namespace details
    {
        struct collapse_sentinel
        {
        };

        template<typename It, typename S>
        struct collapse_iter
        {
            using difference_type = ::std::iter_difference_t<It>;
            using value_type      = ::std::iter_value_t<It>;
            using reference       = value_type;   // prvalue copies of run values

            using iterator_concept  = ::std::conditional_t<::std::forward_iterator<It>,
                                                           ::std::forward_iterator_tag,
                                                           ::std::input_iterator_tag>;
            using iterator_category = iterator_concept;

            It         in_  ;
            S          end_ ;
            value_type cur_ ;

            [[nodiscard]] constexpr value_type operator*() const noexcept
            {
                return cur_;
            }

            constexpr collapse_iter& operator++() noexcept
            {
                ++in_;

                // skip the remainder of the current run
                while ( in_ != end_ && *in_ == cur_ )
                    ++in_;

                if ( in_ != end_ )
                    cur_ = *in_;

                return *this;
            }

            [[nodiscard]] constexpr collapse_iter operator++( int ) noexcept
            {
                auto copy = *this;
                ++*this;
                return copy;
            }

            [[nodiscard]] friend constexpr bool operator==( collapse_iter const& a, collapse_iter const& b ) noexcept
            {
                return a.in_ == b.in_;
            }

            [[nodiscard]] friend constexpr bool operator==( collapse_iter const& i, collapse_sentinel ) noexcept
            {
                return i.in_ == i.end_;
            }

            [[nodiscard]] friend constexpr bool operator==( collapse_sentinel, collapse_iter const& i ) noexcept
            {
                return i.in_ == i.end_;
            }

            [[nodiscard]] friend constexpr bool operator!=( collapse_iter const& i, collapse_sentinel ) noexcept
            {
                return i.in_ != i.end_;
            }

            [[nodiscard]] friend constexpr bool operator!=( collapse_sentinel, collapse_iter const& i ) noexcept
            {
                return i.in_ != i.end_;
            }
        };

        template<typename It, typename S>
        struct collapse_view
        {
            using iter_t = collapse_iter<It, S>;

            It first_;
            S  end_  ;

            [[nodiscard]] constexpr iter_t begin() const noexcept
            {
                if ( first_ == end_ )
                    return { first_, end_, {} };
                return { first_, end_, *first_ };
            }

            [[nodiscard]] constexpr collapse_sentinel end() const noexcept
            {
                return {};
            }
        };
    }

    // FACTORIES ---------------------------------------------------------------
    // `collapse(r)` - first element of every run of equal adjacent values.
    // Requires forward_range; run values must be equality-comparable and
    // copyable (they are cached by the iterator).  Keep `r` alive while the
    // view is iterated (same lifetime contract as standard views).

    template<std::ranges::forward_range R>
    requires ( std::equality_comparable<std::ranges::range_value_t<R>>
               && std::copyable<std::ranges::range_value_t<R>> )
    [[nodiscard]]
    constexpr auto collapse( R&& r ) noexcept
    {
        auto first = r.begin();
        auto end   = r.end();
        using iter_t = decltype( first );
        return details::collapse_view<iter_t, decltype( end )>{ first, end };
    }
}

// std::ranges conformance ---------------------------------------------------
// `collapse_view` is a `view`: it copies the underlying iterators at
// construction and owns no elements, so it is safe to pass as a prvalue to
// range adaptors.  It is intentionally NOT a `borrowed_range` - an rvalue view
// is only valid while its copied iterators are (same lifetime contract as the
// other seq views).

template<typename It, typename S>
inline constexpr bool std::ranges::enable_view<::lbyte::stx::seq::details::collapse_view<It, S>> = true;

