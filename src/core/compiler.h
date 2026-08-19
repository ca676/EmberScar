// SPDX-License-Identifier: MIT
// Copyright (c) 2026 CHENG-AN PENG & I-FANG PENG
//
// Compiler-specific attribute macros, isolated so that the rest of the
// code base never has to spell out __attribute__ directly.

#pragma once

#ifdef __GNUC__
#define NOINLINE __attribute__((noinline))
#define FORCEINLINE __attribute__((always_inline)) inline
#define COLD __attribute__((cold))
#else
#define NOINLINE
#define FORCEINLINE inline
#define COLD
#endif
