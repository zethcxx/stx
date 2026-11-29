export module lbyte.stx.literals;

// Literal suffixes are exported by the module that owns the underlying type.
// This module is the umbrella: importing it brings every group at once.
export import lbyte.stx.core  ;
export import lbyte.stx.mem   ;
export import lbyte.stx.endian;
export import lbyte.stx.ct    ;
