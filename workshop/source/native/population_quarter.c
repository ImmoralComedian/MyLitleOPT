/* Own exact-build adapter. Game results remain in the game's existing fields. */
#include <stdint.h>
#include <emmintrin.h>
typedef unsigned char Byte;
#define U32(p,o) (*(const uint32_t *)((const Byte *)(p)+(o)))
#define I32(p,o) (*(const int32_t *)((const Byte *)(p)+(o)))
#define PTR(p,o) (*(Byte *const *)((const Byte *)(p)+(o)))
#define EXPORT __declspec(dllexport)
static Byte *image;

/* The native daily parallel-for owns each population ID once per pass. No
 * shared hash buckets, allocation, locks or result cache are introduced.
 * A second call on the same date always uses the original calculation. */
typedef struct {
    const Byte *pop, *world, *category;
    uint32_t id, day, species, colony, size, flags;
} Stamp;
static Stamp stamps[65536];

EXPORT unsigned configure(Byte *base) {
    if (image && image != base) return 0;
    image=base;
    return 1;
}

EXPORT unsigned reuse_population(const Byte *pop, uint64_t *stage, uint32_t day) {
    uint32_t id=U32(pop,0x10), index=id&0xffffff;
    if (index>=65536) return 0;
    Stamp *s=&stamps[index];
    Byte *world=PTR(image,0x3359b98);
    if (!world || world[0xa0]!=1 || image[0x339b42b] || I32(image,0x2a43214)>=0) {
        s->pop=0;
        return 0;
    }
    Byte *category=PTR(pop,0x1a0);
    uint32_t species=U32(pop,0x198), colony=U32(pop,0x1a8);
    uint32_t size=U32(pop,0x3d0), flags=*(const uint16_t *)(pop+0x188);
    unsigned reuse=s->pop==pop && s->world==world && s->id==id &&
        s->day+1==day && s->category==category && s->species==species &&
        s->colony==colony && s->size==size && s->flags==flags &&
        (uint32_t)(day+id)%90!=0;
    s->pop=pop; s->world=world; s->category=category;
    s->id=id; s->day=day; s->species=species; s->colony=colony;
    s->size=size; s->flags=flags;
    if (reuse) {
        const uint64_t *current=(const uint64_t *)(pop+0x840);
        for (unsigned i=0;i<6;i++) stage[i]=current[i];
    }
    return reuse;
}

static uint64_t modifier(const Byte *group, int index, int type) {
    int64_t value=*(const int64_t *)(PTR(group,0xa0)+(uintptr_t)index*16);
    if (U32(PTR(image,0x2a42d50),(intptr_t)type*0xb0+0xa8)&32) {
        if (value<0) value=0;
        if (value>100000) value=100000;
    }
    return (uint64_t)value;
}

/* SIMD compares four requested keys at once; the fifth shares the same scan.
 * First occurrence wins, duplicate requested keys still add independently.
 * Unsigned addition preserves the original fixed-point wrap semantics. */
EXPORT uint64_t *job_bonus(const Byte *job, uint64_t *out, const Byte *group) {
    const Byte *definition=PTR(job,0x18);
    int key1=I32(definition,0x8c), key3=I32(definition,0x90);
    int key4=I32(PTR(definition,0xb80),0xb40);
    __m128i keys=_mm_set_epi32(key3,27,key1,26);
    const int *types=(const int *)PTR(group,0x78);
    unsigned pending=31;
    uint64_t sum=0;
    for (int i=0;i<I32(group,0x84) && pending;i++) {
        int type=types[i];
        unsigned matched=(unsigned)_mm_movemask_ps(_mm_castsi128_ps(
            _mm_cmpeq_epi32(keys,_mm_set1_epi32(type))));
        matched=(matched | ((unsigned)(type==key4)<<4)) & pending;
        if (matched) {
            uint64_t value=modifier(group,i,type);
            if (matched&1) sum+=value;
            if (matched&2) sum+=value;
            if (matched&4) sum+=value;
            if (matched&8) sum+=value;
            if (matched&16) sum+=value;
            pending^=matched;
        }
    }
    *out=sum;
    return out;
}

int native_entry(void *module, unsigned reason, void *reserved) {
    (void)module; (void)reason; (void)reserved;
    return 1;
}
