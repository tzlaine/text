// Copyright (C) 2022 T. Zachary Laine
//
// Distributed under the Boost Software License, Version 1.0. (See
// accompanying file LICENSE_1_0.txt or copy at
// http://www.boost.org/LICENSE_1_0.txt)
#ifndef BOOST_TEXT_DETAIL_BREAKS_IMPL_HPP
#define BOOST_TEXT_DETAIL_BREAKS_IMPL_HPP

#include <boost/text/break_view.hpp>
#include <boost/text/detail/algorithm.hpp>


namespace boost { namespace text { namespace detail {

    template<
        template<class>
        class PrevFunc,
        template<class, class>
        class NextFunc,
        typename CPIter,
        typename Sentinel>
    break_view<CPIter, Sentinel, PrevFunc<CPIter>, NextFunc<CPIter, Sentinel>>
    breaks_impl(CPIter first, Sentinel last)
    {
        return {first, last, {}, {}};
    }

    template<
        template<class>
        class PrevFunc,
        template<class, class>
        class NextFunc,
        typename CPRange>
    break_view<
        std::ranges::iterator_t<CPRange>,
        std::ranges::sentinel_t<CPRange>,
        PrevFunc<std::ranges::iterator_t<CPRange>>,
        NextFunc<
            std::ranges::iterator_t<CPRange>,
            std::ranges::sentinel_t<CPRange>>>
    breaks_cr_impl(CPRange && range)
    {
        return {std::ranges::begin(range), std::ranges::end(range), {}, {}};
    }

}}}

#endif
