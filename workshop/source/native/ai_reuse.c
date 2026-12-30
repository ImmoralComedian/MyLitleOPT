#define M_CHANNEL 148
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

/* Immutable after private preflight, before workers. */
static unsigned omit169,chosen169;
__declspec(dllexport) unsigned choices169(unsigned mask) {
    if(chosen169||mask>=16u)return 0;
    omit169=mask;chosen169=1;return 1;
}
#define OFF40 (omit169 & 1u)
#define OFF41 (omit169 & 2u)
#define OFF42 (omit169 & 4u)
#define OFF43 (omit169 & 8u)
/* Exact numerical snapshots and pass-local military distance sharing.
   No script results, RNG or game objects are retained across planning passes. */
#include <stdint.h>
#include <stddef.h>
typedef unsigned char B;
#define API __declspec(dllexport)
#define P(p,o) (*(B **)((B *)(p)+(o)))
#define U(p,o) (*(uint32_t *)((B *)(p)+(o)))
#define I(p,o) (*(int32_t *)((B *)(p)+(o)))
#define Q(p,o) (*(int64_t *)((B *)(p)+(o)))
#define FN(r,t) ((t)(image+(r)))
static B *image;
static unsigned (*thread_id)(void);
int native_entry(void *m,unsigned reason,void *reserved){return 1;}
API unsigned configure(B *base,unsigned (*tid)(void)){
    if(!base || !tid || (image && image!=base))return 0;
    image=base;thread_id=tid;return 1;
}
#ifdef MLO_AI_FIXTURE
static unsigned metrics[3];
API unsigned fixture_metric(unsigned i){return i<3?metrics[i]:0;}
#define MISS(i) (__atomic_fetch_add(&metrics[i],1,__ATOMIC_RELAXED))
#else
#define MISS(i) ((void)0)
#endif
enum {RESOURCES=128,SCORES=256,THREADS=16,TARGETS=2048,SEARCHES=8,THREATS=1024};
typedef struct {unsigned busy,valid,n,special;uint64_t hash;unsigned count;B indices[RESOURCES];int64_t defines[4],values[RESOURCES][7],result;} Score;
static Score scores[SCORES];
static const unsigned define_rvas[4]={0x3398bc0,0x3398bd0,0x3398bd8,0x3398bc8};
typedef int64_t *(*ScoreFn)(B *,int64_t *,B *,B *,B *);
static int64_t *score_original(B *plan,int64_t *out,B *economy,B *produce,B *upkeep){
    MISS(0);return FN(0xc647f0,ScoreFn)(plan,out,economy,produce,upkeep);
}
static uint64_t mix(uint64_t h,uint64_t v){return (h^v)*0x100000001b3ull;}
API int64_t *resource_score(B *plan,int64_t *out,B *economy,B *produce,B *upkeep){
    if(OFF40)return score_original(plan,out,economy,produce,upkeep);
    int n=I(P(economy,0x20),12),special_n=I(plan,0x7c);
    if(n<0 || n>RESOURCES || special_n<0 || special_n>256)
        return score_original(plan,out,economy,produce,upkeep);
    int64_t *vectors[7];
    for(unsigned k=0;k<5;k++)vectors[k]=(int64_t *)P(P(economy,k*32),0);
    vectors[5]=(int64_t *)P(P(produce,0),0);vectors[6]=(int64_t *)P(P(upkeep,0),0);
    unsigned special=0;
    for(int i=0;i<special_n;i++){
        int id=I(P(P(plan,0x70),i*8),8);
        if(id<0 || id>=n)return score_original(plan,out,economy,produce,upkeep);
        if(vectors[5][id]>0){special=1;break;}
    }
    uint64_t h=mix(mix(0xcbf29ce484222325ull,n),special);
    int64_t defines[4];
    for(unsigned k=0;k<4;k++){defines[k]=Q(image,define_rvas[k]);h=mix(h,defines[k]);}
    /* A resource with zero production AND zero upkeep contributes exactly zero.
       Do not read its five country values or retain them as dependencies. */
    /* 145. Preserve ascending resource order, including for the exact
       collision check. Zero rows have no dependency on the country values. */
    B indices[RESOURCES];unsigned count=0;
    /* Four independent integer chains avoid serializing seven loads and
       multiplies per resource. This selects a candidate only. Count, IDs,
       every active cell and all defines are still checked exactly. */
    uint64_t h1=h^1,h2=h^2,h3=h^3;
    for(int i=0;i<n;i++)if(vectors[5][i] || vectors[6][i]){
        indices[count++]=(B)i;
        h=mix(mix(h,(unsigned)i),vectors[0][i]);
        h1=mix(mix(h1,vectors[1][i]),vectors[2][i]);
        h2=mix(mix(h2,vectors[3][i]),vectors[4][i]);
        h3=mix(mix(h3,vectors[5][i]),vectors[6][i]);
    }
    h=mix(mix(h,h1),mix(h2,h3));
    Score *s=&scores[(h^(h>>32))&(SCORES-1)];unsigned idle=0;
    if(!__atomic_compare_exchange_n(&s->busy,&idle,1,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED))
        return score_original(plan,out,economy,produce,upkeep);
    unsigned equal=s->valid && s->hash==h && s->n==(unsigned)n && s->special==special;
    for(unsigned k=0;equal && k<4;k++)equal=s->defines[k]==defines[k];
    if(equal&&s->count!=count)equal=0;
    if(equal){
        uint64_t delta=0;
        for(unsigned j=0;j<count;j++){
            unsigned i=indices[j];
            delta|=s->indices[j]^i;
            for(unsigned k=0;k<7;k++)delta|=(uint64_t)s->values[j][k]^(uint64_t)vectors[k][i];
        }
        equal=delta==0;
    }
    if(!equal){
        s->count=count;
        for(unsigned k=0;k<4;k++)s->defines[k]=defines[k];
        for(unsigned j=0;j<count;j++){
            unsigned i=indices[j];s->indices[j]=(B)i;
            for(unsigned k=0;k<7;k++)s->values[j][k]=vectors[k][i];
        }
        s->result=*score_original(plan,out,economy,produce,upkeep);
        s->hash=h;s->n=n;s->special=special;s->valid=1;
    }
    *out=s->result;__atomic_store_n(&s->busy,0,__ATOMIC_RELEASE);return out;
}
typedef struct {B *country,*exception,*start;int64_t power;unsigned special,flags,cloak;int maximum;} Key;
typedef struct {Key key;uint32_t subject181,owner181,origin181;int result;} Search;
typedef struct {B *country,*system;int cloak;unsigned force,valid,has_true,has_false;int64_t min_true,max_false;} Threat;
/* M055. Numeric layout index. The former arena bound still applies. No change
   to the engine contract, pass root, thread owners or native fallback. */
#include <emmintrin.h>
enum { GRIDS171=96, SPAN171=TARGETS*4, BUCKETS181=256 };
typedef struct {uint32_t present,id,dist;} Row181;
_Static_assert(sizeof(Row181)==12,"three fields per map row");
_Static_assert(SPAN171<=UINT16_MAX&&GRIDS171<=UINT8_MAX,"index range");
typedef struct {unsigned n,entries,next,base,count,tag,probe;Search searches[SEARCHES];} Grid171;
typedef struct {unsigned touched_count,depth,busy,hot,victim,threat_busy,nested,cold,miss_threat;
    uint16_t refs181[THREATS];Threat threats[THREATS];unsigned cursor,used,pressure172;
    B aliases[BUCKETS181];
    Grid171 grid[GRIDS171];
    Row181 next181[SPAN171],mask181[SPAN171];
    uint16_t filled181[SPAN171];int distances[SEARCHES][SPAN171];} Frame;

static void reset171(Frame *f);
/* Keep the directory out of the large distance tables. Ownership is
 * acquired per planning pass and released only after all pointers clear. */
static Frame frames[THREADS];
typedef struct {_Alignas(64) unsigned tid;} A145Owner;
static A145Owner a145_owners[THREADS];
static unsigned slot145(unsigned tid,unsigned offset){
    (void)tid;return offset;
}
static Frame *current(unsigned tid){
    if(!tid)return 0;
    for(unsigned i=0;i<THREADS;i++){
        unsigned j=slot145(tid,i);
        if(__atomic_load_n(&a145_owners[j].tid,__ATOMIC_ACQUIRE)==tid)return &frames[j];
    }
    return 0;
}
_Static_assert(THREATS==1024,"threat slot range");
static void forget145(Frame *f){
    /* Each active slot is registered once when first used in this pass. */
    for(unsigned j=0;j<f->touched_count;j++){
        Threat *t=f->threats+f->refs181[j];t->valid=0;t->country=0;t->system=0;
    }
    f->touched_count=0;f->miss_threat=0;
}

API void military_pass(B *planner){
    unsigned tid=thread_id();Frame *f=current(tid);
    if(!tid){FN(0xd1f510,void (*)(B *))(planner);return;}
    if(f){
        f->nested=1;f->depth++;FN(0xd1f510,void (*)(B *))(planner);f->depth--;reset171(f);
        forget145(f);
        return;
    }
    for(unsigned i=0;i<THREADS;i++){
        unsigned idle=0;
        unsigned j=slot145(tid,i);
        if(__atomic_compare_exchange_n(&a145_owners[j].tid,&idle,tid,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED)){f=&frames[j];break;}
    }
    if(!f){FN(0xd1f510,void (*)(B *))(planner);return;}
    f->depth=1;f->busy=0;f->nested=0;f->cold=0;f->threat_busy=0;
    FN(0xd1f510,void (*)(B *))(planner);
    reset171(f);forget145(f);
f->depth=0;__atomic_store_n(&a145_owners[f-frames].tid,0,__ATOMIC_RELEASE);
}
typedef B (*ThreatFn)(B *,int64_t *,int,B *,B);
static B threat_original(B *country,int64_t *power,int cloak,B *system,B force){
    MISS(2);return FN(0xcb8450,ThreatFn)(country,power,cloak,system,force);
}
/* For strictly positive power the original query either accepts independent of
   power, or compares it with the SAME hostile sum. Zero has a separate branch.
   Reuse only proven sides of that threshold; unknown intervals call the engine. */
static inline int threat_key181(const Threat *t,B *country,B *system,int cloak,B force){
    return t->valid&&t->country==country&&t->system==system&&t->cloak==cloak&&t->force==force;
}
API B system_threat(B *country,int64_t *power,int cloak,B *system,B force){
    Frame *f=current(thread_id());
    if(!f||f->depth!=1||f->threat_busy||f->nested||!power||*power<=0)
        return threat_original(country,power,cloak,system,force);
    if(f->miss_threat>=1024){
        /* Sustained scan with no key reuse. Try again after a bounded
           interval and block nested callbacks throughout the native call. */
        if(++f->miss_threat==4096)f->miss_threat=0;
        f->threat_busy=1;B result=threat_original(country,power,cloak,system,force);f->threat_busy=0;
        return result;
    }
    int64_t value=*power;
    /* Regular strides between systems need good dispersion. Ten mixed bits
       select a candidate. Only exact identity and a proven threshold authorize reuse. */
    unsigned h=(unsigned)(((uintptr_t)system>>4)+((uintptr_t)country>>6));
    unsigned bin=(h+((unsigned)cloak*31u+force))*UINT32_C(2654435761)>>22;
    Threat *t=f->threats+bin;
    if(!threat_key181(t,country,system,cloak,force)){
        /* Probe the adjacent lane once. On a third collision preserve the
           first occupant rather than letting a cyclic walk erase both. */
        if(t->valid){
            bin^=1u;t=f->threats+bin;
            if(threat_key181(t,country,system,cloak,force)){f->miss_threat=0;goto accepted;}
        }
        if(!t->valid)f->refs181[f->touched_count++]=(uint16_t)bin;
        t->country=country;t->system=system;t->cloak=cloak;t->force=force;
        t->has_true=0;t->has_false=0;t->valid=1;
        f->miss_threat++;
    }else{
        f->miss_threat=0;
    }
accepted:
    if(t->has_true&&value>=t->min_true)return 1;
    if(t->has_false&&value<=t->max_false)return 0;
    f->threat_busy=1;B result=threat_original(country,power,cloak,system,force);f->threat_busy=0;
    if(f->nested)return result;
    if(result){t->min_true=value;t->has_true=1;}else{t->max_false=value;t->has_false=1;}
    return result;
}

typedef int (*DistanceFn)(B *,B *,int64_t *,unsigned,B *,int);
static int distance_original(B *ctx,B *start,int64_t *power,unsigned cloak,B *map,int maximum){
    MISS(1);return FN(0xf82320,DistanceFn)(ctx,start,power,cloak,map,maximum);
}
static unsigned same_key(const Key *a,const Key *b){
    return a->country==b->country && a->exception==b->exception && a->start==b->start &&
        a->power==b->power && a->special==b->special && a->flags==b->flags &&
        a->cloak==b->cloak && a->maximum==b->maximum;
}
/* Strict input image for a *complete* search. Occupied rows require the
   original marker byte, the full target ID and an unset (-1) destination.
   Padding and the ID/result of empty rows have no meaning. The index hash
   below may miss an old layout but can never authorize a cached result. */
static inline unsigned probe181(const B *p){return p[0]?U(p,4):UINT32_MAX;}
static inline unsigned tag181(const B *rows,unsigned n,unsigned count){
    unsigned h=n*65537u+count;
    h=h*31u+probe181(rows);
    h=h*31u+probe181(rows+12*(n>>1));
    h=h*31u+probe181(rows+12*(n-1));
    return h*UINT32_C(2654435761);
}
static inline __m128i diff181(const B *x,const B *y,const B *mask){
    __m128i a=_mm_loadu_si128((const __m128i *)x);
    __m128i b=_mm_loadu_si128((const __m128i *)y);
    __m128i m=_mm_loadu_si128((const __m128i *)mask);
    return _mm_and_si128(_mm_xor_si128(a,b),m);
}
static inline int single181(const Row181 *want,const B *row){
    if(row[0]!=want->present)return 0;
    if(!row[0])return 1;
    uint64_t payload;
    __builtin_memcpy(&payload,row+4,sizeof(payload));
    return payload==(UINT64_C(0xffffffff00000000)|want->id);
}
static inline int layout181(const Frame *f,const Grid171 *g,const B *rows,unsigned n){
    const Row181 *expected=f->next181+g->base;
    if(n<=2)return single181(expected,rows)&&(n==1||single181(expected+1,rows+12));
    unsigned i=0;
    for(;n-i>=4;i+=4){
        const B *p=rows+12*i,*a=(const B *)(expected+i),*m=(const B *)(f->mask181+g->base+i);
        __m128i d=_mm_or_si128(diff181(p,a,m),_mm_or_si128(diff181(p+16,a+16,m+16),diff181(p+32,a+32,m+32)));
        if(_mm_movemask_epi8(_mm_cmpeq_epi8(d,_mm_setzero_si128()))!=65535)return 0;
    }
    for(;i<n;i++){
        if(!single181(expected+i,rows+12*i))return 0;
    }
    return 1;
}

static void retire171(Grid171 *g){
    for(unsigned i=0;i<g->entries;i++){
        Key *k=&g->searches[i].key;k->country=0;k->exception=0;k->start=0;g->searches[i].subject181=0;g->searches[i].owner181=0;g->searches[i].origin181=0;
    }
    g->entries=0;g->next=0;g->n=0;g->base=0;g->count=0;g->tag=0;g->probe=0;
}
static void reset171(Frame *f){
    for(unsigned a=0;a<f->used;a++)retire171(f->grid+a);
    f->hot=0;f->victim=0;f->cursor=0;f->used=0;f->pressure172=0;
}
/* Strictly disjoint intervals. Invalidate aliases before writing even
 * the first new ID. No object addresses in the storage allocator. */
static Grid171 *assign171(Frame *f,unsigned n){
    unsigned lo=f->cursor<=SPAN171-n?f->cursor:0,hi=lo+n;
    unsigned use=f->used;
    for(unsigned a=0;a<f->used;a++){
        Grid171 *g=f->grid+a;
        if(g->n&&g->base<hi&&lo<g->base+g->n)retire171(g);
        if(!g->n)use=a;
    }
    if(use==GRIDS171){
        use=f->victim;f->victim=(use+1)%GRIDS171;
        retire171(f->grid+use);
    }else if(use==f->used)f->used++;
    Grid171 *g=f->grid+use;
    f->cursor=hi;f->hot=use;g->n=n;g->base=lo;
    return g;
}
static inline Key key171(B *ctx,B *start,int64_t *power,unsigned cloak,int maximum){
    return (Key){P(ctx,8),P(ctx,16),start,*power,U(ctx,24),U(ctx,28),cloak,maximum};
}
static inline int fits181(const Grid171 *g,unsigned n,unsigned count,unsigned probe){
    return g->n==n&&g->count==count&&g->probe==probe;
}
static Grid171 *select181(Frame *f,B *rows,unsigned n,unsigned count,unsigned probe){
    unsigned tag=tag181(rows,n,count),bucket=tag>>24;
    unsigned slot=f->aliases[bucket];
    if(slot<f->used&&slot!=f->hot){
        Grid171 *g=f->grid+slot;
        if(g->tag==tag&&fits181(g,n,count,probe)&&layout181(f,g,rows,n)){
            f->hot=slot;return g;
        }
    }
    for(unsigned i=0;i<f->used;i++){
        Grid171 *g=f->grid+i;
        if(i!=slot&&i!=f->hot&&g->tag==tag&&fits181(g,n,count,probe)&&layout181(f,g,rows,n)){
            f->hot=i;f->aliases[bucket]=(B)i;return g;
        }
    }
    unsigned filled=0;
    for(unsigned j=0;j<n;j++){
        B *p=rows+12*j;
        if(p[0]){
            if(I(p,8)!=-1)return 0;
            filled++;
        }
    }
    if(filled!=count)return 0;
    if(f->used==GRIDS171&&f->cursor<=SPAN171-n&&((++f->pressure172&7u)!=0)){
        f->cold++;return 0;
    }
    Grid171 *g=assign171(f,n);
    f->aliases[bucket]=(B)f->hot;g->tag=tag;g->probe=probe;g->count=count;
    filled=0;
    for(unsigned j=0;j<n;j++){
        const B *p=rows+12*j;
        unsigned active=p[0]?UINT32_MAX:0;
        f->next181[g->base+j]=(Row181){p[0],active?U(p,4):0,UINT32_MAX};
        f->mask181[g->base+j]=(Row181){255,active,active};
        if(active)f->filled181[g->base+filled++]=(uint16_t)j;
    }
    return g;
}
static inline __attribute__((always_inline)) int distances181(B *ctx,B *start,int64_t *power,unsigned cloak,B *map,int maximum,
                        unsigned subject,unsigned owner,unsigned origin){
    Frame *f=current(thread_id());
    if(!f||f->depth!=1||f->busy||f->nested||!map||!ctx||!power||
       (U(ctx,28)&~63u)||I(map,16)<1||!P(map,8))
        return distance_original(ctx,start,power,cloak,map,maximum);
    uint64_t extent=(uint64_t)U(map,20)+map[24]+1;
    unsigned count=U(map,16),probe=map[24];
    if(extent>TARGETS||count>extent)return distance_original(ctx,start,power,cloak,map,maximum);
    /* Keep short probation for scans of a single table with one-off keys.
       Allow one complete rotation of the directory when grids alternate. */
    unsigned cutoff=f->used>=16?GRIDS171+8:(f->used>=8?20:12);
    if(f->cold>=cutoff){
        if(++f->cold>=cutoff+32)f->cold=0;
        return distance_original(ctx,start,power,cloak,map,maximum);
    }
    unsigned n=(unsigned)extent;B *rows=P(map,8);
    Grid171 *g=f->grid+f->hot;
    if(!fits181(g,n,count,probe)||!layout181(f,g,rows,n)){
        g=select181(f,rows,n,count,probe);
        if(!g)return distance_original(ctx,start,power,cloak,map,maximum);
    }
    /* m_search already verifies these full IDs. Keep only the numbers.
       The original export has its own separate, untagged namespace. */
    Key key=key171(ctx,start,power,cloak,maximum);
    for(unsigned i=0;i<g->entries;i++){
        Search *s=&g->searches[i];
        if(s->subject181!=subject||s->owner181!=owner||s->origin181!=origin||!same_key(&s->key,&key))continue;
        f->cold=0;
        const int *distance=f->distances[i]+g->base;
        if(count==n){
            for(unsigned j=0;j<n;j++)I(rows,12*j+8)=distance[j];
        }else{
            const uint16_t *slots=f->filled181+g->base;
            for(unsigned j=0;j<count;j++)I(rows,12*slots[j]+8)=distance[j];
        }
        return s->result;
    }
    ++f->cold;
    f->busy=1;int result=distance_original(ctx,start,power,cloak,map,maximum);f->busy=0;
    if(f->nested)return result;
    Key after=key171(ctx,start,power,cloak,maximum);
    if(rows!=P(map,8)||count!=U(map,16)||probe!=map[24]||(uint64_t)U(map,20)+probe+1!=n||
       !same_key(&key,&after)){
        reset171(f);f->nested=1;return result;
    }
    unsigned at=g->entries<SEARCHES?g->entries:g->next%SEARCHES;
    Search *s=&g->searches[at];unsigned filled=0;
    for(unsigned j=0;j<n;j++){
        B *p=rows+12*j;const Row181 *expected=f->next181+g->base+j;
        if(p[0]!=expected->present||(p[0]&&U(p,4)!=expected->id)){
            reset171(f);f->nested=1;return result;
        }
        if(p[0])f->distances[at][g->base+filled++]=I(p,8);
    }
    s->key=key;s->subject181=subject;s->owner181=owner;s->origin181=origin;s->result=result;
    if(g->entries<SEARCHES)g->entries++;else g->next++;
    return result;
}
API int target_distances(B *ctx,B *start,int64_t *power,unsigned cloak,B *map,int maximum){
    return distances181(ctx,start,power,cloak,map,maximum,UINT32_MAX,UINT32_MAX,UINT32_MAX);
}

/* AI unity opt-out. Live ownership is checked at each boundary; no saved flag,
   retained country pointer or background task. Other resources stay native. */
enum { U_ACQUIRE,U_COPY_TRAD,U_COPY_PERK,U_TIER,U_COLONY_COMMAND,U_TRAD_COMMAND,
 U_READ,U_WRITE,U_GET,U_SET,U_ADD,U_SUB,U_CREDIT,U_DEBIT,U_AFFORD,U_AFFORD_TEXT,
 U_MISSING,U_MISSING_TEXT,U_CAP,U_DEFICIT,U_WEIGHT,U_ECONOMY,U_LEDGER,U_PLAN,U_COUNT };
static void *unity_original[U_COUNT];
static void *unity_heap;
static void *(*unity_alloc)(void *,unsigned,size_t);
static int (*unity_free)(void *,unsigned,void *);
static void *(*unity_tls_get)(unsigned);
static int (*unity_tls_set)(unsigned,void *);
static unsigned unity_tls;
static B *unity_country(unsigned id){
 B *db=P(image,0x335a1e8);unsigned at=id&0xffffff;
 if(!db||at>=U(db,0x20))return 0;
 B *c=P(P(db,0x18),8+(size_t)at*16);
 return c&&U(c,0x20)==id?c:0;
}
static unsigned owner169(B *c){
 B *w=P(image,0x3359b98);
 return w&&w[0xa0]==1&&c&&unity_country(U(c,0x20))==c&&!c[0x361c];
}
static unsigned unity_ai(B *c){return !OFF41&&owner169(c);}
static B *unity_resource(void){B *db=P(image,0x3357ad8);return db?P(db,0xe8):0;}
static unsigned unity_ignored(B *r,B *c){return r&&r==unity_resource()&&unity_ai(c);}
static int unity_index(void){B *r=unity_resource();return r?I(r,8):-1;}
static B *unity_colony_owner(B *p){
 B *carrier=FN(0xdeb860,B *(*)(uint64_t))(*(uint64_t *)(p+0x10f8));
 unsigned owner=~0u;
 unsigned *id=((unsigned *(*)(B *,unsigned *))P(P(carrier,0),0x58))(carrier,&owner);
 return unity_country(*id);
}
static void unity_clear(B *table){
 B *v=P(table,0);int id=unity_index();
 if(v&&id>=0&&id<I(v,12))Q(P(v,0),(size_t)id*8)=0;
}
/* A borrowed read-only table cannot be edited in place. Copy only when the
   unity cell is nonzero, and leave the caller's data and allocator untouched. */
typedef struct {B outer[32],view[24];int64_t small[128];void *allocation;unsigned only;} UnityTable;
static B *unity_without(UnityTable *s,B *table,B *c){
 s->allocation=0;s->only=0;
 if(!unity_ai(c))return table;
 B *v=P(table,0);int id=unity_index(),n=I(v,12);
 if(id<0||id>=n||!Q(P(v,0),(size_t)id*8))return table;
 int64_t *values=s->small;
 if(n>128){
  if(n>1048576)return table;
  s->allocation=unity_alloc(unity_heap,0,(size_t)n*8);
  if(!s->allocation)return table;
  values=(int64_t *)s->allocation;
 }
 for(unsigned i=0;i<32;i++)s->outer[i]=table[i];
 for(unsigned i=0;i<24;i++)s->view[i]=v[i];
 unsigned any=0;
 for(int i=0;i<n;i++){values[i]=i==id?0:Q(P(v,0),(size_t)i*8);any|=values[i]!=0;}
 P(s->view,0)=(B *)values;P(s->outer,0)=s->view;s->only=!any;
 return s->outer;
}
static void unity_release(UnityTable *s){if(s->allocation)unity_free(unity_heap,0,s->allocation);}
API unsigned unity_configure(void **p){
 if(!image||!p||unity_original[0])return 0;
 for(unsigned i=0;i<U_COUNT+6;i++)if(!p[i])return 0;
 for(unsigned i=0;i<U_COUNT;i++)unity_original[i]=p[i];
 unity_heap=p[U_COUNT];unity_alloc=p[U_COUNT+1];unity_free=p[U_COUNT+2];
 unity_tls_get=p[U_COUNT+3];unity_tls_set=p[U_COUNT+4];
 unity_tls=((unsigned (*)(void))p[U_COUNT+5])();
 return unity_tls!=~0u;
}
API B unity_planning_gate(B *c){return unity_ai(c)?1:FN(0x81fda0,B (*)(B *))(c);}
#define UORIG(i,t) ((t)unity_original[i])
#define COUNTRY_THREE(name,idx) API void name(B *c,B *a,B *b){if(!unity_ai(c))UORIG(idx,void (*)(B *,B *,B *))(c,a,b);}
COUNTRY_THREE(unity_acquire,U_ACQUIRE)
COUNTRY_THREE(unity_copy_trad,U_COPY_TRAD)
COUNTRY_THREE(unity_copy_perk,U_COPY_PERK)
API void unity_tier(B *p,int n){
 /* Resets/loss of tiers remain possible; only new ascension is disabled. */
 if(n<=I(p,0x110)||!unity_ai(unity_colony_owner(p)))UORIG(U_TIER,void (*)(B *,int))(p,n);
}
API void unity_colony_command(B *cmd){
 unsigned id=U(cmd,0x20),at=id&0xffffff;B *db=P(image,0x335a388),*p=0;
 if(db&&at<U(db,0x20))p=P(P(db,0x18),8+(size_t)at*16);
 if(p&&U(p,0x10)==id&&unity_ai(unity_colony_owner(p)))return;
 UORIG(U_COLONY_COMMAND,void (*)(B *))(cmd);
}
API void unity_trad_command(B *cmd){if(!unity_ai(unity_country(U(cmd,0x20))))UORIG(U_TRAD_COMMAND,void (*)(B *))(cmd);}
API void unity_read(B *a,B *out,int mode){
 UORIG(U_READ,void (*)(B *,B *,int))(a,out,mode);
 if(unity_ai(P(a,0x10)))unity_clear(out);
}
API void unity_write(B *a,B *in,int mode){
 UORIG(U_WRITE,void (*)(B *,B *,int))(a,in,mode);
 if(unity_ai(P(a,0x10)))unity_clear(a+0x28);
}
API int64_t *unity_get(B *a,int64_t *out,B *r){
 if(unity_ignored(r,P(a,0x10))){*out=0;return out;}
 return UORIG(U_GET,int64_t *(*)(B *,int64_t *,B *))(a,out,r);
}
#define SCALAR(name,idx) API void name(B *a,B *r,int64_t value){if(!unity_ignored(r,P(a,0x10)))UORIG(idx,void (*)(B *,B *,int64_t))(a,r,value);}
SCALAR(unity_set,U_SET)
SCALAR(unity_add,U_ADD)
SCALAR(unity_sub,U_SUB)
API void unity_credit(B *a,B *table,unsigned reason,B *recipient){
 UnityTable scratch;B *input=unity_without(&scratch,table,P(a,0x10));
 if(!scratch.only)UORIG(U_CREDIT,void (*)(B *,B *,unsigned,B *))(a,input,reason,recipient);
 unity_release(&scratch);
}
API void unity_debit(B *a,B *table){
 UnityTable scratch;B *input=unity_without(&scratch,table,P(a,0x10));
 if(!scratch.only)UORIG(U_DEBIT,void (*)(B *,B *))(a,input);
 unity_release(&scratch);
}
API B unity_afford(B *a,B *table){
 UnityTable scratch;B *input=unity_without(&scratch,table,P(a,0x10));
 B result=scratch.only?1:UORIG(U_AFFORD,B (*)(B *,B *))(a,input);
 unity_release(&scratch);return result;
}
API B unity_afford_text(B *a,B *table,B *tip){
 UnityTable scratch;B *input=unity_without(&scratch,table,P(a,0x10));
 B result=scratch.only?1:UORIG(U_AFFORD_TEXT,B (*)(B *,B *,B *))(a,input,tip);
 unity_release(&scratch);return result;
}
API B unity_missing(B *a,B *table,B *tip){
 UnityTable scratch;B *input=unity_without(&scratch,table,P(a,0x10));
 B result=UORIG(U_MISSING,B (*)(B *,B *,B *))(a,input,tip);
 unity_release(&scratch);return result;
}
API void unity_missing_text(B *a,B *table,B *label,B *tip){
 UnityTable scratch;B *input=unity_without(&scratch,table,P(a,0x10));
 UORIG(U_MISSING_TEXT,void (*)(B *,B *,B *,B *))(a,input,label,tip);
 unity_release(&scratch);
}
API int64_t *unity_cap(B *r,int64_t *out,B *c){
 if(unity_ignored(r,c)){*out=0;return out;}
 return UORIG(U_CAP,int64_t *(*)(B *,int64_t *,B *))(r,out,c);
}
API B unity_deficit(B *c,B *r,B test){
 return unity_ignored(r,c)?0:UORIG(U_DEFICIT,B (*)(B *,B *,B))(c,r,test);
}
API int64_t *unity_weight(B *r,int64_t *out,B *ctx){
 if(Q(ctx,8)==4&&unity_ignored(r,unity_country(U(ctx,0x10)))){*out=0;return out;}
 return UORIG(U_WEIGHT,int64_t *(*)(B *,int64_t *,B *))(r,out,ctx);
}
API void unity_economy(B *c,B *out,B *category,B *tip){
 UORIG(U_ECONOMY,void (*)(B *,B *,B *,B *))(c,out,category,tip);
 if(unity_ai(c))unity_clear(out);
}
API void unity_ledger(B *pool,B *c,B *r,int64_t amount,B *recipients){
 if(!unity_ignored(r,c))UORIG(U_LEDGER,void (*)(B *,B *,B *,int64_t,B *))(pool,c,r,amount,recipients);
}
API void unity_plan(B *planner){
 B *c=FN(0xcc0650,B *(*)(B *))(P(planner,0));void *prior=unity_tls_get(unity_tls);
 if(!unity_tls_set(unity_tls,unity_ai(c)?c:0)){UORIG(U_PLAN,void (*)(B *))(planner);return;}
 UORIG(U_PLAN,void (*)(B *))(planner);unity_tls_set(unity_tls,prior);
}
/* Use the existing exact numeric score cache with unity absent from both
   production and upkeep. The cache's key therefore still matches its inputs. */
API int64_t *unity_resource_score(B *plan,int64_t *out,B *economy,B *produce,B *upkeep){
 B *c=unity_tls_get(unity_tls);
 UnityTable a,b;B *p=unity_without(&a,produce,c),*u=unity_without(&b,upkeep,c);
 int64_t *result=resource_score(plan,out,economy,p,u);
 unity_release(&b);unity_release(&a);return result;
}

/* Stable campaign policy. Only the dirty strategic rebuild is delayed; native
 * mission servicing, orders, movement, combat and task completion still run.
 * Copies contain IDs/scalars only. Stored addresses are identity tokens and are
 * never dereferenced. Minister destruction invalidates every token, including
 * same-process reloads that recycle world/country/minister addresses. */
enum { C128_BUCKETS=64,C128_WAYS=4,C128_WORDS=2048,C128_PERIOD=360 };
typedef struct {
 uintptr_t planner,world,country;
 unsigned generation,id,valid,n;
 int day;
 uint32_t words[C128_WORDS];
} Campaign128;
typedef struct {unsigned busy;Campaign128 slot[C128_WAYS];} CampaignBucket128;
static CampaignBucket128 campaigns128[C128_BUCKETS];
static unsigned campaign_generation128=1;
static B *(*campaign_destructor128)(B *,uintptr_t);
API unsigned campaign128_configure(void **bindings,unsigned n){
 if(!image||!bindings||n!=1||!bindings[0]||campaign_destructor128)return 0;
 campaign_destructor128=(B *(*)(B *,uintptr_t))bindings[0];return 1;
}
API B *campaign128_destroy(B *planner,uintptr_t flags){
 __atomic_fetch_add(&campaign_generation128,1,__ATOMIC_ACQ_REL);
 return campaign_destructor128(planner,flags);
}
static CampaignBucket128 *campaign_bucket128(B *p){
 uintptr_t v=(uintptr_t)p;v^=v>>17;v^=v>>9;
 return &campaigns128[(v>>4)&(C128_BUCKETS-1)];
}
static unsigned campaign_lock128(CampaignBucket128 *b){
 unsigned idle=0;return __atomic_compare_exchange_n(&b->busy,&idle,1,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED);
}
static void campaign_unlock128(CampaignBucket128 *b){__atomic_store_n(&b->busy,0,__ATOMIC_RELEASE);}
static Campaign128 *campaign_slot128(CampaignBucket128 *b,B *p){
 Campaign128 *old=&b->slot[0];
 for(unsigned i=0;i<C128_WAYS;i++){
  Campaign128 *s=&b->slot[i];if(s->planner==(uintptr_t)p)return s;
  if(!s->valid||s->day<old->day)old=s;
 }
 return old;
}
static B *campaign_resolve128(unsigned rva,unsigned id,unsigned off){
 B *db=P(image,rva);unsigned at=id&0xffffff;
 if(!db||at>=U(db,32))return 0;
 B *p=P(P(db,24),(size_t)at*16+8);return p&&U(p,off)==id?p:0;
}
static unsigned campaign_ai128(B *c){
 if(!owner169(c))return 0;
 B *d=P(c,0x2f28);if(!d)return 0;
 B *s=d+32;const B *v=Q(s,24)>15?P(s,0):s;
 return Q(s,16)==7&&v&&v[0]=='d'&&v[1]=='e'&&v[2]=='f'&&v[3]=='a'&&v[4]=='u'&&v[5]=='l'&&v[6]=='t';
}
typedef struct {Campaign128 *s;unsigned n,compare;} CampaignWriter128;
static unsigned campaign_word128(CampaignWriter128 *w,unsigned value){
 if(w->n>=C128_WORDS||(w->compare&&(w->n>=w->s->n||w->s->words[w->n]!=value)))return 0;
 if(!w->compare)w->s->words[w->n]=value;
 w->n++;return 1;
}
static unsigned campaign_ids128(CampaignWriter128 *w,B *p,unsigned data,unsigned count,unsigned stride,unsigned offset){
 unsigned n=U(p,count);B *ids=P(p,data);
 if(n>1024||(n&&!ids)||!campaign_word128(w,n))return 0;
 for(unsigned i=0;i<n;i++)if(!campaign_word128(w,U(ids,(size_t)i*stride+offset)))return 0;
 return 1;
}
static unsigned campaign_snapshot128(Campaign128 *s,B *p,B *c,unsigned compare){
 CampaignWriter128 w={s,0,compare};
 if(!campaign_word128(&w,p[0x50])||!campaign_word128(&w,U(c,0x2f30)&0x180)||
    !campaign_ids128(&w,c,0x3160,0x316c,4,0)||
    !campaign_ids128(&w,c,0x3480,0x348c,4,0)||
    !campaign_ids128(&w,c,0x3070,0x307c,4,0))return 0;
 B *wars=P(c,0x3070);unsigned nw=U(c,0x307c);
 for(unsigned i=0;i<nw;i++){
  B *war=campaign_resolve128(0x335a280,U(wars,i*4),0x20);
  if(!war||!campaign_ids128(&w,war,0x88,0x94,24,8)||!campaign_ids128(&w,war,0xa0,0xac,24,8))return 0;
 }
 unsigned n=U(p,0xcc);B *rows=P(p,0xc0);
 if(n>256||(n&&!rows)||!campaign_word128(&w,n))return 0;
 for(unsigned i=0;i<n;i++){
  B *m=P(rows,(size_t)i*8);if(!m||U(m,0x30)>7)return 0;
  unsigned fleet=U(m,0x10),system=U(m,0x18),starbase=U(m,0x5c);
  if(!campaign_word128(&w,U(m,0x30))||!campaign_word128(&w,U(m,0x58))||
     !campaign_word128(&w,fleet)||!campaign_word128(&w,system)||!campaign_word128(&w,starbase))return 0;
  B *f=campaign_resolve128(0x3357ba0,fleet,0x30);
  B *g=campaign_resolve128(0x335a398,system,8);
  /* D28020/DBCC60: mission+5c -> starbase -> ship -> fleet, not colony. */
  B *a=campaign_resolve128(0x335a1f8,starbase,8);
  unsigned ship_id=a?U(a,0x98):~0u;
  B *ship=campaign_resolve128(0x335a1c8,ship_id,0x18);
  unsigned station_id=ship?U(ship,0xa58):~0u;
  B *station=campaign_resolve128(0x3357ba0,station_id,0x30);
  /* Existence is separate from owner: an unowned object may still be alive. */
  if(!campaign_word128(&w,(f!=0)|((g!=0)<<1)|((a!=0)<<2)|((ship!=0)<<3)|((station!=0)<<4))||
     !campaign_word128(&w,f?U(f,0x448):~0u)||!campaign_word128(&w,f?U(f,0x44c):~0u)||
     !campaign_word128(&w,g?U(g,0x1598):~0u)||!campaign_word128(&w,ship_id)||!campaign_word128(&w,station_id)||
     !campaign_word128(&w,station?U(station,0x448):~0u)||!campaign_word128(&w,station?U(station,0x44c):~0u))return 0;
 }
 if(compare)return w.n==s->n;
 s->n=w.n;return 1;
}
static int campaign_day128(B *w){return (int)(((int64_t)I(w,0xc0)-43800000)/24);}
/* Relay passes RSI/R14 as RDX/R8. The result feeds ONLY the existing parity
 * branch; global time is never edited. Unknown/contended cases use native day. */
API int campaign128_day(B *date,B *planner,B *country){
 int original=FN(0xa68870,int (*)(B *))(date);B *world=P(image,0x3359b98);
 if(!world||date!=world+0xc0||I(world,0xc0)<43800000||!campaign_ai128(country))return original;
 CampaignBucket128 *b=campaign_bucket128(planner);
 if(!campaign_lock128(b))return original;
 Campaign128 *s=campaign_slot128(b,planner);int day=campaign_day128(world);
 unsigned same=s->valid&&s->planner==(uintptr_t)planner&&s->world==(uintptr_t)world&&
  s->country==(uintptr_t)country&&s->id==U(country,0x20)&&
  s->generation==__atomic_load_n(&campaign_generation128,__ATOMIC_ACQUIRE)&&
  day>=s->day&&day-s->day<C128_PERIOD;
 unsigned keep=same&&campaign_snapshot128(s,planner,country,1);
 campaign_unlock128(b);
 /* First build, deadline or changed dependency uses the original eligibility.
  * This policy never makes a dirty rebuild more frequent than native. */
 unsigned parity=U(country,0x20)&1;return keep?(int)((parity^1)*7):original;
}
API void campaign128_build(B *planner,unsigned mode,B war){
 FN(0xd20250,void (*)(B *,unsigned,B))(planner,mode,war);
 B *world=P(image,0x3359b98);B *country=FN(0xcc0650,B *(*)(B *))(planner);
 if(!world||I(world,0xc0)<43800000||!campaign_ai128(country)||planner[0x51])return;
 CampaignBucket128 *b=campaign_bucket128(planner);if(!campaign_lock128(b))return;
 Campaign128 *s=campaign_slot128(b,planner);s->valid=0;
 s->planner=(uintptr_t)planner;s->world=(uintptr_t)world;s->country=(uintptr_t)country;
 s->id=U(country,0x20);s->day=campaign_day128(world);
 s->generation=__atomic_load_n(&campaign_generation128,__ATOMIC_ACQUIRE);
 s->valid=campaign_snapshot128(s,planner,country,0);
 campaign_unlock128(b);
}

/* Experimental AI civilian service. Called by our five-year country on_action.
 * No physical colony vessel, construction order, timer, background thread or
 * retained object pointer is created. Native eligibility, prices and completion
 * methods are used. Science, outposts, human and special empires stay native.
 * All world mutation occurs in the script event phase, never in the worker AI.
 */
enum { C129_ACTION,C129_COLONIZER,C129_STATION,C129_COUNT,C129_RESOURCES=512,C129_TARGETS=2048 };
static void *civilian_original129[C129_COUNT];
static unsigned civilian_busy129;
#define CORIG(i,t) ((t)civilian_original129[i])
#define CV(p,o,t) ((t)P(P(p,0),o))
API unsigned civilian129_configure(void **p,unsigned n){
 if(!image||!p||n!=C129_COUNT||civilian_original129[0])return 0;
 for(unsigned i=0;i<n;i++)if(!p[i])return 0;
 for(unsigned i=0;i<n;i++)civilian_original129[i]=p[i];return 1;
}
static int civilian_name129(B *object,const char *name){
 if(!object)return 0;unsigned len=0;while(name[len])len++;
 if(Q(object,0x30)!=len)return 0;
 B *s=Q(object,0x38)>15?P(object,0x20):object+0x20;if(!s)return 0;
 for(unsigned i=0;i<len;i++)if(s[i]!=(B)name[i])return 0;return 1;
}
static B *civilian_action129(const char *name){
 B *db=P(image,0x3357520);if(!db)return 0;unsigned len=0;while(name[len])len++;
 B s[48]={0};P(s,16)=(B *)name;Q(s,32)=len;Q(s,40)=len>15?len:16;
 B *slot=0;FN(0x297070,void (*)(B *,B **,B *))(db+0x68,&slot,s);
 if(!slot||slot[4]==255||!P(slot,0x38)||P(slot,0x38)[0x71])return 0;
 return P(slot,0x38);
}
static B *civilian_capital129(B *c){return campaign_resolve128(0x335a388,U(c,0x19d8),0x10);}
static int civilian_enabled129(B *c){
 B *resources=P(image,0x3357ad8);
 return campaign_ai128(c)&&civilian_capital129(c)&&resources&&U(resources,0x64)>0&&
  U(resources,0x64)<=C129_RESOURCES&&civilian_action129("mlopt129_civilian_service");
}
typedef struct {
 B *view;int64_t *values;unsigned cap,n;B *resolver;B *vtable;int64_t *resolved;unsigned size,pad;
 int64_t data[C129_RESOURCES];
} CivilianTable129;
static void civilian_table129(CivilianTable129 *t){
 unsigned n=U(P(image,0x3357ad8),0x64);
 t->view=(B *)&t->values;t->values=t->data;t->cap=t->n=n;
 t->resolver=(B *)&t->vtable;t->vtable=image+0x25366a0;t->resolved=t->data;t->size=n;t->pad=0;
 for(unsigned i=0;i<n;i++)t->data[i]=0;
}
static B *civilian_colonizer_design129(B *c){
 B *db=P(image,0x3357a38);if(!db)return 0;
 unsigned n=U(db,0xbc);B *sizes=P(db,0xb0);if(n>512||(n&&!sizes))return 0;
 for(unsigned i=0;i<n;i++){
  B *size=P(sizes,(size_t)i*8);if(!size||size[0x9f8]!=2)continue;
  unsigned id=~0u;FN(0x7e0a30,unsigned *(*)(B *,unsigned *,B *,uintptr_t,uintptr_t,uintptr_t,uintptr_t))(c,&id,size,0,0,0,0);
  B *d=campaign_resolve128(0x3359b10,id,0x10);if(!d||!U(d,0x2c)||!P(d,0x20))continue;
  if(!(U(P(c,0x2f28),0x80)&0x800)){if(d[0x30]&1)continue;}
  else if(!(d[0x30]&1)){
   unsigned k=0,nd=U(d,0x2c);B *frames=P(d,0x20);if(nd>512)continue;
   for(;k<nd;k++){B *frame=P(frames,(size_t)k*0x110+8);if(!frame||(frame[0x100]&2))break;}
   if(k!=nd)continue;
  }
  if(!FN(0xf3bb20,B (*)(B *,B *,unsigned))(d,c,0))continue;
  if(!(d[0x30]&1)&&!FN(0xe8faa0,B (*)(B *,B *,unsigned,B *))(P(d,0x20),c,U(d,0x12c),0))continue;
  return d;
 }return 0;
}
static B *civilian_design129(B *c,unsigned kind,B *carrier,B *implementation){
 B *design=kind==2?civilian_colonizer_design129(c):
  FN(0x7e0700,B *(*)(B *,unsigned,uintptr_t,B *))(c,kind,kind,carrier);
 if(!design||campaign_resolve128(0x3359b10,U(design,0x10),0x10)!=design)return 0;
 FN(0xdf4d50,B *(*)(B *,unsigned,unsigned))(implementation,U(design,0x10),0);
 return design;
}
static void civilian_design_end129(B *implementation){FN(0x1ca680,void (*)(B *))(implementation+16);}
static int civilian_price129(B *c,B *design,CivilianTable129 *cost){
 if(!P(design,0x20)||!U(design,0x2c))return 0;
 B ctx[24]={0};U(ctx,0)=U(c,0x20);P(ctx,8)=P(design,0x20);P(ctx,16)=c+0x3670;
 civilian_table129(cost);FN(0xc1ef00,void (*)(B *,B *,int64_t,B *))(ctx,(B *)cost,100000,0);
 for(unsigned i=0;i<cost->n;i++)if(cost->data[i]<0)return 0;
 return 1;
}
static B *civilian_account129(B *c){return FN(0x8165e0,B *(*)(B *))(c);}
static int civilian_pay129(B *c,CivilianTable129 *cost){
 B *a=civilian_account129(c);if(!unity_afford(a,(B *)cost))return 0;
 unity_debit(a,(B *)cost);return 1;
}
static void civilian_refund129(B *c,CivilianTable129 *cost){unity_credit(civilian_account129(c),(B *)cost,0,0);}
static B *civilian_planet129(unsigned id){return campaign_resolve128(0x335a360,id,0x18);}
static int civilian_owned_system129(B *p,B *c){
 B *sys=CV(p+0x20,0x80,B *(*)(B *))(p+0x20);
 return sys&&campaign_resolve128(0x335a398,U(sys,8),8)==sys&&U(sys,0x1598)==U(c,0x20);
}
static int civilian_unowned129(B *p){
 unsigned id=~0u;CV(p+0x20,0x58,unsigned *(*)(B *,unsigned *))(p+0x20,&id);
 return !campaign_resolve128(0x335a1e8,id,0x20);
}
static B *civilian_builder129(B *c){
 unsigned n=U(c,0x316c);B *ids=P(c,0x3160);if(n>65536||(n&&!ids))return 0;
 for(unsigned i=0;i<n;i++){
  B *f=campaign_resolve128(0x3357ba0,U(ids,(size_t)i*4),0x30);
  if(f&&U(f,0x448)==U(c,0x20)&&f[0x1280]==1&&U(f,0x32c)>0&&P(f,0x320)&&
   campaign_resolve128(0x335a1c8,U(P(f,0x320),0),0x18))return f;
 }return 0;
}
static void civilian_context_end129(B *ctx){
 FN(0x2d0040,void (*)(B *))(ctx+0x70);
 for(int off=0x58;off>=0x48;off-=8){B *p=P(ctx,off);if(p)CV(p,0,void (*)(B *,unsigned))(p,1);}
 FN(0x2cfa00,void (*)(B *))(P(ctx,0x60));
}
static void civilian_station_event129(unsigned kind,B *ship,B *planet){
 B *action=civilian_action129(kind==5?"on_building_mining_station":"on_building_research_station");
 if(!action||!ship||campaign_resolve128(0x335a1c8,U(ship,0x18),0x18)!=ship)return;
 B root[368],from[368];FN(0x429770,void (*)(B *))(root);FN(0x429770,void (*)(B *))(from);
 Q(root,8)=8;U(root,0x10)=U(ship,0x18);Q(from,8)=2;U(from,0x10)=U(planet,0x18);P(root,0x38)=from;
 CORIG(C129_ACTION,uint64_t (*)(B *,B *,B *,unsigned,B *))(0,action,root,0,0);
 civilian_context_end129(root);civilian_context_end129(from);
}
/* Ordinary builders are still present for expansion. They serve only as an
 * event scope, regardless of location. If none exists, the completed station
 * is the ship scope; no temporary construction fleet is manufactured. */
API unsigned civilian129_station(B *c,B *p,unsigned kind){
 if(OFF43||!civilian_enabled129(c)||!p||(kind!=5&&kind!=6)||!civilian_owned_system129(p,c)||!civilian_unowned129(p))return 0;
 B *carrier=p+0x20;if(FN(0xeba160,B (*)(B *))(carrier)||!FN(0xeba9a0,B (*)(B *,B *,unsigned))(carrier,c,kind))return 0;
 B impl[0x540];B *d=civilian_design129(c,kind,carrier,impl);if(!d)return 0;
 CivilianTable129 price;unsigned done=0;
 if(civilian_price129(c,d,&price)&&civilian_pay129(c,&price)){
  unsigned pid=U(p,0x18);B *f=civilian_builder129(c);
  if(f){
   FN(0xebb5d0,void (*)(B *,B *,B *))(carrier,f,impl);
   p=civilian_planet129(pid);done=p&&FN(0xeba160,B (*)(B *))(p+0x20);
  }
  else {
   B *ship=FN(0xebbf20,B *(*)(B *,B *,B *,B))(carrier,c,impl,0);
   done=ship&&campaign_resolve128(0x335a1c8,U(ship,0x18),0x18)==ship;
   if(done)civilian_station_event129(kind,ship,p);
  }
  if(!done)civilian_refund129(c,&price);
 }
 civilian_design_end129(impl);return done;
}
static int civilian_species129(B *c,B *p,B *species){
 if(!species||!FN(0x62d8f0,B (*)(B *,B *,B *,B *))(P(image,0x3357a00),c,species,0))return 0;
 int64_t habitability=0;FN(0xb29f60,int64_t *(*)(int64_t *,B *,B *,B *,B *,B *,B *))(&habitability,species,p+0x20,c,P(p,0x148),0,0);
 return habitability>=Q(image,0x33978e8)&&CV(p+0x20,0x348,B (*)(B *,unsigned,B *))(p+0x20,U(species,0x10),0);
}
static int civilian_colony_price129(B *c,B *impl,B *species,CivilianTable129 *cost){
 B *capital=civilian_capital129(c);if(!capital)return 0;
 /* ColonyCarrierReference and ProductionSiteReference use different tags:
  * planet is0 in the former and1 in the latter. Never memcpy between them. */
 if(capital[0x10fc]!=0||!civilian_planet129(U(capital,0x10f8)))return 0;
 B carrier[24]={0},ref[24]={0},buildable[0x578];
 U(carrier,0)=U(capital,0x10f8);carrier[4]=1;P(ref,0)=image+0x2528568;P(ref,8)=P(image,0x3358148);U(ref,16)=U(species,0x10);
 FN(0xc170e0,B *(*)(B *,B *,B *,B *))(buildable,carrier,impl,ref);
 civilian_table129(cost);FN(0xc1d130,void (*)(B *,B *,B *,B *))(buildable,(B *)cost,0,0);
 CV(buildable,0,B *(*)(B *,unsigned))(buildable,0);
 for(unsigned i=0;i<cost->n;i++)if(cost->data[i]<0)return 0;return 1;
}
static B *civilian_existing_colonizer129(B *c,B *species){
 unsigned n=U(c,0x316c);B *ids=P(c,0x3160);if(n>65536||(n&&!ids))return 0;
 for(unsigned i=0;i<n;i++){
  B *f=campaign_resolve128(0x3357ba0,U(ids,(size_t)i*4),0x30);
  if(!f||U(f,0x448)!=U(c,0x20)||U(f,0x44c)!=U(c,0x20)||f[0x1280]!=2||U(f,0x32c)!=1||!P(f,0x320))continue;
  B *ship=campaign_resolve128(0x335a1c8,U(P(f,0x320),0),0x18);
  B *ref=ship&&!(U(ship,0x510)&8)?P(ship,0xb20):0;
  if(ref&&U(ref,0x10)==U(species,0x10))return ship;
 }return 0;
}
API unsigned civilian129_colony(B *c,B *p,B *species){
 if(OFF42||!civilian_enabled129(c)||!p||!civilian_owned_system129(p,c)||!civilian_unowned129(p)||
  !FN(0xf2a6d0,B (*)(B *,B *,B *))(p,c,0)||!civilian_species129(c,p,species))return 0;
 B impl[0x540];B *d=civilian_design129(c,2,p+0x20,impl);if(!d)return 0;
 B *old_ship=civilian_existing_colonizer129(c,species);unsigned old_id=old_ship?U(old_ship,0x18):~0u;
 CivilianTable129 price;unsigned done=0,paid=0;
 if(old_ship||(civilian_colony_price129(c,impl,species,&price)&&(paid=civilian_pay129(c,&price)))){
  B ref[24]={0};P(ref,0)=image+0x2528568;P(ref,8)=P(image,0x3358148);U(ref,16)=U(species,0x10);
  unsigned pid=U(p,0x18);
  /* The native create_colony effect does not fire the travel/start phase.
   * Calling DFA5F0 with no colony ship gives story events an invalid FROM.
   * Use the same ownership/species initialization as create_colony instead. */
  B *carrier=p+0x20;
  CV(carrier,0x138,void (*)(B *,B *,unsigned,unsigned))(carrier,c,0,6);
  CV(carrier,0x68,void (*)(B *,B *,unsigned))(carrier,c,1);
  FN(0xf2a5d0,void (*)(B *,B *))(p,ref);
  CV(carrier,0x168,void (*)(B *,B *))(carrier,c);
  FN(0xf36060,void (*)(B *,B *))(p,P(image,0x33586c0));
  B *colony=campaign_resolve128(0x335a388,U(p,0xe0),0x10);
  if(colony){
   /* Ordinary colonization grows settlers before completion. Supply exactly
    * the native completion threshold once, using its own pop-group method. */
   int have=FN(0xf06940,int (*)(B *))(colony),need=(int)U(image,0x335a49c);
   if(need>have)FN(0xee9ef0,void (*)(B *,int))(colony,need-have);
   done=CV(carrier,0x2f8,B (*)(B *,B *))(carrier,c);
  }
  p=civilian_planet129(pid);
  if(colony){
   old_ship=campaign_resolve128(0x335a1c8,old_id,0x18);
   if(old_ship)FN(0xdd1be0,void (*)(B *,B,B))(old_ship,1,0);
  }else if(paid)civilian_refund129(c,&price);
 }
 civilian_design_end129(impl);return done;
}
/* Copy IDs before callbacks can add colonies, change ownership or resize lists.
 * Very large/unknown shapes fall back to native planning instead of truncation. */
static int civilian_shape129(B *c){
 B *ai=P(c,0x1fa8);if(!ai||U(c,0x337c)>C129_TARGETS)return 0;
 B *list=CV(ai,0x28,B *(*)(B *,unsigned))(ai,1);
 return list&&U(list,0x14)<=C129_TARGETS;
}
API unsigned civilian129_service(B *c){
 if((OFF42&&OFF43)||!civilian_enabled129(c)||!civilian_shape129(c)||!image[0x335a3a0])return 0;
 unsigned idle=0;if(!__atomic_compare_exchange_n(&civilian_busy129,&idle,1,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED))return 0;
 unsigned cid=U(c,0x20),count=0,systems[C129_TARGETS];
 unsigned ns=OFF43?0:U(c,0x337c);B *ids=P(c,0x3370);
 if(ns&&!ids)goto end;
 for(unsigned i=0;i<ns;i++)systems[i]=U(ids,(size_t)i*4);
 for(unsigned i=0;i<ns;i++){
  c=campaign_resolve128(0x335a1e8,cid,0x20);if(!civilian_enabled129(c))goto end;
  B *s=campaign_resolve128(0x335a398,systems[i],8);if(!s||U(s,0x1598)!=cid)continue;
  unsigned np=U(s,0x564),planets[C129_TARGETS];B *ps=P(s,0x558);
  if(np>C129_TARGETS||(np&&!ps))continue;
  for(unsigned j=0;j<np;j++)planets[j]=U(ps,(size_t)j*4);
  for(unsigned j=0;j<np;j++){
   c=campaign_resolve128(0x335a1e8,cid,0x20);if(!civilian_enabled129(c))goto end;
   B *p=civilian_planet129(planets[j]);if(!p)continue;
   if(!civilian_unowned129(p)||FN(0xeba160,B (*)(B *))(p+0x20))continue;
   unsigned kind=FN(0xeb9de0,B (*)(B *))(p+0x20);
   if(kind==5||kind==6)count+=civilian129_station(c,p,kind);
  }
 }
 c=campaign_resolve128(0x335a1e8,cid,0x20);if(!civilian_enabled129(c)||!civilian_shape129(c))goto end;
 {
  if(OFF42)goto end;
  B *list=CV(P(c,0x1fa8),0x28,B *(*)(B *,unsigned))(P(c,0x1fa8),1),*rows=P(list,8);
  unsigned n=U(list,0x14),species[C129_TARGETS],planets[C129_TARGETS];
  if(n&&!rows)goto end;
  for(unsigned i=0;i<n;i++){B *row=P(rows,(size_t)i*8);species[i]=row?U(row,4):~0u;planets[i]=row?U(row,8):~0u;}
  for(unsigned i=0;i<n;i++){
   c=campaign_resolve128(0x335a1e8,cid,0x20);if(!civilian_enabled129(c))goto end;
   count+=civilian129_colony(c,civilian_planet129(planets[i]),campaign_resolve128(0x335a1e0,species[i],0x10));
  }
 }
end:__atomic_store_n(&civilian_busy129,0,__ATOMIC_RELEASE);return count;
}
API uint64_t civilian129_on_action(B *a,B *action,B *ctx,unsigned seed,B *extra){
 if(civilian_name129(action,"mlopt129_civilian_service")&&ctx&&Q(ctx,8)==4)
  civilian129_service(campaign_resolve128(0x335a1e8,U(ctx,0x10),0x20));
 return CORIG(C129_ACTION,uint64_t (*)(B *,B *,B *,unsigned,B *))(a,action,ctx,seed,extra);
}
API uint64_t civilian129_colonizer(B *minister){
 B *c=FN(0xcc0650,B *(*)(B *))(minister);
 B *capital=c?civilian_capital129(c):0;
 if(!OFF42&&civilian_enabled129(c)&&civilian_shape129(c)&&capital&&capital[0x10fc]==0&&civilian_planet129(U(capital,0x10f8)))return 0;
 return CORIG(C129_COLONIZER,uint64_t (*)(B *))(minister);
}
API B *civilian129_station_selection(B *minister,B *fleet,B *assigned,B *extra){
 B *c=fleet?campaign_resolve128(0x335a1e8,U(fleet,0x448),0x20):0;
 if(!OFF43&&civilian_enabled129(c)&&civilian_shape129(c))return P(image,0x33584a0);
 return CORIG(C129_STATION,B *(*)(B *,B *,B *,B *))(minister,fleet,assigned,extra);
}

/* Only the D1FF09 military planning query. Caller ignores the return value.
   The original plan still owns the set of candidates, scoring and orders.
   Missing candidates keep the game's -1. No forecast address is dereferenced. */
#define M_CAP 1024
enum { MTargets=384, MBins=1024 };
typedef struct {
    MU fleet,country,source,cloak,flags,count,ids[MTargets];int dist[MTargets],result;
    uint16_t at[MBins];
} MRow;
static int m_prepare(MRow *r,MU day){
    (void)day;
    for(MU j=0;j<MBins;j++)r->at[j]=0;
    for(MU j=0;j<r->count;j++){
        MU i=m_hash(r->ids[j])&(MBins-1);
        while(r->at[i]){
            if(r->ids[r->at[i]-1]==r->ids[j])return 0;
            i=(i+1)&(MBins-1);
        }
        r->at[i]=(uint16_t)(j+1);
    }
    return r->count>0;
}
/* MRow contains only copied data. Slots cannot be reused until the old
   callback relinquishes ownership. Empty -> filling -> queued -> working
   -> published -> leased -> published. No wait on simulation threads. */
enum { MFree=0, MUse=1, MQueued=2, MReady=3, MBanks=M_CAP*2, MLanes=4 };
_Static_assert(M_CAP>=128 && !(M_CAP&(M_CAP-1)) && M_CAP<=8192,"monthly bounds");
typedef struct {
    _Alignas(64) MU state,month,tag,day;
    MQ world,epoch;
    MRow row;
} MCell;
typedef struct { _Alignas(64) MQ dirty,parts[MBanks/(64*MLanes)]; MU running; } MLane;
static MCell m_cells[MBanks];
static MLane m_lanes[MLanes];
static inline int m_take(MU *p,MU expected){
    return __atomic_compare_exchange_n(p,&expected,MUse,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED);
}
static inline MCell *m_at(MU month,MU hash){
    return m_cells+(month&1)*M_CAP+(hash&(M_CAP-1));
}
#define WINDOW174 180u
/* 174. Only M148, M151 and M152. A slot never extends its own life.
   The publisher uses alternate banks; a reader can use either one.
   Both read and fill lease the row before inspecting non-atomic fields.
   The clock is in absolute game days. No elapsed time across a reload.
   Counters 6..11: queries, no ready row, rejected identity/window,
   rejected caller, uses aged >30 days, uses aged >90 days. */
static inline MCell *m_read(const MNow *n,MU hash){
    MCell *best=0;
    MU seen=0;
    m_inc(6);
    for(MU i=0;i<2;++i){
        MCell *c=m_at(n->month+i,hash);
        if(MLOAD(c->state)!=MReady||!m_take(&c->state,MReady))continue;
        seen=1;
        if(c->epoch!=n->epoch||c->world!=n->world||c->tag!=hash||
           c->day>=n->day||n->day-c->day>WINDOW174||
           (best&&c->day<=best->day)){
            MSTORE(c->state,MReady);
            continue;
        }
        if(best)MSTORE(best->state,MReady);
        best=c;
    }
    if(!best)m_inc(seen?8:7);
    return best;
}
static inline void m_drop(MCell *c){m_inc(9);MSTORE(c->state,MReady);}
static inline void used174(MCell *c,const MNow *n){
    MU age=n->day-c->day;
    if(age>30)m_inc(10);
    if(age>90)m_inc(11);
    m_inc(3);
    MSTORE(c->state,MReady);
}
static inline MCell *m_offer(const MNow *n,MU hash){
    MCell *c=m_at(n->month+1,hash);
    MU state=MLOAD(c->state);
    if((state!=MFree&&state!=MReady)||!m_take(&c->state,state))return 0;
    if(state==MReady&&c->world==n->world&&c->epoch==n->epoch&&
       c->month==n->month+1&&c->day<=n->day){
        /* First complete owner wins collisions, not the most recent writer. */
        MSTORE(c->state,MReady);return 0;
    }
    c->month=n->month+1;c->world=n->world;c->epoch=n->epoch;c->day=n->day;c->tag=hash;
    return c;
}
static void m_drain(void *opaque,void *arg){
    (void)opaque;MLane *lane=(MLane *)arg;
    for(;;){
        MQ map=__atomic_exchange_n(&lane->dirty,0,__ATOMIC_ACQ_REL);
        while(map){
            MU page=__builtin_ctzll(map);map&=map-1;
            MQ tasks=__atomic_exchange_n(lane->parts+page,0,__ATOMIC_ACQ_REL);
            while(tasks){
                MU bit=__builtin_ctzll(tasks);tasks&=tasks-1;
                MCell *c=m_cells+((page*MLanes+(MU)(lane-m_lanes))*64+bit);
                if(!m_take(&c->state,MQueued))continue;
                int ok=m_prepare(&c->row,c->day);
                m_inc(ok?1:2);
                MSTORE(c->state,ok?MReady:MFree);
            }
        }
        if(MLOAD(lane->dirty))continue;
        __atomic_exchange_n(&lane->running,0,__ATOMIC_ACQ_REL);
        if(!MLOAD(lane->dirty)||!m_take(&lane->running,0))return;
    }
}
static inline void m_send(MCell *c){
    MU idx=(MU)(c-m_cells),page=idx/64/MLanes;
    MLane *lane=m_lanes+((idx/64)%MLanes);
    m_inc(0);MSTORE(c->state,MQueued);
    __atomic_fetch_or(&lane->parts[page],UINT64_C(1)<<(idx%64),__ATOMIC_RELEASE);
    __atomic_fetch_or(&lane->dirty,UINT64_C(1)<<page,__ATOMIC_RELEASE);
    if(!__atomic_exchange_n(&lane->running,1,__ATOMIC_ACQ_REL)){
        m_inc(4);
        if(!m_submit(m_drain,lane,0)){
            /* No accepted callback, no game work displaced. Drop queued
               work on that lane. A later offer can submit again. */
            m_inc(5);
            for(;;){
                MQ map=__atomic_exchange_n(&lane->dirty,0,__ATOMIC_ACQ_REL);
                while(map){
                    MU p=__builtin_ctzll(map);map&=map-1;
                    MQ pending=__atomic_exchange_n(lane->parts+p,0,__ATOMIC_ACQ_REL);
                    while(pending){
                        MU b=__builtin_ctzll(pending);pending&=pending-1;
                        MCell *v=m_cells+((p*MLanes+(MU)(lane-m_lanes))*64+b);
                        if(m_take(&v->state,MQueued))MSTORE(v->state,MFree);
                    }
                }
                __atomic_exchange_n(&lane->running,0,__ATOMIC_ACQ_REL);
                if(!MLOAD(lane->dirty)||!m_take(&lane->running,0))break;
            }
        }
    }
}

static int m_search(Frame *owner_frame,B *ctx,B *start,int64_t *power,unsigned cloak,B *map,int maximum){
    MNow n;
    if(!m_now(&n)||!ctx||!map||!start||!power||!P(ctx,0)||!P(ctx,8)||!P(map,8)||
       (U(ctx,28)&~63u)||!U(map,16)||U(map,16)>MTargets||
       (MQ)U(map,20)+map[24]+1>TARGETS)
        return distance_original(ctx,start,power,cloak,map,maximum);
    B *fleet=P(ctx,0),*owner=P(ctx,8),*rows=P(map,8);
    MU id=U(fleet,0x30),who=U(owner,0x20),origin=U(start,8),flags=U(ctx,28);
    MU size=U(map,20)+map[24]+1,count=U(map,16);
    if(m_resolve(0x3357ba0,id,0x30)!=fleet||m_ai(who)!=owner||U(fleet,0x448)!=who||
       U(fleet,0x44c)!=who||m_resolve(0x335a398,origin,8)!=start)
        return distance_original(ctx,start,power,cloak,map,maximum);
    /* Origin may change between AI planning passes. Identity and control
       of the current fleet and system are still resolved by full ID. */
    MU hash=m_hash(((MQ)who<<32)|id);
    MCell *c=m_read(&n,hash);
    if(c){
        const MRow *r=&c->row;
        if(r->fleet==id&&r->country==who&&r->cloak==cloak&&r->flags==flags){
            MU found=0,j=0;uint16_t slots[MTargets],look[MTargets];
            for(MU i=0;i<size;i++){
                B *p=rows+12*i;if(!p[0])continue;
                if(j>=count||I(p,8)!=-1){j=count+1;break;}
                MU key=U(p,4),b=m_hash(key)&(MBins-1);
                while(r->at[b]&&r->ids[r->at[b]-1]!=key)b=(b+1)&(MBins-1);
                if(r->at[b])found++;
                slots[j]=(uint16_t)i;look[j++]=r->at[b];
            }
            if(j==count&&found){
                for(j=0;j<count;j++)if(look[j])I(rows,12*slots[j]+8)=r->dist[look[j]-1];
                int result=r->result;used174(c,&n);return result;
            }
        }
        m_drop(c);
    }
    MU seen=0;
    for(MU i=0;i<size;i++)if(rows[12*i]){
        if(I(rows,12*i+8)!=-1)return distance_original(ctx,start,power,cloak,map,maximum);
        ++seen;
    }
    if(seen!=count)return distance_original(ctx,start,power,cloak,map,maximum);
    int val=distances181(ctx,start,power,cloak,map,maximum,id,who,origin);
    if(n.epoch!=MLOAD(*m_epoch)||rows!=P(map,8)||count!=U(map,16)||
       (MQ)U(map,20)+map[24]+1!=size||m_ai(who)!=owner||
       m_resolve(0x3357ba0,id,0x30)!=fleet||U(fleet,0x448)!=who||U(fleet,0x44c)!=who||owner_frame->nested){
        /* Do not reuse the output of a call that changed its owner or world. */
        reset171(owner_frame);owner_frame->nested=1;
        return val;
    }
    c=m_offer(&n,hash);if(!c)return val;
    MRow *r=&c->row;r->fleet=id;r->country=who;r->source=origin;r->flags=flags;r->cloak=cloak;
    r->result=val;r->count=0;
    for(MU i=0;i<size;i++)if(rows[12*i]){
        if(r->count>=count){MSTORE(c->state,MFree);return val;}
        r->ids[r->count]=U(rows,12*i+4);r->dist[r->count++]=I(rows,12*i+8);
    }
    if(r->count==count)m_send(c);else MSTORE(c->state,MFree);
    return val;
}
MX int month173_targets(B *ctx,B *start,int64_t *power,unsigned cloak,B *map,int maximum){
    if(!m_base)return distance_original(ctx,start,power,cloak,map,maximum);
    Frame *f=current(thread_id());
    if(!f||f->depth!=1||f->busy||f->nested)return distance_original(ctx,start,power,cloak,map,maximum);
    return m_search(f,ctx,start,power,cloak,map,maximum);
}
