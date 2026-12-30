/* Own bounded adapters for pure job preparation. No persistent object results,
 * telemetry, allocation, workers or change to the assignment side effects. */
#include <stdint.h>
#include <stddef.h>
#include <emmintrin.h>
typedef unsigned char Byte;
#define API __declspec(dllexport)
#define PTR(p,o) (*(Byte **)((Byte *)(p)+(o)))
#define U32(p,o) (*(uint32_t *)((Byte *)(p)+(o)))
#define I32(p,o) (*(int32_t *)((Byte *)(p)+(o)))
#define I64(p,o) (*(int64_t *)((Byte *)(p)+(o)))
static Byte *image;
int native_entry(void *m,unsigned reason,void *reserved){return 1;}
API unsigned configure(Byte *base){if(!base || (image && image!=base))return 0;image=base;return 1;}

/* 148.1. Invocation-owned cache. No ownership survives a callback. Only
 * lookup misses read the existing colony, always during the original call.
 * Keys and values use separate lanes for a bounded sub-page stack frame. */
typedef struct {
    Byte *colony,*other;
    int64_t other_value,own_value;
    unsigned own_ready;
    uint16_t *positions;
    unsigned misses,zeros182;
    uint64_t bands182;
    uint64_t occupied[4];
    int keys[256];
    int64_t values[256];
} Index;
_Static_assert(sizeof(Index)<=3200,"bound preparation stack");
static Byte *resolve(unsigned dbOffset,unsigned fallback,uint32_t id){
    Byte *db=PTR(image,dbOffset);uint32_t index=id&0xffffff;
    if(db && index<U32(db,0x20)){
        Byte *p=PTR(PTR(db,0x18),(uintptr_t)index*16+8);
        if(p && U32(p,0x10)==id)return p;
    }
    return PTR(image,fallback);
}
static Byte *colony(uint32_t id){return resolve(0x335a388,0x3359b88,id);}
static Byte *job(uint32_t id){return resolve(0x335a238,0x33588b0,id);}

static void reset(Index *index,Byte *p){
    index->own_ready=0;
    index->colony=p;index->positions=0;index->misses=0;index->zeros182=0;
    for(unsigned i=0;i<4;i++)index->occupied[i]=0;
}
static inline int64_t read_value148(Byte *p,int key,int i){
    int64_t v=I64(PTR(p,0x1a8),(intptr_t)i*16);
    if(U32(PTR(image,0x2a42d50),(intptr_t)key*0xb0+0xa8)&32){
        if(v<0)v=0;
        if(v>100000)v=100000;
    }
    return v;
}
static int64_t scan_from148(Byte *p,int key,int start){
    int count=I32(p,0x18c);Byte *keys=PTR(p,0x180);
    if(count<=0)return 0;
    int i=start;
    __m128i match=_mm_set1_epi32(key);
    /* Pack all-ones equality results in input order. The first
     * matching row wins even when there are duplicates across blocks. */
    for(;i<=count-32;i+=32){
        __m128i m0=_mm_cmpeq_epi32(_mm_loadu_si128((const __m128i *)(keys+((intptr_t)i+0)*4)),match);
        __m128i m4=_mm_cmpeq_epi32(_mm_loadu_si128((const __m128i *)(keys+((intptr_t)i+4)*4)),match);
        __m128i m8=_mm_cmpeq_epi32(_mm_loadu_si128((const __m128i *)(keys+((intptr_t)i+8)*4)),match);
        __m128i m12=_mm_cmpeq_epi32(_mm_loadu_si128((const __m128i *)(keys+((intptr_t)i+12)*4)),match);
        __m128i m16=_mm_cmpeq_epi32(_mm_loadu_si128((const __m128i *)(keys+((intptr_t)i+16)*4)),match);
        __m128i m20=_mm_cmpeq_epi32(_mm_loadu_si128((const __m128i *)(keys+((intptr_t)i+20)*4)),match);
        __m128i m24=_mm_cmpeq_epi32(_mm_loadu_si128((const __m128i *)(keys+((intptr_t)i+24)*4)),match);
        __m128i m28=_mm_cmpeq_epi32(_mm_loadu_si128((const __m128i *)(keys+((intptr_t)i+28)*4)),match);
        __m128i a0=_mm_packs_epi32(m0,m4);
        __m128i a8=_mm_packs_epi32(m8,m12);
        __m128i a16=_mm_packs_epi32(m16,m20);
        __m128i a24=_mm_packs_epi32(m24,m28);
        unsigned mask=(unsigned)_mm_movemask_epi8(_mm_packs_epi16(a0,a8));
        mask|=(unsigned)_mm_movemask_epi8(_mm_packs_epi16(a16,a24))<<16;
        if(mask){i+=(int)(__builtin_ctz(mask));goto found;}
    }
    for(;i<=count-4;i+=4){
        __m128i part=_mm_loadu_si128((const __m128i *)(keys+(intptr_t)i*4));
        unsigned mask=(unsigned)_mm_movemask_epi8(_mm_cmpeq_epi32(part,match));
        if(mask){i+=(int)(__builtin_ctz(mask)/4);goto found;}
    }
    for(;i<count;i++)if(I32(keys,(intptr_t)i*4)==key){
found:;
        return read_value148(p,key,i);
    }
    return 0;
}
static inline int64_t scan(Byte *p,int key){
    return scan_from148(p,key,0);
}
/* The positions belong to the current range and its stack only.
 * Zero proves absence. Walk backwards so each bucket points to its
 * first row. If its full key differs, look in the remaining suffix.
 * This also preserves the first match for repeated keys. */
#define TABLE148 1024u
#define MISS148 24u
static __attribute__((noinline)) uint64_t build148(Byte *p,uint16_t *positions,unsigned zeros){
    uint64_t bands=0;
    const int *keys=(const int *)PTR(p,0x180);
    int n=I32(p,0x18c);
    for(unsigned i=0;i<TABLE148;i++)positions[i]=0;
    /* 182. Index sooner, but pay for a second membership filter only
       on long tables with several zero-valued lookups. A zero is just a
       scheduling hint, never a proof that a modifier is absent. */
    if(n<=1024 || zeros<10){
        for(int i=n;i>0;i--){
            unsigned h=(unsigned)keys[i-1]&(TABLE148-1);
            positions[h]=(uint16_t)(i | (positions[h]?0x8000:0));
        }
        return UINT64_MAX;
    }
    for(int i=n;i>0;i--){
        unsigned raw=(unsigned)keys[i-1],h=raw&(TABLE148-1);
        bands|=UINT64_C(1)<<((raw>>10)&63u);
        /* Bit 15 means that more than one row shares this bucket. */
        positions[h]=(uint16_t)(i | (positions[h]?0x8000:0));
    }
    return bands;
}
static inline int64_t query148(Index *index,int key){
    Byte *p=index->colony;
    /* Only count misses inside range148, never probes that hit the
     * per-invocation cache. Building early hurts short repeated queries. */
    if(index->positions && ++index->misses>=MISS148){
        if(index->misses==MISS148)index->bands182=build148(p,index->positions,index->zeros182);
        unsigned i=index->positions[(unsigned)key&(TABLE148-1)];
        if(!i)return 0;
        unsigned many=i&0x8000u;
        i&=0x7fffu;
        if(I32(PTR(p,0x180),(intptr_t)(i-1)*4)==key)
            return read_value148(p,key,(int)(i-1));
        /* 182. A shared low bucket used to force a scan of the suffix.
           An absent band proves there is no such full key. A band collision
           always requires the original first-match search. No shared state. */
        if(!many||!(index->bands182&(UINT64_C(1)<<(((unsigned)key>>10)&63u))))return 0;
        return scan_from148(p,key,(int)i);
    }
    int64_t value=scan(p,key);
    index->zeros182+=(value==0);
    return value;
}
static inline __attribute__((always_inline)) int64_t lookup(Index *index,int key){
    unsigned at=(uint32_t)key&255;
    uint64_t bit=UINT64_C(1)<<(at%64);
    if((index->occupied[at/64]&bit)&&index->keys[at]==key)return index->values[at];
    int64_t v=query148(index,key);
    index->occupied[at/64]|=bit;index->keys[at]=key;index->values[at]=v;
    return v;
}
static inline __attribute__((always_inline)) int64_t own_modifier(Index *idx,Byte *p){
    if(idx->colony==p){
        /* Same invocation, no callback or colony changes within the range. */
        if(!idx->own_ready){idx->own_value=lookup(idx,0xac);idx->own_ready=1;}
        return idx->own_value;
    }
    if(idx->other!=p){idx->other=p;idx->other_value=scan(p,0xac);}
    return idx->other_value;
}
/* Signed fixed point, including the engine's overflowing intermediate values. */
static int64_t fixed(int64_t a,int64_t b){
    if((uint64_t)a+0xb504f333<0x16a09e667 && (uint64_t)b+0xb504f333<0x16a09e667)
        return (int64_t)((uint64_t)a*(uint64_t)b)/100000;
    int64_t hi=a>b?a:b,lo=a>b?b:a;
    int64_t rem=(int64_t)((uint64_t)(hi%100000)*(uint64_t)lo);
    return (int64_t)((uint64_t)(rem/100000)+(uint64_t)(hi/100000)*(uint64_t)lo);
}
static int64_t minimum(int64_t a,int64_t b){return a<b?a:b;}
static inline __attribute__((always_inline)) void prepare_job(Index *idx,Byte *p,int64_t common,uint32_t missingGroup){
    Byte *def=PTR(p,0x18);int64_t cap=I64(p,0x110),amount=0;
    U32(p,0x154)=0;U32(p,0x158)=missingGroup;
    if(cap>0 && def[0xb92]){
        int64_t a=lookup(idx,I32(def,0x80));
        int64_t b=lookup(idx,I32(def,0x9c));
        int64_t sum=(int64_t)((uint64_t)b+(uint64_t)common);
        amount=fixed(minimum(sum,I64(image,0x3396d20)),a);
    }
    I64(p,0x120)=minimum(amount,cap);
    int64_t start=minimum(I64(p,0x120),I64(p,0x118));
    I64(p,0xf8)=start;I64(p,0xf0)=start;
    int64_t v=fixed(start,own_modifier(idx,colony(U32(p,0x218))));
    int64_t lower=(int64_t)(0-(uint64_t)start);
    I64(p,0x108)=v<lower?lower:v;
}
/* Bound both frames separately. No stack pointer outlives this call. */
static __attribute__((noinline)) void range148(Index *idx,Byte *entries,int count,int64_t common,uint32_t missing){
    uint16_t positions[TABLE148];
    idx->positions=positions;
    for(int k=0;k<count;k++)prepare_job(idx,job(U32(entries,(intptr_t)k*8)),common,missing);
    idx->positions=0;
}
static int shape(Byte *workspace){
    int ranges=I32(workspace,0x44),jobs=I32(workspace,0x8c);
    if(ranges<0 || ranges>8192 || jobs<0 || jobs>65536)return 0;
    for(int i=0;i<ranges;i++){
        Byte *r=PTR(workspace,0x38)+(intptr_t)i*12;
        int begin=I32(r,4),count=I32(r,8);
        if(begin<0 || count<0 || begin>jobs || count>jobs-begin)return 0;
    }
    return 1;
}
API void prepare_capacity(Byte *workspace){
    if(!shape(workspace)){
        ((void (*)(Byte *))(image+0xc47600))(workspace);return;
    }
    Index temp,*idx=&temp;idx->other=0;idx->other_value=0;
    for(int i=0;i<I32(workspace,0x44);i++){
        Byte *r=PTR(workspace,0x38)+(intptr_t)i*12;
        reset(idx,colony(U32(r,0)));
        int64_t common=lookup(idx,0xab);
        Byte *entries=PTR(workspace,0x80)+(intptr_t)I32(r,4)*8;
        if(I32(r,8)>0){
            uint32_t missing=U32(PTR(image,0x3358888),0x10);
            int n=I32(idx->colony,0x18c),count=I32(r,8);
            /* Short and highly repetitive ranges keep the streaming scan.
             * Count never exceeds 65536. A row offset in the indexed case
             * and the one-based end sentinel both fit in uint16_t. */
            if(count>=64&&n>=192&&n<=8192&&n<=16*count)range148(idx,entries,count,common,missing);
            else for(int k=0;k<count;k++)prepare_job(idx,job(U32(entries,(intptr_t)k*8)),common,missing);
        }
    }
}

static int job_flags(uint32_t id,Byte *value){
    Byte *p=job(id),*c=colony(U32(p,0x218)),*def=PTR(p,0x18),*category=PTR(def,0xb80);
    /* No unknown callback may run during the preflight; fallback then sees the
     * exact original state. The hash lookup below only reads its map. */
    if(PTR(PTR(category,0),8)!=image+0x1c9600)return 0;
    Byte *slot;
    ((void (*)(Byte *,Byte **,Byte **))(image+0xf08ce0))(c+0x1060,&slot,&category);
    int32_t last=(int32_t)(U32(c,0x1074)+(uint32_t)c[0x1078]+1);
    Byte *sentinel=PTR(c,0x1068)+(intptr_t)last*24;
    Byte *preferred=slot==sentinel?PTR(image,0x3358728):PTR(slot,0x10);
    *value=(def==preferred)|((U32(def,0x960)>>4)&2);
    return 1;
}
/* One byte per row id. Only clear the job range. An out-of-band sentinel
 * preserves single-read semantics even when the flag value is zero.
 * Large workspaces use another bounded frame, never a global buffer. */
static inline __attribute__((always_inline)) int collect145(Byte *workspace,Byte *lower,Byte *upper,int rows,int jobs){
    int n=upper?2048:jobs;
    for(int j=0;j<n;j++)lower[j]=255;
    if(upper)for(int j=2048;j<jobs;j++)upper[j-2048]=255;
    Byte *data=PTR(workspace,0x50),*ids=PTR(workspace,0x80);
    for(int i=0;i<rows;i++){
        unsigned j=U32(data,(intptr_t)i*24+0x10);
        if(j>=(unsigned)jobs)return 0;
        Byte *v=(upper&&j>=2048)?upper+(j-2048):lower+j;
        if(*v==255&&!job_flags(U32(ids,(intptr_t)j*8),v))return 0;
    }
    for(int i=0;i<rows;i++){
        Byte *row=data+(intptr_t)i*24;
        unsigned j=U32(row,0x10);
        Byte v=(upper&&j>=2048)?upper[j-2048]:lower[j];
        row[0x16]=(row[0x16]&252)|v;
    }
    return 1;
}
static __attribute__((noinline)) int collect_large145(Byte *workspace,Byte *lower,int rows,int jobs){
    Byte upper[2048];
    return collect145(workspace,lower,upper,rows,jobs);
}
API void prepare_flags(Byte *workspace){
    int rows=I32(workspace,0x5c),jobs=I32(workspace,0x8c);
    Byte values[2048];
    if(rows>=0&&rows<=1048576&&jobs>=0&&jobs<=4096){
        if(!rows)return;
        if(jobs<=2048?collect145(workspace,values,0,rows,jobs):collect_large145(workspace,values,rows,jobs))return;
    }
    ((void (*)(Byte *))(image+0xc461f0))(workspace);
}
