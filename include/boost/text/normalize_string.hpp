// Copyright (C) 2020 T. Zachary Laine
//
// Distributed under the Boost Software License, Version 1.0. (See
// accompanying file LICENSE_1_0.txt or copy at
// http://www.boost.org/LICENSE_1_0.txt)
#ifndef BOOST_TEXT_NORMALIZE_STRING_HPP
#define BOOST_TEXT_NORMALIZE_STRING_HPP

#include <boost/text/concepts.hpp>
#include <boost/text/normalize.hpp>
#include <boost/text/transcode_view.hpp>
#include <boost/text/detail/normalize.hpp>


namespace boost { namespace text { namespace detail {
    template<
        nf Normalization,
        typename String,
        typename CPIter,
        typename Sentinel,
        bool UTF8Input =
            boost::text::detail::utf8_fast_path<CPIter, Sentinel>::value &&
                Normalization != nf::d && Normalization != nf::kd,
        bool UTF8Output = sizeof(*std::declval<String>().begin()) == 1>
    struct normalization_string_appender
    {
        using type = detail::utf16_string_appender<String>;
    };

    template<
        nf Normalization,
        typename String,
        typename CPIter,
        typename Sentinel>
    struct normalization_string_appender<
        Normalization,
        String,
        CPIter,
        Sentinel,
        false,
        true>
    {
        using type = detail::utf16_to_utf8_string_appender<String>;
    };

    template<
        nf Normalization,
        typename String,
        typename CPIter,
        typename Sentinel>
    struct normalization_string_appender<
        Normalization,
        String,
        CPIter,
        Sentinel,
        true,
        true>
    {
        using type = detail::utf8_string_appender<String>;
    };

    template<
        nf Normalization,
        typename String,
        typename CPIter,
        typename Sentinel>
    using normalization_string_appender_t =
        typename normalization_string_appender<
            Normalization,
            String,
            CPIter,
            Sentinel>::type;
}}}

namespace boost { namespace text {

    template<
        nf Normalization,
        utf_iter I,
        std::sentinel_for<I> S,
        utf_string String>
    inline void normalize_append(I first, S last, String & s)
    {
        if constexpr (utf32_iter<I>) {
            detail::normalization_string_appender_t<Normalization, String, I, S>
                appender(s);
            detail::norm_impl<Normalization, decltype(s.begin()), I, S>::call(
                first, last, appender);
        } else {
            auto code_points = std::ranges::subrange(first, last) | as_utf32;
            return boost::text::normalize_append(
                code_points.begin(), code_points.end(), s);
        }
    }

    template<nf Normalization, utf_range_like R, utf_string String>
    inline void normalize_append(R && r, String & s)
    {
        if constexpr (std::is_pointer_v<std::remove_reference_t<R>>) {
            return boost::text::normalize_append<Normalization>(
                r, null_sentinel, s);
        } else {
            return boost::text::normalize_append<Normalization>(
                std::ranges::begin(r), std::ranges::end(r), s);
        }
    }

    namespace dtl {
        template<typename T>
        concept reserve_capacity_sized_range =
            // clang-format off
            std::ranges::sized_range<T> && requires(T const tc, T t) {
            { tc.capacity() } -> std::integral;
            { tc.reserve(tc.capacity()) };
            // clang-format on
        };
    }

    template<nf Normalization, utf_string String>
    void normalize(String & s)
    {
        auto const r = s | as_utf32;

        String temp;
        if constexpr (dtl::reserve_capacity_sized_range<String>) {
            if constexpr (Normalization == nf::d || Normalization == nf::kd)
                temp.reserve(s.size() / 2 * 3);
            else
                temp.reserve(s.size());
        }

        boost::text::normalize_append<Normalization>(r.begin(), r.end(), temp);

        if constexpr (dtl::reserve_capacity_sized_range<String>) {
            if (temp.size() <= s.capacity()) {
                s = temp;
                return;
            }
        }
        std::ranges::swap(s, temp);
    }

}}

#endif
