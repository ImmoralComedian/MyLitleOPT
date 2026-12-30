/* Exact structure snapshots. Each state belongs exclusively to one caller.
 * Banks retain copied IDs and row indices, never game pointers or values. */
#include <stdint.h>
#include <stdatomic.h>
#include <emmintrin.h>
#define API __declspec(dllexport)
#define MAX_ROWS 2048u
#define MIN_ROWS 64u
#define ADMIT 8u
typedef uint32_t (*Mapping)(void *,uint32_t);
typedef uint64_t *(*Original)(void *,uint64_t *,void *,uint32_t);
typedef struct {uint32_t count,valid,mask;uint32_t keys[MAX_ROWS],slots[MAX_ROWS*2];} Bank;
typedef struct {Bank banks[2];uint32_t active,hint_count,hint_first,hint_mid,hint_last,hits;} State;
typedef struct {atomic_uint owner,held;State state;} Lease;
static Lease leases[128];
static Original original_fn;
static Mapping mapping_fn;
static const uint8_t *const *metadata_slot;
static uint32_t (*thread_id)(void);
static atomic_uint configured;
int native_entry(void *m,unsigned reason,void *reserved){return 1;}
API uint64_t li_size(void){return sizeof(State);}
API uint64_t li_pool_bytes(void){return sizeof(leases);}

API unsigned li_configure(void **bindings,uint32_t count){
    if(!bindings || count!=4 || !bindings[0] || !bindings[1] || !bindings[2] || !bindings[3])return 0;
    if(atomic_load_explicit(&configured,memory_order_acquire)==1)
        return original_fn==(Original)bindings[0] && mapping_fn==(Mapping)bindings[1] &&
               metadata_slot==(const uint8_t *const *)bindings[2] && thread_id==(uint32_t (*)(void))bindings[3];
    unsigned expected=0;
    if(!atomic_compare_exchange_strong(&configured,&expected,2))return 0;
    original_fn=(Original)bindings[0];mapping_fn=(Mapping)bindings[1];
    metadata_slot=(const uint8_t *const *)bindings[2];thread_id=(uint32_t (*)(void))bindings[3];
    atomic_store_explicit(&configured,1,memory_order_release);return 1;
}

static Lease *acquire(void){
    uint32_t tid=thread_id();
    if(!tid)return 0;
    uint32_t start=(tid*0x9e3779b9u)>>25;
    for(uint32_t i=0;i<128;i++){
        Lease *lease=&leases[(start+i)&127];
        uint32_t owner=atomic_load_explicit(&lease->owner,memory_order_relaxed);
        if(!owner){
            atomic_compare_exchange_strong(&lease->owner,&owner,tid);
            if(!owner)owner=tid;
        }
        if(owner!=tid)continue;
        unsigned expected=0;
        if(atomic_compare_exchange_strong_explicit(&lease->held,&expected,1,memory_order_acquire,memory_order_relaxed))return lease;
        return 0;
    }
    return 0;
}

static int same(const Bank *b,const uint32_t *keys,uint32_t count,uint32_t prefix){
    if(!b->valid || b->count!=count)return 0;
    uint32_t i=0;
    /* 147. Compare up to the end of the required prefix, in 64-byte
       groups with independent source loads. An ID mismatch always fails. */
    for(;i+16<=prefix;i+=16){
        const __m128i *x=(const __m128i*)(keys+i),*y=(const __m128i*)(b->keys+i);
        __m128i q0=_mm_xor_si128(_mm_loadu_si128(x),_mm_loadu_si128(y));
        __m128i q1=_mm_xor_si128(_mm_loadu_si128(x+1),_mm_loadu_si128(y+1));
        __m128i q2=_mm_xor_si128(_mm_loadu_si128(x+2),_mm_loadu_si128(y+2));
        __m128i q3=_mm_xor_si128(_mm_loadu_si128(x+3),_mm_loadu_si128(y+3));
        __m128i d=_mm_or_si128(_mm_or_si128(q0,q1),_mm_or_si128(q2,q3));
        if(_mm_movemask_epi8(_mm_cmpeq_epi8(d,_mm_setzero_si128()))!=65535)return 0;
    }
    for(;i+4<=prefix;i+=4){
        __m128i a=_mm_loadu_si128((const __m128i *)(keys+i));
        __m128i saved=_mm_loadu_si128((const __m128i *)(b->keys+i));
        if(_mm_movemask_epi8(_mm_cmpeq_epi32(a,saved))!=65535)return 0;
    }
    for(;i<prefix;i++)if(keys[i]!=b->keys[i])return 0;
    return 1;
}

static void prepare(Bank *b,const uint32_t *keys,uint32_t count){
    uint32_t capacity=2;
    while(capacity<count*2)capacity*=2;
    b->valid=0;b->count=count;b->mask=capacity-1;
    for(uint32_t i=0;i<count;i++)b->keys[i]=keys[i];
    for(uint32_t i=0;i<capacity;i++)b->slots[i]=0;
    for(uint32_t i=0;i<count;i++){
        uint32_t slot=(b->keys[i]*0x9e3779b9u)&b->mask;
        while(b->slots[slot] && b->keys[b->slots[slot]-1]!=b->keys[i])slot=(slot+1)&b->mask;
        if(!b->slots[slot])b->slots[slot]=i+1;
    }
    b->valid=1;
}

static uint32_t position(const Bank *b,uint32_t key){
    uint32_t slot=(key*0x9e3779b9u)&b->mask;
    while(b->slots[slot]){
        uint32_t row=b->slots[slot]-1;
        if(b->keys[row]==key)return row;
        slot=(slot+1)&b->mask;
    }
    return b->count;
}

static int answers(const Bank *b,const uint32_t *keys,uint32_t count,uint32_t key,uint32_t mapped,uint32_t *a,uint32_t *z){
    if(!b->valid || b->count!=count)return 0;
    *a=position(b,key);*z=position(b,mapped);
    uint32_t last=*a>*z?*a:*z;
    /* First-match semantics depend only on the prefix through the later match.
     * A missing key requires checking every ID. Equal suffixes are irrelevant. */
    return same(b,keys,count,last<count?last+1:count);
}

static Bank *select_bank(State *s,const uint32_t *keys,uint32_t count,uint32_t key,uint32_t mapped,uint32_t *a,uint32_t *z){
    if(answers(&s->banks[s->active],keys,count,key,mapped,a,z))return &s->banks[s->active];
    uint32_t back=s->active^1;
    if(answers(&s->banks[back],keys,count,key,mapped,a,z)){s->active=back;return &s->banks[back];}
    uint32_t first=keys[0],mid=keys[count/2],last=keys[count-1];
    /* This hint controls construction cost only; it never authorizes a hit. */
    if(s->hint_count!=count || s->hint_first!=first || s->hint_mid!=mid || s->hint_last!=last){
        s->hint_count=count;s->hint_first=first;s->hint_mid=mid;s->hint_last=last;s->hits=1;
        return 0;
    }
    if(++s->hits<ADMIT)return 0;
    prepare(&s->banks[back],keys,count);
    s->active=back;s->hits=0;
    *a=position(&s->banks[back],key);*z=position(&s->banks[back],mapped);
    return &s->banks[back];
}

static uint64_t value(const uint64_t *values,const uint8_t *meta,uint32_t key,uint32_t row,uint32_t count){
    if(row>=count)return 0;
    uint64_t v=values[row*2];
    uint32_t flags=*(const uint32_t *)(meta+(int64_t)(int32_t)key*0xb0+0xa8);
    if(flags&32){if(v>>63)return 0;if(v>100000)return 100000;}
    return v;
}

static unsigned pair(State *s,Mapping mapping,void *owner,const uint8_t *block,
                     const uint8_t *meta,uint64_t *out,uint32_t key,unsigned use_pool){
    int32_t count=*(const int32_t *)(block+0x1c);
    if(count<MIN_ROWS || count>MAX_ROWS)return 0;
    const uint32_t *keys=*(const uint32_t *const *)(block+0x10);
    uint32_t mapped=mapping(owner,key),a=count,z=count;
    /* The admitted count is at least 64. One unaligned load covers the
       original four-row probe. The lowest set bit is the first occurrence
       even when IDs repeat or the two query IDs are identical. */
    __m128i head=_mm_loadu_si128((const __m128i*)keys);
    unsigned first=_mm_movemask_ps(_mm_castsi128_ps(_mm_cmpeq_epi32(head,_mm_set1_epi32((int)key))));
    unsigned second=_mm_movemask_ps(_mm_castsi128_ps(_mm_cmpeq_epi32(head,_mm_set1_epi32((int)mapped))));
    if(first&&second){
        const uint64_t *values=*(const uint64_t *const *)(block+0x38);
        *out=value(values,meta,key,__builtin_ctz(first),count)+value(values,meta,mapped,__builtin_ctz(second),count);
        return 1;
    }
    Lease *lease=0;
    {
        if(use_pool){lease=acquire();if(!lease)return 0;s=&lease->state;}
        if(!select_bank(s,keys,(uint32_t)count,key,mapped,&a,&z)){
            if(lease)atomic_store_explicit(&lease->held,0,memory_order_release);
            return 0;
        }
    }
    const uint64_t *values=*(const uint64_t *const *)(block+0x38);
    *out=value(values,meta,key,a,count)+value(values,meta,mapped,z,count);
    if(lease)atomic_store_explicit(&lease->held,0,memory_order_release);
    return 1;
}

API unsigned li_pair(State *s,Mapping mapping,void *owner,const uint8_t *block,
                     const uint8_t *meta,uint64_t *out,uint32_t key){
    return pair(s,mapping,owner,block,meta,out,key,0);
}

/* Same ABI as the original. All references are invocation-local. No timer,
 * worker, allocation, retained game value or engine-object pointer. */
API uint64_t *li_lookup(void *owner,uint64_t *out,void *block,uint32_t key){
    if(atomic_load_explicit(&configured,memory_order_acquire)!=1)return out;
    if(!pair(0,mapping_fn,owner,block,*metadata_slot,out,key,1))return original_fn(owner,out,block,key);
    return out;
}

