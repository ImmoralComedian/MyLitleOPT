#include <emmintrin.h>
/* Own ordered merge with checked numeric source plans. Cache slots contain
   values and indices only. Conditions and description work stay in the game. */
typedef unsigned char *Ptr;
typedef unsigned short U16;
typedef unsigned int U32;
typedef unsigned long long U64;
typedef long long I64;
#define API __declspec(dllexport)
#define P(p,o) (*(Ptr *)((p)+(o)))
#define D(p,o) (*(U32 *)((p)+(o)))
#define Q(p,o) (*(U64 *)((p)+(o)))
#define LIMIT_DEST 256
#define LIMIT_SOURCE 128
#define HASH_SLOTS 1024
#define SKIP 65535
static Ptr *metadata_slot;
typedef struct {
    U16 slots[HASH_SLOTS], mapping[LIMIT_SOURCE], origins[LIMIT_SOURCE];
    U64 amounts[LIMIT_SOURCE];
    Ptr keys, values, source, metadata;
    U32 initial, next, count, hash_mask;
} Batch;
typedef struct {
    _Alignas(64) U32 busy; U32 valid,initial,count,next;
    U32 keys[LIMIT_DEST],types[LIMIT_SOURCE];
    U16 mapping[LIMIT_SOURCE];
} SourcePlan;
static SourcePlan plans[256];
int native_entry(void *m,U32 reason,void *reserved){return 1;}
API U32 configure(Ptr *slot){if(!slot)return 0;metadata_slot=slot;return 1;}
static int ordinary(I64 n){return n>=-3037000499ll && n<=3037000499ll;}
static int overlaps(Ptr a,U64 an,Ptr b,U64 bn){return (U64)a<(U64)b+bn && (U64)b<(U64)a+an;}
static int valid_range(Ptr p,U64 n){return p && (U64)p<=~0ull-n;}
static int storage(Ptr data,U64 bytes,Ptr object,U32 offset,U32 inline_bytes){
    return data==object+offset ? bytes<=inline_bytes : !overlaps(data,bytes,object,0xb8);
}
static int shape(Batch *b,Ptr dest,Ptr source){
    if(!metadata_slot || !*metadata_slot || !dest || !source || overlaps(dest,0xb8,source,0xb8))return 0;
    b->initial=D(dest,0x1c);b->next=b->initial;b->count=D(source,0x44);
    if(b->initial>LIMIT_DEST || b->count<4 || b->count>LIMIT_SOURCE || D(dest,0x44)!=b->initial)return 0;
    if(b->count>D(source,0x40))return 0;
    U32 kc=D(dest,0x18),vc=D(dest,0x40);
    if(kc<b->initial || vc<b->initial || kc>8192 || vc>8192)return 0;
    b->keys=P(dest,0x10);b->values=P(dest,0x38);b->source=P(source,0x38);b->metadata=*metadata_slot;
    U64 kb=4ull*kc,vb=16ull*vc,sb=16ull*b->count;
    if(!valid_range(b->keys,kb) || !valid_range(b->values,vb) || !valid_range(b->source,sb))return 0;
    if(!storage(b->keys,kb,dest,0x20,16) || !storage(b->values,vb,dest,0x48,64))return 0;
    return !overlaps(b->keys,kb,b->values,vb) && !overlaps(b->source,sb,b->keys,kb) &&
           !overlaps(b->source,sb,b->values,vb) && !overlaps(b->source,sb,dest,0xb8) &&
           !overlaps(b->keys,kb,source,0xb8) && !overlaps(b->values,vb,source,0xb8);
}
static U32 type_at(const Batch *b,U32 index){
    return index<b->initial ? D(b->keys,4ull*index) : D(b->source,16ull*b->origins[index-b->initial]+8);
}
static U32 position(const Batch *b,U32 type){
    U32 at=(type*2654435761u)&b->hash_mask;
    /* The per-call table is at most half full; an empty slot always exists. */
    while(b->slots[at] && type_at(b,b->slots[at]-1)!=type)at=(at+1)&b->hash_mask;
    return at;
}
static int index_destination(Batch *b){
    /* 4..384 keys in shape(). Round twice the bound up to the next
     * power of two only when a local index must actually be built. */
    U32 required=2*(b->initial+b->count);
    b->hash_mask=(1u<<(32-__builtin_clz(required-1)))-1;
    for(U32 i=0;i<=b->hash_mask;++i)b->slots[i]=0;
    for(U32 i=0;i<b->initial;++i){
        U32 type=D(b->keys,4ull*i);
        if(type>=65536 || D(b->values,16ull*i+8)!=type)return 0;
        U32 at=position(b,type);if(b->slots[at])return 0;
        b->slots[at]=(U16)(i+1);
    }
    return 1;
}
static int plan(Batch *b,I64 scale,U32 allow,U32 exclude){
    for(U32 i=0;i<b->count;++i){
        b->mapping[i]=SKIP;Ptr record=b->source+16ull*i;U32 type=D(record,8);
        if(type>=65536)return 0;
        U32 flags=D(b->metadata,0xb0ull*type+0x9c);
        if(!(flags&allow) || (flags&exclude))continue;
        if(scale!=100000 && !ordinary((I64)Q(record,0)))return 0;
        I64 val=(I64)Q(record,0);
        b->amounts[i]=scale==100000?(U64)val:(U64)((val*scale)/100000);
        U32 at=position(b,type);
        if(!b->slots[at]){
            b->origins[b->next-b->initial]=(U16)i;
            b->slots[at]=(U16)(++b->next);
        }
        b->mapping[i]=b->slots[at]-1;
    }
    return 1;
}
static U32 commit(const Batch *b,Ptr dest,I64 scale){
    U32 next=b->initial,applied=0;
    for(U32 i=0;i<b->count;++i){
        U32 index=b->mapping[i];if(index==SKIP)continue;
        Ptr record=b->source+16ull*i;U32 type=D(record,8);
        U64 amount=b->amounts[i];
        if(index==next){
            D(b->keys,4ull*next)=type;D(dest,0x1c)=next+1;
            Q(b->values,16ull*next)=amount;Q(b->values,16ull*next+8)=(U64)type;
            D(dest,0x44)=++next;D(b->metadata,0xb0ull*type+0xa8)|=0x20000000;
        }else Q(b->values,16ull*index)+=amount;
        applied=1;
    }
    return 1|(applied<<1);
}
static int matching(const SourcePlan *p,Batch *b,U32 allow,U32 exclude,I64 scale){
    if(!p->valid || p->initial!=b->initial || p->count!=b->count)return 0;
    if(D(b->source,16ull*(b->count-1)+8)!=p->types[b->count-1])return 0;
    U32 i=0;
    for(;i+4<=b->initial;i+=4){
        __m128i expected=_mm_loadu_si128((const __m128i *)(p->keys+i));
        __m128i now=_mm_loadu_si128((const __m128i *)(b->keys+4ull*i));
        Ptr v=b->values+16ull*i;
        __m128i ids=_mm_set_epi32(D(v,56),D(v,40),D(v,24),D(v,8));
        __m128i same=_mm_and_si128(_mm_cmpeq_epi32(expected,now),_mm_cmpeq_epi32(now,ids));
        if(_mm_movemask_epi8(same)!=65535)return 0;
    }
    for(;i<b->initial;i++){
        U32 type=D(b->keys,4ull*i);
        if(type!=p->keys[i] || D(b->values,16ull*i+8)!=type)return 0;
    }
    for(U32 i=0;i<b->count;i++){
        U32 type=D(b->source,16ull*i+8);if(type!=p->types[i])return 0;
        U32 flags=D(b->metadata,0xb0ull*type+0x9c);
        U32 index=p->mapping[i];
        if(((flags&allow)!=0 && !(flags&exclude))!=(index!=SKIP))return 0;
        b->mapping[i]=(U16)index;
        if(index!=SKIP){
            I64 value=(I64)Q(b->source,16ull*i);
            if(scale!=100000&&!ordinary(value))return 0;
            b->amounts[i]=scale==100000?(U64)value:(U64)((value*scale)/100000);
        }
    }
    return 1;
}
static void remember(SourcePlan *p,const Batch *b){
    p->initial=b->initial;p->count=b->count;p->next=b->next;
    for(U32 i=0;i<b->initial;i++)p->keys[i]=D(b->keys,4ull*i);
    for(U32 i=0;i<b->count;i++){
        p->types[i]=D(b->source,16ull*i+8);
        p->mapping[i]=b->mapping[i];
    }
    p->valid=1;
}
/* Direct mapping only after an exact check of both increasing ID
 * intervals, the destination value tags and the current metadata. No
 * stored pointers, publication or writes to game data during planning. */
static inline int linear148(Batch *b,I64 scale,U32 allow,U32 exclude){
    U32 n=b->count,first=D(b->source,8);
    if(first>=65536 || first+n>65536 || D(b->source,16ull*(n-1)+8)!=first+n-1)return 0;
    U32 start=b->initial?D(b->keys,0):first;
    if(start>first || first-start>b->initial || start+b->initial>65536)return 0;
    if(b->initial && D(b->keys,4ull*(b->initial-1))!=start+b->initial-1)return 0;
    U32 i=0;
    __m128i seq=_mm_set_epi32(start+3,start+2,start+1,start);
    for(;i+4<=b->initial;i+=4){
        __m128i now=_mm_loadu_si128((const __m128i *)(b->keys+4ull*i));
        Ptr v=b->values+16ull*i;
        __m128i ids=_mm_set_epi32(D(v,56),D(v,40),D(v,24),D(v,8));
        __m128i same=_mm_and_si128(_mm_cmpeq_epi32(seq,now),_mm_cmpeq_epi32(now,ids));
        if(_mm_movemask_epi8(same)!=65535)return 0;
        seq=_mm_add_epi32(seq,_mm_set1_epi32(4));
    }
    for(;i<b->initial;i++){
        U32 type=start+i;
        if(D(b->keys,4ull*i)!=type || D(b->values,16ull*i+8)!=type)return 0;
    }
    U32 next=b->initial;
    for(U32 i=0;i<n;i++){
        Ptr record=b->source+16ull*i;U32 type=first+i;
        if(D(record,8)!=type)return 0;
        U32 flags=D(b->metadata,0xb0ull*type+0x9c);
        if(!(flags&allow)||(flags&exclude)){b->mapping[i]=SKIP;continue;}
        I64 val=(I64)Q(record,0);
        if(scale!=100000&&!ordinary(val))return 0;
        b->amounts[i]=scale==100000?(U64)val:(U64)((val*scale)/100000);
        U32 index=type-start;
        b->mapping[i]=(U16)(index<b->initial?index:next++);
    }
    b->next=next;
    return 1;
}
/* Every path stages current values in the call-local batch. */
/* 0: unchanged, use original loop. 1: handled/no selected records. 3: handled/applied.
   The game's virtual empty check already ran; its description phase still runs after us. */
API U32 try_batch(Ptr dest,Ptr source,I64 scale,U32 allow,U32 exclude){
    if(scale!=100000 && !ordinary(scale))return 0;
    Batch batch;
    if(!shape(&batch,dest,source))return 0;
    allow&=D(dest,0xac);
    U32 h=batch.initial*17+batch.count*13+D(batch.source,8);
    /* Stable for the same layout on different owners and workers.
       The slot is only a hint. matching() always rechecks all keys, flags and IDs. */
    U32 first=D(batch.source,8),last=D(batch.source,16ull*(batch.count-1)+8);
    h^=(first>>6)^(first>>12)^(last*131u)^(exclude*9u);
    SourcePlan *p=&plans[h&255];U32 idle=0,result=0;
    if(!__atomic_compare_exchange_n(&p->busy,&idle,1,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED))p=0;
    int same=p && matching(p,&batch,allow,exclude,scale);
    if(same){
        batch.next=p->next;
    }else{
        if(!linear148(&batch,scale,allow,exclude)&&
           (!index_destination(&batch) || !plan(&batch,scale,allow,exclude)))goto done;
    }
    if(batch.next>D(dest,0x18) || batch.next>D(dest,0x40))goto done;
    if(p){
        if(!same)remember(p,&batch);
        __atomic_store_n(&p->busy,0,__ATOMIC_RELEASE);p=0;
    }
    result=commit(&batch,dest,scale);
done:
    if(p)__atomic_store_n(&p->busy,0,__ATOMIC_RELEASE);
    return result;
}
