#define M_CHANNEL 152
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
/* Own bounded snapshot cache for one researched country modifier producer.
   Original arithmetic/aggregation remains the authority on every cache miss. */
typedef unsigned char U8;
typedef unsigned int U32;
typedef unsigned long long U64;
typedef unsigned char *Ptr;
typedef U64 (*CountryFn)(Ptr);
typedef U8 (*Predicate)(Ptr);
#define API __declspec(dllexport)
#define WORDS 1024
#define SLOTS 128
#define P(p,o) (*(Ptr *)((p)+(o)))
#define D(p,o) (*(U32 *)((p)+(o)))
#define Q(p,o) (*(U64 *)((p)+(o)))
typedef struct { U32 count, sources, weighted, padding; U64 data[WORDS]; } Key;
typedef struct {
    _Alignas(64) U32 lock; U32 valid, previous, day;
    U64 output;
    Key keys[2];
} Entry;
static Entry entries[SLOTS];
static Ptr *world_slot, *registry_slot, *fallback_slot, *scope_fallback_slot, *metadata_slot, *tag_slot;
static U64 *multiplier_slot, *weight_bonus_slot;
static CountryFn original_branch, original_pulse;
static U32 *delay_slot;
static U32 disabled, audit_stride = 257, cache_enabled = 1, cadence_enabled = 1;
static U64 counters[43];
typedef Ptr (*SelectFn)(Ptr,Ptr);
static Ptr *selector_fallback;
static SelectFn original_selector;
static U32 selector_disabled, selector_stride = 257;
static U64 selector_fast_calls;
enum { CALLS, HITS, MISSES, AUDITS, MISMATCHES, UNSUPPORTED, BUSY, BYPASS,
       NONEMPTY, WORD_COUNT, PULSES, SKIPPED, DUE, DIRTY, BAD_WORLD, ORIGINAL,
       CHANGED_OUTPUT, UNSTABLE_INPUT, SELECT_CALLS, SELECT_FAST, SELECT_FALLBACK,
       SELECT_AUDIT, SELECT_MISMATCH, NONEMPTY_HITS, NONEMPTY_AUDITS, NONEMPTY_MISSES,
       SOURCES, EMPTY_SOURCES, WEIGHTED_SOURCES, WEIGHTED_CALLS, WEIGHTED_HITS,
       WEIGHTED_AUDITS, WEIGHTED_MISSES,
       TRAD_CALLS, TRAD_FAST, TRAD_FALLBACK, TRAD_AUDIT, TRAD_MISMATCH,
       TRAD_BUSY, TRAD_RECORDS_FAST, TRAD_RECORDS_AUDIT, TRAD_APPLY, TRAD_CONDITIONS };

int native_entry(void *module, unsigned int reason, void *reserved) { return 1; }
static void inc(U32 n) { (void)n; }
static int active(Ptr world) { return world && world[0xa0] == 1; }
static int put(Key *key, U64 value) {
    if (key->count == WORDS) return 0;
    key->data[key->count++] = value;
    return 1;
}
static U8 predicate(Ptr object, U32 offset) {
    return ((Predicate)P(P(object,0),offset))(object);
}
static Ptr resolve(U32 id) {
    Ptr registry = *registry_slot;
    U32 index = id & 0xffffff;
    if (!registry || index >= D(registry,0x20)) return *fallback_slot;
    Ptr result = P(P(registry,0x18),16ull*index+8);
    if (!result || D(result,8) != id) return *fallback_slot;
    return result;
}
static int records(Key *key, Ptr modifier) {
    U32 count = D(modifier,0x44);
    if (count > 256) return 0;
    Ptr data = P(modifier,0x38), metadata = *metadata_slot;
    if (!put(key,count) || (count && (!data || !metadata))) return 0;
    if(count>(WORDS-key->count)/4)return 0;
    U64 *out=key->data+key->count;
    for(U32 i=0;i<count;++i){
        Ptr record=data+16ull*i;
        U32 type=D(record,8);
        if(type>65535)return 0;
        Ptr info=metadata+0xb0ull*type;
        out[0]=Q(record,0);out[1]=Q(record,8);
        out[2]=D(info,0x9c);out[3]=D(info,0xa8)&0x20000000;
        out+=4;
    }
    key->count+=4*count;
    return 1;
}
static int source_key(Key *key, U32 id) {
    Ptr source = resolve(id);
    if (!source || !P(source,0x20)) return 0;
    Ptr modifier = P(source,0x20)+0x3e8;
    U8 empty = predicate(modifier,0x40);
    if (!put(key,id) || !put(key,(U64)source) || !put(key,(U64)modifier) || !put(key,empty)) return 0;
    /* The original weight helper is pure; its output is unused for an empty
       descriptor. Recheck emptiness every call, but omit irrelevant weights. */
    if (empty) return 1;
    ++key->weighted;
    if (!put(key,source[0x22e])) return 0;
    if (source[0x22e] && !put(key,*weight_bonus_slot)) return 0;
    return put(key,Q(source,0x50)) && put(key,Q(source,0x58)) &&
           put(key,*multiplier_slot) && records(key,modifier);
}
static int snapshot(Key *key, Ptr country, Ptr world) {
    key->count = 0; key->sources = 0; key->weighted = 0;
    Ptr scope = P(country,0x2f60);
    if (!scope) return 0;
    if (!predicate(scope,0x88)) scope = *scope_fallback_slot;
    if (!scope) return 0;
    U32 count = D(scope,0x34);
    if (count > 64) return 0;
    key->sources = count;
    Ptr ids = P(scope,0x28);
    if (count && !ids) return 0;
    if (!put(key,(U64)country) || !put(key,D(country,0x20)) || !put(key,(U64)world) ||
        !put(key,(U64)scope) || !put(key,(U64)*tag_slot) ||
        !put(key,(U64)*metadata_slot) || !put(key,count)) return 0;
    for (U32 i=0; i<count; ++i) if (!source_key(key,D(ids,4ull*i))) return 0;
    return 1;
}
static int equal(const Key *a, const Key *b) {
    if (a->count != b->count) return 0;
    /* 147. Compare complete initialized words only. No digest is authoritative. */
    U32 i=0;
    if(a->count<24){
        for(;i<a->count;i++)if(a->data[i]!=b->data[i])return 0;
        return 1;
    }
    for(;i+8<=a->count;i+=8){
        const __m128i *l=(const __m128i*)(a->data+i),*r=(const __m128i*)(b->data+i);
        __m128i q0=_mm_xor_si128(_mm_loadu_si128(l),_mm_loadu_si128(r));
        __m128i q1=_mm_xor_si128(_mm_loadu_si128(l+1),_mm_loadu_si128(r+1));
        __m128i q2=_mm_xor_si128(_mm_loadu_si128(l+2),_mm_loadu_si128(r+2));
        __m128i q3=_mm_xor_si128(_mm_loadu_si128(l+3),_mm_loadu_si128(r+3));
        __m128i changed=_mm_or_si128(_mm_or_si128(q0,q1),_mm_or_si128(q2,q3));
        if(_mm_movemask_epi8(_mm_cmpeq_epi8(changed,_mm_setzero_si128()))!=65535)return 0;
    }
    for(;i<a->count;++i)if(a->data[i]!=b->data[i])return 0;
    return 1;
}
/* 147. Only the owner of the country slot may switch these two banks. */
static inline Key *prior147(Entry *e){return &e->keys[e->previous];}
static inline Key *work147(Entry *e){return &e->keys[e->previous^1];}
static U64 rebuild(Ptr country) { inc(ORIGINAL); return original_branch(country); }
static U64 audit(Entry *entry, Ptr country) {
    inc(AUDITS);
    if (work147(entry)->sources) inc(NONEMPTY_AUDITS);
    if (work147(entry)->weighted) inc(WEIGHTED_AUDITS);
    U64 before = Q(country,0x1648), result = rebuild(country);
    if ((result & 255) || before != Q(country,0x1648)) {
        inc(MISMATCHES); __atomic_store_n(&disabled,1,__ATOMIC_RELAXED); entry->valid = 0;
    }
    return result;
}
static U64 hit(Entry *entry, Ptr country) { (void)entry; (void)country; return 0; }
static U64 miss(Entry *entry, Ptr country, Ptr world, U32 day) {
    inc(MISSES);
    if (work147(entry)->sources) inc(NONEMPTY_MISSES);
    if (work147(entry)->weighted) inc(WEIGHTED_MISSES);
    entry->previous^=1;
    U64 result = rebuild(country);
    entry->output = Q(country,0x1648); entry->day = day;
    entry->valid = snapshot(work147(entry),country,world) && equal(prior147(entry),work147(entry));
    if (!entry->valid) inc(UNSTABLE_INPUT);
    return result;
}
static U64 locked_call(Entry *entry, Ptr country, Ptr world) {
    if (!snapshot(work147(entry),country,world)) {
        inc(UNSUPPORTED); entry->valid=0; return rebuild(country);
    }
    if (work147(entry)->sources) inc(NONEMPTY);
    if (work147(entry)->weighted) inc(WEIGHTED_CALLS);
    (void)0;
    (void)0;
    (void)0;
    (void)0;
    U32 day = D(world,0xc4);
    int same_output = entry->output == Q(country,0x1648);
    if (entry->valid && !same_output) inc(CHANGED_OUTPUT);
    if (entry->valid && day >= entry->day && same_output && equal(prior147(entry),work147(entry))) {
        entry->day=day; return hit(entry,country);
    }
    return miss(entry,country,world,day);
}
/* Keep the last applied country modifier branch in force for at most 90 days.
   This producer updates the country's own table. No table pointer or
   numeric amount is written back. The next unpredicted call rebuilds it. */
#define M_CAP 512
typedef struct {MU id,player,stable,until;MQ registry,country;} MRow;
static int m_prepare(MRow *r,MU day){
    r->until=day+91u; /* includes the next 90-day pulse */
    return r->stable!=0;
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
#define WINDOW174 90u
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

static U64 m_frozen(Entry *entry,Ptr country,Ptr world){
    MNow n;MU id=D(country,0x20);
    if(!m_now(&n)||n.world!=(uintptr_t)world||m_resolve(0x335a1e8,id,0x20)!=country)
        return locked_call(entry,country,world);
    MU hash=m_hash(id);MCell *c=m_read(&n,hash);
    if(c){
        const MRow *r=&c->row;
        if(r->id==id&&r->country==(uintptr_t)country&&r->registry==(uintptr_t)*registry_slot&&
           r->player==D(country,0x361c)&&n.day<r->until){
            entry->valid=0;used174(c,&n);return hit(entry,country);
        }
        m_drop(c);
    }
    U64 val=locked_call(entry,country,world);
    if(!(val&255)&&entry->valid&&n.epoch==MLOAD(*m_epoch)&&m_resolve(0x335a1e8,id,0x20)==country){
        c=m_offer(&n,hash);
        if(c){
            MRow *r=&c->row;r->id=id;r->player=D(country,0x361c);r->stable=1;
            r->registry=(uintptr_t)*registry_slot;r->country=(uintptr_t)country;m_send(c);
        }
    }
    return val;
}

API U64 cached_branch(Ptr country) {
    inc(CALLS); Ptr world = *world_slot;
    if (!cache_enabled || __atomic_load_n(&disabled,__ATOMIC_RELAXED) || !active(world)) {
        inc(BYPASS); return rebuild(country);
    }
    Entry *entry = &entries[D(country,0x20) & (SLOTS-1)];
    U32 expected = 0;
    if (!__atomic_compare_exchange_n(&entry->lock,&expected,1,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED)) {
        inc(BUSY); return rebuild(country);
    }
    U64 result = m_base?m_frozen(entry,country,world):locked_call(entry,country,world);
    __atomic_store_n(&entry->lock,0,__ATOMIC_RELEASE);
    return result;
}
API U64 periodic_country(Ptr country) {
    inc(PULSES); Ptr world = *world_slot;
    if (!cadence_enabled || !active(world) || (*delay_slot != 5 && *delay_slot != 90)) {
        inc(BAD_WORLD); return original_pulse(country);
    }
    if (country[0x16e8]) { inc(DIRTY); return original_pulse(country); }
    /* Match the original uint32 day+ID arithmetic; this call is already five-day gated. */
    if ((U32)(D(world,0xc4)+D(country,0x20)) % 90 == 0) {
        inc(DUE); return original_pulse(country);
    }
    inc(SKIPPED); return 0;
}
API U32 configure(void **bindings, U32 count, U32 stride, U32 cache, U32 cadence) {
    if (count != 11 || !stride) return 0;
    for (U32 i=0; i<count; ++i) if (!bindings[i]) return 0;
    world_slot=bindings[0]; registry_slot=bindings[1]; fallback_slot=bindings[2];
    scope_fallback_slot=bindings[3]; multiplier_slot=bindings[4]; metadata_slot=bindings[5];
    tag_slot=bindings[6]; original_branch=(CountryFn)bindings[7]; original_pulse=(CountryFn)bindings[8];
    delay_slot=bindings[9]; weight_bonus_slot=bindings[10]; audit_stride=stride; cache_enabled=cache; cadence_enabled=cadence;
    return 1;
}
/* Only the three researched calls inside 0x756060 use this adapter.
   No variants means 0x42f400 returns its fallback without evaluating scripts.
   Read fallback validity/flag now; never keep an answer across game changes. */
API Ptr static_selector(Ptr definition, Ptr country) {
    inc(SELECT_CALLS);
    Ptr fallback = *selector_fallback;
    if (__atomic_load_n(&selector_disabled,__ATOMIC_RELAXED) ||
        D(definition,0xa2c) != 0 || !fallback) {
        inc(SELECT_FALLBACK); return original_selector(definition,country);
    }
    Ptr answer = predicate(fallback,0x38) && !(fallback[0x2e8] & 1)
                 ? fallback+0x118 : definition+0x128;
    return answer;
}
API U32 configure_selector(Ptr *fallback, SelectFn original, U32 stride) {
    if (!fallback || !original || !stride) return 0;
    selector_fallback=fallback; original_selector=original; selector_stride=stride;
    return 1;
}
API U32 selector_is_disabled(void) { return __atomic_load_n(&selector_disabled,__ATOMIC_RELAXED); }
API double metric(U32 index) { (void)index; return 0; }
API U32 is_disabled(void) { return __atomic_load_n(&disabled,__ATOMIC_RELAXED); }
API U32 state_bytes(void) { return sizeof(entries); }

/* Skip unused script-context preparation only at the researched tradition CALL.
   Constant modifiers still go through the game's original applying function.
   Nonzero swap counts, conditions, special mode, or a valid fallback keep the
   entire original path. No decision is cached across calls. */
typedef void (*TraditionFn)(Ptr,Ptr,Ptr,U8);
typedef void (*ApplyFn)(Ptr,Ptr,U64);
typedef void (*ConditionsFn)(Ptr,Ptr,Ptr,U64);
typedef U32 (*ThreadFn)(void);
static TraditionFn original_tradition;
static ApplyFn original_apply;
static ConditionsFn original_conditions;
static ThreadFn current_thread;
static Ptr *tradition_fallback;
static U32 tradition_disabled, tradition_stride=257, audit_owner;
static U64 tradition_eligible;
typedef struct { Ptr destination, descriptor, conditions; U32 applied, checked, wrong; } AuditFrame;
static AuditFrame tradition_audit;

API void tradition_apply_probe(Ptr destination, Ptr descriptor, U64 scale) {
    inc(TRAD_APPLY);
    if (__atomic_load_n(&audit_owner,__ATOMIC_ACQUIRE)==current_thread()) {
        ++tradition_audit.applied;
        if (destination!=tradition_audit.destination || descriptor!=tradition_audit.descriptor || scale!=100000)
            tradition_audit.wrong=1;
    }
    original_apply(destination,descriptor,scale);
}
API void tradition_conditions_probe(Ptr destination, Ptr conditions, Ptr context, U64 scale) {
    inc(TRAD_CONDITIONS);
    if (__atomic_load_n(&audit_owner,__ATOMIC_ACQUIRE)==current_thread()) {
        ++tradition_audit.checked;
        if (destination!=tradition_audit.destination || conditions!=tradition_audit.conditions ||
            scale!=100000 || D(conditions,0x14)!=0) tradition_audit.wrong=1;
    }
    original_conditions(destination,conditions,context,scale);
}
static void audit_tradition(Ptr definition, Ptr destination, Ptr country, U32 has_records) {
    U32 expected=0, tid=current_thread();
    if (!tid || !__atomic_compare_exchange_n(&audit_owner,&expected,tid,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED)) {
        inc(TRAD_BUSY); original_tradition(definition,destination,country,0); return;
    }
    tradition_audit.destination=destination;
    tradition_audit.descriptor=definition+0x2a0;
    tradition_audit.conditions=definition+0x420;
    tradition_audit.applied=0; tradition_audit.checked=0; tradition_audit.wrong=0;
    inc(TRAD_AUDIT);
    if (has_records) inc(TRAD_RECORDS_AUDIT);
    /* Apply exactly once: on audits the original does all work, and the two
       callsite probes observe which inputs it actually passes to the applyers. */
    original_tradition(definition,destination,country,0);
    if (tradition_audit.wrong || tradition_audit.applied!=1 || tradition_audit.checked!=1) {
        inc(TRAD_MISMATCH); __atomic_store_n(&tradition_disabled,1,__ATOMIC_RELAXED);
    }
    __atomic_store_n(&audit_owner,0,__ATOMIC_RELEASE);
}
API void static_tradition(Ptr definition, Ptr destination, Ptr country, U8 special) {
    inc(TRAD_CALLS);
    Ptr fallback=*tradition_fallback;
    if (__atomic_load_n(&tradition_disabled,__ATOMIC_RELAXED) || special ||
        D(definition,0x634)!=0 || D(definition,0x434)!=0 || !fallback || predicate(fallback,0x38)) {
        inc(TRAD_FALLBACK); original_tradition(definition,destination,country,special); return;
    }
    original_apply(destination,definition+0x2a0,100000);
}
API U32 configure_tradition(void **bindings, U32 count, U32 stride) {
    if (count!=5 || !stride) return 0;
    for (U32 i=0;i<count;++i) if (!bindings[i]) return 0;
    tradition_fallback=bindings[0]; original_tradition=(TraditionFn)bindings[1];
    original_apply=(ApplyFn)bindings[2]; original_conditions=(ConditionsFn)bindings[3];
    current_thread=(ThreadFn)bindings[4]; tradition_stride=stride;
    return 1;
}
API U32 tradition_is_disabled(void) { return __atomic_load_n(&tradition_disabled,__ATOMIC_RELAXED); }
