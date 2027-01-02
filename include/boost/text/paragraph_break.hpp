// Copyright (C) 2020 T. Zachary Laine
//
// Distributed under the Boost Software License, Version 1.0. (See
// accompanying file LICENSE_1_0.txt or copy at
// http://www.boost.org/LICENSE_1_0.txt)
#ifndef BOOST_TEXT_PARAGRAPH_BREAK_HPP
#define BOOST_TEXT_PARAGRAPH_BREAK_HPP

#include <boost/text/detail/breaks_impl.hpp>


namespace boost::text::detail {

    // The logic below is derived from Bidi_Class=Paragraph_Separator in
    // DerivedBidiClass.txt.
    inline bool paragraph_break(uint32_t cp)
    {
        return cp == 0xa ||                  // LF
               cp == 0xd ||                  // CR
               (0x1c <= cp && cp <= 0x1e) || // INFORMATION SEPARATORs
               cp == 0x85 ||                 // NEXT LINE (NEL)
               cp == 0x2029                  // PARAGRAPH SEPARATOR
            ;
    }

    template<typename CPIter, typename Sentinel>
    CPIter prev_paragraph_break_impl(CPIter first, CPIter it, Sentinel last)
    {
        // CRLF special case.
        if (it != first && it != last && *std::ranges::prev(it) == 0xd &&
            *it == 0xa) {
            --it;
        }
        auto prev_it =
            std::ranges::find_last_if(first, it, detail::paragraph_break)
                .begin();
        if (prev_it == it)
            return first;
        return ++prev_it;
    }

    template<typename CPIter, typename Sentinel>
    CPIter next_paragraph_break_impl(CPIter first, Sentinel last)
    {
        if (first == last)
            return first;
        first = std::ranges::find_if(
            std::ranges::next(first), last, detail::paragraph_break);
        if (first == last)
            return first;
        // Eat LF after CR.
        if (*first == 0xd && std::ranges::next(first) != last &&
            *std::ranges::next(first) == 0xa) {
            ++first;
        }
        return ++first;
    }

    template<typename CPIter, typename Sentinel>
    struct next_paragraph_callable
    {
        auto operator()(CPIter it, Sentinel last) const
            -> cp_iter_ret_t<CPIter, CPIter>
        {
            return detail::next_paragraph_break_impl(it, last);
        }
    };

    template<typename CPIter>
    struct prev_paragraph_callable
    {
        auto operator()(CPIter first, CPIter it, CPIter last) const
            -> cp_iter_ret_t<CPIter, CPIter>
        {
            return detail::prev_paragraph_break_impl(first, it, last);
        }
    };


    template<typename CPRange, typename CPIter>
    std::ranges::iterator_t<CPRange>
    prev_paragraph_break_cr_impl(CPRange && range, CPIter it)
    {
        return detail::prev_paragraph_break_impl(
            std::ranges::begin(range), it, std::ranges::end(range));
    }

    template<typename CPRange, typename CPIter>
    std::ranges::iterator_t<CPRange>
    next_paragraph_break_cr_impl(CPRange && range, CPIter it)
    {
        return detail::next_paragraph_break_impl(it, std::ranges::end(range));
    }

    template<typename CPIter, typename Sentinel>
    bool at_paragraph_break_impl(CPIter first, CPIter it, Sentinel last)
    {
        if (it == last)
            return true;
        return detail::prev_paragraph_break_impl(first, it, last) == it;
    }

    template<typename CPRange, typename CPIter>
    bool at_paragraph_break_cr_impl(CPRange && range, CPIter it)
    {
        if (it == std::ranges::end(range))
            return true;
        return detail::prev_paragraph_break_impl(
                   std::ranges::begin(range), it, std::ranges::end(range)) ==
               it;
    }

    template<typename CPIter, typename Sentinel>
    utf_view<format::utf32, CPIter>
    paragraph_impl(CPIter first, CPIter it, Sentinel last)
    {
        first = detail::prev_paragraph_break_impl(first, it, last);
        return utf_view<format::utf32, CPIter>{
            first, detail::next_paragraph_break_impl(first, last)};
    }

    template<typename CPRange, typename CPIter>
    utf_view<format::utf32, std::ranges::iterator_t<CPRange>>
    paragraph_cr_impl(CPRange && range, CPIter it)
    {
        auto first = detail::prev_paragraph_break_impl(
            std::ranges::begin(range), it, std::ranges::end(range));
        return utf_view<format::utf32, CPIter>{
            first,
            detail::next_paragraph_break_impl(first, std::ranges::end(range))};
    }

    template<code_point_iter I, std::sentinel_for<I> S>
    I prev_paragraph_break(I first, I it, S last)
    {
        return detail::prev_paragraph_break_impl(first, it, last);
    }

    template<code_point_iter I, std::sentinel_for<I> S>
    I next_paragraph_break(I first, S last)
    {
        return detail::next_paragraph_break_impl(first, last);
    }

    template<code_point_range R>
    std::ranges::borrowed_iterator_t<R>
    prev_paragraph_break(R && r, std::ranges::iterator_t<R> it)
    {
        return detail::prev_paragraph_break_cr_impl(r, it);
    }

    template<code_point_range R>
    std::ranges::borrowed_iterator_t<R>
    next_paragraph_break(R && r, std::ranges::iterator_t<R> it)
    {
        return detail::next_paragraph_break_cr_impl(r, it);
    }

    template<code_point_iter I, std::sentinel_for<I> S>
    bool at_paragraph_break(I first, I it, S last)
    {
        return detail::at_paragraph_break_impl(first, it, last);
    }

    template<code_point_range R>
    bool at_paragraph_break(R && r, std::ranges::iterator_t<R> it)
    {
        return detail::at_paragraph_break_cr_impl(r, it);
    }

    template<code_point_iter I, std::sentinel_for<I> S>
    utf_view<format::utf32, I> paragraph(I first, I it, S last)
    {
        return detail::paragraph_impl(first, it, last);
    }

    template<code_point_range R>
    auto paragraph(R && r, std::ranges::iterator_t<R> it)
    {
        if constexpr (std::ranges::borrowed_range<R>)
            return detail::paragraph_cr_impl(r, it);
        else
            return std::ranges::dangling{};
    }

    namespace dtl {
        struct paragraphs_impl : detail::pipeable<paragraphs_impl>
        {
            template<code_point_iter I, std::sentinel_for<I> S>
            auto operator()(I first, S last) const
            {
                return detail::breaks_impl<
                    detail::prev_paragraph_callable,
                    detail::next_paragraph_callable>(first, last);
            }

            template<code_point_range R>
            auto operator()(R && r) const
            {
                if constexpr (std::ranges::borrowed_range<R>) {
                    return detail::breaks_cr_impl<
                        detail::prev_paragraph_callable,
                        detail::next_paragraph_callable>(r);
                } else {
                    return std::ranges::dangling{};
                }
            }
        };
    }

    inline constexpr dtl::paragraphs_impl paragraphs;
}

#endif
