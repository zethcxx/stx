module;
#define STX_MODULE_BUILD

#include "lbyte/stx/own.hpp"

export module lbyte.stx.own;

import lbyte.stx.core;
import lbyte.stx.fn;

export namespace lbyte::stx::own
{
    using ::lbyte::stx::own::fn_deleter ;
    using ::lbyte::stx::own::owned      ;
    using ::lbyte::stx::own::adopt      ;
    using ::lbyte::stx::own::make       ;
    using ::lbyte::stx::own::adopt_with ;
    using ::lbyte::stx::own::as_mut     ;
}

export namespace lbyte::stx::own::flags
{
    using ::lbyte::stx::own::flags::check_null;
    using ::lbyte::stx::own::flags::no_check  ;
}
