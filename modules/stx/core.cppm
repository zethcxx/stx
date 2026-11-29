module;

#define STX_MODULE_BUILD

#include "lbyte/stx/core.hpp"
#include <functional>

#if __has_include(<format>)
    #include <format>
#endif

export module lbyte.stx.core;

export namespace lbyte::stx
{
    using ::lbyte::stx::u8               ;
    using ::lbyte::stx::u16              ;
    using ::lbyte::stx::u32              ;
    using ::lbyte::stx::u64              ;

    using ::lbyte::stx::i8               ;
    using ::lbyte::stx::i16              ;
    using ::lbyte::stx::i32              ;
    using ::lbyte::stx::i64              ;

    using ::lbyte::stx::uchar            ;
    using ::lbyte::stx::ushort           ;
    using ::lbyte::stx::uint             ;
    using ::lbyte::stx::ulong            ;
    using ::lbyte::stx::ulonglong        ;

    using ::lbyte::stx::f32              ;
    using ::lbyte::stx::f64              ;

    using ::lbyte::stx::isize            ;
    using ::lbyte::stx::usize            ;

    using ::lbyte::stx::uptr             ;
    using ::lbyte::stx::iptr             ;

    using ::lbyte::stx::version_info     ;
    using ::lbyte::stx::version          ;
    using ::lbyte::stx::newtype          ;
    using ::lbyte::stx::offset_s         ;
    using ::lbyte::stx::is_offset_tag    ;
    using ::lbyte::stx::off_s            ;
    using ::lbyte::stx::rva_s            ;
    using ::lbyte::stx::va_s             ;

    using ::lbyte::stx::address_like     ;
    using ::lbyte::stx::binary_readable  ;
    using ::lbyte::stx::byte_swappable   ;
    using ::lbyte::stx::byte_offset      ;

    using ::lbyte::stx::normalize_addr   ;

    using ::lbyte::stx::rcast            ;
    using ::lbyte::stx::scast            ;
    using ::lbyte::stx::bcast            ;
    using ::lbyte::stx::ccast            ;
    using ::lbyte::stx::dcast            ;

    using ::lbyte::stx::contiguous_buffer;
    using ::lbyte::stx::writable_buffer  ;
    using ::lbyte::stx::bounded_array    ;
    using ::lbyte::stx::bounded_array_t  ;
    using ::lbyte::stx::array_of         ;
    using ::lbyte::stx::buffer_type      ;

    using ::lbyte::stx::defer            ;
    using ::lbyte::stx::null_t           ;
    using ::lbyte::stx::null             ;
}

export namespace lbyte::stx::literals
{
    using ::lbyte::stx::literals::operator""_f32   ;
    using ::lbyte::stx::literals::operator""_f64   ;

    using ::lbyte::stx::literals::operator""_u8    ;
    using ::lbyte::stx::literals::operator""_u16   ;
    using ::lbyte::stx::literals::operator""_u32   ;
    using ::lbyte::stx::literals::operator""_u64   ;

    using ::lbyte::stx::literals::operator""_i8    ;
    using ::lbyte::stx::literals::operator""_i16   ;
    using ::lbyte::stx::literals::operator""_i32   ;
    using ::lbyte::stx::literals::operator""_i64   ;

    using ::lbyte::stx::literals::operator""_uz    ;
    using ::lbyte::stx::literals::operator""_iz    ;
    using ::lbyte::stx::literals::operator""_uptr  ;
    using ::lbyte::stx::literals::operator""_iptr  ;
    using ::lbyte::stx::literals::operator""_usize ;
    using ::lbyte::stx::literals::operator""_isize ;

    using ::lbyte::stx::literals::operator""_off_s ;
    using ::lbyte::stx::literals::operator""_rva_s ;
    using ::lbyte::stx::literals::operator""_va_s  ;

    using ::lbyte::stx::literals::operator""_kib   ;
    using ::lbyte::stx::literals::operator""_mib   ;
    using ::lbyte::stx::literals::operator""_gib   ;
    using ::lbyte::stx::literals::operator""_tib   ;
    using ::lbyte::stx::literals::operator""_pib   ;

    using ::lbyte::stx::literals::operator""_kb    ;
    using ::lbyte::stx::literals::operator""_mb    ;
    using ::lbyte::stx::literals::operator""_gb    ;
    using ::lbyte::stx::literals::operator""_tb    ;
    using ::lbyte::stx::literals::operator""_pb    ;
}

// --- std::hash + std::formatter ---------------------------------------------------

#include "lbyte/stx/detail/null_support.hpp"

