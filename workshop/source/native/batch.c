#define M_CHANNEL 149
/* 173.0. Shared by nine independent DLLs. Initialization only before game
   start. No game address from a previous call is ever dereferenced.
   The worker owns a static record, never calls the engine or reads its clock.
   Only the foreground admission code below touches live objects. */
#include <stdint.h>
typedef unsigned char MByte;
typedef uint32_t MU;
typedef uint64_t MQ;
#define MX __declspec(dllexport)
#define MP(x,i) (*(MByte**)((MByte*)(x)+(i)))
#define MD(x,i) (*(MU*)((MByte*)(x)+(i)))
#define MLOAD(x) __atomic_load_n(&(x),__ATOMIC_ACQUIRE)
#define MSTORE(x,y) __atomic_store_n(&(x),(y),__ATOMIC_RELEASE)
typedef void (*MTask)(void *,void *);
typedef int (*MSubmit)(MTask,void *,void *);
typedef struct {MQ epoch,world;MU day,month;} MNow;
static MQ *m_epoch;
static MByte *m_base;
static MSubmit m_submit;
static _Alignas(64) MQ m_count[12];
static inline void m_inc(MU i){__atomic_fetch_add(m_count+i,1,__ATOMIC_RELAXED);}
MX MQ month173_stats(MU i){return i<12?MLOAD(m_count[i]):0;}
MX MU month173_bind(MByte *base_,MQ *epoch_,MSubmit queue_,MU channel){
    if(m_base||!base_||!epoch_||((uintptr_t)epoch_&7)||!queue_||channel!=M_CHANNEL)return 0;
    m_epoch=epoch_;m_submit=queue_;m_base=base_;return 173;
}
static inline MU m_hash(MQ a){a^=a>>29;a*=UINT64_C(0x9e3779b97f4a7c15);return (MU)(a^(a>>32));}
static inline int m_now(MNow *n){
    MByte *b=m_base;
    if(!b)return 0;
    MByte *w=MP(b,0x3359b98),*app=MP(b,0x335a3d8);
    if(!w||!app||app[0x180]||w[0xa0]!=1||MD(w,8)>=10||b[0x339b42b]||b[0x33502e0]||
       b[0x2a43207]||b[0x2a431f3]||b[0x2a43205]||!b[0x2a431f2])return 0;
    MU hour=MD(w,0xc0);
    if(hour<43800000u||hour>INT32_MAX)return 0;
    n->world=(uintptr_t)w;n->epoch=MLOAD(*m_epoch);
    n->day=(hour-43800000u)/24;n->month=n->day/30;
    return n->epoch!=0;
}
static inline MByte *m_resolve(MU db,MU id,MU off){
    MByte *reg=MP(m_base,db);MU slot=id&0xffffff;
    if(!reg||id==UINT32_MAX||!MP(reg,24)||MD(reg,32)>0x1000000||slot>=MD(reg,32))return 0;
    MByte *v=MP(MP(reg,24),16ull*slot+8);return v&&MD(v,off)==id?v:0;
}
static inline MByte *m_ai(MU id){
    MByte *c=m_resolve(0x335a1e8,id,0x20);
    return c&&c!=MP(m_base,0x3358118)&&!MD(c,0x361c)&&MP(c,0)==m_base+0x258c188?c:0;
}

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
    union { U16 slots[HASH_SLOTS]; U64 sums181[LIMIT_SOURCE]; }; U16 mapping[LIMIT_SOURCE], origins[LIMIT_SOURCE];
    U64 amounts[LIMIT_SOURCE];
    Ptr keys, values, source, metadata;
    U32 initial, next, count, hash_mask;
} Batch;
typedef struct {
    _Alignas(64) U32 busy; U32 valid,initial,count,next,cold,dense;
    U32 keys[LIMIT_DEST],types[LIMIT_SOURCE];
    U16 mapping[LIMIT_SOURCE];
    U16 group172[LIMIT_SOURCE], dest172[LIMIT_SOURCE];
    U32 groups172;
} SourcePlan;
/* Split numeric preparation between the engine's existing workers.
 * Select a preferred lane by stack region, never retain an address. This
 * hint has no correctness role. Each plan is leased, including on hits. */
enum { LANES171=16 };
/* Stack-region fingerprints are not addresses. They only pick a plan to
   try first. A collision, migrated job, or full directory is harmless:
   the plan must still be leased and verified against the entire input. */
static _Alignas(64) U32 hints181[LANES171];
static SourcePlan plans[LANES171][128];
static inline SourcePlan *lease171(U32 h,const Batch *call) {
    U64 k=((U64)call)>>16;
    U32 hint=(U32)(k*2654435761u)|0x80000000u;
    U32 lane=(hint>>15)&15;
    for(unsigned a=0;a<LANES171;a++){
        U32 slot=(lane+a)&(LANES171-1);
        U32 prev=__atomic_load_n(hints181+slot,__ATOMIC_RELAXED);
        if(prev==hint||(!prev && __atomic_compare_exchange_n(hints181+slot,&prev,hint,0,__ATOMIC_RELAXED,__ATOMIC_RELAXED))){
            lane=slot;break;
        }
    }
    for(unsigned a=0;a<2;a++){
        SourcePlan *p=&plans[(lane+a)&(LANES171-1)][h&127];
        U32 idle=0;
        if(__atomic_compare_exchange_n(&p->busy,&idle,1,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED))return p;
    }
    return 0;
}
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
/* A layout, never an address, selects this precomputed destination index.
   Only indices are shared. Source amounts still belong to the exact caller.
   Reordering cannot redirect a write to an unrelated modifier. */
#define M_CAP 512
typedef struct {
    U32 initial,mask;U16 keys[LIMIT_DEST],slots[HASH_SLOTS];
} MRow;
/* The foreground already indexed and validated this destination. Publish
   its completed slots under the same exclusive lease before plan() can
   edit the call-local hash table. No callback, pointer, or second build. */
enum { MFree=0, MUse=1, MReady=3, MBanks=M_CAP*2 };
_Static_assert(M_CAP>=128 && !(M_CAP&(M_CAP-1)) && M_CAP<=8192,"monthly bounds");
typedef struct {
    _Alignas(64) MU state,month,tag,day;
    MQ world,epoch;
    MRow row;
} MCell;
static MCell m_cells[MBanks];
static inline int m_take(MU *p,MU expected){
    return __atomic_compare_exchange_n(p,&expected,MUse,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED);
}
static inline MCell *m_at(MU month,MU hash){
    return m_cells+(month&1)*M_CAP+(hash&(M_CAP-1));
}
static inline MCell *m_read(const MNow *n,MU hash){
    MCell *c=m_at(n->month,hash);
    if(MLOAD(c->state)!=MReady||!m_take(&c->state,MReady))return 0;
    if(c->month==n->month&&c->tag==hash&&c->epoch==n->epoch&&c->world==n->world&&c->day<n->day)return c;
    MSTORE(c->state,MReady);return 0;
}
static inline void m_drop(MCell *c){MSTORE(c->state,MReady);}
static inline void m_hit(MCell *c){m_inc(3);m_drop(c);}
static inline MCell *m_offer(const MNow *n,MU hash){
    MCell *c=m_at(n->month+1,hash);
    MU state=MLOAD(c->state);
    if((state!=MFree&&state!=MReady)||!m_take(&c->state,state))return 0;
    if(state==MReady&&c->world==n->world&&c->epoch==n->epoch&&
       c->month==n->month+1&&c->day<=n->day){
        /* First complete owner wins collisions, not the most recent writer. */
        m_drop(c);return 0;
    }
    c->month=n->month+1;c->world=n->world;c->epoch=n->epoch;c->day=n->day;c->tag=hash;
    return c;
}
static int m_index(Batch *b){
    MNow n;if(b->initial<16||!m_now(&n))return index_destination(b);
    MU mask=(1u<<(32-__builtin_clz(2*(b->initial+b->count)-1)))-1;
    /* The fingerprint is independent of row order. It locates a candidate.
       Type/extent checks below are still mandatory before any writes. */
    MU signature=0;
    for(MU i=0;i<b->initial;i++){
        MU t=D(b->keys,4ull*i);
        signature+=t*(t+193u);
    }
    MU hash=m_hash(((MQ)signature<<32)^b->initial^mask);
    MCell *c=m_read(&n,hash);
    if(c){
        MRow *r=&c->row;
        int valid=r->initial==b->initial&&r->mask==mask;
        MU match=0;
        /* Four zero-extended 16-bit indices must match both uncompressed
           sources. Tail rows still use the same full 32-bit identity. */
        for(;valid&&match+4<=b->initial;match+=4){
            const Ptr vals=b->values+16ull*match;
            __m128i tags=_mm_set_epi32(D(vals,56),D(vals,40),D(vals,24),D(vals,8));
            __m128i keys=_mm_loadu_si128((const __m128i *)(b->keys+4ull*match));
            __m128i old=_mm_loadl_epi64((const __m128i *)(r->keys+match));
            __m128i ids=_mm_unpacklo_epi16(old,_mm_setzero_si128());
            valid=_mm_movemask_epi8(_mm_and_si128(_mm_cmpeq_epi32(keys,tags),_mm_cmpeq_epi32(keys,ids)))==65535;
        }
        for(MU i=match;valid&&i<b->initial;i++){
            MU type=D(b->keys,4ull*i);
            valid=type==r->keys[i]&&type==D(b->values,16ull*i+8);
        }
        if(valid){
            b->hash_mask=mask;
            for(MU i=0;i<=mask;i++)b->slots[i]=r->slots[i];
            m_hit(c);return 1;
        }
        /* Rebind a permutation by immutable type. Never use a stale
           ordinal or rebuild the amounts. Preserve the original index. */
        if(r->initial==b->initial&&r->mask==mask){
            U16 current[LIMIT_DEST];MU i;
            for(i=0;i<r->initial;i++)current[i]=0;
            for(i=0;i<r->initial;i++){
                MU t=D(b->keys,4ull*i),p=(t*2654435761u)&mask;
                if(t>65535||D(b->values,16ull*i+8)!=t)break;
                while(r->slots[p]&&r->keys[r->slots[p]-1]!=t)p=(p+1)&mask;
                if(!r->slots[p]||current[r->slots[p]-1])break;
                current[r->slots[p]-1]=(U16)(i+1);
            }
            if(i==r->initial){
                b->hash_mask=mask;
                /* The lease is exclusive. Keep this binding for later
                   readers of the same forecast in its destination month. */
                for(i=0;i<=mask;i++){
                    U16 slot=r->slots[i]?current[r->slots[i]-1]:0;
                    b->slots[i]=slot;r->slots[i]=slot;
                }
                for(i=0;i<r->initial;i++)r->keys[i]=(U16)D(b->keys,4ull*i);
                m_hit(c);return 1;
            }
        }
        m_drop(c);
    }
    if(!index_destination(b))return 0;
    c=m_offer(&n,hash);
    if(c){
        MRow *r=&c->row;r->initial=b->initial;r->mask=mask;
        for(MU i=0;i<b->initial;i++)r->keys[i]=(U16)D(b->keys,4ull*i);
        for(MU i=0;i<=mask;i++)r->slots[i]=b->slots[i];
        m_inc(0);m_inc(1);m_inc(6);
        m_drop(c);
    }
    return 1;
}

__attribute__((noinline)) static int plan(Batch *b,I64 scale,U32 allow,U32 exclude){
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
/* Compile once per leased, dense plan. For an existing destination
   each term is rounded separately. The addition itself is uint64 modulo
   2^64. No observer can see intermediate values within this numeric loop.
   Insertion, metadata flags, sparse filters and callbacks stay ordered. */
static void compile172(SourcePlan *p){
    U16 first[LIMIT_DEST];
    p->groups172=0;
    if(!p->dense || p->count<8 || p->count<2*p->initial)return;
    for(U32 i=0;i<p->count;i++)first[p->mapping[i]]=SKIP;
    U32 n=0;
    for(U32 i=0;i<p->count;i++){
        U16 at=p->mapping[i];
        if(first[at]==SKIP){first[at]=(U16)n;p->dest172[n++]=at;}
        p->group172[i]=first[at];
    }
    if(n*2<=p->count)p->groups172=n;
}
static void merge172(const SourcePlan *p,Batch *b){
    /* matching() validated each term. The call-local index is now dead. */
    U32 groups=p->groups172;
    if(groups==1){
        U64 total=0;
        for(U32 i=0;i<b->count;i++)total+=b->amounts[i];
        Q(b->values,16ull*p->dest172[0])+=total;
        return;
    }
    /* Each term has already been rounded and checked. Fold into
       call-local unsigned accumulators; publish in first-seen order.
       The hash slots are dead on this path and no lease is shared. */
    U64 *sums=b->sums181;
    for(U32 i=0;i<groups;i++)sums[i]=0;
    for(U32 i=0;i<b->count;i++)sums[p->group172[i]]+=b->amounts[i];
    for(U32 i=0;i<groups;i++)Q(b->values,16ull*p->dest172[i])+=sums[i];
}
static int matching(SourcePlan *p,Batch *b,U32 allow,U32 exclude,I64 scale){
    if(!p->valid || p->initial!=b->initial || p->count!=b->count)return 0;
    if(!p->dense&&D(b->source,16ull*(b->count-1)+8)!=p->types[b->count-1])return 0;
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
    if(p->dense){
        /* No stores until all types, flags, metadata and amounts are checked.
         * shape() verified the two capacities and non-overlapping arrays.
         * No retaining or sharing source values between calls. */
        U32 changed=b->count,changed_type=0;
        for(U32 j=0;j<b->count;j++){
            Ptr from=b->source+16ull*j;
            U32 type=D(from,8);
            if(type!=p->types[j]){
                if(changed!=b->count||type>=65536)return 0;
                changed=j;changed_type=type;
            }
            U32 flags=D(b->metadata,0xb0ull*type+0x9c);
            if(!(flags&allow)||(flags&exclude))return 0;
            I64 value=(I64)Q(from,0);
            if(scale!=100000&&!ordinary(value))return 0;
            b->amounts[j]=scale==100000?(U64)value:(U64)((value*scale)/100000);
        }
        /* Repair a single edited source slot only if the new key belongs
           to this exact verified destination. No arithmetic extrapolation. */
        if(changed!=b->count){
            U32 at=0;
            __m128i wanted=_mm_set1_epi32((int)changed_type);
            for(;at+4<=b->initial;at+=4){
                __m128i got=_mm_loadu_si128((const __m128i *)(p->keys+at));
                U32 mask=(U32)_mm_movemask_epi8(_mm_cmpeq_epi32(got,wanted));
                if(mask){at+=__builtin_ctz(mask)>>2;break;}
            }
            while(at<b->initial&&p->keys[at]!=changed_type)at++;
            if(at==b->initial)return 0;
            p->mapping[changed]=(U16)at;
            p->types[changed]=changed_type;p->groups172=0;
        }
        return 2;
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
    p->dense=b->initial==b->next;
    for(U32 i=0;i<b->initial;i++)p->keys[i]=D(b->keys,4ull*i);
    for(U32 i=0;i<b->count;i++){
        p->types[i]=D(b->source,16ull*i+8);
        p->mapping[i]=b->mapping[i];
        if(b->mapping[i]==SKIP)p->dense=0;
    }
    compile172(p);p->valid=1;
}
/* Direct mapping only after an exact check of both increasing ID
 * intervals, the destination value tags and the current metadata. No
 * stored pointers, publication or writes to game data during planning. */
__attribute__((noinline)) static int linear148(Batch *b,I64 scale,U32 allow,U32 exclude){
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
    U32 h=batch.initial*17+batch.count*13;
    /* Stable for the same layout on different owners and workers.
       The slot is only a hint. matching() always rechecks all keys, flags and IDs. */
    U32 first=D(batch.source,8),last=D(batch.source,16ull*(batch.count-1)+8);
    if(batch.initial){
        first=D(batch.keys,0);last=D(batch.keys,4ull*(batch.initial-1));
    }
    h^=first^(first>>6)^(first>>12)^(last*131u)^(exclude*9u);
    /* A hint for mixed source layouts only. Every key, value tag and
       flag is checked again by matching; collisions only cost a miss. */
    U32 center=batch.count/2;
    U32 salt=D(batch.source,16ull*center+8);
    h^=(salt*2654435761u)>>24;
    /* Different allowed classes can produce different SKIP slots for the
       very same layout. Partition by the effective mask. This hint never
       bypasses verification of the full destination, source IDs or flags. */
    h^=(allow*2654435761u)>>24;
    SourcePlan *p=lease171(h,&batch);U32 result=0;
    if(p&&p->cold>=8){
        if(++p->cold>=40)p->cold=0;
        __atomic_store_n(&p->busy,0,__ATOMIC_RELEASE);p=0;
    }
    int same=p ? matching(p,&batch,allow,exclude,scale) : 0;
    if(same==2){
        /* Exact existing destinations, no insertion or metadata mutation.
           Destination cannot overlap source. Preserve duplicate add order. */
        if(p->groups172)merge172(p,&batch);
        else {
            U32 i=0;
            for(;i+2<=batch.count;i+=2){
                U32 a=p->mapping[i],b=p->mapping[i+1];
                Q(batch.values,16ull*a)+=batch.amounts[i];
                Q(batch.values,16ull*b)+=batch.amounts[i+1];
            }
            if(i<batch.count)Q(batch.values,16ull*p->mapping[i])+=batch.amounts[i];
        }
        p->cold=0;result=3;goto done;
    }
    if(same){
        batch.next=p->next;
    }else{
        if(!linear148(&batch,scale,allow,exclude)&&
           (!(m_base?m_index(&batch):index_destination(&batch)) || !plan(&batch,scale,allow,exclude)))goto done;
    }
    if(batch.next>D(dest,0x18) || batch.next>D(dest,0x40))goto done;
    if(p){
        if(!same){remember(p,&batch);p->cold++;}else p->cold=0;
        __atomic_store_n(&p->busy,0,__ATOMIC_RELEASE);p=0;
    }
    result=commit(&batch,dest,scale);
done:
    if(p)__atomic_store_n(&p->busy,0,__ATOMIC_RELEASE);
    return result;
}
