module;

#define STX_MODULE_BUILD
#include "lbyte/stx/ct/str.hpp"

export module lbyte.stx.ct.str;

import lbyte.stx.core;

export namespace lbyte::stx::ct
{
    using ::lbyte::stx::ct::fixed_string;
    using ::lbyte::stx::ct::fmt         ;
    using ::lbyte::stx::ct::endian      ;
    using ::lbyte::stx::ct::str_type    ;
    using ::lbyte::stx::ct::str         ;

    using ::lbyte::stx::ct::args            ;
    using ::lbyte::stx::ct::u8bytes         ;
    using ::lbyte::stx::ct::codepoint_literal;
    using ::lbyte::stx::ct::u8str           ;
    using ::lbyte::stx::ct::utf8            ;
    using ::lbyte::stx::ct::codepoint       ;
    using ::lbyte::stx::ct::istr_t          ;
    using ::lbyte::stx::ct::istr            ;
    using ::lbyte::stx::ct::vstr            ;
    using ::lbyte::stx::ct::vstr_of     ;
    using ::lbyte::stx::ct::byte_block  ;

    #if __has_include(<ctre.hpp>)
        using ::lbyte::stx::ct::re;
    #endif

    using ::lbyte::stx::ct::repeat_t;
    using ::lbyte::stx::ct::repeat  ;
}

export namespace lbyte::stx::literals
{
    using ::lbyte::stx::literals::operator""_istr    ;
    using ::lbyte::stx::literals::operator""_istr_be ;
    using ::lbyte::stx::literals::operator""_vstr    ;

    using ::lbyte::stx::literals::operator""_u8bytes ;
    using ::lbyte::stx::literals::operator""_u8str   ;
    using ::lbyte::stx::literals::operator""_utf8    ;
    using ::lbyte::stx::literals::operator""_codepoint;
}

export namespace lbyte::stx
{
    // arr_of overload for ct::str_type (the arr.hpp overloads come from lbyte.stx.arr)
    using ::lbyte::stx::arr_of;
}

