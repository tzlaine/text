// Copyright (C) 2020 T. Zachary Laine
//
// Distributed under the Boost Software License, Version 1.0. (See
// accompanying file LICENSE_1_0.txt or copy at
// http://www.boost.org/LICENSE_1_0.txt)
#ifndef BOOST_TEXT_CONFIG_HPP
#define BOOST_TEXT_CONFIG_HPP

#include <boost/config.hpp>

// Included for definition of __cpp_lib_concepts.
#include <iterator>

#include <coroutine>


/** When you insert into a rope, the incoming sequence may be inserted as a
    new segment, or if it falls within an existing string-segment, it may be
    inserted into the string object used to represent that segment.  This only
    happens if the incoming sequence will fit within the existing segment's
    capacity, or if the segment is smaller than a certain limit.
    BOOST_TEXT_STRING_INSERT_MAX is that limit. */
#ifndef BOOST_TEXT_STRING_INSERT_MAX
#    define BOOST_TEXT_STRING_INSERT_MAX 4096
#endif

// GCC 12 claims to support 201907L <= __cpp_deduction_guides, but does not.
#if defined(__cpp_deduction_guides) && 201907L <= __cpp_deduction_guides &&    \
    (!defined(__GNUC__) || 13 <= __GNUC__)
#define BOOST_TEXT_USE_ALIAS_CTAD 1
#else
#define BOOST_TEXT_USE_ALIAS_CTAD 0
#endif

#ifndef BOOST_TEXT_DOXYGEN

// Implements separate compilation features as described in
// http://www.boost.org/more/separate_compilation.html

//  normalize macros

#if !defined(BOOST_TEXT_DYN_LINK) && !defined(BOOST_TEXT_STATIC_LINK) &&       \
    !defined(BOOST_ALL_DYN_LINK) && !defined(BOOST_ALL_STATIC_LINK)
#    define BOOST_TEXT_STATIC_LINK
#endif

#if defined(BOOST_ALL_DYN_LINK) && !defined(BOOST_TEXT_DYN_LINK)
#    define BOOST_TEXT_DYN_LINK
#elif defined(BOOST_ALL_STATIC_LINK) && !defined(BOOST_TEXT_STATIC_LINK)
#    define BOOST_TEXT_STATIC_LINK
#endif

#if defined(BOOST_TEXT_DYN_LINK) && defined(BOOST_TEXT_STATIC_LINK)
#    error Must not define both BOOST_TEXT_DYN_LINK and BOOST_TEXT_STATIC_LINK
#endif

//  enable dynamic or static linking as requested

#if defined(BOOST_ALL_DYN_LINK) || defined(BOOST_TEXT_DYN_LINK)
#    if defined(BOOST_TEXT_SOURCE)
#        define BOOST_TEXT_DECL BOOST_SYMBOL_EXPORT
#    else
#        define BOOST_TEXT_DECL BOOST_SYMBOL_IMPORT
#    endif
#else
#    define BOOST_TEXT_DECL
#endif

#endif // doxygen

#endif
