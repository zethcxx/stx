#pragma once

// lbyte.stx.seq — range facilities that standard C++23 does not provide yet
// (cycle is the canonical example: it is still coming to the standard), grouped
// under `namespace lbyte::stx::seq` so they never collide with std names when
// both using-directives are active.
//
//   range, irange   -> lbyte.stx.seq.range (their own, extensive header)
//   cycle, probe    -> here, plus anywhere the range partition needs it

#include "./seq/range.hpp"   // IWYU pragma: export
#include "./seq/cycle.hpp"   // IWYU pragma: export
#include "./seq/probe.hpp"   // IWYU pragma: export