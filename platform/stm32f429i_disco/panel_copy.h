/* Column of a row-major picture to a contiguous run: the landscape transpose of display_ltdc.c. C and C++. */
#pragma once
#include <stdint.h>

#if defined(__GNUC__)
typedef uint32_t __attribute__((may_alias)) pge_copy_word;
#else
typedef uint32_t pge_copy_word;
#endif

/* dst[k] = src[k * stride] for k < n. Aligned stores only; a pair is little-endian, first pixel in the low half. */
static inline void pge_copy_column(uint16_t* dst, const uint16_t* src, uint32_t stride, uint32_t n) {
  if (n && ((uintptr_t)dst & 2u)) {
    *dst++ = *src;
    src += stride;
    n--;
  }
  pge_copy_word* d = (pge_copy_word*)dst;
  for (; n >= 2u; n -= 2u, src += 2u * stride) *d++ = (uint32_t)src[0] | ((uint32_t)src[stride] << 16);
  if (n) *(uint16_t*)d = *src;
}
