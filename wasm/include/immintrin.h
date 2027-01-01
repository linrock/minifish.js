// The few SSE2 intrinsics that minifish's simd.h uses, as WebAssembly SIMD.
#pragma once
#include <wasm_simd128.h>

typedef v128_t __m128i;

#define _mm_add_epi16(a, b)   wasm_i16x8_add(a, b)
#define _mm_sub_epi16(a, b)   wasm_i16x8_sub(a, b)
#define _mm_min_epi16(a, b)   wasm_i16x8_min(a, b)
#define _mm_max_epi16(a, b)   wasm_i16x8_max(a, b)
#define _mm_mullo_epi16(a, b) wasm_i16x8_mul(a, b)
#define _mm_madd_epi16(a, b)  wasm_i32x4_dot_i16x8(a, b)
#define _mm_add_epi32(a, b)   wasm_i32x4_add(a, b)
#define _mm_setzero_si128()   wasm_i16x8_const_splat(0)
#define _mm_set1_epi16(x)     wasm_i16x8_splat(x)
