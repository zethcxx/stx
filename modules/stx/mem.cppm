module;

#define STX_MODULE_BUILD

#include "lbyte/stx/mem.hpp"
#include <functional>

#if __has_include(<format>)
    #include <format>
#endif

export module lbyte.stx.mem;

import lbyte.stx.core;
import lbyte.stx.fn;

export namespace lbyte::stx
{
    using ::lbyte::stx::ptr;
    using ::lbyte::stx::xref;
}

export namespace lbyte::stx::mem
{
    using ::lbyte::stx::mem::read       ;
    using ::lbyte::stx::mem::read_raw   ;
    using ::lbyte::stx::mem::read_le    ;
    using ::lbyte::stx::mem::read_be    ;

    using ::lbyte::stx::mem::write      ;
    using ::lbyte::stx::mem::write_raw  ;
    using ::lbyte::stx::mem::write_le   ;
    using ::lbyte::stx::mem::write_be   ;

    using ::lbyte::stx::mem::diff       ;

    using ::lbyte::stx::mem::align_up   ;
    using ::lbyte::stx::mem::align_down ;
    using ::lbyte::stx::mem::gap_align_v;
    using ::lbyte::stx::mem::gap_v      ;
}

export namespace lbyte::stx::literals
{
    using ::lbyte::stx::literals::operator""_ptr   ;
    using ::lbyte::stx::literals::operator""_ptr8  ;
    using ::lbyte::stx::literals::operator""_ptr16 ;
    using ::lbyte::stx::literals::operator""_ptr32 ;
    using ::lbyte::stx::literals::operator""_ptr64 ;
    using ::lbyte::stx::literals::operator""_ptrv  ;
}

// --- std::hash + std::formatter ---------------------------------------------------

#include "lbyte/stx/detail/ptr_support.hpp"
#include "lbyte/stx/detail/xref_support.hpp"

