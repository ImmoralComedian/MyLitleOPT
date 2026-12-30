/* MyLitleOPT 172.0 · Windows x64 only, game digest and byte guards in the adapter.
   Algorithmic references: Yidhar / stellaris-perf (MIT), see source/CREDITS172.md.
   Lifetimes: initialized before resume, never detached mid-game. No game state
   is retained between calls. Bench counters compile out of the shipped DLL. */
#include <emmintrin.h>
#include <stdint.h>
typedef unsigned char B;
typedef uint32_t U;
#define EXPORT __declspec(dllexport)
#define FIELD(t,p,o) (*(t *)((B *)(p)+(o)))
#define PTR(p,o) FIELD(B*,p,o)
#define WORD(p,o) FIELD(U,p,o)
#define LEN(p,o) FIELD(int32_t,p,o)
static B *image;
static void *saved;
int native_entry(void *module,U reason,void *reserved){return 1;}
EXPORT U bind172(B *base,void *original){
    if (!base || !original || saved) return 0;
    saved=original; image=base; return 1;
}
#if defined(BENCH172)
static uint64_t counts172[8];
#define COUNT(i) __atomic_fetch_add(counts172+(i),1,__ATOMIC_RELAXED)
EXPORT uint64_t count172(U i){return i<8 ? counts172[i] : 0;}
#else
#define COUNT(i) ((void)0)
#endif

/* Static CHasFlagTrigger. A hint is never an answer: identical ids in
   different lists, moved entries and reloads all require an exact comparison.
   Unknown/dynamic flag expressions always execute the original evaluator. */
typedef B (*Eval)(B *,B *);
typedef B *(*Flags)(B *,B *);
/* Hints never authorize a hit. They contain only a candidate index.
   A list address contributes low-entropy lane selection, never stored. */
static _Alignas(64) U position[16][2048];
static inline B find172(const uint16_t *ids,U n,uint16_t key){
    if(n<8){
        if(ids[0]==key)return 1;
        if(n<=3)return (n>1 && ids[1]==key) || (n==3 && ids[2]==key);
        for(U j=1;j<n;j++)if(ids[j]==key)return 1;
        return 0;
    }
    U i=0,*hint=0;
    if(n>=24){
        uint64_t x=(uint64_t)ids>>5;
        hint=position[(x^(x>>10)^(x>>17))&15]+(key&2047u);
        U at=__atomic_load_n(hint,__ATOMIC_RELAXED);
        if(at<n && ids[at]==key){COUNT(1);return 1;}
    }
    const __m128i needle=_mm_set1_epi16((short)key);
    for(;i+32<=n;i+=32){
        __m128i a=_mm_cmpeq_epi16(_mm_loadu_si128((const __m128i *)(ids+i)),needle);
        __m128i b=_mm_cmpeq_epi16(_mm_loadu_si128((const __m128i *)(ids+i+8)),needle);
        __m128i c=_mm_cmpeq_epi16(_mm_loadu_si128((const __m128i *)(ids+i+16)),needle);
        __m128i d=_mm_cmpeq_epi16(_mm_loadu_si128((const __m128i *)(ids+i+24)),needle);
        if(!_mm_movemask_epi8(_mm_or_si128(_mm_or_si128(a,b),_mm_or_si128(c,d))))continue;
        U bits=_mm_movemask_epi8(a);
        if(!bits){i+=8;bits=_mm_movemask_epi8(b);}
        if(!bits){i+=8;bits=_mm_movemask_epi8(c);}
        if(!bits){i+=8;bits=_mm_movemask_epi8(d);}
        i+=(U)__builtin_ctz(bits)>>1;
        goto yes;
    }
    for(;i+8<=n;i+=8){
        __m128i v=_mm_loadu_si128((const __m128i *)(ids+i));
        U bits=_mm_movemask_epi8(_mm_cmpeq_epi16(v,needle));
        if(bits){i+=(U)__builtin_ctz(bits)>>1;goto yes;}
    }
    for(;i<n;i++)if(ids[i]==key)goto yes;
    return 0;
yes:
    if(hint)__atomic_store_n(hint,i,__ATOMIC_RELAXED);
    return 1;
}
EXPORT B invoke172(B *trigger,B *scope){
    if(FIELD(uint64_t,trigger,0x248)){
        COUNT(0);return ((Eval)saved)(trigger,scope);
    }
    uint16_t key=FIELD(uint16_t,trigger,0x220);
    Flags get=FIELD(Flags,PTR(trigger,0),0xf8);
    B *list=get(trigger,scope);
    /* Like the stock function the accessor is called exactly once.
       It returns a valid list reference including for an empty scope. */
    int32_t n=LEN(list,0x1c);
    return n>0 && find172(FIELD(uint16_t*,list,0x10),(U)n,key);
}
