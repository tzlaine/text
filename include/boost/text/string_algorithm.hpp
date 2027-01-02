// Copyright (C) 2020 T. Zachary Laine
//
// Distributed under the Boost Software License, Version 1.0. (See
// accompanying file LICENSE_1_0.txt or copy at
// http://www.boost.org/LICENSE_1_0.txt)
#ifndef BOOST_TEXT_STRING_ALGORITHM_HPP
#define BOOST_TEXT_STRING_ALGORITHM_HPP

#include <boost/text/concepts.hpp>
#include <boost/text/grapheme_view.hpp>
#include <boost/text/string_view.hpp>
#include <boost/text/transcode_view.hpp>
#include <boost/text/detail/algorithm.hpp>

#include <algorithm>


namespace boost { namespace text { namespace detail {

    template<typename T>
    using ptr_arr_value_t =
        std::remove_pointer_t<std::remove_extent_t<std::remove_reference_t<T>>>;

    template<typename V>
    auto remove_utf32_terminator(utf_view<format::utf32, V> view)
    {
        if constexpr (std::ranges::common_range<V>) {
            if (!view.empty() && view.back() == 0){
                return std::ranges::subrange(
                           view.begin(), std::ranges::prev(view.end())) |
                       as_utf32;
            } else {
                return std::ranges::subrange(view.begin(), view.end());
            }
        } else {
            return view;
        }
    }

    template<typename Char>
    auto
    remove_utf32_terminator(std::ranges::subrange<Char *, null_sentinel_t> view)
    {
        return view;
    }

    template<typename R>
    auto as_utf32_no_terminator(R & r)
        -> decltype(detail::remove_utf32_terminator(r | as_utf32))
    {
        return detail::remove_utf32_terminator(r | as_utf32);
    }

    template<typename Char>
    auto as_utf32_no_terminator(Char * r)
        -> decltype(detail::remove_utf32_terminator(r | as_utf32))
    {
        return detail::remove_utf32_terminator(r | as_utf32);
    }

    template<typename I>
    auto as_utf32_no_sentinel_or_terminator(I first, I last)
        -> decltype(detail::remove_utf32_terminator(
            std::ranges::subrange(first, last) | as_utf32))
    {
        return detail::remove_utf32_terminator(
            std::ranges::subrange(first, last) | as_utf32);
    }

    template<typename I, typename S>
    auto as_utf32_no_sentinel_or_terminator(I first, S last)
    {
        auto it = first;
        while (it != last) {
            ++it;
        }
        return std::ranges::subrange(first, it) | as_utf32;
    }

    template<
        typename R,
        bool Pointer = std::is_pointer<std::remove_reference_t<R>>::value>
    struct as_utf32_common_view_dispatch
    {
        static constexpr auto call(R & r)
            -> decltype(detail::as_utf32_no_sentinel_or_terminator(
                std::ranges::begin(r), std::ranges::end(r)))
        {
            return detail::as_utf32_no_sentinel_or_terminator(
                std::ranges::begin(r), std::ranges::end(r));
        }
    };

    template<typename Ptr>
    struct as_utf32_common_view_dispatch<Ptr, true>
    {
        using char_type = std::remove_pointer_t<Ptr>;
        using string_view_t = basic_string_view<char_type>;
        static constexpr auto call(Ptr p)
            -> decltype(std::ranges::subrange((char_type *)0, (char_type *)0) | as_utf32)
        {
            string_view_t sv(p);
            return std::ranges::subrange(sv.data(), sv.data() + sv.size()) |
                   as_utf32;
        }
    };

    template<typename R>
    auto as_utf32_common_view_no_terminator(R & r)
        -> decltype(as_utf32_common_view_dispatch<R>::call(r))
    {
        return as_utf32_common_view_dispatch<R>::call(r);
    }

}}}

namespace boost { namespace text {

    // Code point iterator overloads.

    template<
        code_point_iter I1,
        std::sentinel_for<I1> S1,
        code_point_iter I2,
        std::sentinel_for<I2> S2>
    std::ranges::subrange<I1> find(I1 first1, S1 last1, I2 first2, S2 last2)
    {
        return v1::dtl::find(first1, last1, first2, last2);
    }

    template<code_point_iter I1, code_point_iter I2>
    std::ranges::subrange<I1> rfind(I1 first1, I1 last1, I2 first2, I2 last2)
    {
        return v1::dtl::rfind(first1, last1, first2, last2);
    }

    template<
        code_point_iter I1,
        std::sentinel_for<I1> S1,
        code_point_iter I2,
        std::sentinel_for<I2> S2>
    I1 find_first_of(I1 first1, S1 last1, I2 first2, S2 last2)
    {
        return v1::dtl::find_first_of(first1, last1, first2, last2);
    }

    template<code_point_iter I1, code_point_iter I2>
    I1 find_last_of(I1 first1, I1 last1, I2 first2, I2 last2)
    {
        return v1::dtl::find_last_of(first1, last1, first2, last2);
    }

    template<
        code_point_iter I1,
        std::sentinel_for<I1> S1,
        code_point_iter I2,
        std::sentinel_for<I2> S2>
    I1 find_first_not_of(I1 first1, S1 last1, I2 first2, S2 last2)
    {
        return v1::dtl::find_first_not_of(first1, last1, first2, last2);
    }

    template<code_point_iter I1, code_point_iter I2>
    I1 find_last_not_of(I1 first1, I1 last1, I2 first2, I2 last2)
    {
        return v1::dtl::find_last_not_of(first1, last1, first2, last2);
    }

    template<
        code_point_iter I1,
        std::sentinel_for<I1> S1,
        code_point_iter I2,
        std::sentinel_for<I2> S2>
    bool starts_with(I1 first1, S1 last1, I2 first2, S2 last2)
    {
        return v1::dtl::starts_with(first1, last1, first2, last2);
    }

    template<code_point_iter I1, code_point_iter I2>
    bool ends_with(I1 first1, I1 last1, I2 first2, I2 last2)
    {
        return v1::dtl::ends_with(first1, last1, first2, last2);
    }

    template<
        code_point_iter I1,
        std::sentinel_for<I1> S1,
        code_point_iter I2,
        std::sentinel_for<I2> S2>
    bool contains(I1 first1, S1 last1, I2 first2, S2 last2)
    {
        return v1::dtl::contains(first1, last1, first2, last2);
    }

    // Code point range overloads.

    template<utf_range_like R1, utf_range_like R2>
    auto find(R1 && r1, R2 && r2)
    {
        if constexpr (
            !std::is_pointer_v<std::remove_cvref_t<R1>> &&
            !std::ranges::borrowed_range<R1>) {
            return std::ranges::dangling{};
        } else {
            auto r1_ = detail::as_utf32_no_terminator(r1);
            auto r2_ = detail::as_utf32_no_terminator(r2);
            return v1::dtl::find(
                std::ranges::begin(r1_),
                std::ranges::end(r1_),
                std::ranges::begin(r2_),
                std::ranges::end(r2_));
        }
    }

    template<utf_range_like R1, utf_range_like R2>
    auto rfind(R1 && r1, R2 && r2)
    {
        if constexpr (
            !std::is_pointer_v<std::remove_cvref_t<R1>> &&
            !std::ranges::borrowed_range<R1>) {
            return std::ranges::dangling{};
        } else {
            auto r1_ = detail::as_utf32_common_view_no_terminator(r1);
            auto r2_ = detail::as_utf32_common_view_no_terminator(r2);
            return v1::dtl::rfind(
                std::ranges::begin(r1_),
                std::ranges::end(r1_),
                std::ranges::begin(r2_),
                std::ranges::end(r2_));
        }
    }

    template<utf_range_like R1, utf_range_like R2>
    auto find_first_of(R1 && r1, R2 && r2)
    {
        if constexpr (
            !std::is_pointer_v<std::remove_cvref_t<R1>> &&
            !std::ranges::borrowed_range<R1>) {
            return std::ranges::dangling{};
        } else {
            auto r1_ = detail::as_utf32_no_terminator(r1);
            auto r2_ = detail::as_utf32_no_terminator(r2);
            return v1::dtl::find_first_of(
                std::ranges::begin(r1_),
                std::ranges::end(r1_),
                std::ranges::begin(r2_),
                std::ranges::end(r2_));
        }
    }

    template<utf_range_like R1, utf_range_like R2>
    auto find_last_of(R1 && r1, R2 && r2)
    {
        if constexpr (
            !std::is_pointer_v<std::remove_cvref_t<R1>> &&
            !std::ranges::borrowed_range<R1>) {
            return std::ranges::dangling{};
        } else {
            auto r1_ = detail::as_utf32_common_view_no_terminator(r1);
            auto r2_ = detail::as_utf32_common_view_no_terminator(r2);
            return v1::dtl::find_last_of(
                std::ranges::begin(r1_),
                std::ranges::end(r1_),
                std::ranges::begin(r2_),
                std::ranges::end(r2_));
        }
    }

    template<utf_range_like R1, utf_range_like R2>
    auto find_first_not_of(R1 && r1, R2 && r2)
    {
        if constexpr (
            !std::is_pointer_v<std::remove_cvref_t<R1>> &&
            !std::ranges::borrowed_range<R1>) {
            return std::ranges::dangling{};
        } else {
            auto r1_ = detail::as_utf32_no_terminator(r1);
            auto r2_ = detail::as_utf32_no_terminator(r2);
            return v1::dtl::find_first_not_of(
                std::ranges::begin(r1_),
                std::ranges::end(r1_),
                std::ranges::begin(r2_),
                std::ranges::end(r2_));
        }
    }

    template<utf_range_like R1, utf_range_like R2>
    auto find_last_not_of(R1 && r1, R2 && r2)
    {
        if constexpr (
            !std::is_pointer_v<std::remove_cvref_t<R1>> &&
            !std::ranges::borrowed_range<R1>) {
            return std::ranges::dangling{};
        } else {
            auto r1_ = detail::as_utf32_common_view_no_terminator(r1);
            auto r2_ = detail::as_utf32_common_view_no_terminator(r2);
            return v1::dtl::find_last_not_of(
                std::ranges::begin(r1_),
                std::ranges::end(r1_),
                std::ranges::begin(r2_),
                std::ranges::end(r2_));
        }
    }

    template<utf_range_like R1, utf_range_like R2>
    bool starts_with(R1 && r1, R2 && r2)
    {
        auto r1_ = detail::as_utf32_no_terminator(r1);
        auto r2_ = detail::as_utf32_no_terminator(r2);
        return v1::dtl::starts_with(
            std::ranges::begin(r1_),
            std::ranges::end(r1_),
            std::ranges::begin(r2_),
            std::ranges::end(r2_));
    }

    template<utf_range_like R1, utf_range_like R2>
    bool ends_with(R1 && r1, R2 && r2)
    {
        auto r1_ = detail::as_utf32_common_view_no_terminator(r1);
        auto r2_ = detail::as_utf32_common_view_no_terminator(r2);
        return v1::dtl::ends_with(
            std::ranges::begin(r1_),
            std::ranges::end(r1_),
            std::ranges::begin(r2_),
            std::ranges::end(r2_));
    }

    template<utf_range_like R1, utf_range_like R2>
    bool contains(R1 && r1, R2 && r2)
    {
        auto r1_ = detail::as_utf32_no_terminator(r1);
        auto r2_ = detail::as_utf32_no_terminator(r2);
        return v1::dtl::contains(
            std::ranges::begin(r1_),
            std::ranges::end(r1_),
            std::ranges::begin(r2_),
            std::ranges::end(r2_));
    }

    // Grapheme iterator overloads.

    template<
        grapheme_iter I1,
        std::sentinel_for<I1> S1,
        grapheme_iter I2,
        std::sentinel_for<I2> S2>
    std::ranges::subrange<I1> find(I1 first1, S1 last1, I2 first2, S2 last2)
    {
        return v1::dtl::find(first1, last1, first2, last2);
    }

    template<grapheme_iter I1, grapheme_iter I2>
    std::ranges::subrange<I1> rfind(I1 first1, I1 last1, I2 first2, I2 last2)
    {
        return v1::dtl::rfind(first1, last1, first2, last2);
    }

    template<
        grapheme_iter I1,
        std::sentinel_for<I1> S1,
        grapheme_iter I2,
        std::sentinel_for<I2> S2>
    I1 find_first_of(I1 first1, S1 last1, I2 first2, S2 last2)
    {
        return v1::dtl::find_first_of(first1, last1, first2, last2);
    }

    template<grapheme_iter I1, grapheme_iter I2>
    I1 find_last_of(I1 first1, I1 last1, I2 first2, I2 last2)
    {
        return v1::dtl::find_last_of(first1, last1, first2, last2);
    }

    template<
        grapheme_iter I1,
        std::sentinel_for<I1> S1,
        grapheme_iter I2,
        std::sentinel_for<I2> S2>
    I1 find_first_not_of(I1 first1, S1 last1, I2 first2, S2 last2)
    {
        return v1::dtl::find_first_not_of(first1, last1, first2, last2);
    }

    template<grapheme_iter I1, grapheme_iter I2>
    I1 find_last_not_of(I1 first1, I1 last1, I2 first2, I2 last2)
    {
        return v1::dtl::find_last_not_of(first1, last1, first2, last2);
    }

    template<
        grapheme_iter I1,
        std::sentinel_for<I1> S1,
        grapheme_iter I2,
        std::sentinel_for<I2> S2>
    bool starts_with(I1 first1, S1 last1, I2 first2, S2 last2)
    {
        return v1::dtl::starts_with(first1, last1, first2, last2);
    }

    template<grapheme_iter I1, grapheme_iter I2>
    bool ends_with(I1 first1, I1 last1, I2 first2, I2 last2)
    {
        return v1::dtl::ends_with(first1, last1, first2, last2);
    }

    template<
        grapheme_iter I1,
        std::sentinel_for<I1> S1,
        grapheme_iter I2,
        std::sentinel_for<I2> S2>
    bool contains(I1 first1, S1 last1, I2 first2, S2 last2)
    {
        return v1::dtl::contains(first1, last1, first2, last2);
    }

    // Grapheme range overloads.

    template<grapheme_range R1, grapheme_range R2>
    auto find(R1 && r1, R2 && r2)
    {
        if constexpr (
            !std::is_pointer_v<std::remove_cvref_t<R1>> &&
            !std::ranges::borrowed_range<R1>) {
            return std::ranges::dangling{};
        } else {
            return v1::dtl::find(
                std::ranges::begin(r1),
                std::ranges::end(r1),
                std::ranges::begin(r2),
                std::ranges::end(r2));
        }
    }
    template<grapheme_range R1, utf_range_like R2>
    auto find(R1 && r1, R2 && r2)
    {
        if constexpr (
            !std::is_pointer_v<std::remove_cvref_t<R1>> &&
            !std::ranges::borrowed_range<R1>) {
            return std::ranges::dangling{};
        } else {
            auto r2_ =
                boost::text::as_graphemes(detail::as_utf32_no_terminator(r2));
            return v1::dtl::find(
                std::ranges::begin(r1),
                std::ranges::end(r1),
                std::ranges::begin(r2_),
                std::ranges::end(r2_));
        }
    }
    template<utf_range_like R1, grapheme_range R2>
    auto find(R1 && r1, R2 && r2)
    {
        if constexpr (
            !std::is_pointer_v<std::remove_cvref_t<R1>> &&
            !std::ranges::borrowed_range<R1>) {
            return std::ranges::dangling{};
        } else {
            auto r1_ =
                boost::text::as_graphemes(detail::as_utf32_no_terminator(r1));
            return v1::dtl::find(
                std::ranges::begin(r1_),
                std::ranges::end(r1_),
                std::ranges::begin(r2),
                std::ranges::end(r2));
        }
    }

    template<grapheme_range R1, grapheme_range R2>
    auto rfind(R1 && r1, R2 && r2)
    {
        if constexpr (
            !std::is_pointer_v<std::remove_cvref_t<R1>> &&
            !std::ranges::borrowed_range<R1>) {
            return std::ranges::dangling{};
        } else {
            return v1::dtl::rfind(
                std::ranges::begin(r1),
                std::ranges::end(r1),
                std::ranges::begin(r2),
                std::ranges::end(r2));
        }
    }
    template<grapheme_range R1, utf_range_like R2>
    auto rfind(R1 && r1, R2 && r2)
    {
        if constexpr (
            !std::is_pointer_v<std::remove_cvref_t<R1>> &&
            !std::ranges::borrowed_range<R1>) {
            return std::ranges::dangling{};
        } else {
            auto r2_ = boost::text::as_graphemes(
                detail::as_utf32_common_view_no_terminator(r2));
            return v1::dtl::rfind(
                std::ranges::begin(r1),
                std::ranges::end(r1),
                std::ranges::begin(r2_),
                std::ranges::end(r2_));
        }
    }
    template<utf_range_like R1, grapheme_range R2>
    auto rfind(R1 && r1, R2 && r2)
    {
        if constexpr (
            !std::is_pointer_v<std::remove_cvref_t<R1>> &&
            !std::ranges::borrowed_range<R1>) {
            return std::ranges::dangling{};
        } else {
            auto r1_ = boost::text::as_graphemes(
                detail::as_utf32_common_view_no_terminator(r1));
            return v1::dtl::rfind(
                std::ranges::begin(r1_),
                std::ranges::end(r1_),
                std::ranges::begin(r2),
                std::ranges::end(r2));
        }
    }

    template<grapheme_range R1, grapheme_range R2>
    auto find_first_of(R1 && r1, R2 && r2)
    {
        if constexpr (
            !std::is_pointer_v<std::remove_cvref_t<R1>> &&
            !std::ranges::borrowed_range<R1>) {
            return std::ranges::dangling{};
        } else {
            return v1::dtl::find_first_of(
                std::ranges::begin(r1),
                std::ranges::end(r1),
                std::ranges::begin(r2),
                std::ranges::end(r2));
        }
    }
    template<grapheme_range R1, utf_range_like R2>
    auto find_first_of(R1 && r1, R2 && r2)
    {
        if constexpr (
            !std::is_pointer_v<std::remove_cvref_t<R1>> &&
            !std::ranges::borrowed_range<R1>) {
            return std::ranges::dangling{};
        } else {
            auto r2_ =
                boost::text::as_graphemes(detail::as_utf32_no_terminator(r2));
            return v1::dtl::find_first_of(
                std::ranges::begin(r1),
                std::ranges::end(r1),
                std::ranges::begin(r2_),
                std::ranges::end(r2_));
        }
    }
    template<utf_range_like R1, grapheme_range R2>
    auto find_first_of(R1 && r1, R2 && r2)
    {
        if constexpr (
            !std::is_pointer_v<std::remove_cvref_t<R1>> &&
            !std::ranges::borrowed_range<R1>) {
            return std::ranges::dangling{};
        } else {
            auto r1_ =
                boost::text::as_graphemes(detail::as_utf32_no_terminator(r1));
            return v1::dtl::find_first_of(
                std::ranges::begin(r1_),
                std::ranges::end(r1_),
                std::ranges::begin(r2),
                std::ranges::end(r2));
        }
    }

    template<grapheme_range R1, grapheme_range R2>
    auto find_last_of(R1 && r1, R2 && r2)
    {
        if constexpr (
            !std::is_pointer_v<std::remove_cvref_t<R1>> &&
            !std::ranges::borrowed_range<R1>) {
            return std::ranges::dangling{};
        } else {
            return v1::dtl::find_last_of(
                std::ranges::begin(r1),
                std::ranges::end(r1),
                std::ranges::begin(r2),
                std::ranges::end(r2));
        }
    }
    template<grapheme_range R1, utf_range_like R2>
    auto find_last_of(R1 && r1, R2 && r2)
    {
        if constexpr (
            !std::is_pointer_v<std::remove_cvref_t<R1>> &&
            !std::ranges::borrowed_range<R1>) {
            return std::ranges::dangling{};
        } else {
            auto r2_ = boost::text::as_graphemes(
                detail::as_utf32_common_view_no_terminator(r2));
            return v1::dtl::find_last_of(
                std::ranges::begin(r1),
                std::ranges::end(r1),
                std::ranges::begin(r2_),
                std::ranges::end(r2_));
        }
    }
    template<utf_range_like R1, grapheme_range R2>
    auto find_last_of(R1 && r1, R2 && r2)
    {
        if constexpr (
            !std::is_pointer_v<std::remove_cvref_t<R1>> &&
            !std::ranges::borrowed_range<R1>) {
            return std::ranges::dangling{};
        } else {
            auto r1_ = boost::text::as_graphemes(
                detail::as_utf32_common_view_no_terminator(r1));
            return v1::dtl::find_last_of(
                std::ranges::begin(r1_),
                std::ranges::end(r1_),
                std::ranges::begin(r2),
                std::ranges::end(r2));
        }
    }

    template<grapheme_range R1, grapheme_range R2>
    auto find_first_not_of(R1 && r1, R2 && r2)
    {
        return v1::dtl::find_first_not_of(
            std::ranges::begin(r1),
            std::ranges::end(r1),
            std::ranges::begin(r2),
            std::ranges::end(r2));
    }
    template<grapheme_range R1, utf_range_like R2>
    auto find_first_not_of(R1 && r1, R2 && r2)
    {
        if constexpr (
            !std::is_pointer_v<std::remove_cvref_t<R1>> &&
            !std::ranges::borrowed_range<R1>) {
            return std::ranges::dangling{};
        } else {
            auto r2_ =
                boost::text::as_graphemes(detail::as_utf32_no_terminator(r2));
            return v1::dtl::find_first_not_of(
                std::ranges::begin(r1),
                std::ranges::end(r1),
                std::ranges::begin(r2_),
                std::ranges::end(r2_));
        }
    }
    template<utf_range_like R1, grapheme_range R2>
    auto find_first_not_of(R1 && r1, R2 && r2)
    {
        if constexpr (
            !std::is_pointer_v<std::remove_cvref_t<R1>> &&
            !std::ranges::borrowed_range<R1>) {
            return std::ranges::dangling{};
        } else {
            auto r1_ =
                boost::text::as_graphemes(detail::as_utf32_no_terminator(r1));
            return v1::dtl::find_first_not_of(
                std::ranges::begin(r1_),
                std::ranges::end(r1_),
                std::ranges::begin(r2),
                std::ranges::end(r2));
        }
    }

    template<grapheme_range R1, grapheme_range R2>
    auto find_last_not_of(R1 && r1, R2 && r2)
    {
        if constexpr (
            !std::is_pointer_v<std::remove_cvref_t<R1>> &&
            !std::ranges::borrowed_range<R1>) {
            return std::ranges::dangling{};
        } else {
            return v1::dtl::find_last_not_of(
                std::ranges::begin(r1),
                std::ranges::end(r1),
                std::ranges::begin(r2),
                std::ranges::end(r2));
        }
    }
    template<grapheme_range R1, utf_range_like R2>
    auto find_last_not_of(R1 && r1, R2 && r2)
    {
        if constexpr (
            !std::is_pointer_v<std::remove_cvref_t<R1>> &&
            !std::ranges::borrowed_range<R1>) {
            return std::ranges::dangling{};
        } else {
            auto r2_ = boost::text::as_graphemes(
                detail::as_utf32_common_view_no_terminator(r2));
            return v1::dtl::find_last_not_of(
                std::ranges::begin(r1),
                std::ranges::end(r1),
                std::ranges::begin(r2_),
                std::ranges::end(r2_));
        }
    }
    template<utf_range_like R1, grapheme_range R2>
    auto find_last_not_of(R1 && r1, R2 && r2)
    {
        if constexpr (
            !std::is_pointer_v<std::remove_cvref_t<R1>> &&
            !std::ranges::borrowed_range<R1>) {
            return std::ranges::dangling{};
        } else {
            auto r1_ = boost::text::as_graphemes(
                detail::as_utf32_common_view_no_terminator(r1));
            return v1::dtl::find_last_not_of(
                std::ranges::begin(r1_),
                std::ranges::end(r1_),
                std::ranges::begin(r2),
                std::ranges::end(r2));
        }
    }

    template<grapheme_range R1, grapheme_range R2>
    bool starts_with(R1 && r1, R2 && r2)
    {
        return v1::dtl::starts_with(
            std::ranges::begin(r1),
            std::ranges::end(r1),
            std::ranges::begin(r2),
            std::ranges::end(r2));
    }
    template<grapheme_range R1, utf_range_like R2>
    bool starts_with(R1 && r1, R2 && r2)
    {
        auto r2_ =
            boost::text::as_graphemes(detail::as_utf32_no_terminator(r2));
        return v1::dtl::starts_with(
            std::ranges::begin(r1),
            std::ranges::end(r1),
            std::ranges::begin(r2_),
            std::ranges::end(r2_));
    }
    template<utf_range_like R1, grapheme_range R2>
    bool starts_with(R1 && r1, R2 && r2)
    {
        auto r1_ =
            boost::text::as_graphemes(detail::as_utf32_no_terminator(r1));
        return v1::dtl::starts_with(
            std::ranges::begin(r1_),
            std::ranges::end(r1_),
            std::ranges::begin(r2),
            std::ranges::end(r2));
    }

    template<grapheme_range R1, grapheme_range R2>
    bool ends_with(R1 && r1, R2 && r2)
    {
        return v1::dtl::ends_with(
            std::ranges::begin(r1),
            std::ranges::end(r1),
            std::ranges::begin(r2),
            std::ranges::end(r2));
    }
    template<grapheme_range R1, utf_range_like R2>
    bool ends_with(R1 && r1, R2 && r2)
    {
        auto r2_ = boost::text::as_graphemes(
            detail::as_utf32_common_view_no_terminator(r2));
        return v1::dtl::ends_with(
            std::ranges::begin(r1),
            std::ranges::end(r1),
            std::ranges::begin(r2_),
            std::ranges::end(r2_));
    }
    template<utf_range_like R1, grapheme_range R2>
    bool ends_with(R1 && r1, R2 && r2)
    {
        auto r1_ = boost::text::as_graphemes(
            detail::as_utf32_common_view_no_terminator(r1));
        return v1::dtl::ends_with(
            std::ranges::begin(r1_),
            std::ranges::end(r1_),
            std::ranges::begin(r2),
            std::ranges::end(r2));
    }

    template<grapheme_range R1, grapheme_range R2>
    bool contains(R1 && r1, R2 && r2)
    {
        return v1::dtl::contains(
            std::ranges::begin(r1),
            std::ranges::end(r1),
            std::ranges::begin(r2),
            std::ranges::end(r2));
    }
    template<grapheme_range R1, utf_range_like R2>
    bool contains(R1 && r1, R2 && r2)
    {
        auto r2_ =
            boost::text::as_graphemes(detail::as_utf32_no_terminator(r2));
        return v1::dtl::contains(
            std::ranges::begin(r1),
            std::ranges::end(r1),
            std::ranges::begin(r2_),
            std::ranges::end(r2_));
    }
    template<utf_range_like R1, grapheme_range R2>
    bool contains(R1 && r1, R2 && r2)
    {
        auto r1_ =
            boost::text::as_graphemes(detail::as_utf32_no_terminator(r1));
        return v1::dtl::contains(
            std::ranges::begin(r1_),
            std::ranges::end(r1_),
            std::ranges::begin(r2),
            std::ranges::end(r2));
    }

}}


#endif
