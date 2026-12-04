module;
#define STX_MODULE_BUILD

// Global module fragment
#include "lbyte/stx/fn.hpp"

export module lbyte.stx.fn;

import lbyte.stx.core;

export namespace lbyte::stx::fn
{
    using ::lbyte::stx::fn::caller_t;
    using ::lbyte::stx::fn::caller  ;

    using ::lbyte::stx::fn::self_t;
    using ::lbyte::stx::fn::self  ;
    using ::lbyte::stx::fn::bind  ;

    using ::lbyte::stx::fn::is_bind_v            ;
    using ::lbyte::stx::fn::bind_has_typed_self_v;
    using ::lbyte::stx::fn::bind_self_element_t  ;
}
