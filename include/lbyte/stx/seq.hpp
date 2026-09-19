#pragma once

// lbyte.stx.seq — range facilities that standard C++23 does not provide yet
// (cycle is the canonical example: it is still coming to the standard), grouped
// under `namespace lbyte::stx::seq` so they never collide with std names when
// both using-directives are active.
//
//   range, irange   -> lbyte.stx.seq.range (their own, extensive header)
//   cycle, probe, collapse, scan, through -> here

#include "./seq/range.hpp"    // IWYU pragma: export
#include "./seq/cycle.hpp"    // IWYU pragma: export
#include "./seq/probe.hpp"    // IWYU pragma: export
#include "./seq/collapse.hpp" // IWYU pragma: export
#include "./seq/scan.hpp"     // IWYU pragma: export
#include "./seq/through.hpp"  // IWYU pragma: export

