/* Immutable after private preflight, before workers. */
static unsigned omit169,chosen169;
__declspec(dllexport) unsigned choices169(unsigned mask) {
    if(chosen169||mask>=2u)return 0;
    omit169=mask;chosen169=1;return 1;
}
#define OFF27 (omit169 & 1u)
/* Own adapters. No telemetry, new workers, or changes to saved-game data. */
#include <stdint.h>
#include <stddef.h>
#include <emmintrin.h>
typedef unsigned char Byte;
#define EXPORT __declspec(dllexport)
#define U32(p,o) (*(const uint32_t *)((const Byte *)(p)+(o)))
#define I32(p,o) (*(const int32_t *)((const Byte *)(p)+(o)))
#define PTR(p,o) (*(Byte *const *)((const Byte *)(p)+(o)))
#define FN(r,t) ((t)(image+(r)))
static Byte *image;
static uint32_t (*thread_id)(void);
EXPORT unsigned configure(Byte *base,uint32_t (*tid)(void)) {
    if(image && image!=base)return 0;
    image=base;thread_id=tid;return 1;
}

typedef struct {int key;uint32_t epoch;uint64_t value;} Modifier;
typedef struct {int64_t base,bonus,result;int power;unsigned valid;} Weight;
typedef struct {uint32_t id,epoch;int count;} Assignment;
typedef struct {Byte *job;uint32_t epoch;Assignment rows[128];} JobIndex;
typedef struct {uint64_t words[1024],hash;unsigned length,ok;} Snapshot;
typedef struct {
    uint32_t tid,depth,epoch,group_epoch;
    Byte *group;uint32_t group_id,rights;
    unsigned has_rights,prepared;
    Modifier modifiers[512];Weight weights[64];JobIndex jobs[8];
    unsigned economy_depth,recipe_depth;Snapshot scratch;
} Lane;
static Lane lanes[64];

/* Slots have one owning OS thread. A full slot table falls back immediately;
 * no spin locks, allocator, new thread, or shared mutable results. */
static Lane *lane(unsigned create) {
    uint32_t tid=thread_id(),start=((tid>>2)^(tid>>10))&63;
    for(unsigned i=0;i<64;i++) {
        Lane *p=&lanes[(start+i)&63];
        uint32_t owner=__atomic_load_n(&p->tid,__ATOMIC_RELAXED);
        if(owner==tid)return p;
        if(!owner && create && __atomic_compare_exchange_n(&p->tid,&owner,tid,0,__ATOMIC_RELAXED,__ATOMIC_RELAXED))return p;
    }
    return 0;
}

static void reset_group(Lane *p,Byte *group) {
    if(p->group==group && p->group_id==U32(group,0x10))return;
    p->group=group;p->group_id=U32(group,0x10);p->has_rights=0;p->prepared=0;
    if(++p->group_epoch==0) {
        for(unsigned i=0;i<512;i++)p->modifiers[i].epoch=0;
        p->group_epoch=1;
    }
}

/* Exact 4.6.0 conservative row pruning. No cached object addresses survive a
 * call. Unknown eligibility, script scopes, traits and promotion cases stay in
 * the original engine. All bounds are work limits, never game-rule limits. */
typedef struct {int64_t weight;int32_t count,group,job;int16_t rank;Byte flags,pad;} PopRow;
typedef struct {uint32_t first,last;} PopRange;

static Byte *population_object(uint32_t registry,uint32_t fallback,uint32_t id) {
    Byte *db=PTR(image,registry);uint32_t index=id&0xffffff;
    if(db && index<U32(db,0x20)) {
        Byte *object=PTR(PTR(db,0x18),(uintptr_t)index*16+8);
        if(object && U32(object,0x10)==id)return object;
    }
    return PTR(image,fallback);
}

/* These are exactly the first three, side-effect-free tests of 419e70.
 * The flags have just been refreshed by b34060. Neither 'possible' nor the
 * scripted weight has been reached when one of these tests rejects a row. */
static unsigned row_mask_reject(Byte *workspace,PopRow *row) {
    if((uint32_t)row->group>=U32(workspace,0x74) ||
       (uint32_t)row->job>=U32(workspace,0x8c))return 0;
    Byte *ref=PTR(workspace,0x68)+(uintptr_t)row->group*8;
    uint32_t job_id=U32(PTR(workspace,0x80),(uintptr_t)row->job*8);
    Byte *job=population_object(0x335a238,0x33588b0,job_id);
    Byte *def=PTR(job,0x18);
    if((def[0x964]&ref[5])!=def[0x964])return 1;
    unsigned present=0x400,absent=0;
    static const uint16_t bits[6]={1,0x80,0x100,0x200,0x800,0x1000};
    for(unsigned i=0;i<6;i++) {
        if(ref[4]&(1u<<i))present|=bits[i];else absent|=bits[i];
    }
    unsigned needed=*(uint16_t *)(def+0x2f8),excluded=*(uint16_t *)(def+0x2fa);
    return (needed&present)!=needed || (excluded&absent)!=excluded;
}

static void population_evaluate_rows(Byte *ctx,Byte *range_bytes) {
    PopRange range=*(PopRange *)range_bytes;Byte *w=PTR(ctx,0);
    uint32_t count=U32(w,0x5c),length=range.last-range.first;
    if(image[0x339b42b] || range.last>count || length>4096 || !length) {
        FN(0xc46370,void (*)(Byte *,Byte *))(ctx,range_bytes);return;
    }
    PopRow *rows=(PopRow *)PTR(w,0x50);
    /* A pair can straddle a worker boundary: odd indices are inert in the
     * original, but an even row still owns the following retention row. */
    uint32_t first=(range.first+1)&~1u;
    uint32_t cursor=first;unsigned calls=0,tail_pruned=0;
    while(cursor<range.last) {
        if(cursor+1<count && row_mask_reject(w,&rows[cursor])) {
            cursor+=2;tail_pruned=1;continue;
        }
        PopRange run={cursor,range.last};
        /* Recheck each rejected boundary after preceding native callbacks.
         * Never retain a rejection observed before an arbitrary callback. */
        if(++calls<=8) {
            for(uint32_t end=cursor+2;end<range.last;end+=2) {
                if(end+1<count && row_mask_reject(w,&rows[end])) {run.last=end;break;}
            }
        }
        FN(0xc46370,void (*)(Byte *,Byte *))(ctx,(Byte *)&run);
        cursor=run.last;tail_pruned=0;
    }
    /* Preserve the engine's worker iteration marker even when the last row
     * was pruned. No random/script evaluation is skipped on this path. */
    if(tail_pruned) {
        void *worker=FN(0x1d0b8e0,void *(*)(void))();
        Byte *state=FN(0x1d0aac0,Byte *(*)(void *))(worker);
        *(uint32_t *)(state+0x10)=(range.last-1)&~1u;
    }
}

EXPORT void promote_groups(Byte *workspace) {
    int n=I32(workspace,0x8c);
    if(image[0x339b42b] || n<0 || n>4096)goto original;
    for(int i=0;i<n;i++) {
        Byte *job=population_object(0x335a238,0x33588b0,
                                   U32(PTR(workspace,0x80),(uintptr_t)i*8));
        Byte *category=PTR(PTR(job,0x18),0xb80);
        /* Only the exact, constant-true validity method is eligible. */
        if(PTR(PTR(category,0),8)!=image+0x1c9600)goto original;
        int count=I32(job,0x154);
        if(count<0 || count>8192)goto original;
        for(int j=0;j<count;j++) {
            uint32_t id=U32(PTR(job,0x148),(uintptr_t)j*8);
            Byte *group=population_object(0x335a1d0,0x3358888,id);
            if(PTR(group,0x1a0)!=category)goto original;
        }
    }
    return;
original:
    FN(0xc48200,void (*)(Byte *))(workspace);
}


EXPORT void job_range(Byte *ctx,Byte *range) {
    Lane *p=lane(1);
    if(p) {
        p->depth++;p->group=0;
        if(++p->epoch==0){for(unsigned i=0;i<8;i++)p->jobs[i].epoch=0;p->epoch=1;}
    }
    population_evaluate_rows(ctx,range);
    if(p){p->depth--;p->group=0;}
}

EXPORT uint32_t common_rights(Byte *group) {
    Lane *p=lane(0);
    if(!p || p->depth!=1 || image[0x339b42b])return FN(0xb1e540,uint32_t (*)(Byte *))(group);
    reset_group(p,group);
    if(!p->has_rights){p->rights=FN(0xb1e540,uint32_t (*)(Byte *))(group);p->has_rights=1;}
    return p->rights;
}

static uint64_t modifier_value(Byte *group,int i,int type) {
    int64_t v=*(int64_t *)(PTR(group,0xa0)+(uintptr_t)i*16);
    if(U32(PTR(image,0x2a42d50),(intptr_t)type*0xb0+0xa8)&32) {
        if(v<0)v=0;if(v>100000)v=100000;
    }
    return (uint64_t)v;
}

static unsigned prepare_modifiers(Lane *p) {
    if(p->prepared)return 1;
    int n=I32(p->group,0x84);
    if(n>256)return 0;
    const int *types=(const int *)PTR(p->group,0x78);
    for(int i=0;i<n;i++) {
        int key=types[i];unsigned h=(uint32_t)key*2654435761u&511;
        while(p->modifiers[h].epoch==p->group_epoch && p->modifiers[h].key!=key)h=(h+1)&511;
        Modifier *m=&p->modifiers[h];
        if(m->epoch!=p->group_epoch){m->epoch=p->group_epoch;m->key=key;m->value=modifier_value(p->group,i,key);}
    }
    p->prepared=1;return 1;
}

static uint64_t lookup(Lane *p,int key) {
    unsigned h=(uint32_t)key*2654435761u&511;
    while(p->modifiers[h].epoch==p->group_epoch) {
        if(p->modifiers[h].key==key)return p->modifiers[h].value;
        h=(h+1)&511;
    }
    return 0;
}

/* Match the game's signed division and wrapping intermediate arithmetic,
 * including its large-value branch. Never substitute float or reassociate. */
static int64_t fixed(int64_t a,int64_t b) {
    if((uint64_t)a+0xb504f333<0x16a09e667 && (uint64_t)b+0xb504f333<0x16a09e667)
        return (int64_t)((uint64_t)a*(uint64_t)b)/100000;
    int64_t hi=a>b?a:b,lo=a>b?b:a;
    int64_t rem=(int64_t)((uint64_t)(hi%100000)*(uint64_t)lo);
    return (int64_t)((uint64_t)(rem/100000)+(uint64_t)(hi/100000)*(uint64_t)lo);
}

typedef struct {unsigned busy,valid,count;int64_t factor;uint64_t values[128],scaled[128];} RecipeVector;
static RecipeVector recipe_vectors[256];
#ifdef MLO_RECIPE_FIXTURE
static unsigned recipe_calcs;
EXPORT unsigned recipe_calculations(void){return recipe_calcs;}
#endif

/* Local numeric work only. Conditions, scalars and commit order stay outside. */
#ifdef MLO_RECIPE_FIXTURE
#define RECIPE_FIXED(v,f) (recipe_calcs++,(uint64_t)fixed((int64_t)(v),(f)))
#else
#define RECIPE_FIXED(v,f) ((uint64_t)fixed((int64_t)(v),(f)))
#endif
static unsigned cheap_recipe_inputs(const uint64_t *values,unsigned n,int64_t factor) {
    if(n>4 || (uint64_t)factor+0xb504f333>=0x16a09e667)return 0;
    for(unsigned i=0;i<n;i++)if(values[i]+0xb504f333>=0x16a09e667)return 0;
    return 1;
}

static void add_recipe_vector(uint64_t *out,const uint64_t *values,unsigned n,int64_t factor) {
    if(factor==100000){for(unsigned i=0;i<n;i++)out[i]+=values[i];return;}
    uintptr_t a=(uintptr_t)out,b=(uintptr_t)values;
    unsigned overlap=a<b+n*8 && b<a+n*8;
    if(!overlap && cheap_recipe_inputs(values,n,factor)) {
        for(unsigned i=0;i<n;i++)out[i]+=(uint64_t)((int64_t)(values[i]*(uint64_t)factor)/100000);
#ifdef MLO_RECIPE_FIXTURE
        recipe_calcs+=n;
#endif
        return;
    }
    RecipeVector *v=&recipe_vectors[((b>>4)^(b>>16))&255];unsigned idle=0;
    if(n>128 || overlap ||
       !__atomic_compare_exchange_n(&v->busy,&idle,1,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED)) {
        for(unsigned i=0;i<n;i++)out[i]+=RECIPE_FIXED(values[i],factor);
        return;
    }
    unsigned same=v->valid && v->count==n && v->factor==factor;
    unsigned i=0;
    if(same)for(;i+3<n;i+=4) {
        __m128i a=_mm_cmpeq_epi32(_mm_loadu_si128((const __m128i *)(values+i)),
                                  _mm_loadu_si128((const __m128i *)(v->values+i)));
        __m128i b=_mm_cmpeq_epi32(_mm_loadu_si128((const __m128i *)(values+i+2)),
                                  _mm_loadu_si128((const __m128i *)(v->values+i+2)));
        if(_mm_movemask_epi8(_mm_and_si128(a,b))!=65535)break;
        __m128i first=_mm_add_epi64(_mm_loadu_si128((const __m128i *)(out+i)),
                                    _mm_loadu_si128((const __m128i *)(v->scaled+i)));
        __m128i second=_mm_add_epi64(_mm_loadu_si128((const __m128i *)(out+i+2)),
                                     _mm_loadu_si128((const __m128i *)(v->scaled+i+2)));
        _mm_storeu_si128((__m128i *)(out+i),first);
        _mm_storeu_si128((__m128i *)(out+i+2),second);
    }
    for(;i<n;i++) {
        uint64_t cell=values[i];
        uint64_t scaled=same && v->values[i]==cell?v->scaled[i]:RECIPE_FIXED(cell,factor);
        v->values[i]=cell;v->scaled[i]=scaled;out[i]+=scaled;
    }
    v->count=n;v->factor=factor;v->valid=1;__atomic_store_n(&v->busy,0,__ATOMIC_RELEASE);
}
#undef RECIPE_FIXED

/* Arbitrary triggers/scalars keep their order and short-circuiting. Only
 * unchanged numeric cells reuse multiplication results. Commit each row before
 * evaluating the next trigger, since a callback may observe the current sum. */
EXPORT void recipe_resources(Byte *recipe,Byte *out,Byte *ctx,int64_t scale) {
    unsigned n=U32(PTR(out,0),12);Lane *p=lane(1);
    if(!p || p->recipe_depth || n>128 || image[0x339b42b]) {
        FN(0x1851a60,void (*)(Byte *,Byte *,Byte *,int64_t))(recipe,out,ctx,scale);return;
    }
    p->recipe_depth=1;
    int count=I32(recipe,0x14);
    for(int i=0;i<count;i++) {
        Byte *condition=PTR(recipe,8)+(uintptr_t)i*0xd8;
        if(I32(condition,0x8c)!=0) {
            if(!((Byte (*)(Byte *))PTR(PTR(ctx,0),0x38))(ctx))continue;
            if(!((Byte (*)(Byte *,Byte *))PTR(PTR(condition,0),8))(condition,ctx))continue;
        }
        int64_t scalar;
        scalar=*FN(0x3e5b70,int64_t *(*)(Byte *,int64_t *,Byte *))(PTR(recipe,0x38)+(uintptr_t)i*0x3d0,&scalar,ctx);
        int current_count=I32(PTR(out,0),12);
        if(current_count<=0)continue;
        int64_t factor=fixed(scalar,scale);
        Byte *source=PTR(PTR(recipe,0x20),(uintptr_t)i*32);
        add_recipe_vector((uint64_t *)PTR(PTR(out,0),0),(const uint64_t *)PTR(source,0),(unsigned)current_count,factor);
    }
    p->recipe_depth=0;
}

static int64_t numeric_weight(Lane *p,int64_t base,int64_t bonus,int power) {
    unsigned h=(unsigned)(((uint64_t)base>>3)^((uint64_t)bonus>>5)^(unsigned)power)&63;
    Weight *w=&p->weights[h];
    if(w->valid && w->base==base && w->bonus==bonus && w->power==power)return w->result;
    int64_t factor=100000;
    for(int i=0;i<power;i++)factor=fixed(factor,bonus);
    int64_t result=fixed(base,factor);
    *w=(Weight){base,bonus,result,power,1};return result;
}

static int linear_assignment(Byte *job,uint32_t id,int *count) {
    Byte *rows=PTR(job,0x148);
    for(int i=0;i<I32(job,0x154);i++)if(U32(rows,i*8)==id){*count=I32(rows,i*8+4);return 1;}
    return 0;
}

static int assignment(Lane *p,Byte *job,uint32_t id,int *count) {
    int n=I32(job,0x154);
    if(n<8 || n>64)return linear_assignment(job,id,count);
    JobIndex *j=&p->jobs[((uintptr_t)job>>4)&7];
    if(j->job!=job || j->epoch!=p->epoch) {
        for(unsigned k=0;k<128;k++)j->rows[k].epoch=0;
        Byte *rows=PTR(job,0x148);
        for(int i=0;i<n;i++) {
            uint32_t key=U32(rows,i*8);unsigned h=key*2654435761u&127;
            while(j->rows[h].epoch && j->rows[h].id!=key)h=(h+1)&127;
            if(!j->rows[h].epoch)j->rows[h]=(Assignment){key,1,I32(rows,i*8+4)};
        }
        j->job=job;j->epoch=p->epoch;
    }
    unsigned h=id*2654435761u&127;
    while(j->rows[h].epoch) {
        if(j->rows[h].id==id){*count=j->rows[h].count;return 1;}
        h=(h+1)&127;
    }
    return 0;
}

EXPORT int64_t *job_weight(Byte *job,int64_t *out,Byte *ctx) {
    Lane *p=lane(0);
    if(!p || p->depth!=1 || image[0x339b42b] || *(uint64_t *)(ctx+8)!=32 ||
       !p->group || p->group_id!=U32(ctx,0x10) || !prepare_modifiers(p))
        return FN(0x91a770,int64_t *(*)(Byte *,int64_t *,Byte *))(job,out,ctx);
    Byte *def=PTR(job,0x18),*category=PTR(def,0xb80);
    /* Dynamic scripts are evaluated every time before checking numeric inputs. */
    p->depth++;
    FN(0x3d8eb0,int64_t *(*)(Byte *,int64_t *,Byte *))(def+0xaa0,out,ctx);
    p->depth--;
    out[1]=-100000;*(int32_t *)(out+2)=0;
    if(*out>=0) {
        uint64_t bonus=100000+lookup(p,26)+lookup(p,I32(def,0x8c))+lookup(p,27)+
                       lookup(p,I32(def,0x90))+lookup(p,I32(category,0xb40));
        *out=numeric_weight(p,*out,(int64_t)bonus,I32(image,0x335a47c));
    }
    int count;
    if(assignment(p,job,U32(ctx,0x10),&count)) {
        out[1]=fixed(*out,*(int64_t *)(category+0x8a8));*(int32_t *)(out+2)=count;
    }
    return out;
}

/* The economy cache accepts only numeric source tables: no trigger, scripted
 * scalar, or triggered economic-category modifier may be hidden from its key.
 * The key contains the complete consumed numeric data, not just an ID/hash. */
typedef struct {
    Snapshot inputs;
    uint64_t delta[128];
} SourceResult;
typedef struct {
    unsigned busy,valid,count,rows;
    Snapshot common;
    SourceResult sources[16];
    uint64_t total[128];
} Economy;
static Economy economy_cache[64];
typedef void (*EconomyFn)(Byte *,Byte *,int64_t,Byte *);

static void put(Snapshot *s,uint64_t v) {
    if(s->length==1024){s->ok=0;return;}
    s->words[s->length++]=v;s->hash=(s->hash^v)*1099511628211ull;
}

static Byte *colony(uint32_t id) {
    Byte *db=PTR(image,0x335a388);uint32_t index=id&0xffffff;
    if(db && index<U32(db,0x20)) {
        Byte *p=PTR(PTR(db,0x18),(uintptr_t)index*16+8);
        if(p && U32(p,0x10)==id)return p;
    }
    return PTR(image,0x3359b88);
}

static unsigned virtual_bool(Byte *p,unsigned offset) {
    return ((Byte (*)(Byte *))PTR(PTR(p,0),offset))(p)!=0;
}

static void snapshot_modifiers(Snapshot *s,Byte *m) {
    int n=I32(m,0x1c);
    if(n<0 || n>256){s->ok=0;return;}
    put(s,(unsigned)n);
    for(int i=0;i<n;i++) {
        int type=I32(PTR(m,0x10),i*4);
        put(s,(uint32_t)type);put(s,*(uint64_t *)(PTR(m,0x38)+i*16));
        put(s,U32(PTR(image,0x2a42d50),(intptr_t)type*0xb0+0xa8)&32);
    }
}

static void snapshot_category(Snapshot *s,Byte *category,unsigned count,unsigned upkeep) {
    for(unsigned depth=0;depth<8 && s->ok;depth++) {
        unsigned valid=virtual_bool(category,8);put(s,valid);
        if(!valid)return;
        if(I32(category,upkeep?0x14c:0x134)!=0){s->ok=0;return;}
        put(s,U32(category,0x168));put(s,U32(category,upkeep?0xfc:0xf4));
        Byte *keys=PTR(category,0xd8);
        for(unsigned i=0;i<count;i++) {
            put(s,U32(keys,i*32+(upkeep?16:8)));put(s,U32(keys,i*32+(upkeep?20:12)));
        }
        category=PTR(category,0xc8);
    }
    s->ok=0;
}

static void snapshot_recipe(Snapshot *s,Byte *recipe,unsigned count) {
    int n=I32(recipe,0x14);
    if(n<0 || n>16){s->ok=0;return;}
    put(s,(unsigned)n);
    for(int i=0;i<n && s->ok;i++) {
        Byte *condition=PTR(recipe,8)+i*0xd8,*weight=PTR(recipe,0x38)+i*0x3d0;
        if(I32(condition,0x8c)!=0 || PTR(weight,0x3b8)){s->ok=0;return;}
        Byte *vector=PTR(PTR(recipe,0x20),i*32);
        if(U32(vector,12)!=count){s->ok=0;return;}
        put(s,*(uint64_t *)(weight+0x3c8));
        uint64_t *values=(uint64_t *)PTR(vector,0);
        for(unsigned j=0;j<count;j++)put(s,values[j]);
    }
}

static void begin_snapshot(Snapshot *s) {
    s->length=0;s->ok=1;s->hash=1469598103934665603ull;
}

static unsigned same_snapshot(const Snapshot *a,const Snapshot *s) {
    if(a->length!=s->length || a->hash!=s->hash)return 0;
    for(unsigned i=0;i<s->length;i++)if(a->words[i]!=s->words[i])return 0;
    return 1;
}

static void copy_snapshot(Snapshot *to,const Snapshot *from) {
    to->length=from->length;to->hash=from->hash;to->ok=from->ok;
    for(unsigned i=0;i<from->length;i++)to->words[i]=from->words[i];
}

/* Only preflighted constant recipes and non-triggered categories reach here.
 * Native per-source arithmetic preserves fixed-point rounding before summation.
 * Context is unused on these verified branches; descriptions use the original. */
static void source_delta(Byte *row,int64_t scale,Byte *mod,unsigned n,unsigned upkeep,unsigned modifiers,uint64_t *delta) {
    uint64_t scratch[128];
    struct {uint64_t *values;uint32_t capacity,count;} data={delta,n,n},temp={scratch,n,n};
    void *handle=&data,*temporary=&temp;
    for(unsigned i=0;i<n;i++){delta[i]=0;scratch[i]=0;}
    int64_t factor=fixed(*(const int64_t *)(row+16),scale);
    FN(0x1851a60,void (*)(Byte *,void *,Byte *,int64_t))(PTR(row,8),&handle,0,factor);
    if(modifiers) FN(upkeep?0x461860:0x461540,void (*)(uintptr_t,Byte *,Byte *,Byte *,int64_t,void *,void *,Byte *))
        (0,PTR(row,0),0,mod,factor,&handle,&temporary,0);
}

static unsigned reuse_economy(Snapshot *s,Byte *rows,unsigned records,Byte *out,int64_t scale,
                              Byte *mod,unsigned n,unsigned upkeep,unsigned modifiers) {
    Economy *e=&economy_cache[(s->hash^(s->hash>>32))&63];unsigned idle=0;
    if(!__atomic_compare_exchange_n(&e->busy,&idle,1,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED))return 0;
    unsigned result=0;
    if(!e->valid || e->count!=n || !same_snapshot(&e->common,s)) {
        e->valid=0;e->rows=0;e->count=n;
        for(unsigned i=0;i<n;i++)e->total[i]=0;
        copy_snapshot(&e->common,s);
    }
    for(unsigned j=0;j<records;j++) {
        Byte *row=rows+j*24;begin_snapshot(s);put(s,*(const uint64_t *)(row+16));
        snapshot_recipe(s,PTR(row,8),n);
        if(modifiers && s->ok)snapshot_category(s,PTR(row,0),n,upkeep);
        if(!s->ok){e->valid=0;goto done;}
        SourceResult *r=&e->sources[j];
        if(j<e->rows && same_snapshot(&r->inputs,s))continue;
        if(j<e->rows)for(unsigned i=0;i<n;i++)e->total[i]-=r->delta[i];
        source_delta(row,scale,mod,n,upkeep,modifiers,r->delta);
        copy_snapshot(&r->inputs,s);
        for(unsigned i=0;i<n;i++)e->total[i]+=r->delta[i];
    }
    for(unsigned j=records;j<e->rows;j++)
        for(unsigned i=0;i<n;i++)e->total[i]-=e->sources[j].delta[i];
    e->rows=records;e->valid=1;
    uint64_t *values=(uint64_t *)PTR(PTR(out,0),0);
    for(unsigned i=0;i<n;i++)values[i]+=e->total[i];
    result=1;
done:
    __atomic_store_n(&e->busy,0,__ATOMIC_RELEASE);
    return result;
}

static void economy(Byte *object,Byte *out,int64_t scale,Byte *tooltip,unsigned kind) {
    const uintptr_t targets[4]={0x45c3c0,0x45d2e0,0xb18a90,0xb19960};
    EconomyFn original=FN(targets[kind],EconomyFn);
    if(OFF27){original(object,out,scale,tooltip);return;}
    Byte *world=PTR(image,0x3359b98);
    if(tooltip || !object || !world || world[0xa0]!=1 || image[0x339b42b]) {
        original(object,out,scale,tooltip);return;
    }
    unsigned n=U32(PTR(out,0),12);Byte *catalog=PTR(image,0x3357ad0);
    unsigned upkeep=kind&1,group=kind>>1,offset=(group?0x4c0:0x28)+upkeep*24;
    int records=I32(object,offset+12);
    if(!records)return;
    Lane *p=lane(1);
    if(!p || p->economy_depth || n>128 || U32(catalog,0x64)!=n || records<0 || records>16) {
        original(object,out,scale,tooltip);return;
    }
    p->economy_depth=1;
    Snapshot *s=&p->scratch;begin_snapshot(s);
    put(s,kind);put(s,(uint64_t)scale);put(s,n);put(s,*(uint64_t *)(image+0x3397d80));
    Byte *category_catalog=PTR(image,0x3357ad8);
    if(!category_catalog || U32(category_catalog,0x64)!=n)s->ok=0;
    for(unsigned i=0;i<n && s->ok;i++) {
        Byte *resource=PTR(PTR(catalog,0x58),i*8);
        if(U32(resource,8)!=i || PTR(PTR(category_catalog,0x58),i*8)!=resource)s->ok=0;
    }
    Byte *m=group?object+0x50:colony(U32(object,0x200))+0x170;
    unsigned modifiers=!virtual_bool(m,0x40);put(s,modifiers);
    if(s->ok && modifiers)snapshot_modifiers(s,m);
    if(!s->ok || !reuse_economy(s,PTR(object,offset),records,out,scale,m,n,upkeep,modifiers))
        original(object,out,scale,tooltip);
    p->economy_depth=0;
}

EXPORT void job_production(Byte *p,Byte *out,int64_t scale,Byte *tip){economy(p,out,scale,tip,0);}
EXPORT void job_upkeep(Byte *p,Byte *out,int64_t scale,Byte *tip){economy(p,out,scale,tip,1);}
static int (*aggregate_disabled)(Byte *);
EXPORT void group_production(Byte *p,Byte *out,int64_t scale,Byte *tip){if(!aggregate_disabled||!aggregate_disabled(p))economy(p,out,scale,tip,2);}
EXPORT void group_upkeep(Byte *p,Byte *out,int64_t scale,Byte *tip){if(!aggregate_disabled||!aggregate_disabled(p))economy(p,out,scale,tip,3);}
int native_entry(void *module,unsigned reason,void *reserved){(void)module;(void)reason;(void)reserved;return 1;}

EXPORT unsigned configure_ai_economy(int (*predicate)(Byte *)){
 if(!predicate||(aggregate_disabled&&aggregate_disabled!=predicate))return 0;
 aggregate_disabled=predicate;return 1;
}
