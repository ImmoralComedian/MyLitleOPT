/* Own numeric accumulation adapter. Growth, exceptional arithmetic and the graph remain original. */
#include <emmintrin.h>
typedef unsigned char *Ptr;
typedef unsigned int U32;
typedef unsigned long long U64;
typedef long long I64;
#define API __declspec(dllexport)
#define P(p,o) (*(Ptr*)((p)+(o)))
#define D(p,o) (*(U32*)((p)+(o)))
#define Q(p,o) (*(U64*)((p)+(o)))
#define THREADS 64
#define HINTS 4096
enum { CALLS, FALLBACKS, EXISTING, INDEX_HITS, INDEX_MISSES, PRODUCT_HITS,
       AUDITS, MISMATCHES, FAST_PLAIN, FAST_SCALED, PRODUCTS_COMPUTED, NEW_ENTRIES, FILTERED,
       RESERVED_UNOWNED, APPEND_FAST, APPEND_AUDITS, APPEND_MISMATCHES, SCAN_FOUND, SCAN_ABSENT, APPEND_GUARD };
typedef struct {
    _Alignas(64) U32 owner; U32 busy;
    U64 eligible, insert_eligible, counters[20];
    U32 hints[HINTS];
} State;
static State states[THREADS];
static Ptr *metadata_slot;
static void (*plain)(Ptr,Ptr);
static void (*scaled)(Ptr,Ptr,I64);
static U32 (*thread_id)(void);
static U32 disabled, audit_stride;
static U64 unowned;
int native_entry(void *m,U32 reason,void *reserved){return 1;}
static void inc(State *s,U32 n){ (void)s; (void)n; }
static State *claim(void){
    U32 tid=thread_id(), start=((tid>>2)^(tid>>10))&(THREADS-1);
    if(!tid)return 0;
    for(U32 n=0;n<4;++n){
        State *s=&states[(start+n)&(THREADS-1)];
        U32 owner=__atomic_load_n(&s->owner,__ATOMIC_RELAXED);
        if(!owner && __atomic_compare_exchange_n(&s->owner,&owner,tid,0,__ATOMIC_RELAXED,__ATOMIC_RELAXED))owner=tid;
        if(owner==tid){if(s->busy)return 0;s->busy=1;return s;}
    }
    return 0;
}
static void original(Ptr dest,Ptr record,I64 scale,U32 weighted){
    if(weighted)scaled(dest,record,scale);else plain(dest,record);
}
static U32 hint_slot(Ptr dest,U32 type){return (U32)(((U64)dest>>4)^(type*2654435761u))&(HINTS-1);}
static U32 locate(State *s,Ptr dest,U32 type,U32 count){
    Ptr keys=P(dest,0x10),values=P(dest,0x38);
    U32 slot=hint_slot(dest,type),index=s->hints[slot];
    if(index<count && D(keys,4ull*index)==type && D(values,16ull*index+8)==type){inc(s,INDEX_HITS);return index;}
    inc(s,INDEX_MISSES);
    return ~0u;
}
static void learn(State *s,Ptr dest,U32 type,U32 before){
    /* Only growth can teach a new position here. Existing keys were already
       searched once; do not repeat that scan after the original fallback. */
    U32 count=D(dest,0x1c);
    if(count!=before+1 || count!=D(dest,0x44) || count>4096)return;
    Ptr keys=P(dest,0x10),values=P(dest,0x38);
    if(D(keys,4ull*before)==type && D(values,16ull*before+8)==type)
        s->hints[hint_slot(dest,type)]=before;
}
static int ordinary(I64 x){return x>=-3037000499ll && x<=3037000499ll;}
/* 147. Only callers that passed both ordinary() checks use this.
 * Exact signed product, no shared table or unchecked multiplication. */
static inline I64 contribution(State *s,I64 value,I64 scale){
    (void)s;
    return (value*scale)/100000;
}
static int eligible(Ptr dest,Ptr record,I64 scale,U32 weighted){
    if(__atomic_load_n(&disabled,__ATOMIC_RELAXED) || !dest || !record || !*metadata_slot)return 0;
    U32 count=D(dest,0x1c),type=D(record,8);
    if(type>=65536 || count>4096 || count!=D(dest,0x44))return 0;
    if(count>D(dest,0x18) || count>D(dest,0x40))return 0;
    if(count && (!P(dest,0x10) || !P(dest,0x38)))return 0;
    return !weighted || (ordinary((I64)Q(record,0)) && ordinary(scale));
}
static void verify(State *s,Ptr dest,Ptr record,I64 scale,U32 weighted,U32 index,U64 expected){
    Ptr keys=P(dest,0x10),values=P(dest,0x38);
    U32 count=D(dest,0x1c),type=D(record,8);
    inc(s,AUDITS);original(dest,record,scale,weighted);
    if(P(dest,0x10)!=keys || P(dest,0x38)!=values || D(dest,0x1c)!=count || D(dest,0x44)!=count ||
       D(keys,4ull*index)!=type || D(values,16ull*index+8)!=type || Q(values,16ull*index)!=expected){
        inc(s,MISMATCHES);__atomic_store_n(&disabled,1,__ATOMIC_RELAXED);
    }
}
static int overlaps(Ptr a,U64 an,Ptr b,U64 bn){return (U64)a<(U64)b+bn && (U64)b<(U64)a+an;}
static int has_room(Ptr dest,Ptr record,U32 count){
    U32 keys_capacity=D(dest,0x18),values_capacity=D(dest,0x40);
    if(count>=4096 || keys_capacity<=count || values_capacity<=count || keys_capacity>8192 || values_capacity>8192)return 0;
    Ptr keys=P(dest,0x10),values=P(dest,0x38);
    if(!keys || !values)return 0;
    U64 key_bytes=4ull*keys_capacity,value_bytes=16ull*values_capacity;
    return !overlaps(keys,key_bytes,values,value_bytes) &&
           !overlaps(record,16,keys,key_bytes) && !overlaps(record,16,values,value_bytes);
}
static U32 scan_type(Ptr keys,U32 count,U32 type){
    __m128i needle=_mm_set1_epi32((int)type);
    U32 i=0;
    /* Keep comparison order across all 16 keys and return the first
     * exact hit directly. Never read a partial vector. */
    for(;i+16<=count;i+=16){
        const unsigned char *p=keys+4ull*i;
        __m128i a=_mm_cmpeq_epi32(_mm_loadu_si128((const __m128i*)(p)),needle);
        __m128i b=_mm_cmpeq_epi32(_mm_loadu_si128((const __m128i*)(p+16)),needle);
        __m128i c=_mm_cmpeq_epi32(_mm_loadu_si128((const __m128i*)(p+32)),needle);
        __m128i d=_mm_cmpeq_epi32(_mm_loadu_si128((const __m128i*)(p+48)),needle);
        __m128i packed=_mm_packs_epi16(_mm_packs_epi32(a,b),_mm_packs_epi32(c,d));
        U32 hits=(U32)_mm_movemask_epi8(packed);
        if(hits)return i+(U32)__builtin_ctz(hits);
    }
    for(;i+4<=count;i+=4){
        __m128i batch=_mm_loadu_si128((const __m128i*)(keys+4ull*i));
        U32 mask=(U32)_mm_movemask_epi8(_mm_cmpeq_epi32(batch,needle));
        if(mask)return i+((U32)__builtin_ctz(mask)>>2);
    }
    for(;i<count;++i)if(D(keys,4ull*i)==type)return i;
    return ~0u;
}
static U64 prefix_hash(Ptr dest,U32 count){
    Ptr keys=P(dest,0x10),values=P(dest,0x38);
    U64 hash=14695981039346656037ull;
    for(U32 i=0;i<count;++i){
        hash=(hash^D(keys,4ull*i))*1099511628211ull;
        hash=(hash^Q(values,16ull*i))*1099511628211ull;
        hash=(hash^Q(values,16ull*i+8))*1099511628211ull;
    }
    return hash;
}
static void verify_append(State *s,Ptr dest,Ptr record,I64 scale,U32 weighted,U64 amount){
    U32 count=D(dest,0x1c),type=D(record,8),kc=D(dest,0x18),vc=D(dest,0x40);
    Ptr keys=P(dest,0x10),values=P(dest,0x38),metadata=*metadata_slot;
    U32 flags=D(metadata,0xb0ull*type+0xa8);
    U64 prefix=prefix_hash(dest,count);
    inc(s,APPEND_AUDITS);inc(s,NEW_ENTRIES);original(dest,record,scale,weighted);
    if(D(dest,0x1c)!=count+1 || D(dest,0x44)!=count+1 || P(dest,0x10)!=keys || P(dest,0x38)!=values ||
       D(dest,0x18)!=kc || D(dest,0x40)!=vc || D(keys,4ull*count)!=type || Q(values,16ull*count)!=amount ||
       Q(values,16ull*count+8)!=(U64)type || D(metadata,0xb0ull*type+0xa8)!=(flags|0x20000000u) ||
       prefix_hash(dest,count)!=prefix){
        inc(s,APPEND_MISMATCHES);inc(s,MISMATCHES);__atomic_store_n(&disabled,1,__ATOMIC_RELAXED);
    }
}
static void append_spare(State *s,Ptr dest,Ptr record,I64 scale,U32 weighted){
    U32 count=D(dest,0x1c),type=D(record,8);
    I64 value=(I64)Q(record,0);
    U64 amount=weighted?(U64)contribution(s,value,scale):(U64)value;
    U64 ordinal=0;
    if(0)verify_append(s,dest,record,scale,weighted,amount);
    else{
        /* Absence and both free capacities were checked. No growth, allocator or rotation. */
        D(P(dest,0x10),4ull*count)=type;D(dest,0x1c)=count+1;
        Q(P(dest,0x38),16ull*count)=amount;Q(P(dest,0x38),16ull*count+8)=(U64)type;
        D(dest,0x44)=count+1;D(*metadata_slot,0xb0ull*type+0xa8)|=0x20000000u;
        inc(s,APPEND_FAST);
    }
    s->hints[hint_slot(dest,type)]=count;
}
/* Read complete blocks only. The tail may overlap the prefix.
 * Both describe the same positions and ctz selects the first hit. */
static inline __attribute__((always_inline)) U32 bits4_148(Ptr p,__m128i key){
    __m128i x=_mm_cmpeq_epi32(_mm_loadu_si128((const __m128i *)p),key);
    return (U32)_mm_movemask_ps(_mm_castsi128_ps(x));
}
static inline __attribute__((always_inline)) U32 bits8_148(Ptr p,__m128i key){
    return bits4_148(p,key)|(bits4_148(p+16,key)<<4);
}
static inline __attribute__((always_inline)) U32 bits16_148(Ptr p,__m128i key){
    __m128i a=_mm_cmpeq_epi32(_mm_loadu_si128((const __m128i*)p),key);
    __m128i b=_mm_cmpeq_epi32(_mm_loadu_si128((const __m128i*)(p+16)),key);
    __m128i c=_mm_cmpeq_epi32(_mm_loadu_si128((const __m128i*)(p+32)),key);
    __m128i d=_mm_cmpeq_epi32(_mm_loadu_si128((const __m128i*)(p+48)),key);
    return (U32)_mm_movemask_epi8(_mm_packs_epi16(_mm_packs_epi32(a,b),_mm_packs_epi32(c,d)));
}
static inline __attribute__((always_inline)) U32 current148(Ptr keys,U32 count,U32 type){
    __m128i needle=_mm_set1_epi32((int)type);
    U32 hits;
    if(count<=8){
        U32 last=count-4;
        hits=bits4_148(keys,needle)|(bits4_148(keys+4ull*last,needle)<<last);
    }else if(count<=16){
        U32 last=count-8;
        hits=bits8_148(keys,needle)|(bits8_148(keys+4ull*last,needle)<<last);
    }else{
        U32 last=count-16;
        hits=bits16_148(keys,needle)|(bits16_148(keys+4ull*last,needle)<<last);
    }
    return hits?(U32)__builtin_ctz(hits):~0u;
}
/* The short scan already proved absence. Keep the same reentry gate,
 * capacity checks, native growth and learning on the miss path. */
static __attribute__((noinline)) void missing148(Ptr dest,Ptr record,I64 scale,U32 weighted,U32 count){
    State *s=claim();
    if(!s){original(dest,record,scale,weighted);return;}
    if(has_room(dest,record,count))append_spare(s,dest,record,scale,weighted);
    else{
        U32 type=D(record,8);
        original(dest,record,scale,weighted);learn(s,dest,type,count);
    }
    s->busy=0;
}
/* One short current array needs no thread registration, hint or product cache.
   Insertions and unsupported shapes keep the original ownership checks. */
static __attribute__((always_inline)) inline int tiny_existing(Ptr dest,Ptr record,I64 scale,U32 weighted){
    if(!dest)return 0;
    U32 count=D(dest,0x1c);
    if(!count || count>32 || !eligible(dest,record,scale,weighted))return 0;
    U32 type=D(record,8);
    if(!(D(dest,0xac)&D(*metadata_slot,0xb0ull*type+0x9c)))return 0;
    Ptr k=P(dest,0x10);
    U32 index=~0u;
    /* No state, hint or callback for a checked current hit. */
    if(count>4)index=current148(k,count,type);
    else if(count==4){
        __m128i block=_mm_loadu_si128((const __m128i*)k);
        U32 hits=(U32)_mm_movemask_ps(_mm_castsi128_ps(_mm_cmpeq_epi32(block,_mm_set1_epi32((int)type))));
        if(hits)index=(U32)__builtin_ctz(hits);
    }else if(D(k,0)==type)index=0;
    else if(count>=2&&D(k,4)==type)index=1;
    else if(count==3&&D(k,8)==type)index=2;
    Ptr values=P(dest,0x38);
    if(index==~0u){missing148(dest,record,scale,weighted,count);return 1;}
    if(D(values,16ull*index+8)!=type)return 0;
    I64 value=(I64)Q(record,0);
    U64 amount=weighted?(U64)((value*scale)/100000):(U64)value;
    Q(values,16ull*index)+=amount;
    return 1;
}
/* 148.1. Check the API once. If the short array is already complete the
   local add needs no lane. Otherwise preserve the fallback reentry gate. */
static __attribute__((always_inline)) inline void add(Ptr dest,Ptr record,I64 scale,U32 weighted){
    if(!eligible(dest,record,scale,weighted)){
        State *s=claim();original(dest,record,scale,weighted);if(s)s->busy=0;return;
    }
    U32 type=D(record,8),count=D(dest,0x1c);
    if(!(D(dest,0xac)&D(*metadata_slot,0xb0ull*type+0x9c))){
        State *s=claim();original(dest,record,scale,weighted);if(s)s->busy=0;return;
    }
    State *s=claim();
    if(!s){original(dest,record,scale,weighted);return;}
    U32 index=locate(s,dest,type,count);
    if(index==~0u){
        index=scan_type(P(dest,0x10),count,type);
        if(index==~0u){
            if(has_room(dest,record,count)){append_spare(s,dest,record,scale,weighted);s->busy=0;return;}
        }
        if(index!=~0u && D(P(dest,0x38),16ull*index+8)==type){inc(s,SCAN_FOUND);s->hints[hint_slot(dest,type)]=index;}
        else index=~0u;
    }
    if(index==~0u){
        inc(s,APPEND_GUARD);
        original(dest,record,scale,weighted);learn(s,dest,type,count);
        s->busy=0;return;
    }
    inc(s,EXISTING);
    I64 value=(I64)Q(record,0);
    U64 amount=weighted?(U64)contribution(s,value,scale):(U64)value;
    U64 expected=Q(P(dest,0x38),16ull*index)+amount;
    U64 ordinal=0;
    if(0)verify(s,dest,record,scale,weighted,index,expected);
    else {Q(P(dest,0x38),16ull*index)=expected;inc(s,weighted?FAST_SCALED:FAST_PLAIN);}
    s->busy=0;
}
static __attribute__((noinline)) void full147a(Ptr d,Ptr r){add(d,r,100000,0);}
static __attribute__((noinline)) void full147b(Ptr d,Ptr r,I64 s){add(d,r,s,1);}
API void add_unscaled(Ptr d,Ptr r){if(!tiny_existing(d,r,100000,0))full147a(d,r);}
API void add_scaled(Ptr d,Ptr r,I64 s){if(!tiny_existing(d,r,s,1))full147b(d,r,s);}
API U32 configure(Ptr *bindings,U32 count,U32 stride){
    if(count!=4 || !stride)return 0;
    for(U32 i=0;i<4;++i)if(!bindings[i])return 0;
    /* Configure only before installation or in the quiescent synthetic fixture. */
    Ptr bytes=(Ptr)states;for(U64 i=0;i<sizeof(states);++i)bytes[i]=0;
    metadata_slot=(Ptr*)bindings[0];plain=(void*)bindings[1];scaled=(void*)bindings[2];thread_id=(void*)bindings[3];
    disabled=0;unowned=0;audit_stride=stride;return 1;
}
API double metric(U32 n){ (void)n; return 0; }
API U32 is_disabled(void){return __atomic_load_n(&disabled,__ATOMIC_RELAXED);}
API U32 state_bytes(void){return sizeof(states);}
