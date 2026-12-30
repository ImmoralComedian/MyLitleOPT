#define M_CHANNEL 154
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

/* Exact incremental stable ordering of freshly evaluated job matrix rows.
 * Own implementation; no worker, clock, telemetry, or saved-game changes. */
#include <stdint.h>
#include <stddef.h>
typedef unsigned char Byte;
#define EXPORT __declspec(dllexport)
#define MAX_ROWS 4096
#define CACHE_SLOTS 64
#define I32(p,o) (*(const int32_t *)((const Byte *)(p)+(o)))
#define PTR(p,o) (*(Byte *const *)((const Byte *)(p)+(o)))
typedef struct {int64_t weight;int32_t count,group,job;int16_t rank;Byte flags,pad;} Row;
typedef struct {int64_t weight;int32_t count;uint32_t priority;} Key;
_Static_assert(sizeof(Key)==16 && sizeof(Row)==24 && offsetof(Row,rank)==20,"matrix sizes");
typedef struct {uint32_t id;int32_t begin,count;} Range;
typedef struct {uint32_t id;uint16_t count,identity;} Header148;
typedef struct {Header148 meta;Key keys[MAX_ROWS];uint16_t order[MAX_ROWS];} Cache;
static Byte *image;
/* A lane owns disjoint slots in both classes and one scratch area. Only
 * numeric keys and indices persist. The new rows are always read afresh.
 * No game callbacks or blocking inside a lane. */
#define M145_LANES 32
typedef struct {
    _Alignas(64) uint32_t busy;
    Byte changed[MAX_ROWS];
    uint16_t retained[MAX_ROWS],dirty[MAX_ROWS],temporary[MAX_ROWS];
    Row output[MAX_ROWS];
} Lane;
static Lane lanes[M145_LANES];
static Cache caches[CACHE_SLOTS];
/* Keep a larger set of compact numeric orders for small ranges.
 * The same lane protects an entry for its entire lifetime. When a job
 * changes size, the complete key set is checked in the chosen class. */
#define SMALL148 512
#define BUCKETS148 1024u
typedef struct {Header148 meta;Key keys[SMALL148];uint16_t order[SMALL148];} Small148;
typedef struct {Header148 *meta;Key *keys;uint16_t *order;} View148;
static Small148 small148[BUCKETS148];
/* Distinct small ranges can refresh their orders concurrently.
 * The low bits choose the lane. No cache key can acquire two lanes. */
#define SMALL_LANES148 128u
typedef struct {
    _Alignas(64) uint32_t busy;
    Byte changed[SMALL148];
    uint16_t retained[SMALL148],dirty[SMALL148],temporary[SMALL148];
    Row output[SMALL148];
} SmallLane148;
typedef struct {
    uint32_t *busy;
    Byte *changed;
    uint16_t *retained,*dirty,*temporary;
    Row *output;
} Scratch148;
static SmallLane148 work148[SMALL_LANES148];
_Static_assert(BUCKETS148%SMALL_LANES148==0 && CACHE_SLOTS%M145_LANES==0,"cache ownership");
static inline Scratch148 scratch148(unsigned n,unsigned hash){
    if(n<=SMALL148){
        SmallLane148 *p=&work148[hash%SMALL_LANES148];
        return (Scratch148){&p->busy,p->changed,p->retained,p->dirty,p->temporary,p->output};
    }
    Lane *p=&lanes[hash%M145_LANES];
    return (Scratch148){&p->busy,p->changed,p->retained,p->dirty,p->temporary,p->output};
}
static inline View148 view148(unsigned n,unsigned hash){
    if(n<=SMALL148){
        Small148 *p=&small148[hash&(BUCKETS148-1)];
        return (View148){&p->meta,p->keys,p->order};
    }
    Cache *p=&caches[hash&(CACHE_SLOTS-1)];
    return (View148){&p->meta,p->keys,p->order};
}


EXPORT unsigned configure(Byte *base) {
    if(image && image!=base)return 0;
    image=base;return 1;
}

static void original(Byte *workspace) {
    ((void (*)(Byte *))(image+0xc46a60))(workspace);
}

/* Load rank and flags as a single word on x64, ignoring padding.
 * All negative ranks sort last, preserving their original order. */
static inline Key key(const Row *r){
    uint32_t word;
    __builtin_memcpy(&word,(const Byte *)r+20,4);
    if(word&0x8000u)return (Key){0,0,0};
    return (Key){r->weight,r->count,(word&0x27fffu)+1u};
}
static inline unsigned equal(Key a,Key b){
    return a.weight==b.weight && a.count==b.count && a.priority==b.priority;
}
static inline unsigned before(const Key *current,uint16_t a,uint16_t b){
    Key x=current[a],y=current[b];
    if(x.priority!=y.priority)return x.priority>y.priority;
    if(x.weight!=y.weight)return x.weight>y.weight;
    if(x.count!=y.count)return x.count<y.count;
    return a<b;
}

static void merge(const Key *current,const uint16_t *a,unsigned na,const uint16_t *b,unsigned nb,uint16_t *out) {
    unsigned i=0,j=0,k=0;
    /* Retained and dirty lists may have a very different length.
     * Predictable branches are cheaper for highly skewed merges. */
    if(na>4*nb || nb>4*na){
        while(i<na && j<nb)out[k++]=before(current,a[i],b[j])?a[i++]:b[j++];
    }else while(i<na && j<nb){
        uint16_t x=a[i],y=b[j];
        unsigned left=before(current,x,y);
        out[k++]=left?x:y;i+=left;j+=1-left;
    }
    while(i<na)out[k++]=a[i++];
    while(j<nb)out[k++]=b[j++];
}

static void sort_short_runs(const Key *current,uint16_t *dirty,unsigned n) {
    /* Sort bounded small runs in place, then merge them. This avoids five
     * full passes over tiny runs while retaining the exact index comparator. */
    for(unsigned start=0;start<n;start+=32){
        unsigned end=start+32<n?start+32:n;
        for(unsigned i=start+1;i<end;i++){
            uint16_t value=dirty[i];unsigned at=i;
            while(at>start && before(current,value,dirty[at-1])){dirty[at]=dirty[at-1];at--;}
            dirty[at]=value;
        }
    }
 }
static __attribute__((noinline)) uint16_t *sort_dirty(Scratch148 *l,const Key *current,unsigned n) {
    uint16_t *dirty=l->dirty,*other=l->temporary;
    sort_short_runs(current,dirty,n);
    for(unsigned width=32;width<n;width*=2){
        for(unsigned start=0;start<n;start+=2*width){
            unsigned middle=start+width<n?start+width:n;
            unsigned end=middle+width<n?middle+width:n;
            merge(current,dirty+start,middle-start,dirty+middle,end-middle,other+start);
        }
        uint16_t *swap=dirty;dirty=other;other=swap;
    }
    return dirty;
}
/* A cached permutation can be almost sorted even when every key
 * changed. Build a strictly ordered subsequence using current keys only.
 * If the next index belongs before the last one and fits after the
 * penultimate one, move the last one to the residual run. Otherwise
 * move the new one. Exactly one distinct index leaves the run per
 * inversion. Nothing is published or changed on an abandoned attempt. */
static __attribute__((noinline)) int repair148(Scratch148 *l,const Key *keys,uint16_t *order,unsigned n,unsigned first){
    unsigned kept=first,rest=0;
    for(unsigned i=0;i<first;i++)l->retained[i]=order[i];
    for(unsigned i=first;i<n;i++){
        uint16_t x=order[i];
        if(!before(keys,x,l->retained[kept-1])){
            l->retained[kept++]=x;
            continue;
        }
        if(rest>=n/16u)return 0;
        if(kept==1 || before(keys,l->retained[kept-2],x)){
            l->temporary[rest++]=l->retained[kept-1];
            l->retained[kept-1]=x;
        }else l->temporary[rest++]=x;
    }
    /* Only now may we overwrite the original dirty list. */
    for(unsigned i=0;i<rest;i++)l->dirty[i]=l->temporary[i];
    uint16_t *sorted=rest>1?sort_dirty(l,keys,rest):l->dirty;
    merge(keys,l->retained,kept,sorted,rest,order);
    return 1;
}
/* Sort the tail of a large, disjoint job workspace while the caller owns
   the front. Keys and a stable permutation only. No worker reads a Row,
   a live pointer, a cache lane or a parent stack. No wait on completion. */
/* Branchless prefix check when the previous order is reusable.
   Negative ranks still have the single canonical all-zero key. */
static inline uint64_t m_diff(const Row *r,const Key *k){
    uint32_t word;
    __builtin_memcpy(&word,(const Byte *)r+20,4);
    uint64_t use=(uint64_t)((word>>15)&1u)-1u;
    return (((uint64_t)r->weight&use)^(uint64_t)k->weight)|
           (((uint32_t)r->count&(uint32_t)use)^(uint32_t)k->count)|
           ((((word&0x27fffu)+1u)&(uint32_t)use)^k->priority);
}

static inline MU m_prefix(const Row *rows,const Key *keys,MU n){
    MU i=0;
    for(;i+4<=n;i+=4){
        uint64_t diff=m_diff(rows+i,keys+i)|m_diff(rows+i+1,keys+i+1)|
            m_diff(rows+i+2,keys+i+2)|m_diff(rows+i+3,keys+i+3);
        if(diff)break;
    }
    return i;
}
enum { MJobs=8, MWidth=4, MMinimum=768 };
typedef struct {
    _Alignas(64) MU state,n,second;
    Key keys[MAX_ROWS];
    uint16_t left[MAX_ROWS],right[MAX_ROWS];
    Row result[MAX_ROWS];
} MJob;
typedef struct { MJob *job;MU index; } MLease;
/* 181. Stable projection of already ascending dirty indices. All ranks
   outside the compact domain keep the ordinary comparison sort. Splitting
   by exact priority preserves every secondary comparison and input tie.
   Scratch is owned by the lane, or is a worker's private pair of arrays. */
static inline unsigned bucket181(uint32_t p){
    if(!p)return 64;
    p--;
    return (p&~0x2001fu)?65u:31u-(p&31u)+(p&0x20000u?0u:32u);
}
static __attribute__((noinline)) uint16_t *priority181(Scratch148 *l,const Key *keys,unsigned n,const MU *state){
    if(n<128)return sort_dirty(l,keys,n);
    /* A homogeneous priority cannot benefit from the histogram. This
       prediction only chooses the algorithm, never an ordering. */
    uint32_t first=keys[l->dirty[0]].priority;
    if(first){
        unsigned i=1;
        while(i<8&&keys[l->dirty[i]].priority==first)i++;
        if(i==8)return sort_dirty(l,keys,n);
    }
    uint16_t ends[65];
    for(unsigned b=0;b<65;b++)ends[b]=0;
    for(unsigned i=0;i<n;i++){
        unsigned b=bucket181(keys[l->dirty[i]].priority);
        if(b>=65)return sort_dirty(l,keys,n);
        ends[b]++;
    }
    if(ends[64]==n)return l->dirty;
    unsigned sum=0;
    for(unsigned b=0;b<65;b++){
        unsigned size=ends[b];
        if(size==n)return sort_dirty(l,keys,n);
        ends[b]=(uint16_t)sum;
        sum+=size;
    }
    if(state&&MLOAD(*state)==3)return 0;
    uint16_t *out=l->temporary;
    for(unsigned i=0;i<n;i++){
        uint16_t at=l->dirty[i];
        out[ends[bucket181(keys[at].priority)]++]=at;
    }
    unsigned start=0;
    for(unsigned b=0;b<64;b++){
        unsigned size=ends[b]-start;
        if(size>1){
            if(state&&MLOAD(*state)==3)return 0;
            Scratch148 part={0,0,0,out+start,l->dirty+start,0};
            uint16_t *sorted=sort_dirty(&part,keys,size);
            if(sorted!=out+start)for(unsigned j=0;j<size;j++)out[start+j]=sorted[j];
        }
        start=ends[b];
    }
    return out; /* Canonical negative ranks already have their final input order. */
}

static MJob m_jobs[MJobs];
static MQ m_hints[256];
static void m_sort(void *unused,void *arg){
    (void)unused;MJob *job=arg;
    if(MLOAD(job->state)==3){MSTORE(job->state,0);return;}
    for(MU i=0;i<job->n;i++)job->left[i]=(uint16_t)i;
    Scratch148 tmp={0,0,0,job->left,job->right,0};
    uint16_t *result=priority181(&tmp,job->keys,job->n,&job->state);
    if(!result){MSTORE(job->state,0);return;}
    job->second=result==job->right;
    m_inc(1);
    MU state=1;
    if(!__atomic_compare_exchange_n(&job->state,&state,2,0,__ATOMIC_RELEASE,__ATOMIC_RELAXED))
        MSTORE(job->state,0);
}
static MJob *m_dispatch(Row *rows,MU n,MU id){
    /* Warm incremental sorts are usually cheaper than copying. This
       sample can only opt out of scheduling, never authorize reuse. */
    MU slot=m_hash(id)&255;
    MQ hint=((MQ)id<<32)|n;
    for(MU i=0;i<6;i++){
        Key k=key(rows+(i*(n-1))/5);
        hint=(hint^k.weight^k.priority^((MQ)(MU)k.count<<32))*UINT64_C(0x9e3779b97f4a7c15);
    }
    if(__atomic_load_n(m_hints+slot,__ATOMIC_RELAXED)==hint ||
       __atomic_exchange_n(m_hints+slot,hint,__ATOMIC_RELAXED)==hint)return 0;
    /* Samples can only decline a speculative submission. A nondecreasing
       prefix needs no worker. The caller still evaluates every current key. */
    unsigned prefix=1;
    Key prev=key(rows);
    for(;prefix<32;prefix++){
        Key pair[2]={prev,key(rows+prefix)};
        if(before(pair,1,0))break;
        prev=pair[1];
    }
    if(prefix==32)return 0;
    for(MU i=0;i<MJobs;i++){
        MJob *job=&m_jobs[(slot+i)%MJobs];
        MU zero=0;
        if(!__atomic_compare_exchange_n(&job->state,&zero,4,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED))continue;
        job->n=n;
        for(MU j=0;j<n;j++)job->keys[j]=key(rows+j);
        m_inc(0);m_inc(4);
        MSTORE(job->state,1);
        if(m_submit(m_sort,job,0))return job;
        m_inc(5);MSTORE(job->state,0);return 0;
    }
    return 0;
}
__attribute__((noinline)) static MU m_start_jobs(MLease *pending,Range *ranges,Row *rows,int count,MNow *stamp){
    if(count<3||count>512||!m_now(stamp))return 0;
    int end=0;
    MQ total=0;
    for(int i=0;i<count;i++){
        if(ranges[i].begin<end)return 0;
        end=ranges[i].begin+ranges[i].count;
        if(ranges[i].count>32&&ranges[i].count<=MAX_ROWS)total+=ranges[i].count;
    }
    if(total<3*MMinimum)return 0;
    MU scheduled=0;
    MQ left=total;
    for(int i=count-1;i>0&&scheduled<MWidth;i--){
        Range r=ranges[i];
        if(r.count<=32||r.count>MAX_ROWS)continue;
        left-=r.count;
        if(3*left<total)break;
        if(r.count<MMinimum)continue;
        MJob *j=m_dispatch(rows+r.begin,r.count,r.id);
        if(j)pending[scheduled++]=(MLease){j,(MU)i};
    }
    return scheduled;
}
static int m_collect(MJob *job,Row *rows,const MNow *stamp){
    MU expected=1;
    if(__atomic_compare_exchange_n(&job->state,&expected,3,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE)){
        /* Late task owns cleanup. Its slot cannot be reused until then. */
        m_inc(2);return 0;
    }
    MNow current;
    int ok=expected==2&&m_now(&current)&&current.world==stamp->world&&current.day==stamp->day&&current.epoch==stamp->epoch;
    if(ok){
        const uint16_t *idx=job->second?job->right:job->left;
        for(MU j=0;j<job->n;j++)job->result[j]=rows[idx[j]];
        for(MU j=0;j<job->n;j++)rows[j]=job->result[j];
        m_inc(3);
    }else m_inc(2);
    MSTORE(job->state,0);return ok;
}

static int update(Row *rows,unsigned n,uint32_t id){
    /* Keep all original low bits to preserve lane and distinct-slot
     * guarantees even across unrelated id domains. */
    unsigned slot=(id^(id>>8)^(id>>16))&(CACHE_SLOTS-1);
    if(n<=SMALL148)slot|=id&(BUCKETS148-CACHE_SLOTS);
    Scratch148 scratch=scratch148(n,slot);
    Scratch148 *l=&scratch;
    uint32_t expected=0;
    if(!__atomic_compare_exchange_n(l->busy,&expected,1,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED))return 0;
    View148 view=view148(n,slot);
    Header148 *meta=view.meta;
    Key *keys=view.keys;
    uint16_t *order=view.order;
    unsigned reusable=meta->id==id && meta->count==n;
    unsigned nd=0,nr=0;
    if(!reusable){
        for(unsigned i=0;i<n;i++){
            keys[i]=key(rows+i);
            l->dirty[i]=(uint16_t)i;
        }
        nd=n;
    }else{
        /* No stores on an unchanged prefix until the first difference. */
        unsigned first=m_base&&n>=MMinimum?m_prefix(rows,keys,n):0;
        while(first<n && equal(key(rows+first),keys[first]))first++;
        if(first<n){
            for(unsigned j=0;j<first;j++)l->changed[j]=0;
            for(unsigned i=first;i<n;i++){
                Key value=key(rows+i);
                unsigned different=!equal(value,keys[i]);
                l->changed[i]=(Byte)different;
                if(different){
                    keys[i]=value;
                    l->dirty[nd++]=(uint16_t)i;
                }
            }
        }
    }
    if(nd){
        /* Predict only a permutation. Current keys are already complete.
         * A reusable slot holds every index once. The stable comparison
         * includes the input index, so proving all adjacent pairs proves
         * the unique total order even when weights or counts changed. */
        if(reusable && !meta->identity && nd*16u>=n){
            unsigned k=1;
            while(k<n && !before(keys,order[k],order[k-1]))k++;
            if(k==n)goto scatter148;
            /* A change near the beginning rarely leaves a useful run.
             * Skip the repair pass on churn and small edits. */
            if(nd*4u>=n && k>=8 && repair148(l,keys,order,n,k))goto scatter148;
        }
        unsigned j=1;
        while(j<n && !before(keys,(uint16_t)j,(uint16_t)(j-1)))j++;
        meta->identity=(uint16_t)(j==n);
        if(meta->identity){
            /* The next incremental update may still need these indices. */
            for(unsigned i=0;i<n;i++)order[i]=(uint16_t)i;
        }else{
            if(reusable && nd<n){
                for(unsigned i=0;i<n;i++)if(!l->changed[order[i]])l->retained[nr++]=order[i];
            }
            uint16_t *sorted=nd>1?priority181(l,keys,nd,0):l->dirty;
            if(!nr)for(unsigned i=0;i<nd;i++)order[i]=sorted[i];
            else merge(keys,l->retained,nr,sorted,nd,order);
        }
        meta->id=id;
        meta->count=(uint16_t)n;
    }
scatter148:
    if(!meta->identity){
        for(unsigned i=0;i<n;i++)l->output[i]=rows[order[i]];
        for(unsigned i=0;i<n;i++)rows[i]=l->output[i];
    }
    __atomic_store_n(l->busy,0,__ATOMIC_RELEASE);
    return 1;
}

static void single_original(Row *rows,Range range) {
    /* b397a0 reads only these three workspace fields. Preserve the original
     * allocator and sort for small/oversized matrices without caching. */
    uint64_t local[12]={0};range.begin=0;
    *(Range **)((Byte *)local+8)=&range;
    *(int32_t *)((Byte *)local+0x14)=1;
    *(Row **)((Byte *)local+0x50)=rows;
    original((Byte *)local);
}

static unsigned valid(Byte *workspace) {
    int count=I32(workspace,0x14),total=I32(workspace,0x5c);
    if(count<0 || total<0 || (count && !PTR(workspace,8)) || (total && !PTR(workspace,0x50)))return 0;
    const Range *r=(const Range *)PTR(workspace,8);
    for(int i=0;i<count;i++)if(r[i].begin<0 || r[i].count<0 ||
        r[i].begin>total || r[i].count>total-r[i].begin)return 0;
    return 1;
}

EXPORT void matrix_sort(Byte *workspace) {
    /* Such a valid workspace cannot contain a cache-sized range. Invalid
     * shapes already delegate to the original, so no cache lock is needed. */
    if(I32(workspace,0x5c)<=32){original(workspace);return;}
    if(!valid(workspace)){original(workspace);return;}
    Range *ranges=(Range *)PTR(workspace,8);Row *rows=(Row *)PTR(workspace,0x50);
    MLease pending[MWidth];MNow stamp;
    MU remain=m_base?m_start_jobs(pending,ranges,rows,I32(workspace,0x14),&stamp):0;
    for(int i=0;i<I32(workspace,0x14);i++) {
        if(remain&&pending[remain-1].index==(MU)i&&
           m_collect(pending[--remain].job,rows+ranges[i].begin,&stamp))continue;
        Range r=ranges[i];
        if(r.count<=1)continue;
        if(r.count<=32 || r.count>MAX_ROWS)single_original(rows+r.begin,r);
        else if(!update(rows+r.begin,(unsigned)r.count,r.id))single_original(rows+r.begin,r);
    }
}
int native_entry(void *module,unsigned reason,void *reserved){(void)module;(void)reason;(void)reserved;return 1;}
