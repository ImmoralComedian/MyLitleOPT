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
        unsigned first=0;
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
            uint16_t *sorted=nd>1?sort_dirty(l,keys,nd):l->dirty;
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
    for(int i=0;i<I32(workspace,0x14);i++) {
        Range r=ranges[i];
        if(r.count<=1)continue;
        if(r.count<=32 || r.count>MAX_ROWS)single_original(rows+r.begin,r);
        else if(!update(rows+r.begin,(unsigned)r.count,r.id))single_original(rows+r.begin,r);
    }
}
int native_entry(void *module,unsigned reason,void *reserved){(void)module;(void)reason;(void)reserved;return 1;}
