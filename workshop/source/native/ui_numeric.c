/* Exact current-value lookup for one economic GUI consumer.
 * Ship double buffers remain in their unchanged original DLL. No cached state. */
#include <stdint.h>
#include <emmintrin.h>
#define API __declspec(dllexport)
static const uint8_t *const *metadata_slot;
int native_entry(void *m,unsigned reason,void *reserved){return 1;}
API unsigned single_configure(const uint8_t *const *slot){
    if(!slot)return 0;
    if(metadata_slot)return metadata_slot==slot;
    metadata_slot=slot;return 1;
}
static uint64_t value(const uint64_t *values,const uint8_t *meta,uint32_t key,uint32_t row,uint32_t count){
    if(row>=count)return 0;
    uint64_t v=values[row*2];
    uint32_t flags=*(const uint32_t *)(meta+(int64_t)(int32_t)key*0xb0+0xa8);
    if(flags&32){if(v>>63)return 0;if(v>100000)return 100000;}
    return v;
}

/* GUI lookup reads current IDs directly; it cannot evict ship snapshot banks. */
static uint64_t *single_scan(void *table,uint64_t *out,uint32_t key){
    const uint8_t *block=table;int32_t count=*(const int32_t *)(block+0x1c);
    const uint32_t *keys=*(const uint32_t *const *)(block+0x10);
    uint32_t i=1;
    __m128i wanted=_mm_set1_epi32((int32_t)key);
    if(count>=5){
        __m128i words=_mm_loadu_si128((const __m128i *)(keys+1));
        unsigned m=(unsigned)_mm_movemask_ps(_mm_castsi128_ps(_mm_cmpeq_epi32(words,wanted)));
        if(m){i=1+(unsigned)__builtin_ctz(m);goto found;}
        i=5;
    }
    /* 147. Process 16 IDs at a time using SSE2. Only a group containing
       a hit needs the four-ID pass. A suffix is never read out of bounds. */
    for(;i+16<=(uint32_t)count;i+=16){
        const __m128i *p=(const __m128i*)(keys+i);
        __m128i a=_mm_cmpeq_epi32(_mm_loadu_si128(p),wanted);
        __m128i b=_mm_cmpeq_epi32(_mm_loadu_si128(p+1),wanted);
        __m128i c=_mm_cmpeq_epi32(_mm_loadu_si128(p+2),wanted);
        __m128i d=_mm_cmpeq_epi32(_mm_loadu_si128(p+3),wanted);
        if(_mm_movemask_epi8(_mm_or_si128(_mm_or_si128(a,b),_mm_or_si128(c,d))))break;
    }
    for(;i+4<=(uint32_t)count;i+=4){
        __m128i words=_mm_loadu_si128((const __m128i *)(keys+i));
        unsigned matches=(unsigned)_mm_movemask_ps(_mm_castsi128_ps(_mm_cmpeq_epi32(words,wanted)));
        if(matches){i+=(uint32_t)__builtin_ctz(matches);goto found;}
    }
    for(;i<(uint32_t)count;i++)if(keys[i]==key)goto found;
    *out=0;return out;
found:
    *out=value(*(const uint64_t *const *)(block+0x38),*metadata_slot,key,i,count);return out;
}
API uint64_t *li_single(void *table,uint64_t *out,uint32_t key){
    const uint8_t *block=table;int32_t count=*(const int32_t *)(block+0x1c);
    if(count<=0){*out=0;return out;}
    const uint32_t *keys=*(const uint32_t *const *)(block+0x10);
    if(keys[0]==key){
        *out=value(*(const uint64_t *const *)(block+0x38),*metadata_slot,key,0,count);return out;
    }
    return single_scan(table,out,key);
}

/* A synchronous fresh lookup; no table or numeric result is retained. */
static uint8_t *economic_image;
API unsigned economic_configure(uint8_t *base) {
    if(!base || (economic_image && economic_image!=base))return 0;
    economic_image=base;return 1;
}
static int64_t economic_fixed(int64_t a,int64_t b) {
    if((uint64_t)a+0xb504f333<0x16a09e667 && (uint64_t)b+0xb504f333<0x16a09e667)
        return (int64_t)((uint64_t)a*(uint64_t)b)/100000;
    int64_t hi=a>b?a:b,lo=a>b?b:a;
    int64_t rem=(int64_t)((uint64_t)(hi%100000)*(uint64_t)lo);
    return (int64_t)((uint64_t)(rem/100000)+(uint64_t)(hi/100000)*(uint64_t)lo);
}
API void economic_add(void *category,void *resource,int32_t key,void *modifier,
                      int64_t scale,uint64_t *out,void *tooltip) {
    if(tooltip) {
        ((void(*)(void *,void *,int32_t,void *,int64_t,uint64_t *,void *))
          (economic_image+0x464970))(category,resource,key,modifier,scale,out,tooltip);
        return;
    }
    if(key==0x25f||!scale)return;
    uint64_t current;
    li_single(modifier,&current,(uint32_t)key);
    if(!current)return;
    *out+=(uint64_t)economic_fixed((int64_t)current,scale);
}
