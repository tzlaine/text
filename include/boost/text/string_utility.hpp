// Copyright (C) 2020 T. Zachary Laine
//
// Distributed under the Boost Software License, Version 1.0. (See
// accompanying file LICENSE_1_0.txt or copy at
// http://www.boost.org/LICENSE_1_0.txt)
#ifndef BOOST_TEXT_STRING_UTILITY_HPP
#define BOOST_TEXT_STRING_UTILITY_HPP

#include <boost/text/transcode_view.hpp>
#include <boost/text/detail/sentinel_tag.hpp>


namespace boost { namespace text {

    template<code_point_iter I, std::sentinel_for<I> S>
    std::string to_string(I first, S last)
    {
        auto const r = std::ranges::subrange(first, last) | as_utf8;
        return std::string(r.begin(), r.end());
    }

    template<code_point_range R>
    std::string to_string(R const & r)
    {
        return boost::text::to_string(
            std::ranges::begin(r), std::ranges::end(r));
    }

    template<code_point_iter I, std::sentinel_for<I> S>
    std::u8string to_u8string(I first, S last)
    {
        auto const r = std::ranges::subrange(first, last) | as_utf8;
        return std::u8string(r.begin(), r.end());
    }

    template<code_point_range R>
    std::u8string to_u8string(R const & r)
    {
        return boost::text::to_string(
            std::ranges::begin(r), std::ranges::end(r));
    }

}}

#endif
