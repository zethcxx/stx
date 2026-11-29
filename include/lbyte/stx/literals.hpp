#pragma once

// Umbrella header only. Literal suffixes live with the type that owns them:
//   core.hpp    -> numeric, strong-type and size literals
//   mem.hpp     -> pointer literals
//   endian.hpp  -> endian literals
//   ct/str.hpp  -> _istr, _vstr and UTF-8 code point literals
//
// With modules, importing lbyte.stx.core exposes only core literals in
// lbyte::stx::literals; lbyte.stx.mem/endian/ct.str add theirs to the same
// namespace. Importing lbyte.stx.literals brings all of them at once.

#include "core.hpp"
#include "mem.hpp"
#include "endian.hpp"
#include "ct.hpp"
