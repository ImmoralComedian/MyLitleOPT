#include <stdint.h>
#include <xmmintrin.h>
#include <emmintrin.h>

#define INLINE static __attribute__((always_inline)) inline
#define EXPORT __declspec(dllexport)
typedef struct { int32_t value[2]; uint8_t flags, padding[3]; } Term;
typedef struct { Term preferred, minimum, maximum; } Layout;

/* The preceding signed32->float32 scale bounds the magnitude to <2^25.
   Integer extraction keeps the original floor/ceil path's FP status flags. */
INLINE int32_t integral_magnitude(__m128 number) {
    uint32_t bits = (uint32_t)_mm_cvtsi128_si32(_mm_castps_si128(number));
    uint32_t exponent = (bits >> 23) & 255;
    if (exponent < 127) return 0;
    uint32_t value = (bits & 0x7fffff) | 0x800000;
    value = exponent <= 150 ? value >> (150-exponent) : value << (exponent-150);
    return bits >> 31 ? -(int32_t)value : (int32_t)value;
}

INLINE int32_t percentage(int32_t value, int32_t parent) {
    int32_t product = (int32_t)((uint32_t)value * (uint32_t)parent);
    __m128 scaled = _mm_cvtsi32_ss(_mm_setzero_ps(), product);
    scaled = _mm_mul_ss(scaled, _mm_set_ss(0.01f));
    scaled = product < 0 ? _mm_sub_ss(scaled, _mm_set_ss(0.5f))
                         : _mm_add_ss(scaled, _mm_set_ss(0.5f));
    return integral_magnitude(scaled);
}

INLINE int32_t resolve(const Term *term, int32_t parent, unsigned axis) {
    int32_t value = term->value[axis];
    return term->flags & (1u << axis) ? percentage(value, parent) : value;
}

INLINE int32_t dimension(const Layout *layout, int32_t parent, unsigned axis) {
    int32_t value = resolve(&layout->preferred, parent, axis);
    if (!(layout->minimum.flags & (16u << axis))) {
        int32_t lower = resolve(&layout->minimum, parent, axis);
        if (lower > value) value = lower;
    }
    if (!(layout->maximum.flags & (16u << axis))) {
        int32_t upper = resolve(&layout->maximum, parent, axis);
        if (upper < value) value = upper;
    }
    return value;
}

INLINE int32_t anchor(const Term *term, int32_t parent, int32_t size, unsigned axis) {
    int32_t value = resolve(term, parent, axis);
    if (value < 0) value = (int32_t)((uint32_t)value - (uint32_t)size + (uint32_t)parent);
    if (term->flags & (4u << axis)) value = (int32_t)((uint32_t)value - (uint32_t)size);
    return value;
}

INLINE int32_t position(const Layout *layout, int32_t parent, int32_t size, unsigned axis) {
    int32_t value = anchor(&layout->preferred, parent, size, axis);
    if (!(layout->minimum.flags & (16u << axis))) {
        int32_t lower = anchor(&layout->minimum, parent, size, axis);
        if (lower > value) value = lower;
    }
    if (!(layout->maximum.flags & (16u << axis))) {
        int32_t upper = anchor(&layout->maximum, parent, size, axis);
        if (upper < value) value = upper;
    }
    return value;
}

int native_entry(void *module, unsigned int reason, void *reserved) {
    (void)module; (void)reason; (void)reserved; return 1;
}
EXPORT int32_t width(const Layout *layout, int32_t parent) { return dimension(layout, parent, 0); }
EXPORT int32_t height(const Layout *layout, int32_t parent) { return dimension(layout, parent, 1); }
EXPORT int32_t xpos(const Layout *layout, int32_t parent, int32_t size) { return position(layout, parent, size, 0); }
EXPORT int32_t ypos(const Layout *layout, int32_t parent, int32_t size) { return position(layout, parent, size, 1); }
