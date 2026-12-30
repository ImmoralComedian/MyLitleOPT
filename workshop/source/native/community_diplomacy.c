#define M_CHANNEL 146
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

/* 168. Settings for already admitted code. The optional settings adapter binds
 * one aligned word owned by a process-lifetime DLL before simulation starts.
 * The word is published with one store. No worker calls JS, IO or the UI.
 * Without that adapter the launcher's ordinary filtered selection still applies. */
#include <stdint.h>
#define MLO168_ALL 0xfffffu
static _Alignas(8) uint64_t local168=UINT64_C(0x1000fffff);
static uint64_t *word168=&local168;
static unsigned limit168=MLO168_ALL;
static unsigned bound168;
static inline uint64_t read168(void){return __atomic_load_n(word168,__ATOMIC_ACQUIRE);}
static inline unsigned on168(unsigned n){return (unsigned)(read168()>>n)&1u;}
__declspec(dllexport) uint64_t *mlo168_word(void){return &local168;}
__declspec(dllexport) unsigned mlo168_bind(uint64_t *addr,unsigned mask){
    if(bound168||!addr||((uintptr_t)addr&7u)||mask>MLO168_ALL)return 0;
    word168=addr;limit168=mask;bound168=1;
    return 168;
}
__declspec(dllexport) unsigned mlo168_publish(unsigned mask){
    if(!bound168||word168!=&local168||(mask&~limit168)||
       ((mask&(1u<<12))&&!(mask&(1u<<9))))return 0;
    uint64_t v=read168();
    if((unsigned)v!=mask){
        if((v>>32)==UINT32_MAX)return 0;
        __atomic_store_n(word168,((v>>32)+1)*UINT64_C(0x100000000)+mask,__ATOMIC_RELEASE);
    }
    return 168;
}
__declspec(dllexport) unsigned mlo168_status(void){return (unsigned)read168();}

/* Preset policy is immutable once the pre-simulation owner has bound it.
 * A sight change only publishes one bit. The owner latches it between
 * complete joined knowledge phases, before its workers access the new bank. */
static unsigned long active169=1,requested169=1,plain169,started169;
__declspec(dllexport) unsigned selection169_start(unsigned ordinary,unsigned sight){
    if(ordinary>=8192||sight>1||started169)return 0;
    plain169=ordinary;
    requested169=active169=sight;started169=1;
    return 1;
}
__declspec(dllexport) unsigned selection169_sight(unsigned enabled){
    if(!started169||enabled>1)return 0;
    __atomic_store_n(&requested169,enabled,__ATOMIC_RELEASE);
    return 1;
}
static unsigned sight169(void){return __atomic_load_n(&active169,__ATOMIC_ACQUIRE);}
__declspec(dllexport) unsigned selection169_status(void){
    return sight169()|(__atomic_load_n(&requested169,__ATOMIC_ACQUIRE)<<1)|((plain169&1u)<<2)|(started169<<3);
}
static unsigned boundary169(void){
    unsigned next=__atomic_load_n(&requested169,__ATOMIC_ACQUIRE);
    if(next==sight169())return 0;
    __atomic_store_n(&active169,next,__ATOMIC_RELEASE);
    return 1;
}

#define OFF50 (plain169 & 1u)
#define OFF51 (plain169 & 2u)
#define OFF59 (plain169 & 4u)
#define OFF61 (plain169 & 8u)
#define OFF62 (plain169 & 16u)
#define OFF72 (plain169 & 32u)
#define OFF76 (plain169 & 64u)
#define OFF79 (plain169 & 128u)
#define OFF81 (plain169 & 256u)
#define OFF85 (plain169 & 512u)
#define OFF37 (plain169 & 1024u)
#define OFF38 (plain169 & 2048u)
#define OFF39 (plain169 & 4096u)
#define OFFBIT37 1024u

/* Own cadence adapter. The engine remains owner of country+33f8. */
#include <stdint.h>
static void economy138_control(uint32_t,uint32_t);
static int omni136_ai(unsigned char *);
static int omni136_try_country(unsigned char *);
static int omni136_skip_snapshot(void);
static void omni136_control(uint32_t,uint32_t);

static int i130_faction_ai(unsigned char *);
static uint64_t i130_generation;
static int i130_module_ai(unsigned char *);
static int f155_unavailable(unsigned char *base,unsigned char *module);
static int64_t *i130_support(unsigned char *,int64_t *);
static int64_t i130_get(unsigned char *,const char *);
static int i130_ai(unsigned char *);
__declspec(dllexport) unsigned ideology130_annual(void);

typedef unsigned char Byte;
typedef int64_t *(*Weight)(Byte *,int64_t *,Byte *,Byte,Byte *);
typedef struct {
    uint32_t version,size;
    Weight original;
    Byte **world;
    const Byte *loading;
} Bindings;
static Bindings binding;
static unsigned policy_country159(const Byte *c);
static unsigned weight_period159(const Byte *c){return policy_country159(c)?360u:90u;}
static unsigned configured;

int native_entry(void *module,unsigned int reason,void *reserved){
    (void)module;(void)reason;(void)reserved;return 1;
}
__declspec(dllexport) unsigned configure(const Bindings *value){
    if(configured||!value||value->version!=1||value->size!=sizeof(Bindings)||
        !value->original||!value->world||!value->loading)return 0;
    binding=*value;configured=1;return 1;
}
__declspec(dllexport) int64_t *periodic_weight(Byte *country,int64_t *out,Byte *tooltip,Byte flag,Byte *resolution){
    Byte *world=*binding.world;
    if(country&&out&&!tooltip&&flag==1&&world&&world[0xa0]==1&&!*binding.loading){
        uint32_t id=*(const uint32_t *)(country+0x20);
        uint32_t day=*(const uint32_t *)(world+0xc4);
        int64_t committed=*(const int64_t *)(country+0x3438);
        /* Match DailyUpdate's full-ID uint32 phase; its10day filter must
           contain both the 90-day and 360-day refresh, including registry generations. */
        if(id!=UINT32_MAX&&committed>0&&(uint32_t)(day+id)%weight_period159(country)!=0){
            *out=committed;return out;
        }
    }
    return binding.original(country,out,tooltip,flag,resolution);
}

/* Own bounded two-year directed-opinion cache. No engine object is retained. */
#include <stdint.h>
#include <stddef.h>
#define OP_CAPACITY 131072u
#define OP_PROBES 16u
typedef unsigned char OpByte;
typedef uint64_t (*OpOriginal)(OpByte *,OpByte *,OpByte *,OpByte *);
typedef struct {
    uint32_t version,size;
    OpOriginal original;
    OpByte **world,**countries;
    const OpByte *profiling;
    const void *scope_vtable;
    uint32_t interval_days,capacity;
} OpBindings;
typedef struct {
    uint32_t busy,valid;
    uint64_t pair,world,registry,epoch;
    uint32_t day,reserved;
    uint64_t value;
} OpEntry;
typedef struct {uint64_t pair,world,registry,epoch;uint32_t day;} OpKey;
static OpBindings op_binding;
static uint32_t op_configured;
static uint64_t op_epoch=1;
static OpEntry op_entries[OP_CAPACITY];

static int op_lock(OpEntry *e){
    uint32_t zero=0;
    return __atomic_compare_exchange_n(&e->busy,&zero,1,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED);
}
static void op_unlock(OpEntry *e){__atomic_store_n(&e->busy,0,__ATOMIC_RELEASE);}
static uint32_t op_hash(uint64_t x){
    x^=x>>30;x*=UINT64_C(0xbf58476d1ce4e5b9);
    x^=x>>27;x*=UINT64_C(0x94d049bb133111eb);x^=x>>31;
    return (uint32_t)x&(OP_CAPACITY-1);
}
static int op_registered(OpByte *registry,OpByte *country,uint32_t id){
    uint32_t slot=id&0xffffff;
    if(id==UINT32_MAX||slot>=*(const uint32_t *)(registry+0x20))return 0;
    OpByte *slots=*(OpByte **)(registry+0x18);
    return slots&&*(OpByte **)(slots+(size_t)slot*16+8)==country;
}
static int op_scope(OpByte *s,uint32_t id){
    return s&&*(const void **)s==op_binding.scope_vtable&&
        *(const uint64_t *)(s+8)==4&&*(const uint32_t *)(s+16)==id;
}
static int op_key(OpByte *from,OpByte *to,OpByte *scope,OpByte *tooltip,OpKey *key){
    if(!op_configured||tooltip||!from||!to||from==to||*op_binding.profiling)return 0;
    OpByte *world=*op_binding.world,*registry=*op_binding.countries;
    if(!world||world[0xa0]!=1||!registry)return 0;
    uint32_t a=*(const uint32_t *)(from+0x20),b=*(const uint32_t *)(to+0x20);
    if(!op_registered(registry,from,a)||!op_registered(registry,to,b))return 0;
    /* Only the canonical country/root and target scopes. Unknown contexts use the engine. */
    if(!op_scope(scope,a)||*(OpByte **)(scope+0x30)!=scope||*(OpByte **)(scope+0x40)!=scope||
       !op_scope(*(OpByte **)(scope+0x38),b))return 0;
    key->pair=((uint64_t)a<<32)|b;key->world=(uintptr_t)world;key->registry=(uintptr_t)registry;
    key->epoch=__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE);
    key->day=*(const uint32_t *)(world+0xc4);
    return 1;
}
static int op_fresh(const OpEntry *e,const OpKey *key){
    return e->valid&&e->world==key->world&&e->registry==key->registry&&e->epoch==key->epoch&&
        key->day>=e->day&&key->day-e->day<op_binding.interval_days;
}
static int op_lookup(const OpKey *key,uint64_t *value,uint32_t *hint){
    uint32_t start=op_hash(key->pair);
    *hint=UINT32_MAX;
    for(uint32_t n=0;n<OP_PROBES;n++){
        uint32_t index=(start+n)&(OP_CAPACITY-1);
        OpEntry *e=&op_entries[index];
        if(!op_lock(e))continue;
        if(op_fresh(e,key)){
            if(e->pair==key->pair){*value=e->value;op_unlock(e);return 1;}
        }else if(*hint==UINT32_MAX)*hint=index;
        int empty=!e->valid;
        op_unlock(e);
        if(empty)break;
    }
    return 0;
}
static void op_publish(const OpKey *key,uint32_t hint,uint64_t value){
    if(hint==UINT32_MAX||key->epoch!=__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE)||
       key->world!=(uintptr_t)*op_binding.world||key->registry!=(uintptr_t)*op_binding.countries)return;
    OpEntry *e=&op_entries[hint];
    if(!op_lock(e))return;
    /* A concurrent fresh result wins; never replace it with a late producer. */
    if(!op_fresh(e,key)&&key->epoch==__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE)){
        e->pair=key->pair;e->world=key->world;e->registry=key->registry;e->epoch=key->epoch;
        e->day=key->day;e->value=value;e->valid=1;
    }
    op_unlock(e);
}
__declspec(dllexport) unsigned opinion_configure(const OpBindings *b){
    if(op_configured||!b||b->version!=1||b->size!=sizeof(*b)||!b->original||!b->world||
       !b->countries||!b->profiling||!b->scope_vtable||b->interval_days!=720||b->capacity!=OP_CAPACITY)return 0;
    op_binding=*b;op_configured=1;return 1;
}
/* Native Interceptor onEnter: the invocation context is intentionally unused. */
__declspec(dllexport) void opinion_reset(void *context){
    (void)context;__atomic_add_fetch(&op_epoch,1,__ATOMIC_ACQ_REL);
}
__declspec(dllexport) uint64_t opinion_evaluate(OpByte *from,OpByte *to,OpByte *scope,OpByte *tooltip){
    OpKey key;uint64_t value;uint32_t hint;
    if(OFF76||!op_key(from,to,scope,tooltip,&key))return op_binding.original(from,to,scope,tooltip);
    if(op_lookup(&key,&value,&hint))return value;
    /* No lock is held across an engine callback, including recursive script evaluation. */
    value=op_binding.original(from,to,scope,tooltip);
    op_publish(&key,hint,value);
    return value;
}

/* Annual intelligence scheduling. Appended to the existing diplomacy subsystem.
 * op_epoch is shared with its already guarded world-lifecycle reset hooks.
 * No engine pointer is retained as a dereferenceable object between calls.
 */
#include <stdint.h>
#include <stddef.h>
#define IQ_COUNTRIES 16384u
#define IQ_NETWORKS 131072u
#define IQ_PERIOD 360u
typedef unsigned char IqByte;
typedef void (*IqTick)(IqByte *);
typedef int64_t *(*IqCountryRate)(IqByte *,int64_t *,IqByte *,IqByte *,void *);
typedef int64_t *(*IqIdeologyRate)(IqByte *,int64_t *);
typedef int (*IqLevel)(IqByte *,void *);
typedef int (*IqMaximum)(IqByte *,IqByte *,void *);
typedef int64_t *(*IqEncryption)(IqByte *,int64_t *,IqByte *);
typedef struct {
    uint32_t version,size;
    IqTick manager,network;
    IqCountryRate country_rate;
    IqIdeologyRate ideology_rate;
    IqByte **world,**countries,**networks;
    const IqByte *profiling;
    IqLevel level;
    IqMaximum maximum;
    IqEncryption encryption;
} IqBindings;
typedef struct {
    uint32_t busy,valid,id,day;
    uint64_t world,registry,epoch;
    uint32_t active,elapsed;
} IqEntry;
typedef struct { uint32_t id,day,generation,reserved; uint64_t world,registry,epoch; } IqKey;
static IqBindings iq_binding;
static uint32_t iq_configured;
static IqEntry iq_countries[IQ_COUNTRIES],iq_networks[IQ_NETWORKS];
#define IQ_VALUES 131072u
typedef struct {
    uint32_t busy,valid,id,kind,day,reserved;
    uint64_t world,registry,epoch,value;
} IqValue;
static IqValue iq_values[IQ_VALUES];
static uint32_t iq_level_epochs[IQ_NETWORKS];

static int iq_lock(IqEntry *e) {
    uint32_t zero=0;
    return __atomic_compare_exchange_n(&e->busy,&zero,1,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED);
}
static void iq_unlock(IqEntry *e) { __atomic_store_n(&e->busy,0,__ATOMIC_RELEASE); }
static int iq_key(IqByte *object,IqByte **registry,uint32_t id_offset,uint32_t capacity,IqKey *key) {
    if(!iq_configured || !object || *iq_binding.profiling) return 0;
    IqByte *world=*iq_binding.world,*reg=*registry;
    if(!world || world[0xa0]!=1 || !reg) return 0;
    uint32_t id=*(const uint32_t *)(object+id_offset),slot=id&0xffffffu;
    if(id==UINT32_MAX || slot>=capacity || slot>=*(const uint32_t *)(reg+0x20)) return 0;
    IqByte *table=*(IqByte **)(reg+0x18);
    if(!table || *(IqByte **)(table+(size_t)slot*16+8)!=object) return 0;
    key->id=id;key->day=*(const uint32_t *)(world+0xc4);key->generation=0;
    key->world=(uintptr_t)world;key->registry=(uintptr_t)reg;
    key->epoch=__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE);
    return 1;
}
static int iq_same(const IqEntry *e,const IqKey *k) {
    return e->valid && e->id==k->id && e->world==k->world && e->registry==k->registry && e->epoch==k->epoch;
}
/* -1: unknown/contended -> engine; 0: already updated; positive: days to apply.
 * The lock is released before any engine callback. Workers consume elapsed only
 * inside this manager's native parallel-for, which joins before manager returns.
 */
static int iq_begin(IqEntry *e,const IqKey *k) {
    if(!iq_lock(e)) return -1;
    int elapsed=1;
    if(iq_same(e,k) && k->day>=e->day) {
        uint32_t gap=k->day-e->day;
        if(gap<IQ_PERIOD) { iq_unlock(e);return 0; }
        /* The normal caller runs daily. An abnormal jump initializes afresh. */
        if(gap<=3600u) elapsed=(int)gap;
    }
    e->id=k->id;e->day=k->day;e->world=k->world;e->registry=k->registry;e->epoch=k->epoch;
    e->elapsed=(uint32_t)elapsed;e->valid=1;
    __atomic_store_n(&e->active,1,__ATOMIC_RELEASE);
    iq_unlock(e);return elapsed;
}
static void iq_end(IqEntry *e,const IqKey *k) {
    if(!iq_lock(e)) return;
    if(iq_same(e,k) && e->day==k->day) __atomic_store_n(&e->active,0,__ATOMIC_RELEASE);
    iq_unlock(e);
}
static unsigned iq_elapsed(IqByte *country) {
    IqKey k;
    if(!iq_key(country,iq_binding.countries,0x20,IQ_COUNTRIES,&k)) return 1;
    IqEntry *e=&iq_countries[k.id&0xffffffu];
    /* One main-thread manager scope owns this entry; workers only read it.
     * Daily engine barriers prevent a second scope from overwriting live rows. */
    if(!__atomic_load_n(&e->active,__ATOMIC_ACQUIRE) || !iq_same(e,&k) || e->day!=k.day) return 1;
    return e->elapsed;
}
static int64_t iq_scaled_rate(int64_t monthly,unsigned elapsed) {
    if(elapsed==1) return monthly;
    int64_t daily=monthly/30;
    uint64_t factor=(uint64_t)elapsed*30u;
    if(daily>INT64_MAX/(int64_t)factor) return INT64_MAX;
    if(daily<INT64_MIN/(int64_t)factor) return INT64_MIN;
    /* Scaling after the original daily truncation preserves stable-rate sums. */
    return daily*(int64_t)factor;
}
static unsigned iq_value_hash(uint32_t id,uint32_t kind) {
    uint64_t x=((uint64_t)id<<32)|kind;
    x^=x>>30;x*=UINT64_C(0xbf58476d1ce4e5b9);
    x^=x>>27;x*=UINT64_C(0x94d049bb133111eb);x^=x>>31;
    return (unsigned)x&(IQ_VALUES-1);
}
static int iq_value_lock(IqValue *e) {
    uint32_t zero=0;
    return __atomic_compare_exchange_n(&e->busy,&zero,1,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED);
}
static void iq_value_unlock(IqValue *e) {__atomic_store_n(&e->busy,0,__ATOMIC_RELEASE);}
static int iq_value_fresh(const IqValue *e,const IqKey *k) {
    return e->valid && e->world==k->world && e->registry==k->registry && e->epoch==k->epoch && e->reserved==k->generation &&
           k->day>=e->day && k->day-e->day<IQ_PERIOD;
}
static int iq_value_get(const IqKey *k,unsigned kind,uint64_t *out,unsigned *hint) {
    unsigned start=iq_value_hash(k->id,kind);*hint=UINT32_MAX;
    for(unsigned n=0;n<16;n++) {
        unsigned index=(start+n)&(IQ_VALUES-1);IqValue *e=&iq_values[index];
        if(!iq_value_lock(e)) continue;
        if(iq_value_fresh(e,k)) {
            if(e->id==k->id && e->kind==kind) {*out=e->value;iq_value_unlock(e);return 1;}
        } else if(*hint==UINT32_MAX) *hint=index;
        int empty=!e->valid;iq_value_unlock(e);
        if(empty) break;
    }
    return 0;
}
static void iq_value_put(const IqKey *k,unsigned kind,unsigned hint,uint64_t value) {
    if(hint==UINT32_MAX || k->epoch!=__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE) ||
       k->world!=(uintptr_t)*iq_binding.world || k->registry!=(uintptr_t)*iq_binding.networks ||
       (kind==1 && k->generation!=__atomic_load_n(&iq_level_epochs[k->id&0xffffffu],__ATOMIC_ACQUIRE))) return;
    IqValue *e=&iq_values[hint];if(!iq_value_lock(e)) return;
    if(!iq_value_fresh(e,k) && k->epoch==__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE) &&
       k->world==(uintptr_t)*iq_binding.world && k->registry==(uintptr_t)*iq_binding.networks &&
       (kind!=1 || k->generation==__atomic_load_n(&iq_level_epochs[k->id&0xffffffu],__ATOMIC_ACQUIRE))) {
        e->id=k->id;e->kind=kind;e->day=k->day;e->world=k->world;e->registry=k->registry;e->epoch=k->epoch;e->reserved=k->generation;
        e->value=value;e->valid=1;
    }
    iq_value_unlock(e);
}
__declspec(dllexport) unsigned intel_configure(const IqBindings *b) {
    if(iq_configured || !b || b->version!=1 || b->size!=sizeof(*b) || !b->manager || !b->network ||
       !b->country_rate || !b->ideology_rate || !b->world || !b->countries || !b->networks || !b->profiling ||
       !b->level || !b->maximum || !b->encryption) return 0;
    iq_binding=*b;iq_configured=1;return 1;
}
__declspec(dllexport) void intel_annual(IqByte *manager) {
    IqByte *owner=manager?*(IqByte **)(manager+8):0;IqKey k;
    if(!iq_key(owner,iq_binding.countries,0x20,IQ_COUNTRIES,&k) || manager!=owner+0x3108) {
        iq_binding.manager(manager);return;
    }
    IqEntry *e=&iq_countries[k.id&0xffffffu];int elapsed=iq_begin(e,&k);
    if(!elapsed) return;
    iq_binding.manager(manager);
    if(elapsed>0) iq_end(e,&k);
}
__declspec(dllexport) int64_t *intel_country_rate(IqByte *data,int64_t *out,IqByte *owner,IqByte *target,void *tooltip) {
    int64_t *result=iq_binding.country_rate(data,out,owner,target,tooltip);
    if(!tooltip) *result=iq_scaled_rate(*result,iq_elapsed(owner));
    return result;
}
/* The guarded leaf relay supplies R12 (the native owner) as the third argument. */
__declspec(dllexport) int64_t *intel_ideology_rate(IqByte *data,int64_t *out,IqByte *owner) {
    int64_t *result=iq_binding.ideology_rate(data,out);
    *result=iq_scaled_rate(*result,iq_elapsed(owner));return result;
}
__declspec(dllexport) void spy_annual(IqByte *network) {
    IqKey k;
    if(!iq_key(network,iq_binding.networks,8,IQ_NETWORKS,&k)) {iq_binding.network(network);return;}
    IqEntry *e=&iq_networks[k.id&0xffffffu];int elapsed=iq_begin(e,&k);
    if(!elapsed) return;
    if(elapsed>0) __atomic_add_fetch(&iq_level_epochs[k.id&0xffffffu],1,__ATOMIC_ACQ_REL);
    int64_t before=*(int64_t *)(network+0x28);
    iq_binding.network(network);
    if(elapsed>1) {
        int64_t after=*(int64_t *)(network+0x28),delta;
        if(!__builtin_sub_overflow(after,before,&delta)) {
            int64_t total,value;
            if(!__builtin_mul_overflow(delta,(int64_t)elapsed,&total) &&
               !__builtin_add_overflow(before,total,&value)) *(int64_t *)(network+0x28)=value>0?value:0;
        }
    }
    if(elapsed>0) {__atomic_add_fetch(&iq_level_epochs[k.id&0xffffffu],1,__ATOMIC_ACQ_REL);iq_end(e,&k);}
}
__declspec(dllexport) int spy_level(IqByte *network,void *tooltip) {
    IqKey k;uint64_t value;unsigned hint;
    if(tooltip || !iq_key(network,iq_binding.networks,8,IQ_NETWORKS,&k)) return iq_binding.level(network,tooltip);
    k.generation=__atomic_load_n(&iq_level_epochs[k.id&0xffffffu],__ATOMIC_ACQUIRE);
    if(iq_value_get(&k,1,&value,&hint)) return (int)(uint32_t)value;
    int result=iq_binding.level(network,0);iq_value_put(&k,1,hint,(uint32_t)result);return result;
}
__declspec(dllexport) int spy_maximum(IqByte *network,IqByte *modifiers,void *tooltip) {
    IqKey k;uint64_t value;unsigned hint;
    if(tooltip || !network || modifiers!=network+0xe8 || !iq_key(network,iq_binding.networks,8,IQ_NETWORKS,&k))
        return iq_binding.maximum(network,modifiers,tooltip);
    if(iq_value_get(&k,2,&value,&hint)) return (int)(uint32_t)value;
    int result=iq_binding.maximum(network,modifiers,0);iq_value_put(&k,2,hint,(uint32_t)result);return result;
}
__declspec(dllexport) int64_t *spy_encryption(IqByte *network,int64_t *out,IqByte *modifiers) {
    IqKey k;uint64_t value;unsigned hint;
    if(!network || modifiers!=network+0xe8 || !iq_key(network,iq_binding.networks,8,IQ_NETWORKS,&k))
        return iq_binding.encryption(network,out,modifiers);
    if(iq_value_get(&k,3,&value,&hint)) {*out=(int64_t)value;return out;}
    int64_t *result=iq_binding.encryption(network,out,modifiers);iq_value_put(&k,3,hint,(uint64_t)*result);return result;
}

/* Own grouped visibility preparation; exact 4.6.0 ABI is guarded by the loader.
 * The native scripted special-system prefix, engine vectors and complex fleet
 * predicate remain engine-owned. Only the completed daily phase is published.
 */
#include <stdint.h>
#include <stddef.h>
#define VS_FLEETS 32768u
#define VS_MAP 131072u
#define VS_COUNTRIES 2048u
#define VS_NONE UINT32_MAX
#define VS_BYTES_LIMIT (UINT64_C(256)*1024*1024)
typedef unsigned char VsByte;
typedef void (*VsPhase)(void *,void *,uint32_t);
typedef unsigned char (*VsPredicate)(VsByte *,VsByte *);
typedef void *(*VsAlloc)(void *,size_t,uint32_t,uint32_t);
typedef int (*VsFree)(void *,size_t,uint32_t);
typedef struct {
    uint32_t version,size;
    VsByte *base;
    VsPhase phase;
    VsPredicate predicate;
    VsAlloc alloc;
    VsFree release;
} VsBindings;
typedef struct {uint32_t id,group,next,pad;VsByte *fleet;} VsFleet;
typedef struct {
    uint64_t key,version;
    uint32_t kind,slot,head,tail,count;
    VsByte *owner,*system;
} VsGroup;
typedef struct {
    VsByte *world,*registry;
    uint64_t epoch,serial;
    uint32_t count,groups;
    VsFleet fleets[VS_FLEETS];
    VsGroup group[VS_FLEETS];
} VsBuffer;
typedef struct {uint64_t key,seen;uint32_t kind,index;} VsMap;
typedef struct {uint64_t version,seen;uint32_t slot;uint8_t answer,used;uint16_t pad;} VsSeen;
typedef struct {
    uint32_t busy,valid,id,capacity,table_capacity,last_count;
    uint64_t bytes,epoch,serial;
    VsByte *country;
    void *memory;
    VsSeen *table;
    uint32_t *front,*back;
    uint8_t *answers;
} VsCountry;
static VsBindings vs_b;
static uint32_t vs_configured,vs_busy,vs_front;
static uint64_t vs_serial=1,vs_epoch,vs_bytes;
static VsBuffer vs_buffers[2];
static VsFleet vs_sort[VS_FLEETS];
static VsMap vs_map[VS_MAP];
static uint32_t vs_map_used[VS_FLEETS*2],vs_map_count,vs_token;
static VsCountry vs_countries[VS_COUNTRIES];
static VsBuffer *vs_active;
static uint32_t vs_u32(const void *p){return *(const uint32_t *)p;}
static int32_t vs_i32(const void *p){return *(const int32_t *)p;}
static VsByte *vs_ptr(const void *p){return *(VsByte *const *)p;}
static VsByte *vs_resolve(VsByte *r,uint32_t id,size_t offset){
    if(!r||id==VS_NONE||(id&0xffffff)>=vs_u32(r+0x20))return 0;
    VsByte *slots=vs_ptr(r+0x18);
    if(!slots)return 0;
    VsByte *p=vs_ptr(slots+(size_t)(id&0xffffff)*16+8);
    return p&&vs_u32(p+offset)==id?p:0;
}
static int vs_known(VsByte *p,size_t vtable_offset,size_t method_offset){
    VsByte *v=p?vs_ptr(p+vtable_offset):0;
    return v&&vs_ptr(v+method_offset)==vs_b.base+0x1c9600;
}
static uint32_t vs_hash(uint64_t x){
    x^=x>>30;x*=UINT64_C(0xbf58476d1ce4e5b9);
    x^=x>>27;x*=UINT64_C(0x94d049bb133111eb);x^=x>>31;
    return (uint32_t)x;
}
static void vs_sort_ids(VsFleet *a,uint32_t n){
    VsFleet *src=a,*dst=vs_sort;
    for(unsigned shift=0;shift<32;shift+=8){
        uint32_t counts[256]={0},cursor[256],sum=0;
        for(uint32_t i=0;i<n;i++)counts[(src[i].id>>shift)&255]++;
        for(uint32_t i=0;i<256;i++){cursor[i]=sum;sum+=counts[i];}
        for(uint32_t i=0;i<n;i++)dst[cursor[(src[i].id>>shift)&255]++]=src[i];
        VsFleet *swap=src;src=dst;dst=swap;
    }
}
static void vs_clear(void){
    for(uint32_t i=0;i<VS_COUNTRIES;i++){
        VsCountry *c=&vs_countries[i];
        if(c->memory){vs_b.release(c->memory,0,0x8000);c->memory=0;}
        c->valid=0;c->busy=0;c->bytes=0;
    }
    for(uint32_t i=0;i<vs_map_count;i++)vs_map[vs_map_used[i]].seen=0;
    vs_map_count=0;vs_token=0;
    vs_buffers[0].serial=0;vs_buffers[1].serial=0;vs_bytes=0;
}

static int vs_prepare(VsBuffer *dst,const VsBuffer *prev){
    VsByte *base=vs_b.base,*world=vs_ptr(base+0x3359b98),*reg=vs_ptr(base+0x3357ba0);
    if(!world||world[0xa0]!=1||base[0x339b42b]||!reg)return 0;
    uint64_t epoch=__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE);
    if(epoch!=vs_epoch||vs_token>UINT32_MAX-VS_FLEETS||
       (prev&&prev->serial&&(world!=prev->world||reg!=prev->registry))){
        vs_clear();vs_epoch=epoch;prev=0;
    }
    int32_t n=vs_i32(world+0x2fc),cap=vs_i32(world+0x2f8);
    uint32_t *ids=(uint32_t *)vs_ptr(world+0x2f0);
    if(n<0||n>cap||n>VS_FLEETS||(n&&!ids))return 0;
    dst->world=world;dst->registry=reg;dst->epoch=epoch;
    dst->serial=++vs_serial;dst->count=0;dst->groups=0;
    /* No retained per-country hash entries. Reset only occupied slots. */
    for(uint32_t i=0;i<vs_map_count;i++)vs_map[vs_map_used[i]].seen=0;
    vs_map_count=0;
    VsByte *owners=vs_ptr(base+0x335a1e8),*systems=vs_ptr(base+0x335a398);
    for(int32_t i=0;i<n;i++){
        VsByte *f=vs_resolve(reg,ids[i],0x30);
        if(!vs_known(f,0x18,0x20))return 0;
        /* Keep ineligible IDs in the sorted roster too, so old-output checks can
           distinguish them from valid IDs absent from the world list. */
        dst->fleets[dst->count++]=(VsFleet){ids[i],VS_NONE,VS_NONE,0,f};
    }
    vs_sort_ids(dst->fleets,dst->count);
    for(uint32_t i=0;i<dst->count;i++){
        VsFleet *r=&dst->fleets[i];VsByte *f=r->fleet;
        if(i&&dst->fleets[i-1].id>=r->id)return 0;
        if(vs_i32(f+0x32c)<=vs_i32(f+0x1340)||(vs_u32(f+0x1268)&0x20))continue;
        uint32_t owner=vs_u32(f+0x448),system=vs_u32(f+0x5a8);
        VsByte *o=vs_resolve(owners,owner,0x20),*s=vs_resolve(systems,system,8);
        uint32_t kind=(vs_i32(f+0x690)==4||(vs_u32(f+0x1268)&0x2000)||
                       !o||!vs_known(s,0,8))?1:0;
        uint64_t key=kind?r->id:((uint64_t)owner<<32)|system;
        uint32_t slot=vs_hash(key^((uint64_t)kind<<63))&(VS_MAP-1),probes=0;
        while(vs_map[slot].seen&&(vs_map[slot].key!=key||vs_map[slot].kind!=kind)){
            slot=(slot+1)&(VS_MAP-1);if(++probes==VS_MAP)return 0;
        }
        VsMap *m=&vs_map[slot];uint32_t g;
        if(m->seen!=dst->serial){
            g=dst->groups++;
            dst->group[g]=(VsGroup){key,0,kind,0,i,0,0,o,s};
            vs_map_used[vs_map_count++]=slot;
            m->key=key;m->kind=kind;m->seen=dst->serial;m->index=g;
        }else g=m->index;
        r->group=g;
    }
    return world==vs_ptr(base+0x3359b98)&&reg==vs_ptr(base+0x3357ba0)&&
           epoch==__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE)&&n==vs_i32(world+0x2fc)&&
           ids==(uint32_t *)vs_ptr(world+0x2f0);
}
static int vs_special(VsByte *country,uint32_t id){
    VsByte *data=vs_ptr(country+0x1f58);uint32_t mask=vs_u32(country+0x1f64);
    uint8_t probe=country[0x1f68];
    if(!data||mask>0x1fffff||(mask&(mask+1))||probe==255)return -1;
    uint32_t h=2166136261u;
    for(unsigned s=0;s<32;s+=8)h=(h^((id>>s)&255))*16777619u;
    VsByte *p=data+(size_t)(h&mask)*8;
    if(*p){
        for(unsigned dist=1;dist<=probe+1;dist++,p+=8){
            if(vs_u32(p+4)==id)return 1;
            if(dist+1>p[8])break;
        }
    }
    return data[(size_t)(mask+probe+1)*8]==255?0:-1;
}
/* -1 selects the untouched native tail. This is deliberately narrower than
 * the engine: unknown virtual methods and uncached relationship rows fall back. */
static int vs_answer(VsBuffer *b,VsGroup *g,VsByte *country,uint32_t cid){
    if(g->kind)return !!vs_b.predicate(country,b->fleets[g->head].fleet);
    if(omni136_ai(country))return 1;
    uint32_t owner=(uint32_t)(g->key>>32),sid=(uint32_t)g->key;
    if(owner==cid)return 1;
    uint32_t index=cid&0xffffff;VsByte *o=g->owner;
    if(!o||vs_i32(o+0x2cac)<0||index>=(uint32_t)vs_i32(o+0x2cac))return -1;
    VsByte *relations=vs_ptr(o+0x2ca0),*def=vs_ptr(o+0x2f28);
    if(!relations||!def)return -1;
    if((vs_u32(relations+(size_t)index*4)&8)&&(vs_u32(def+0x80)&0x200))return 1;
    int special=vs_special(country,sid);
    if(special)return special;
    def=vs_ptr(country+0x2f28);
    if(!def||!vs_known(country,0x18,8))return -1;
    if(vs_b.base[0x2a431fc]||(vs_u32(def+0x80)&0x400000))return 1;
    index=sid&0xffffff;
    if(vs_i32(country+0x6c)<0||index>=(uint32_t)vs_i32(country+0x6c))return 0;
    VsByte *knowledge=vs_ptr(country+0x60);
    return knowledge?knowledge[index]>2:-1;
}
/* Private per-reader storage. Input groups are already resolved once for
   each country. The final roster is sorted in exactly the engine order.
   Compare it directly instead of maintaining a hash table per country.
   No engine-owned writes before all capacities and old IDs are validated. */
static int vs_allocate(VsCountry *c,uint32_t n){
    uint32_t cap=64;
    while(cap<n)cap*=2;
    if(c->memory&&cap<=c->capacity)return 1;
    size_t bytes=(size_t)cap*(sizeof(uint32_t)+sizeof(uint8_t));
    uint64_t before=__atomic_fetch_add(&vs_bytes,bytes,__ATOMIC_RELAXED);
    if(before+bytes>VS_BYTES_LIMIT){__atomic_fetch_sub(&vs_bytes,bytes,__ATOMIC_RELAXED);return 0;}
    void *memory=vs_b.alloc(0,bytes,0x3000,4);
    if(!memory){__atomic_fetch_sub(&vs_bytes,bytes,__ATOMIC_RELAXED);return 0;}
    if(c->memory){vs_b.release(c->memory,0,0x8000);__atomic_fetch_sub(&vs_bytes,c->bytes,__ATOMIC_RELAXED);}
    c->memory=memory;c->bytes=bytes;c->capacity=cap;
    c->back=(uint32_t *)memory;c->answers=(uint8_t *)(c->back+cap);c->valid=0;
    return 1;
}
static int vs_update_locked(VsBuffer *b,VsCountry *c,VsByte *country,uint32_t cid){
    int32_t oldn=vs_i32(country+0x1f84),oldcap=vs_i32(country+0x1f80),newcap=vs_i32(country+0x3798);
    uint32_t *old=(uint32_t *)vs_ptr(country+0x1f78),*added=(uint32_t *)vs_ptr(country+0x3790);
    if(oldn<0||oldn>oldcap||oldn>VS_FLEETS||newcap<0||(oldn&&!old)||b->groups>b->count)return 0;
    if(!vs_allocate(c,b->count))return 0;
    /* Match retained full IDs against the current roster. Previous valid
       output may contain a now retired ID. Let the original handle it. */
    uint32_t j=0;
    for(uint32_t i=0;i<(uint32_t)oldn;i++){
        if(i&&old[i-1]>=old[i])return 0;
        while(j<b->count&&b->fleets[j].id<old[i])j++;
        if(j==b->count||b->fleets[j].id!=old[i])return 0;
    }
    for(uint32_t g=0;g<b->groups;g++){
        int answer=vs_answer(b,&b->group[g],country,cid);
        if(answer<0)return 0;
        c->answers[g]=(uint8_t)answer;
    }
    uint32_t count=0,extra=0;j=0;
    for(uint32_t i=0;i<b->count;i++){
        VsFleet *r=&b->fleets[i];
        if(r->group==VS_NONE||!c->answers[r->group])continue;
        c->back[count++]=r->id;
        while(j<(uint32_t)oldn&&old[j]<r->id)j++;
        extra+=(j==(uint32_t)oldn||old[j]!=r->id);
    }
    if(count>(uint32_t)oldcap||extra>(uint32_t)newcap||(count&&!old)||(extra&&!added))return 0;
    if(extra||count!=(uint32_t)oldn){
        /* Sorted unique vectors of the same length and no additions are
           identical. If they differ, commit new IDs in original order. */
        j=0;extra=0;
        for(uint32_t i=0;i<count;i++){
            while(j<(uint32_t)oldn&&old[j]<c->back[i])j++;
            if(j==(uint32_t)oldn||old[j]!=c->back[i])added[extra++]=c->back[i];
        }
        for(uint32_t i=0;i<count;i++)old[i]=c->back[i];
        *(uint32_t *)(country+0x1f84)=count;
    }
    *(uint32_t *)(country+0x379c)=extra;
    c->id=cid;c->country=country;c->epoch=b->epoch;c->serial=b->serial;c->valid=1;
    return 1;
}

__declspec(dllexport) unsigned visibility_configure(const VsBindings *b){
    if(vs_configured||!b||b->version!=1||b->size!=sizeof(*b)||!b->base||!b->phase||
       !b->predicate||!b->alloc||!b->release)return 0;
    vs_b=*b;vs_configured=1;return 1;
}
__declspec(dllexport) void visibility_phase(void *a,void *b,uint32_t n){
    uint32_t zero=0;
    if(!__atomic_compare_exchange_n(&vs_busy,&zero,1,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED)){
        __atomic_store_n(&vs_active,0,__ATOMIC_RELEASE);vs_b.phase(a,b,n);return;
    }
    VsBuffer *next=&vs_buffers[vs_front^1],*prev=&vs_buffers[vs_front];
    int ready=vs_prepare(next,prev);
    if(ready)__atomic_store_n(&vs_active,next,__ATOMIC_RELEASE);
    vs_b.phase(a,b,n);
    __atomic_store_n(&vs_active,0,__ATOMIC_RELEASE);
    if(ready)vs_front^=1;
    else {vs_buffers[0].serial=0;vs_buffers[1].serial=0;}
    __atomic_store_n(&vs_busy,0,__ATOMIC_RELEASE);
}
__declspec(dllexport) unsigned visibility_update(VsByte *country){
    if(!vs_configured||!country)return 0;
    uint32_t cid=vs_u32(country+0x20),slot=cid&0xffffff;
    if(cid==VS_NONE||slot>=VS_COUNTRIES)return 0;
    VsCountry *c=&vs_countries[slot];uint32_t zero=0;
    if(!__atomic_compare_exchange_n(&c->busy,&zero,1,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED))return 0;
    VsBuffer *b=__atomic_load_n(&vs_active,__ATOMIC_ACQUIRE);
    int ok=b&&b->world==vs_ptr(vs_b.base+0x3359b98)&&b->registry==vs_ptr(vs_b.base+0x3357ba0)&&
        b->epoch==__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE)&&
        vs_resolve(vs_ptr(vs_b.base+0x335a1e8),cid,0x20)==country;
    if(ok)ok=vs_update_locked(b,c,country,cid);
    if(!ok)c->valid=0;
    __atomic_store_n(&c->busy,0,__ATOMIC_RELEASE);
    return ok;
}

/* Per-call pair indexes and annual background casus-belli preparation.
 * Original commit, daily durations and script rules remain engine-owned.
 * Appended to diplomacy's existing source; op_epoch is its world reset epoch.
 */
#include <stdint.h>
#include <stddef.h>
#define CB_SLOTS 64u
#define CB_HASH 4096u
#define CB_LIMIT (CB_HASH/2u)
#define CB_COUNTRIES 16384u
#define CB_PERIOD 360u
typedef unsigned char CbByte;
typedef void (*CbCalculate)(CbByte*,CbByte*,CbByte*,CbByte*,unsigned char);
typedef void (*CbBackground)(CbByte*);
typedef unsigned char (*CbContains)(CbByte*,CbByte*,CbByte*);
typedef uint32_t (*CbThread)(void);
typedef struct {
 uint32_t version,size;
 CbByte *base;
 CbBackground background;
 CbCalculate calculate;
 CbBackground commit;
 CbThread thread;
} CbBindings;
typedef struct { uintptr_t type,target;uint32_t generation,pad; } CbPair;
typedef struct {
 uint32_t owner,depth,generation,pad;
 CbByte *controller,*local_data,*record_data;
 int local_count,record_count;
 CbPair local[CB_HASH],records[CB_HASH];
} CbContext;
typedef struct {
 uint32_t busy,valid,id,day,next,pad;
 uint64_t epoch;
 uintptr_t world,registry,controller;
} CbSchedule;
static CbBindings cb_binding;
static uint32_t cb_configured;
static unsigned policy_country159(const Byte *c){
 return cb_configured&&c&&*(Byte *const *)(c+0x18)==cb_binding.base+0x258c168&&
        !*(const uint32_t *)(c+0x361c);
}
static CbContext cb_contexts[CB_SLOTS];
static CbSchedule cb_schedule[CB_COUNTRIES];

static CbByte *cb_resolve(uint32_t id) {
 CbByte *reg=*(CbByte**)(cb_binding.base+0x335a1e8);
 if(reg) {
  uint32_t n=*(uint32_t*)(reg+0x20),slot=id&0xffffffu;
  CbByte *table=*(CbByte**)(reg+0x18);
  if(table && slot<n) {
   CbByte *country=*(CbByte**)(table+(size_t)slot*16+8);
   if(country && *(uint32_t*)(country+0x20)==id)return country;
  }
 }
 return *(CbByte**)(cb_binding.base+0x3358118);
}
static uint32_t cb_hash(uintptr_t a,uintptr_t b) {
 uint64_t x=(a>>3)^(b*UINT64_C(0x9e3779b97f4a7c15));
 x^=x>>29;x*=UINT64_C(0xbf58476d1ce4e5b9);x^=x>>32;
 return (uint32_t)x&(CB_HASH-1u);
}
static void cb_insert(CbPair *table,uint32_t gen,uintptr_t a,uintptr_t b) {
 uint32_t i=cb_hash(a,b);
 while(table[i].generation==gen) {
  if(table[i].type==a && table[i].target==b)return;
  i=(i+1u)&(CB_HASH-1u);
 }
 table[i].type=a;table[i].target=b;table[i].generation=gen;
}
static unsigned char cb_find(CbPair *table,uint32_t gen,uintptr_t a,uintptr_t b) {
 uint32_t i=cb_hash(a,b);
 while(table[i].generation==gen) {
  if(table[i].type==a && table[i].target==b)return 1;
  i=(i+1u)&(CB_HASH-1u);
 }
 return 0;
}
static CbContext *cb_context(void) {
 uint32_t id=cb_binding.thread();
 CbContext *c=&cb_contexts[(id>>2)&(CB_SLOTS-1u)];
 if(__atomic_load_n(&c->owner,__ATOMIC_ACQUIRE)!=id || c->depth!=1)return 0;
 return c;
}
__declspec(dllexport) void casus_calculate(CbByte *controller,CbByte *country,
 CbByte *type,CbByte *output,unsigned char daily) {
 uint32_t id=cb_binding.thread(),zero=0;
 CbContext *c=&cb_contexts[(id>>2)&(CB_SLOTS-1u)];
 if(__atomic_compare_exchange_n(&c->owner,&zero,id,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED)) {
  c->depth=1;c->controller=controller;c->local_data=0;c->record_data=0;
  c->local_count=-1;c->record_count=-1;
  if(++c->generation==0) {
   for(uint32_t i=0;i<CB_HASH;i++){c->local[i].generation=0;c->records[i].generation=0;}
   c->generation=1;
  }
  cb_binding.calculate(controller,country,type,output,daily);
  c->controller=0;c->local_data=0;c->record_data=0;c->depth=0;
  __atomic_store_n(&c->owner,0,__ATOMIC_RELEASE);
 }else if(zero==id) {
  ++c->depth;cb_binding.calculate(controller,country,type,output,daily);--c->depth;
  /* Native recursive effects may have changed tables. Abandon the outer index. */
  c->local_count=-2;c->record_count=-2;
 }else cb_binding.calculate(controller,country,type,output,daily);
}
__declspec(dllexport) unsigned char casus_local(CbByte *data,int count,CbByte *type,CbByte *target) {
 if(count<=0)return 0;
 CbContext *c=cb_context();
 if(c && count>=8 && count<=(int)CB_LIMIT && c->local_count!=-2) {
  if(c->local_count==-1) {
   for(int i=0;i<count;i++)cb_insert(c->local,c->generation,
    *(uintptr_t*)(data+(size_t)i*16),*(uintptr_t*)(data+(size_t)i*16+8));
   c->local_data=data;c->local_count=count;
  }
  if(c->local_data==data && c->local_count==count)
   return cb_find(c->local,c->generation,(uintptr_t)type,(uintptr_t)target);
  c->local_count=-2;
 }
 for(int i=0;i<count;i++)if(*(CbByte**)(data+(size_t)i*16)==type &&
  *(CbByte**)(data+(size_t)i*16+8)==target)return 1;
 return 0;
}
__declspec(dllexport) unsigned char casus_existing(CbByte *controller,CbByte *type,CbByte *target) {
 int count=*(int*)(controller+0x7c);CbByte *data=*(CbByte**)(controller+0x70);
 CbContext *c=cb_context();
 if(c && c->controller==controller && count>=8 && count<=(int)CB_LIMIT && c->record_count!=-2) {
  if(c->record_count==-1) {
   for(int i=0;i<count;i++)cb_insert(c->records,c->generation,
    *(uintptr_t*)(data+(size_t)i*32+8),(uintptr_t)cb_resolve(*(uint32_t*)(data+(size_t)i*32+0x14)));
   c->record_data=data;c->record_count=count;
  }
  if(c->record_data==data && c->record_count==count)
   return cb_find(c->records,c->generation,(uintptr_t)type,(uintptr_t)target);
  c->record_count=-2;
 }
 return ((CbContains)(cb_binding.base+0x76fe70))(controller,type,target);
}
static int cb_country(CbByte *country) {
 if(!country)return 0;
 uint32_t id=*(uint32_t*)(country+0x20);
 return id!=UINT32_MAX && cb_resolve(id)==country;
}
__declspec(dllexport) void casus_background(CbByte *controller) {
 CbByte *world=*(CbByte**)(cb_binding.base+0x3359b98);
 CbByte *registry=*(CbByte**)(cb_binding.base+0x335a1e8);
 CbByte *country=*(CbByte**)(controller+0x10);
 int count=*(int*)(controller+0x7c);
 if(!cb_configured || !world || world[0xa0]!=1 ||
  *(CbByte*)(cb_binding.base+0x339b42b) || !cb_country(country) || count<0 || count>131072) {
  cb_binding.background(controller);return;
 }
 uint32_t id=*(uint32_t*)(country+0x20),slot=id&0xffffffu;
 if(slot>=CB_COUNTRIES){cb_binding.background(controller);return;}
 CbSchedule *s=&cb_schedule[slot];uint32_t zero=0;
 if(!__atomic_compare_exchange_n(&s->busy,&zero,1,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED)) {
  cb_binding.background(controller);return;
 }
 uint32_t day=*(uint32_t*)(world+0xc4);
 uint64_t epoch=__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE);
 unsigned ai=policy_country159(country);
 int same=s->valid && s->pad==ai && s->id==id && s->world==(uintptr_t)world &&
  s->registry==(uintptr_t)registry && s->controller==(uintptr_t)controller && s->epoch==epoch;
 if(!same || day<s->day || day>=s->next) {
  cb_binding.background(controller);
  s->valid=1;s->id=id;s->day=day;s->epoch=epoch;s->world=(uintptr_t)world;
  s->registry=(uintptr_t)registry;s->controller=(uintptr_t)controller;
  s->pad=ai;
  uint32_t until=ai?1800u:CB_PERIOD-(uint32_t)(((uint64_t)day+id)%CB_PERIOD);
  s->next=day>UINT32_MAX-until?day:day+until;
 }else {
  /* User-selected aggressive mode: no expiration/condition checks between pulses. */
  *(int*)(controller+0xd4)=0;*(int*)(controller+0xec)=0;
  s->day=day;
 }
 __atomic_store_n(&s->busy,0,__ATOMIC_RELEASE);
}
__declspec(dllexport) void casus_defer(CbByte *controller,CbByte *country,CbByte *type) {
 (void)controller;(void)country;(void)type;
 /* Explicit grant/remove functions are not intercepted. Forced revalidation is
  * intentionally deferred to the next complete background pulse. */
}
static int cb_pure_false(CbByte *object) {
 CbByte *table=*(CbByte**)object;
 if(!table)return 0;
 CbByte *method=*(CbByte**)(table+8);
 uintptr_t rva=(uintptr_t)method-(uintptr_t)cb_binding.base;
 if(rva<0x1000 || rva>=0x2000000)return 0;
 return (method[0]==0x30 || method[0]==0x32 || method[0]==0x31 || method[0]==0x33) &&
  method[1]==0xc0 && method[2]==0xc3;
}
__declspec(dllexport) void casus_commit(CbByte *controller) {
 CbByte *country=*(CbByte**)(cb_binding.base+0x3358118);
 CbByte *type=*(CbByte**)(cb_binding.base+0x3359068);
 int count=*(int*)(controller+0x7c);
 if(*(int*)(controller+0xd4) || *(int*)(controller+0xec) || count<0 || count>131072 ||
  !country || !type || !cb_pure_false(country+0x18) || !cb_pure_false(type)) {
  cb_binding.commit(controller);return;
 }
 CbByte *data=*(CbByte**)(controller+0x70);
 for(int i=0;i<count;i++) {
  int *remaining=(int*)(data+(size_t)i*32+0x18);
  if(*remaining>0)--*remaining;
 }
}
__declspec(dllexport) uint32_t casus_configure(const CbBindings *b) {
 if(!b || b->version!=1 || b->size!=sizeof(*b) || !b->base ||
  !b->background || !b->calculate || !b->commit || !b->thread)return 0;
 cb_binding=*b;cb_configured=1;return 1;
}

/* Own annual faction results. The engine owns all faction objects and commands.
 * This extends the existing diplomacy DLL and shares its lifecycle epoch. */
#define F99_CAP 131072u
#define F99_PROBES 16u
#define F99_PERIOD 360u
typedef unsigned char F99Byte;
typedef int64_t *(*F99Number)(F99Byte *,int64_t *,F99Byte *);
typedef unsigned char (*F99Test)(F99Byte *,F99Byte *);
typedef void (*F99Prepare)(F99Byte *,uint32_t);
typedef struct {
    uint32_t version,size;
    F99Byte *base;
    F99Number approval,support,demand;
    F99Test active,satisfied;
    F99Prepare prepare;
} F99Bindings;
typedef struct {
    uint64_t world,registry,countries,epoch,object,definition,subject;
    uint32_t id,owner,kind,day,next;
} F99Key;
typedef struct {uint32_t busy,valid;F99Key key;int64_t value[2];} F99Entry;
static F99Bindings f99;
static unsigned f99_configured;
static F99Entry f99_entries[F99_CAP];
#define F99_P(p,o) (*(F99Byte *const *)((const F99Byte *)(p)+(o)))
#define F99_U(p,o) (*(const uint32_t *)((const F99Byte *)(p)+(o)))
static int f99_lock(F99Entry *e){uint32_t z=0;return __atomic_compare_exchange_n(&e->busy,&z,1,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED);}
static void f99_unlock(F99Entry *e){__atomic_store_n(&e->busy,0,__ATOMIC_RELEASE);}
static int f99_registered(F99Byte *r,F99Byte *p,uint32_t id){
    uint32_t i=id&0xffffff;
    return r&&id!=UINT32_MAX&&i<F99_U(r,0x20)&&F99_P(r,0x18)&&F99_P(F99_P(r,0x18),(size_t)i*16+8)==p;
}
static int f99_key(F99Byte *object,F99Byte *subject,uint32_t kind,F99Key *k){
    if(OFF79||!f99_configured||!object||f99.base[0x339b42b])return 0;
    F99Byte *w=F99_P(f99.base,0x3359b98),*r=F99_P(f99.base,0x335a210),*countries=F99_P(f99.base,0x335a1e8),*country;
    if(!w||w[0xa0]!=1||!countries)return 0;
    uint32_t id,owner;
    F99Byte *definition=0;
    if(kind==6){
        country=F99_P(object,0x10);if(!country)return 0;
        id=owner=F99_U(country,0x20);
        if(F99_P(country,0x2f60)!=object)return 0;
    }else{
        id=F99_U(object,8);owner=F99_U(object,0x28);definition=F99_P(object,0x20);
        if(object[0x18]||!definition||!f99_registered(r,object,id))return 0;
        uint32_t i=owner&0xffffff;
        if(owner==UINT32_MAX||i>=F99_U(countries,0x20)||!F99_P(countries,0x18))return 0;
        country=F99_P(F99_P(countries,0x18),(size_t)i*16+8);
        if(!country||F99_U(country,0x20)!=owner)return 0;
    }
    if(!f99_registered(countries,country,owner))return 0;
    uint32_t day=F99_U(w,0xc4);
    if(day>UINT32_MAX-F99_PERIOD)return 0;
    *k=(F99Key){(uintptr_t)w,(uintptr_t)r,(uintptr_t)countries,
        __atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE),(uintptr_t)object,(uintptr_t)definition,
        (uintptr_t)subject,id,owner,kind,day,day+F99_PERIOD-(uint32_t)(day+owner)%F99_PERIOD};
    return 1;
}
static int f99_same(const F99Key *a,const F99Key *b){
    return a->world==b->world&&a->registry==b->registry&&a->countries==b->countries&&
        a->epoch==b->epoch&&a->object==b->object&&a->definition==b->definition&&
        a->subject==b->subject&&a->id==b->id&&a->owner==b->owner&&a->kind==b->kind;
}
static uint32_t f99_hash(const F99Key *k){
    uint64_t h=((uint64_t)k->id<<32)^k->owner^k->subject^((uint64_t)k->kind*UINT64_C(0x9e3779b97f4a7c15));
    h^=h>>30;h*=UINT64_C(0xbf58476d1ce4e5b9);h^=h>>27;return (uint32_t)h&(F99_CAP-1);
}
static int f99_fresh(const F99Entry *e,const F99Key *k){
    return e->valid&&f99_same(&e->key,k)&&k->day>=e->key.day&&k->day<e->key.next;
}
static int f99_lookup(const F99Key *k,int64_t *v,uint32_t *hint){
    uint32_t start=f99_hash(k);*hint=UINT32_MAX;
    for(unsigned n=0;n<F99_PROBES;n++){
        uint32_t i=(start+n)&(F99_CAP-1);F99Entry *e=&f99_entries[i];
        if(!f99_lock(e))continue;
        if(f99_fresh(e,k)){v[0]=e->value[0];v[1]=e->value[1];f99_unlock(e);return 1;}
        int replace=!e->valid||e->key.epoch!=k->epoch||e->key.world!=k->world||k->day>=e->key.next||f99_same(&e->key,k);
        if(replace&&*hint==UINT32_MAX)*hint=i;
        int empty=!e->valid;f99_unlock(e);if(empty)break;
    }
    return 0;
}
static void f99_publish(const F99Key *k,uint32_t hint,const int64_t *v){
    if(hint==UINT32_MAX||k->epoch!=__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE))return;
    F99Entry *e=&f99_entries[hint];if(!f99_lock(e))return;
    if(!f99_fresh(e,k)&&(!e->valid||e->key.epoch!=k->epoch||e->key.world!=k->world||
       k->day>=e->key.next||f99_same(&e->key,k))&&k->epoch==__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE)){
        e->key=*k;e->value[0]=v[0];e->value[1]=v[1];e->valid=1;
    }
    f99_unlock(e);
}
__declspec(dllexport) unsigned faction_configure(const F99Bindings *b){
    if(f99_configured||!b||b->version!=1||b->size!=sizeof(*b)||!b->base||!b->approval||
       !b->support||!b->demand||!b->active||!b->satisfied||!b->prepare)return 0;
    f99=*b;f99_configured=1;return 1;
}
static int64_t *f99_number(F99Byte *p,int64_t *out,F99Byte *tip,unsigned kind,F99Number original){
    F99Key k;int64_t v[2]={0,0};uint32_t hint;
    if(out&&(kind!=1||!OFF81)&&i130_faction_ai(p)){if(kind==1)return i130_support(p,out);*out=50000;return out;}
    if(!out||tip||!f99_key(p,0,kind,&k))return original(p,out,tip);
    if(!f99_lookup(&k,v,&hint)){
        int64_t *r=original(p,v,0);v[0]=r[0];if(kind==1)v[1]=r[1];
        f99_publish(&k,hint,v);
    }
    out[0]=v[0];if(kind==1)out[1]=v[1];return out;
}
__declspec(dllexport) int64_t *faction_approval(F99Byte *p,int64_t *out,F99Byte *tip){return f99_number(p,out,tip,0,f99.approval);}
__declspec(dllexport) int64_t *faction_support(F99Byte *p,int64_t *out,F99Byte *tip){return f99_number(p,out,tip,1,f99.support);}
static unsigned char f99_test(F99Byte *d,F99Byte *p,unsigned kind,F99Test original){
    F99Key k;int64_t v[2]={0,0};uint32_t hint;
    if(i130_faction_ai(p))return kind==3;
    if(!d||!f99_key(p,d,kind,&k))return original(d,p);
    if(!f99_lookup(&k,v,&hint)){v[0]=original(d,p);f99_publish(&k,hint,v);}return (unsigned char)v[0];
}
__declspec(dllexport) unsigned char faction_active(F99Byte *d,F99Byte *p){return f99_test(d,p,2,f99.active);}
__declspec(dllexport) unsigned char faction_satisfied(F99Byte *d,F99Byte *p){return f99_test(d,p,3,f99.satisfied);}
/* Matches the native signed fixed-point multiplication, including wrapped
 * intermediate products and its large-operand decomposition. */
static int64_t f99_mul(int64_t a,int64_t b){
    uint64_t ua=(uint64_t)a,ub=(uint64_t)b;
    if(ua+UINT64_C(0xb504f333)<UINT64_C(0x16a09e667)&&ub+UINT64_C(0xb504f333)<UINT64_C(0x16a09e667))
        return (int64_t)(ua*ub)/100000;
    int64_t hi=a>b?a:b,lo=a<b?a:b;
    return (int64_t)((uint64_t)((int64_t)((uint64_t)(hi%100000)*(uint64_t)lo)/100000)+(uint64_t)(hi/100000)*(uint64_t)lo);
}
static void f99_factors(F99Byte *p,int64_t *factors){
    F99Key k;uint32_t hint=UINT32_MAX;int cache=f99_key(p,0,5,&k);
    if(cache&&f99_lookup(&k,factors,&hint))return;
    F99Byte *r=F99_P(f99.base,0x335a1e8),*country=F99_P(f99.base,0x3358118);
    uint32_t id=F99_U(p,0x28);
    if(r&&(id&0xffffff)<F99_U(r,0x20)&&F99_P(r,0x18)){
        F99Byte *found=F99_P(F99_P(r,0x18),(size_t)(id&0xffffff)*16+8);
        if(found&&F99_U(found,0x20)==id)country=found;
    }
    _Alignas(16) F99Byte copied[2][0xb8];
    typedef void *(*Copy)(void *,void *);typedef void (*Drop)(void *);
    typedef int64_t *(*Scale)(int64_t *,int64_t *,void *,int);
    Copy copy=(Copy)(f99.base+0x1ca4f0);Drop drop=(Drop)(f99.base+0x4036b0);
    copy(copied[0],country+0x3670);copy(copied[1],p+0xf8);
    struct {void *vtable,*data;uint32_t capacity,count;} vector={0,copied,2,2};
    for(unsigned i=0;i<2;i++){int64_t value=0;((Scale)(f99.base+0x403ee0))(&factors[i],&value,&vector,0x10d+(int)i);}
    drop(copied[1]);drop(copied[0]);
    if(cache)f99_publish(&k,hint,factors);
}
__declspec(dllexport) int64_t *faction_demand(F99Byte *d,int64_t *out,F99Byte *p){
    F99Key k;int64_t v[2]={0,0};uint32_t hint;
    if(out&&i130_faction_ai(p)){*out=0;return out;}
    if(!out||!d||!f99_key(p,d,4,&k))return f99.demand(d,out,p);
    if(!f99_lookup(&k,v,&hint)){
        unsigned satisfied=faction_satisfied(d,p)!=0;int64_t factors[2];f99_factors(p,factors);
        v[0]=f99_mul(f99_mul(*(const int64_t *)(d+(satisfied?0x98:0xa0)),1000),factors[satisfied?0:1]);
        f99_publish(&k,hint,v);
    }
    *out=v[0];return out;
}
__declspec(dllexport) void faction_prepare(F99Byte *p,uint32_t seed){
    F99Key k;int64_t v[2]={0,0};uint32_t hint;
    if(f155_unavailable(f99.base,p))return;
    if(!OFF79&&i130_module_ai(p))return;
    if(!f99_key(p,0,6,&k)){f99.prepare(p,seed);return;}
    if(f99_lookup(&k,v,&hint))return;
    f99.prepare(p,seed);f99_publish(&k,hint,v);
}

/* Willpower annual preparation. No game objects, vectors or script nodes owned.
 * Shared lifecycle epoch with diplomacy91; native workers publish completed values.
 * Immediate destruction, ownership changes and direct reach mutations stay native. */
#define W101_CAP 32768u
#define W101_PROBES 16u
#define W101_PERIOD 360u
typedef unsigned char WByte;
typedef void (*WOne)(WByte *);
typedef void (*WTwo)(WByte *,WByte *);
typedef void (*WIntel)(WByte *,uint32_t);
typedef int64_t *(*WStrength)(WByte *,int64_t *,WByte *);
typedef int64_t *(*WAffinity)(WByte *,int64_t *,uint32_t);
typedef int64_t *(*WResistance)(WByte *,int64_t *,uint32_t,uint32_t);
typedef struct {
    uint32_t version,size;
    WByte *base;
    WOne reach,monthly;
    WStrength strength;
    WAffinity affinity;
    WOne contacts,discoveries;
    WResistance resistance;
    WIntel intel;
    WOne country_monthly;
    WOne authority,affinity_build;
    WTwo conflicts;
    WOne strength_update;
} WBindings;
typedef struct {
    uint64_t world,ideologies,countries,systems,epoch,object,definition,subject,aux;
    uint32_t id,owner,other,kind,day;
} WKey;
typedef struct {uint32_t busy,valid;WKey key;int64_t value;} WEntry;
static WBindings w101;
static unsigned w101_configured;
static WEntry w101_entries[W101_CAP];
static uint64_t w101_reach_generation;
#define WP(p,o) (*(WByte *const *)((const WByte *)(p)+(o)))
#define WU(p,o) (*(const uint32_t *)((const WByte *)(p)+(o)))
#define WQ(p,o) (*(const uint64_t *)((const WByte *)(p)+(o)))
static int wlock(WEntry *e){uint32_t zero=0;return __atomic_compare_exchange_n(&e->busy,&zero,1,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED);}
static void wunlock(WEntry *e){__atomic_store_n(&e->busy,0,__ATOMIC_RELEASE);}
static WByte *wresolve(WByte *reg,uint32_t id,unsigned offset){
    uint32_t slot=id&0xffffff;
    if(!reg||id==UINT32_MAX||slot>=WU(reg,0x20)||!WP(reg,0x18))return 0;
    WByte *p=WP(WP(reg,0x18),(size_t)slot*16+8);
    return p&&WU(p,offset)==id?p:0;
}
static int wbase(WKey *k,unsigned kind){
    if(!w101_configured||w101.base[0x339b42b]||!(WQ(w101.base,0x3350420)&(UINT64_C(1)<<35)))return 0;
    WByte *world=WP(w101.base,0x3359b98);
    if(!world||world[0xa0]!=1)return 0;
    *k=(WKey){0};k->world=(uintptr_t)world;k->ideologies=(uintptr_t)WP(w101.base,0x335a390);
    k->countries=(uintptr_t)WP(w101.base,0x335a1e8);k->systems=(uintptr_t)WP(w101.base,0x335a398);
    k->epoch=__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE);k->kind=kind;k->day=WU(world,0xc4);
    if(kind==0)k->aux=__atomic_load_n(&i130_generation,__ATOMIC_ACQUIRE);
    return k->ideologies&&k->countries&&k->day<=UINT32_MAX-W101_PERIOD;
}
static int wideology(WKey *k,WByte *p){
    if(!p||p[0x318]||!WP(p,0x18))return 0;
    k->id=WU(p,8);if(wresolve((WByte *)(uintptr_t)k->ideologies,k->id,8)!=p)return 0;
    k->object=(uintptr_t)p;k->definition=(uintptr_t)WP(p,0x18);k->owner=WU(p,0x24);return 1;
}
static int wmodule(WKey *k,WByte *p){
    if(!p||!WP(p,0x10))return 0;
    WByte *country=WP(p,0x10);k->owner=WU(country,0x20);k->id=WU(p,0x20);
    if(wresolve((WByte *)(uintptr_t)k->countries,k->owner,0x20)!=country||WP(country,0x2f88)!=p)return 0;
    k->object=(uintptr_t)p;k->definition=(uintptr_t)WP(p,0);k->subject=(uintptr_t)country;
    /* An unadopted country is valid: it must still discover and evaluate ideologies. */
    if(k->id!=UINT32_MAX){
        WByte *ideology=wresolve((WByte *)(uintptr_t)k->ideologies,k->id,8);
        if(!ideology||ideology[0x318])return 0;
        k->aux=(uintptr_t)ideology;
    }
    return 1;
}
static int wsame(const WKey *a,const WKey *b){
    return a->world==b->world&&a->ideologies==b->ideologies&&a->countries==b->countries&&
        a->systems==b->systems&&a->epoch==b->epoch&&a->object==b->object&&
        a->definition==b->definition&&a->subject==b->subject&&a->aux==b->aux&&
        a->id==b->id&&a->owner==b->owner&&a->other==b->other&&a->kind==b->kind;
}
static int wfresh(const WEntry *e,const WKey *k){
    return e->valid&&wsame(&e->key,k)&&k->day>=e->key.day&&k->day-e->key.day<W101_PERIOD;
}
static int wreplace(const WEntry *e,const WKey *k){
    return !e->valid||e->key.epoch!=k->epoch||e->key.world!=k->world||k->day<e->key.day||
        k->day-e->key.day>=W101_PERIOD||
        (e->key.object==k->object&&e->key.kind==k->kind&&e->key.id==k->id&&e->key.other==k->other&&e->key.owner==k->owner);
}
static uint32_t whash(const WKey *k){
    uint64_t n=((uint64_t)k->id<<32)^k->owner^((uint64_t)k->other<<13)^((uint64_t)k->kind*UINT64_C(0x9e3779b97f4a7c15));
    n^=n>>30;n*=UINT64_C(0xbf58476d1ce4e5b9);n^=n>>27;return (uint32_t)n&(W101_CAP-1);
}
static int wlookup(const WKey *k,int64_t *value,uint32_t *hint){
    uint32_t h=whash(k);*hint=UINT32_MAX;
    for(unsigned n=0;n<W101_PROBES;n++){
        uint32_t i=(h+n)&(W101_CAP-1);WEntry *e=&w101_entries[i];if(!wlock(e))continue;
        if(wfresh(e,k)){*value=e->value;wunlock(e);return 1;}
        if(*hint==UINT32_MAX&&wreplace(e,k))*hint=i;
        int empty=!e->valid;wunlock(e);if(empty)break;
    }
    return 0;
}
static void wpublish(const WKey *k,uint32_t hint,int64_t value){
    if(hint==UINT32_MAX||k->epoch!=__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE))return;
    WEntry *e=&w101_entries[hint];if(!wlock(e))return;
    if(!wfresh(e,k)&&wreplace(e,k)&&k->epoch==__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE)){
        e->key=*k;e->value=value;e->valid=1;
    }
    wunlock(e);
}
__declspec(dllexport) unsigned willpower_configure(const WBindings *b){
    if(w101_configured||!b||b->version!=1||b->size!=sizeof(*b)||!b->base||!b->reach||!b->monthly||
       !b->strength||!b->affinity||!b->contacts||!b->discoveries||!b->resistance||!b->intel||
       !b->country_monthly||!b->authority||!b->affinity_build||!b->conflicts||!b->strength_update)return 0;
    w101=*b;w101_configured=1;return 1;
}
__declspec(dllexport) void willpower_reach(WByte *p){
    WKey k;uint32_t hint=UINT32_MAX;int64_t value=0;
    int valid=wbase(&k,0)&&wideology(&k,p);
    if(valid&&wlookup(&k,&value,&hint))return;
    w101.reach(p);
    __atomic_add_fetch(&w101_reach_generation,1,__ATOMIC_RELEASE);
    if(valid)wpublish(&k,hint,0);
}
__declspec(dllexport) void willpower_monthly(WByte *p){
    WKey k;uint32_t hint=UINT32_MAX;int64_t value=0;
    int valid=wbase(&k,1)&&wideology(&k,p);
    if(valid&&wlookup(&k,&value,&hint)){w101.authority(p);return;}
    w101.monthly(p);if(valid)wpublish(&k,hint,0);
}
static void wmodule_gate(WByte *p,unsigned kind,WOne original){
    WKey k;uint32_t hint=UINT32_MAX;int64_t value=0;int valid=wbase(&k,kind)&&wmodule(&k,p);
    if(valid&&wlookup(&k,&value,&hint))return;
    original(p);if(valid)wpublish(&k,hint,0);
}
__declspec(dllexport) void willpower_contacts(WByte *p){wmodule_gate(p,2,w101.contacts);}
__declspec(dllexport) void willpower_discoveries(WByte *p){wmodule_gate(p,3,w101.discoveries);}
__declspec(dllexport) void willpower_affinity_build(WByte *p){wmodule_gate(p,4,w101.affinity_build);}
__declspec(dllexport) void willpower_country_monthly(WByte *p){
    WKey k;uint32_t hint=UINT32_MAX;int64_t value=0;int valid=wbase(&k,10)&&wmodule(&k,p);
    if(valid&&wlookup(&k,&value,&hint)){w101.strength_update(p);return;}
    w101.country_monthly(p);if(valid)wpublish(&k,hint,0);
}
__declspec(dllexport) void willpower_intel(WByte *p,uint32_t id){
    WKey k;uint32_t hint=UINT32_MAX;int64_t value=0;int valid=wbase(&k,5)&&wmodule(&k,p);
    if(valid){WByte *i=wresolve((WByte *)(uintptr_t)k.ideologies,id,8);valid=i&&!i[0x318];k.other=id;k.aux=(uintptr_t)i;}
    if(valid&&wlookup(&k,&value,&hint))return;
    w101.intel(p,id);if(valid)wpublish(&k,hint,0);
}
__declspec(dllexport) int64_t *willpower_affinity(WByte *p,int64_t *out,uint32_t id){
    WKey k;uint32_t hint=UINT32_MAX;int64_t value=0;int valid=out&&wbase(&k,6)&&wmodule(&k,p);
    if(valid){WByte *i=wresolve((WByte *)(uintptr_t)k.ideologies,id,8);valid=i&&!i[0x318];k.other=id;k.aux=(uintptr_t)i;}
    if(valid&&wlookup(&k,&value,&hint)){*out=value;return out;}
    int64_t *result=w101.affinity(p,out,id);if(valid&&result==out)wpublish(&k,hint,*out);return result;
}
__declspec(dllexport) int64_t *willpower_strength(WByte *type,int64_t *out,WByte *scope){
    return w101.strength(type,out,scope);
}
__declspec(dllexport) int64_t *willpower_resistance(WByte *p,int64_t *out,uint32_t system,uint32_t owner){
    WKey k;uint32_t hint=UINT32_MAX;int64_t value=0;int valid=out&&wbase(&k,8)&&wideology(&k,p);
    if(valid){
        WByte *s=wresolve((WByte *)(uintptr_t)k.systems,system,8);
        WByte *c=wresolve((WByte *)(uintptr_t)k.countries,owner,0x20);
        valid=s&&c;k.subject=(uintptr_t)s;k.aux=(uintptr_t)c;k.other=system;k.owner=owner;
    }
    if(valid&&wlookup(&k,&value,&hint)){*out=value;return out;}
    int64_t *result=w101.resistance(p,out,system,owner);if(valid&&result==out)wpublish(&k,hint,*out);return result;
}
__declspec(dllexport) void willpower_conflicts(WByte *map,WByte *ids){
    WKey k;uint32_t hint=UINT32_MAX;int64_t value=0;int valid=wbase(&k,9);
    if(valid){
        WByte *state=WP((WByte *)(uintptr_t)k.world,0x750);
        valid=state&&map==state+0x1938&&ids==state+0x1920;
        k.object=(uintptr_t)map;k.definition=(uintptr_t)ids;k.aux=__atomic_load_n(&w101_reach_generation,__ATOMIC_ACQUIRE);
    }
    if(valid&&wlookup(&k,&value,&hint))return;
    w101.conflicts(map,ids);if(valid)wpublish(&k,hint,0);
}

/* Megastructure preparation. Uses the existing shared lifecycle epoch.
 * No ownership of game objects, no workers, no retained numeric resource totals. */
#define U102_PERIOD 360u
#define AI159_PERIOD 1800u
static unsigned period159(unsigned human){return human?U102_PERIOD:AI159_PERIOD;}
#define U102_PLANS 8192u
#define U102_RECIPES 1024u
#define U102_SOURCES 18u
typedef unsigned char UByte;
typedef void (*UOne)(UByte *);
typedef uint64_t (*UPlan)(UByte *,UByte *,uint64_t);
typedef uint8_t (*USensor)(UByte *,UByte *);
typedef UByte *(*UCountry)(UByte *);
typedef struct {
    uint32_t version,size;UByte *base;
    UPlan plan;UOne upgrade,modes,recipes;USensor sensor;UOne daily,systems;
    UCountry country;
} UBindings;
typedef struct {uint64_t world,epoch,object,country,subject;uint32_t id,other,kind,day;} UKey;
typedef struct {uint32_t busy,valid;UKey key;} UPlanEntry;
typedef struct {uintptr_t recipe,category;uint32_t mask,pad;} USource;
typedef struct {uintptr_t category,recipe;int64_t multiplier;} URecipe;
typedef struct {
    uint32_t busy,valid;uint64_t epoch,world;uint32_t sources,counts[4];
    USource key[U102_SOURCES];URecipe rows[4][U102_SOURCES];
} URecipeEntry;
static UBindings u102;
static unsigned u102_configured;
static UPlanEntry u102_plans[U102_PLANS];
static URecipeEntry u102_recipes[U102_RECIPES];
#define UP(p,o) (*(UByte *const *)((const UByte *)(p)+(o)))
#define UU(p,o) (*(const uint32_t *)((const UByte *)(p)+(o)))
#define UQ(p,o) (*(const uint64_t *)((const UByte *)(p)+(o)))
static int ulock(uint32_t *p){uint32_t z=0;return __atomic_compare_exchange_n(p,&z,1,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED);}
static void uunlock(uint32_t *p){__atomic_store_n(p,0,__ATOMIC_RELEASE);}
static UByte *uresolve(UByte *r,uint32_t id,unsigned offset){
    uint32_t slot=id&0xffffff;
    if(!r||id==UINT32_MAX||slot>=UU(r,0x20)||!UP(r,0x18))return 0;
    UByte *p=UP(UP(r,0x18),(size_t)slot*16+8);
    return p&&UU(p,offset)==id?p:0;
}
/* Validate both sides of the link. The game's read-only placeholder is
   non-null. Never retain a module across a scripted callback without checking
   the country registry and current world again. */
static UByte *f155_manager(UByte *base,UByte *c,uint32_t id){
    if(!base||!c||!UP(base,0x3359b98)||uresolve(UP(base,0x335a1e8),id,0x20)!=c)return 0;
    UByte *m=UP(c,0x2f60);
    return m&&m!=UP(base,0x3358420)&&UP(m,0x10)==c?m:0;
}
static int f155_unavailable(UByte *base,UByte *m){
    if(!m||!base||m==UP(base,0x3358420))return 1;
    UByte *c=UP(m,0x10);
    if(!c||c==UP(base,0x3358118)||UP(c,0x2f60)!=m)return 1;
    /* Outside a running campaign the engine owns initialization. */
    UByte *w=UP(base,0x3359b98);
    return w&&w[0xa0]==1&&f155_manager(base,c,UU(c,0x20))!=m;
}
static UByte *uworld(void){
    if(!u102_configured||u102.base[0x339b42b])return 0;
    UByte *w=UP(u102.base,0x3359b98);return w&&w[0xa0]==1?w:0;
}
/* Exact known database validity getter; unknown subclasses retain their call. */
static int udefinition(UByte *p){
    if(!p||!UP(p,0)||UP(UP(p,0),8)!=u102.base+0x1cbad0)return -1;
    return !p[0x71];
}
static int ucountry(UByte *p){
    return p&&UP(p,0x18)==u102.base+0x258c168&&
        uresolve(UP(u102.base,0x335a1e8),UU(p,0x20),0x20)==p;
}
static int ukey(UKey *k,UByte *ai,UByte *subject,unsigned kind){
    UByte *w=uworld();if(!w||!ai)return 0;
    UByte *c=u102.country(ai);if(!ucountry(c))return 0;
    uint32_t day=UU(w,0xc4),other=UINT32_MAX;
    if(day>UINT32_MAX-AI159_PERIOD)return 0;
    /* A control transition must never inherit the other calendar. */
    if(!UU(c,0x361c))kind|=0x80000000u;
    if(subject){other=UU(subject,0x30);if(uresolve(UP(u102.base,0x3357ba0),other,0x30)!=subject)return 0;}
    *k=(UKey){(uintptr_t)w,__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE),(uintptr_t)ai,
        (uintptr_t)c,(uintptr_t)subject,UU(c,0x20),other,kind,day};return 1;
}
/* Return a claimed slot, -1 for fallback, -2 for a completed non-due plan.
 * Publish before the native call so recursive planning cannot duplicate work. */
static int uplan_due(const UKey *k){
    unsigned period=period159(!(k->kind&0x80000000u));
    uint32_t h=(k->id*2654435761u+k->other*2246822519u+k->kind*3266489917u)&(U102_PLANS-1);
    for(unsigned n=0;n<8;n++){
        UPlanEntry *e=&u102_plans[(h+n)&(U102_PLANS-1)];if(!ulock(&e->busy))continue;
        int same=e->valid&&e->key.world==k->world&&e->key.epoch==k->epoch&&
            e->key.object==k->object&&e->key.country==k->country&&e->key.subject==k->subject&&
            e->key.id==k->id&&e->key.other==k->other&&e->key.kind==k->kind;
        if(same&&k->day>=e->key.day&&k->day-e->key.day<period){uunlock(&e->busy);return -2;}
        if(same||!e->valid||e->key.epoch!=k->epoch||e->key.world!=k->world||
           k->day<e->key.day||k->day-e->key.day>=period159(!(e->key.kind&0x80000000u))){
            e->key=*k;e->valid=1;uunlock(&e->busy);return 1;
        }
        uunlock(&e->busy);
    }
    return -1;
}
__declspec(dllexport) unsigned utopia_configure(const UBindings *b){
    if(u102_configured||!b||b->version!=1||b->size!=sizeof(*b)||!b->base||!b->plan||!b->upgrade||
       !b->modes||!b->recipes||!b->sensor||!b->daily||!b->systems||!b->country)return 0;
    u102=*b;u102_configured=1;return 1;
}
__declspec(dllexport) uint64_t utopia_plan(UByte *ai,UByte *fleet,uint64_t context){
    UKey k;if(ukey(&k,ai,fleet,0)&&uplan_due(&k)==-2)return 0;
    return u102.plan(ai,fleet,context);
}
__declspec(dllexport) void utopia_upgrade(UByte *ai){
    UKey k;if(ukey(&k,ai,0,1)&&uplan_due(&k)==-2)return;u102.upgrade(ai);
}
__declspec(dllexport) void utopia_modes(UByte *ai){
    UKey k;if(ukey(&k,ai,0,2)&&uplan_due(&k)==-2)return;u102.modes(ai);
}
static int usource(USource *s,UByte *p){
    UByte *cat=UP(p,0);if(!cat)return 0;
    uint32_t flags=UU(cat,0x168),mask=0;
    const unsigned bits[4]={12,48,192,0x14000};
    for(unsigned n=0;n<4;n++)if(UU(p,0x1c+n*0x48)||(flags&bits[n]))mask|=1u<<n;
    *s=(USource){(uintptr_t)p,(uintptr_t)cat,mask,UU(cat,8)};return 1;
}
static int usources(UByte *p,USource *s,uint32_t *count){
    UByte *type=UP(p,0x178),*mode=UP(p,0x180);uint32_t n=0,modules=UU(p,0x1a4);
    if(modules>U102_SOURCES-2||!type||!usource(&s[n++],type+0x88))return 0;
    int valid=udefinition(mode);if(valid<0)return 0;
    if(valid&&!usource(&s[n++],mode+0x2f0))return 0;
    UByte *items=UP(p,0x198);if(modules&&!items)return 0;
    for(uint32_t i=0;i<modules;i++){
        UByte *row=items+(size_t)i*40,*d=UP(row,0x18);valid=udefinition(d);
        if(valid<0)return 0;
        if(valid&&row[0x24]&&!usource(&s[n++],d+0x268))return 0;
    }
    *count=n;return 1;
}
/* Zero/one contributing source needs neither sorting nor shared cache lookup. */
static int udirect(UByte *p,const USource *s,uint32_t n){
    const USource *only=0;
    for(uint32_t i=0;i<n;i++)if(s[i].mask){if(only)return 0;only=&s[i];}
    uint32_t mask=only?only->mask:0;
    for(unsigned i=0;i<4;i++)if(mask&(1u<<i)){
        UByte *a=p+0xa8+i*24;if(!UU(a,0x10)||!UP(a,8))return 0;
    }
    for(unsigned i=0;i<4;i++){
        UByte *a=p+0xa8+i*24;uint32_t count=(mask>>i)&1;
        if(count){URecipe *dst=(URecipe *)UP(a,8);*dst=(URecipe){only->category,only->recipe+8+i*0x48,100000};}
        *(uint32_t *)(a+0x14)=count;
    }
    return 1;
}
static int urecipe_same(URecipeEntry *e,UByte *w,uint64_t epoch,const USource *s,uint32_t n){
    if(!e->valid||e->world!=(uintptr_t)w||e->epoch!=epoch||e->sources!=n)return 0;
    for(uint32_t i=0;i<n;i++)if(e->key[i].recipe!=s[i].recipe||e->key[i].category!=s[i].category||e->key[i].mask!=s[i].mask||e->key[i].pad!=s[i].pad)return 0;
    return 1;
}
static int urecipe_copy(URecipeEntry *e,UByte *p){
    for(unsigned i=0;i<4;i++){
        UByte *a=p+0xa8+i*24;uint32_t cap=UU(a,0x10);
        if(cap>0x100000||cap<e->counts[i]||(e->counts[i]&&!UP(a,8)))return 0;
    }
    for(unsigned i=0;i<4;i++){
        UByte *a=p+0xa8+i*24;URecipe *dst=(URecipe *)UP(a,8);
        for(uint32_t j=0;j<e->counts[i];j++)dst[j]=e->rows[i][j];
        *(uint32_t *)(a+0x14)=e->counts[i];
    }
    return 1;
}
__declspec(dllexport) void utopia_recipes(UByte *p){
    UByte *w=uworld();USource key[U102_SOURCES];uint32_t n=0;
    if(!w||!p||!usources(p,key,&n)){u102.recipes(p);return;}
    if(udirect(p,key,n))return;
    uint64_t mixed=1469598103934665603ULL;
    for(uint32_t i=0;i<n;i++){mixed=(mixed^key[i].recipe)*1099511628211ULL;mixed=(mixed^key[i].category)*1099511628211ULL;mixed=(mixed^key[i].mask)*1099511628211ULL;}
    uint32_t h=(uint32_t)(mixed^(mixed>>32))&(U102_RECIPES-1);
    uint64_t epoch=__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE);URecipeEntry *e=&u102_recipes[h];
    if(ulock(&e->busy)){
        int copied=urecipe_same(e,w,epoch,key,n)&&urecipe_copy(e,p);uunlock(&e->busy);if(copied)return;
    }
    u102.recipes(p);
    if(epoch!=__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE)||!ulock(&e->busy))return;
    int valid=1;for(unsigned i=0;i<4;i++)if(UU(p,0xbc+i*24)>U102_SOURCES)valid=0;
    if(valid){
        e->valid=0;e->epoch=epoch;e->world=(uintptr_t)w;e->sources=n;
        for(uint32_t i=0;i<n;i++)e->key[i]=key[i];
        for(unsigned i=0;i<4;i++){
            e->counts[i]=UU(p,0xbc+i*24);URecipe *src=(URecipe *)UP(p,0xb0+i*24);
            if(e->counts[i]&&!src){valid=0;break;}
            for(uint32_t j=0;j<e->counts[i];j++)e->rows[i][j]=src[j];
        }
        e->valid=(unsigned)valid;
    }
    uunlock(&e->busy);
}
static int unode(UByte *p,size_t vt){return p&&UP(p,0)==u102.base+vt&&!p[8]&&!UP(p,0x30);}
static UByte **uchildren(UByte *p,size_t vt,uint32_t n){return unode(p,vt)&&UU(p,0x8c)==n?(UByte **)UP(p,0x80):0;}
/* Accept only an AND containing OR of exact constant has_megastructure leaves.
 * The leaves supply type pointers, so compatible custom Sentry definitions work.
 * Every other scripted rule executes the original interpreter. */
static int usensor(UByte *manager,UByte *country){
    if(!uworld()||!manager||!ucountry(country))return -1;
    typedef UByte *(*Rule)(UByte *,uint32_t);
    UByte *r=((Rule)(u102.base+0x64bb90))(manager+0x30,43);
    if(!r||UU(r,0)!=43)return -1;
    UByte **a=uchildren(r+8,0x2534830,1);if(!a)return -1;
    UByte *either=a[0];if(!unode(either,0x275d760))return -1;
    uint32_t n=UU(either,0x8c);if(!n||n>8)return -1;
    UByte **leaves=(UByte **)UP(either,0x80);if(!leaves)return -1;
    UByte *types[8];for(uint32_t i=0;i<n;i++){
        if(!unode(leaves[i],0x2759380))return -1;
        types[i]=UP(leaves[i],0x78);if(!types[i])return -1;
    }
    uint32_t count=UU(country,0x34a4);uint32_t *ids=(uint32_t *)UP(country,0x3498);
    if(count>65536||(count&&!ids))return -1;
    UByte *reg=UP(u102.base,0x335a1f0);
    for(uint32_t i=0;i<count;i++){
        UByte *p=uresolve(reg,ids[i],8);if(!p)p=UP(u102.base,0x3358f30);
        if(!p)return -1;
        UByte *type=UP(p,0x178);for(uint32_t j=0;j<n;j++)if(type==types[j])return 1;
    }
    return 0;
}
__declspec(dllexport) uint8_t utopia_sensor(UByte *manager,UByte *country){
    int answer=usensor(manager,country);return answer<0?u102.sensor(manager,country):(uint8_t)answer;
}
__declspec(dllexport) void utopia_systems(UByte *country){
    UByte *w=uworld();
    if(w&&usensor(UP(u102.base,0x3357a00),country)==1){
        uint32_t n=UU(w,0x38c),cap=UU(country,0xe8);
        uint32_t *src=(uint32_t *)UP(w,0x380),*dst=(uint32_t *)UP(country,0xe0);
        if(n<=cap&&cap<=0x100000&&(!n||(src&&dst))){
            /* Native full-sensor branch copies this exact list without filtering.
             * Existing contents need no publication when already identical. */
            uint32_t i=0;if(UU(country,0xec)==n)while(i<n&&dst[i]==src[i])i++;
            if(i<n){for(i=0;i<n;i++)dst[i]=src[i];}
            *(uint32_t *)(country+0xec)=n;return;
        }
    }
    u102.systems(country);
}
static int uquiet(UByte *p,UByte *w){
    if(!p||uresolve(UP(u102.base,0x335a1f0),UU(p,8),8)!=p)return 0;
    uint32_t id=UU(p,0x1d0);
    if(id!=UINT32_MAX&&!ucountry(uresolve(UP(u102.base,0x335a1e8),id,0x20)))return 0;
    UByte *type=UP(p,0x178);
    if(!type||UU(type,0x574)||UQ(type,0x9b8)||
       (int32_t)((int64_t)UQ(type,0x9c8)/100000)>0||
       udefinition(UP(p,0x90))!=0||udefinition(UP(p,0x78))!=0||
       UU(p,0x64c)||p[0xc2d]||UU(p,0x64)||UU(p,0x1a4)||UU(p,0x18c)!=UINT32_MAX)return 0;
    uint32_t n=UU(p,0x26c);uint32_t *keys=(uint32_t *)UP(p,0x260);
    if(n>65536||(n&&!keys))return 0;
    for(uint32_t i=0;i<n;i++)if(keys[i]==0x122){
        UByte *v=UP(p,0x288);if(!v)return 0;
        /* Positive raw capacity may be capped; defer all such cases. */
        if((int64_t)UQ(v,(size_t)i*16)>0)return 0;break;
    }
    (void)w;return 1;
}
__declspec(dllexport) void utopia_daily(UByte *p){
    UByte *w=uworld();if(w&&uquiet(p,w)){
        int32_t expiry=(int32_t)UU(p,0x6e8),hours=(int32_t)UU(w,0xc0);
        if(expiry&&(int32_t)((uint32_t)expiry-(uint32_t)hours)/24<1)*(uint32_t *)(p+0x6e8)=0;
        /* Preserve the native invalid-army cleanup even for an unexpected
         * registry/null object implementation. Nonpositive capacity cannot
         * create an army and therefore does not consume the location argument. */
        typedef void (*Capacity)(UByte *,int32_t,uint32_t,UByte *,uint8_t);
        ((Capacity)(u102.base+0xbb2a90))(p+0x18c,0,UU(p,0x1d0),0,4);
        return;
    }
    u102.daily(p);
}

/* Leader planning and immutable prepared bonus packets. Runtime graph nodes,
 * target totals and source ownership stay with the game. Shared lifecycle is
 * inherited from the country system; no extra threads, timers or telemetry. */
#define P103_TRAITS 32u
#define P103_SOURCES 68u
#define P103_ROWS 256u
#define P103_SLOTS 2048u
typedef UByte PByte;
typedef void (*POwn)(PByte *,PByte *);
typedef void (*PTransfer)(PByte *,PByte **,PByte *);
typedef void (*PConditional)(PByte *,PByte *,PByte *,PByte *,PByte *,PByte *);
typedef void (*PExperience)(PByte *,int64_t);
typedef int64_t *(*PLegitimacy)(PByte *,int64_t *,PByte *);
typedef void (*PResource)(PByte *,PByte *,int64_t,PByte *);
typedef struct {uint32_t version,size;PByte *base;UOne ai;POwn own;PTransfer transfer;PConditional conditional;PExperience experience;UOne agenda;PLegitimacy legitimacy;PResource produce,upkeep;UCountry country;} PBindings;
static PBindings p103;static unsigned p103_configured;
#define PCALL(r,t) ((t)(p103.base+(r)))
typedef struct {
    uint64_t world,epoch,object,klass,metadata,traits[P103_TRAITS];
    uint64_t location[4],background,extra[8];uint32_t id,owner,species,level,bonus,count,kind,target,day,status;
} PKey;
typedef struct {int64_t value;uint32_t id,pad;} PRow;
typedef struct {uint32_t first,count,mask,pad;PByte *descriptor,*origin;int64_t scale;} PSource;
typedef struct {PKey key;uint32_t valid,sources,rows,pad;PSource source[P103_SOURCES];PRow row[P103_ROWS];uint32_t ids[P103_ROWS];} PPacket;
typedef struct {uint32_t busy,front,readers[2];PPacket packet[2];} PSlot;
static PSlot p103_slots[P103_SLOTS];
typedef struct {uint32_t busy,valid;uintptr_t world,epoch,ai,country;uint32_t id,day,period;} PAi;
static PAi p103_ai[1024];
static PAi p103_agenda[1024];
static PByte *pworld(void){if(!p103_configured||p103.base[0x339b42b])return 0;PByte *w=UP(p103.base,0x3359b98);return w&&w[0xa0]==1?w:0;}
static int pdefinition(PByte *p){if(!p||!UP(p,0)||UP(UP(p,0),8)!=p103.base+0x1cbad0)return -1;return !p[0x71];}
static int pleader(PByte *p){return p&&uresolve(UP(p103.base,0x335a358),UU(p,0x20),0x20)==p;}
/* Fixed AI policy, sharing the existing country/leader lifecycle and buffers. */
typedef void (*FThree)(PByte *,PByte *,PByte *);
typedef void (*FLevel)(PByte *,uint8_t,uint8_t);
typedef void (*FBulk)(PByte *,uint32_t,uint8_t,uint8_t);
typedef uint8_t (*FPick)(PByte *,uint8_t);
typedef void (*FCouncil)(uint32_t,PByte *,PByte *,PByte *,uint8_t,int64_t);
typedef void (*FControl)(PByte *,PByte *);
typedef struct {UOne rights;FLevel level;FBulk bulk;FPick pick;UOne options;FCouncil council;FThree domain[8];FControl control;} F124;
static F124 f124;static unsigned f124_ready;
static int fixed124_country(PByte *c){
    PByte *w=p103_configured?UP(p103.base,0x3359b98):0;
    return w&&w[0xa0]==1&&c&&uresolve(UP(p103.base,0x335a1e8),UU(c,0x20),0x20)==c&&!c[0x361c];
}
static int fixed124_leader(PByte *leader){
    return !OFF51&&p103_configured&&pleader(leader)&&fixed124_country(uresolve(UP(p103.base,0x335a1e8),UU(leader,0xd8),0x20));
}
__declspec(dllexport) unsigned fixed124_configure(const F124 *b,unsigned count){
    if(f124_ready||!b||count!=15||!p103_configured)return 0;
    for(unsigned i=0;i<count;i++)if(!((void *const *)b)[i])return 0;
    f124=*b;f124_ready=1;return 1;
}
__declspec(dllexport) void fixed124_rights(PByte *ai){
    PByte *c=ai?p103.country(ai):0;if(OFF50||!fixed124_country(c))f124.rights(ai);
}
__declspec(dllexport) void fixed124_level(PByte *p,uint8_t a,uint8_t b){if(!fixed124_leader(p))f124.level(p,a,b);}
__declspec(dllexport) void fixed124_bulk(PByte *p,uint32_t n,uint8_t a,uint8_t b){if(!fixed124_leader(p))f124.bulk(p,n,a,b);}
__declspec(dllexport) uint8_t fixed124_pick(PByte *p,uint8_t a){return fixed124_leader(p)?0:f124.pick(p,a);}
__declspec(dllexport) void fixed124_options(PByte *p){if(!fixed124_leader(p))f124.options(p);}
#define FDOMAIN(n) __declspec(dllexport) void fixed124_domain##n(PByte *p,PByte *d,PByte *s){if(!fixed124_leader(p))f124.domain[n](p,d,s);}
FDOMAIN(0) FDOMAIN(1) FDOMAIN(2) FDOMAIN(3) FDOMAIN(4) FDOMAIN(5) FDOMAIN(6) FDOMAIN(7)
/* Same graph invalidation protocol as native leader trait changes. Only the
 * two countries involved in a completed control transfer need this walk. */
static void fixed124_dirty(PByte *node){
    if(UU(node,8)==UINT32_MAX)return;
    __atomic_store_n(node+0x108,1,__ATOMIC_SEQ_CST);
    PCALL(0x2d2d30,void (*)(PByte *,uint32_t))(node,UINT32_MAX);
    PCALL(0x2d3fc0,void (*)(PByte *,uint32_t,uint32_t))(UP(p103.base,0x3359b78),UU(node,8),UU(UP(node,0),8));
}
static void fixed124_refresh(uint32_t id){
    PByte *country=uresolve(UP(p103.base,0x335a1e8),id,0x20);
    if(!country)return;
    uint32_t *ids=(uint32_t *)UP(country,0x2b50),n=UU(country,0x2b5c);
    for(uint32_t i=0;i<n;i++){
        PByte *leader=uresolve(UP(p103.base,0x335a358),ids[i],0x20);
        if(!leader||UU(leader,0xd8)!=id)continue;
        fixed124_dirty(leader+0x298);fixed124_dirty(leader+0x130);
        PCALL(0x9a67f0,void (*)(PByte *))(leader);
    }
}
__declspec(dllexport) void fixed124_control(PByte *player,PByte *country){
    uint32_t before=player?UU(player,0x5c):UINT32_MAX;
    f124.control(player,country);
    PByte *world=UP(p103.base,0x3359b98);
    if(!world||world[0xa0]!=1||!player||UU(player,0x5c)==before)return;
    if(!OFF51){fixed124_refresh(before);fixed124_refresh(UU(player,0x5c));}
    omni136_control(before,UU(player,0x5c));
    economy138_control(before,UU(player,0x5c));
}
/* A synchronous native fallback, never a shared-object edit. The audited
 * traitless transfer path retains static modifier sources, not this view. */
static void fixed124_transfer_fallback(PByte *leader,PByte **node,PByte *scope){
    if(!fixed124_leader(leader)){p103.transfer(leader,node,scope);return;}
    PByte view[0x930];for(unsigned i=0;i<sizeof(view);i++)view[i]=leader[i];
    *(PByte **)(view+0x900)=0;*(uint32_t *)(view+0x90c)=0;
    *(uint32_t *)(view+0x928)=3;*(uint32_t *)(view+0x92c)=0;
    p103.transfer(view,node,scope);
}
/* Native descriptor ABI: both small vectors have capacity four. Keep a
 * temporary result and merge once, as required by modifier rounding/metadata. */
static void fixed124_descriptor(PByte *d){
    for(unsigned i=0;i<0xb8;i++)d[i]=0;
    *(PByte **)d=p103.base+0x2534200;
    *(PByte **)(d+8)=p103.base+0x25343c8;*(PByte **)(d+0x10)=d+0x20;*(uint32_t *)(d+0x18)=4;
    *(PByte **)(d+0x30)=p103.base+0x25343e8;*(PByte **)(d+0x38)=d+0x48;*(uint32_t *)(d+0x40)=4;
    *(PByte **)(d+0x88)=p103.base+0x2534408;*(PByte **)(d+0xa0)=p103.base+0x2a357b0;
    *(uint32_t *)(d+0xa8)=1;*(uint32_t *)(d+0xac)=UINT32_MAX;d[0xb0]=1;
}
__declspec(dllexport) void fixed124_council(uint32_t id,PByte *position,PByte *dst,PByte *scope,uint8_t planet,int64_t extra){
    PByte *leader=uresolve(UP(p103.base,0x335a358),id,0x20);
    if(!fixed124_leader(leader)){f124.council(id,position,dst,scope,planet,extra);return;}
    if(!((uint8_t (*)(PByte *))UP(UP(leader,0x18),8))(leader+0x18))return;
    if(PCALL(0x9a7f90,uint8_t (*)(PByte *))(leader))return;
    PByte result[0xb8];fixed124_descriptor(result);
    int64_t scale=(int64_t)((uint64_t)extra+300000u);
    if(!planet)PCALL(0x5a0b10,void (*)(PByte *,PByte *,PByte *,int64_t))(position,scope,result,scale);
    else if(UU(position,0x24c)){
        PByte *meta=UP(position,0x140);
        if(meta!=UP(result,0xa0)){
            PByte *copy=((PByte *(*)(PByte *))UP(UP(meta,0),8))(meta);
            ((void (*)(PByte *))UP(UP(UP(result,0xa0),0),0))(UP(result,0xa0));*(PByte **)(result+0xa0)=copy;
        }
        PCALL(0x44e130,void (*)(PByte *,PByte *,PByte *,int64_t))(result,position+0x238,scope,scale);
    }
    PCALL(0x408560,void (*)(PByte *,PByte *,int64_t,uint32_t,uint32_t))(dst,result,100000,UINT32_MAX,0);
    PCALL(0x4036b0,void (*)(PByte *))(result);
}

static int psame(const PKey *a,const PKey *b){
    if(a->world!=b->world||a->epoch!=b->epoch||a->object!=b->object||a->klass!=b->klass||a->metadata!=b->metadata||
       a->id!=b->id||a->owner!=b->owner||a->species!=b->species||a->level!=b->level||a->bonus!=b->bonus||
       a->count!=b->count||a->kind!=b->kind||a->target!=b->target||a->background!=b->background||a->status!=b->status||
       b->day<a->day||b->day-a->day>=360)return 0;
    for(unsigned i=0;i<4;i++)if(a->location[i]!=b->location[i])return 0;
    for(unsigned i=0;i<a->count;i++)if(a->traits[i]!=b->traits[i])return 0;
    for(unsigned i=0;i<8;i++)if(a->extra[i]!=b->extra[i])return 0;return 1;
}
static int pkey(PKey *k,PByte *leader,unsigned kind,unsigned target){
    unsigned fixed=kind==1&&fixed124_leader(leader);
    PByte *w=fixed?UP(p103.base,0x3359b98):pworld();if(!w||!pleader(leader)||pdefinition(UP(leader,0xe0))<0)return 0;
    uint32_t n=fixed?0:UU(leader,0x90c);if(n>P103_TRAITS||(n&&!UP(leader,0x900)))return 0;
    *k=(PKey){0};k->world=(uintptr_t)w;k->epoch=__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE);
    k->object=(uintptr_t)leader;k->klass=UQ(leader,0xe0);k->metadata=UQ(p103.base,0x2a42d50);
    k->id=UU(leader,0x20);k->owner=UU(leader,0xd8);k->species=UU(leader,0xd4);
    k->level=fixed?3:UU(leader,0x928);k->bonus=fixed?0:UU(leader,0x92c);k->extra[6]=fixed;k->count=n;k->kind=kind;k->target=target;k->day=UU(w,0xc4);
    for(unsigned i=0;i<4;i++)k->location[i]=UQ(leader,0x110+8*i);
    k->background=UQ(leader,0x6c4);k->status=UU(leader,0xb80);
    for(unsigned i=0;i<n;i++){k->traits[i]=UQ(UP(leader,0x900),i*8);if(!k->traits[i])return 0;}
    return k->metadata!=0;
}
/* Pin the published packet. The writer never changes a pinned buffer. These
 * operations are bounded: contention goes to the native implementation. */
static PPacket *ppin(PSlot *s,const PKey *k,unsigned *which){
    unsigned f=__atomic_load_n(&s->front,__ATOMIC_SEQ_CST)&1;
    __atomic_fetch_add(&s->readers[f],1,__ATOMIC_SEQ_CST);
    if(f==(__atomic_load_n(&s->front,__ATOMIC_SEQ_CST)&1)&&s->packet[f].valid&&psame(&s->packet[f].key,k)){*which=f;return &s->packet[f];}
    __atomic_fetch_sub(&s->readers[f],1,__ATOMIC_SEQ_CST);return 0;
}
static void punpin(PSlot *s,unsigned f){__atomic_fetch_sub(&s->readers[f],1,__ATOMIC_SEQ_CST);}
static unsigned pempty(PByte *p){return UU(p,0x44)==0;}
static uintptr_t pvt[11];
/* The game keeps source records even outside visible tooltips. Retain one
 * native reference in the packet; destination nodes take their own references.
 * An unpublished buffer is released only after all readers have left it. */
static void pclear(PPacket *p){
    p->valid=0;
    for(unsigned i=0;i<p->sources;i++){PByte *o=p->source[i].origin;if(o)((void (*)(PByte *))UP(UP(o,0),0))(o);}
    p->sources=0;p->rows=0;
}
static int porigin(PPacket *p,PByte *trait,PByte *scope){
    PSource *s=&p->source[p->sources-1];if(!p->key.extra[7]||!s->count)return 1;
    PByte *o=PCALL(0x21ed460,PByte *(*)(size_t,size_t))(0x80,0x40);if(!o)return 0;
    for(unsigned i=0;i<0x80;i++)o[i]=0;
    *(uint32_t *)(o+8)=1;*(uint32_t *)(o+0xc)=PCALL(0x3ed2f0,uint32_t (*)(PByte *))(trait+0x10);
    if(p->key.kind==2){
        *(PByte **)o=p103.base+0x256a4c0;
        PCALL(0x426f60,PByte *(*)(PByte *,PByte *))(o+0x10,scope);
        *(PByte **)(o+0x40)=trait;*(uint64_t *)(o+0x70)=15;
    }else{
        *(PByte **)o=p103.base+(p->key.kind==0?0x2596d38:0x2596d08);
        *(uint32_t *)(o+0x10)=p->key.id;*(PByte **)(o+0x18)=trait;*(uint64_t *)(o+0x48)=15;
    }
    s->origin=o;return 1;
}
/* Scale using the original arithmetic helper, with one existing scratch row.
 * This also preserves its large-value rounding and signed-wrap behavior. */
static int64_t pscale(const PRow *r,int64_t scale){
    if(scale==100000)return r->value;
    PByte scratch[0xb0]={0};PRow result={0,r->id,0};uint32_t id=r->id;
    *(uint32_t **)(scratch+0x10)=&id;*(uint32_t *)(scratch+0x1c)=1;
    *(PRow **)(scratch+0x38)=&result;*(uint32_t *)(scratch+0x44)=1;*(uint32_t *)(scratch+0xac)=UINT32_MAX;
    PCALL(0x2c9e30,void (*)(PByte *,const PRow *,int64_t))(scratch,r,scale);return result.value;
}
static int psource(PPacket *p,PByte *d,int64_t scale){
    if(!d||!UP(d,0)||!UP(UP(d,0),0x40)||p->sources>=P103_SOURCES)return 0;
    uint32_t n=UU(d,0x44),keys=UU(d,0x1c);if(n>P103_ROWS-p->rows||keys>P103_ROWS||
       (n&&!UP(d,0x38))||(keys&&!UP(d,0x10)))return 0;
    uint32_t mask=0;PByte *meta=(PByte *)(uintptr_t)p->key.metadata;
    for(unsigned i=0;i<keys;i++){uint32_t id=UU(UP(d,0x10),i*4);if(id>=65536)return 0;mask|=UU(meta,(size_t)id*0xb0+0x9c);}
    unsigned empty=((uint8_t (*)(PByte *))UP(UP(d,0),0x40))(d);
    PSource *s=&p->source[p->sources++];*s=(PSource){p->rows,empty?0:n,mask,0,d,0,scale};
    if(!empty)for(unsigned i=0;i<n;i++){
        PRow r=((PRow *)UP(d,0x38))[i];if(r.id>=65536)return 0;
        p->ids[p->rows]=r.id;r.value=pscale(&r,scale);p->row[p->rows++]=r;
    }
    return 1;
}
static PByte *pskill(PByte *klass,const char *suffix){
    uint64_t n=UQ(klass,0x30);if(n>128)return 0;PByte *name=klass+0x20;if(UQ(klass,0x38)>15)name=UP(name,0);
    if(!name)return 0;char text[192];unsigned m=0;const char *prefix="skill_";
    while(prefix[m]){text[m]=prefix[m];m++;}for(unsigned i=0;i<n;i++)text[m++]=(char)name[i];
    for(unsigned i=0;suffix[i];i++){if(m>=sizeof(text)-1)return 0;text[m++]=suffix[i];}text[m]=0;
    PByte str[48]={0};*(uint32_t *)str=1;*(char **)(str+0x10)=text;*(uint64_t *)(str+0x20)=m;*(uint64_t *)(str+0x28)=191;
    return PCALL(0x408b30,PByte *(*)(PByte *,PByte *))(UP(p103.base,0x3357ae8),str);
}
static int pbuild(PPacket *p,const PKey *k,PByte *scope){
    pclear(p);p->key=*k;PByte *klass=(PByte *)(uintptr_t)k->klass;
    if(k->kind==3||k->kind==4){
        unsigned count=(unsigned)k->extra[2];PByte array[24]={0},sink[24]={0};
        for(unsigned i=0;i<count;i++)((uint64_t *)p->row)[i]=0;
        *(void **)array=p->row;*(uint32_t *)(array+8)=count;*(uint32_t *)(array+12)=count;
        *(PByte **)sink=p103.base+0x25366a0;*(void **)(sink+8)=p->row;*(uint32_t *)(sink+16)=count;
        *(PByte **)(array+16)=sink;void *wrapper[1]={array};
        (k->kind==3?p103.produce:p103.upkeep)((PByte *)(uintptr_t)k->object+0x28,(PByte *)wrapper,(int64_t)k->extra[0],0);
        if(k->epoch!=__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE))return 0;
        p->rows=count;p->valid=1;return 1;
    }
    if(k->kind==2){
        PByte **rules=(PByte **)(uintptr_t)k->extra[1];
        unsigned total=0;
        for(unsigned i=0;i<k->extra[2];i++){
            PByte *r=rules[i];if(!r)return 0;PByte *d=r+0x520;
            unsigned n=UU(d,0x44),keys=UU(d,0x1c);if(n>P103_ROWS-total||keys>P103_ROWS||
                (n&&!UP(d,0x38))||(keys&&!UP(d,0x10)))return 0;total+=n;
            for(unsigned j=0;j<n;j++)if(((PRow *)UP(d,0x38))[j].id>=65536)return 0;
            for(unsigned j=0;j<keys;j++)if(UU(UP(d,0x10),j*4)>=65536)return 0;
        }
        for(unsigned i=0;i<k->extra[2];i++){
            PByte *r=rules[i];if(!r)return 0;PByte *d=r+0x520;
            if(((uint8_t (*)(PByte *))UP(UP(d,0),0x40))(d))continue;
            if(!((uint8_t (*)(PByte *,PByte *))UP(UP(r,0x6d8),8))(r+0x6d8,scope))continue;
            int64_t value=0;int64_t *v=PCALL(0x3e5b70,int64_t *(*)(PByte *,int64_t *,PByte *))(r+0xd8,&value,scope);
            if(!psource(p,d,*v)||!porigin(p,(PByte *)(uintptr_t)k->extra[6],scope))return 0;
        }
        if(k->epoch!=__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE))return 0;p->valid=1;return 1;
    }
    if(!pdefinition(klass)){p->valid=1;return 1;}
    int32_t level=(int32_t)(k->level+k->bonus);
    if(k->kind==1&&level>0){
        const char *suffixes[3]={"",0,0};unsigned role=(unsigned char)k->location[0];
        if(role==1&&(k->target&1))suffixes[1]="_colony_governor";
        else if(role==2)suffixes[1]="_navy";else if(role==3)suffixes[1]="_army";
        if(k->target&2)suffixes[2]="_background_colony_governor";
        for(unsigned i=0;i<3;i++)if(suffixes[i]){PByte *d=pskill(klass,suffixes[i]);if(!d)return 0;if(!psource(p,d+0x78,(int64_t)level*100000))return 0;}
    }
    for(unsigned i=0;i<k->count;i++){
        PByte *t=(PByte *)(uintptr_t)k->traits[i];if(!psource(p,t+(k->kind==0?0x8c8:0x2c0),100000)||!porigin(p,t,0))return 0;
        if(k->kind==1&&(k->target&4)&&(!psource(p,t+0x11c8,100000)||!porigin(p,t,0)))return 0;
        if(k->kind==1&&(k->target&8)&&(!psource(p,t+0x1348,100000)||!porigin(p,t,0)))return 0;
    }
    if(k->epoch!=__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE))return 0;p->valid=1;return 1;
}
static PPacket *pprepare(const PKey *k,PSlot **slot,unsigned *which,PByte *scope){
    PSlot *s=&p103_slots[(k->id*2654435761u+k->kind*2246822519u+k->target*3266489917u)&(P103_SLOTS-1)];*slot=s;
    PPacket *p=ppin(s,k,which);if(p)return p;if(!ulock(&s->busy))return 0;
    unsigned back=(__atomic_load_n(&s->front,__ATOMIC_SEQ_CST)^1)&1;
    if(__atomic_load_n(&s->readers[back],__ATOMIC_SEQ_CST)){uunlock(&s->busy);return 0;}
    if(!pbuild(&s->packet[back],k,scope)){pclear(&s->packet[back]);uunlock(&s->busy);return 0;}
    __atomic_store_n(&s->front,back,__ATOMIC_SEQ_CST);p=ppin(s,k,which);uunlock(&s->busy);return p;
}
static void papply(PByte *node,const PPacket *p,PByte *sources,unsigned numeric_only){
    PByte *dst=numeric_only?node:node+0x50,*context=numeric_only?sources:node+0x150;
    for(unsigned i=0;i<p->sources;i++){
        const PSource *s=&p->source[i];PByte view[0xb0]={0};*(uintptr_t **)view=pvt;
        *(const uint32_t **)(view+0x10)=p->ids+s->first;*(uint32_t *)(view+0x1c)=s->count;
        *(const PRow **)(view+0x38)=p->row+s->first;*(uint32_t *)(view+0x44)=s->count;
        /* Native descriptions retain the original immutable descriptor and
         * scaling. A stack descriptor must never escape into the source list. */
        PByte *origin=s->origin;
        PCALL(0x2ca070,void (*)(PByte *,PByte *,PByte *,int64_t,uint32_t,uint32_t,void *))(
            dst,UU(dst,0xa8)?s->descriptor:view,context,UU(dst,0xa8)?s->scale:100000,UINT32_MAX,0,origin?&origin:0);
        if(!numeric_only&&UP(p103.base,0x3359b78)[0x988])PCALL(0x2d2d30,void (*)(PByte *,uint32_t))(node,UU(node,0xfc)&s->mask);
    }
}
__declspec(dllexport) unsigned paragons_configure(const PBindings *b){
    if(p103_configured||!b||b->version!=1||b->size!=sizeof(*b)||!b->base||!b->ai||!b->own||!b->transfer||!b->conditional||!b->experience||!b->agenda||!b->legitimacy||!b->produce||!b->upkeep||!b->country)return 0;
    p103=*b;pvt[8]=(uintptr_t)pempty;p103_configured=1;return 1;
}
static void pai(PByte *ai,PAi *table,UOne original,unsigned allow_five){
    PByte *w=pworld(),*c=w&&ai?p103.country(ai):0;
    if(c&&UP(c,0x18)==p103.base+0x258c168&&uresolve(UP(p103.base,0x335a1e8),UU(c,0x20),0x20)==c){
        uint32_t id=UU(c,0x20),day=UU(w,0xc4);uintptr_t epoch=__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE);
        PAi *e=&table[id&1023];if(ulock(&e->busy)){
            unsigned period=(allow_five&&policy_country159(c))?1800u:360u;
 int same=e->valid&&e->period==period&&e->world==(uintptr_t)w&&e->epoch==epoch&&e->ai==(uintptr_t)ai&&e->country==(uintptr_t)c&&e->id==id;
            int skip=same&&day>=e->day&&day-e->day<period;
            if(!skip){e->valid=1;e->period=period;e->world=(uintptr_t)w;e->epoch=epoch;e->ai=(uintptr_t)ai;e->country=(uintptr_t)c;e->id=id;e->day=day;}
            uunlock(&e->busy);if(skip)return;
        }
    }
    original(ai);
}
__declspec(dllexport) void paragons_ai(PByte *ai){if(OFF85){p103.ai(ai);return;}pai(ai,p103_ai,p103.ai,0);}
__declspec(dllexport) void paragons_agenda_ai(PByte *ai){if(OFF85){p103.agenda(ai);return;}pai(ai,p103_agenda,p103.agenda,0);}
__declspec(dllexport) void paragons_own(PByte *leader,PByte *node){
    PKey k;PSlot *s=0;unsigned f=0;PPacket *p=0;unsigned fixed=fixed124_leader(leader);
    if(!fixed){
        if(OFF85||!node||!pkey(&k,leader,0,0)||UU(leader,0x9dc)>65536){p103.own(leader,node);return;}
        k.extra[7]=UU(node,0xf8);if(!(p=pprepare(&k,&s,&f,0))){p103.own(leader,node);return;}
    }
    PByte *c=uresolve(UP(p103.base,0x335a1e8),UU(leader,0xd8),0x20);if(!c)c=UP(p103.base,0x3358118);
    if(((uint8_t (*)(PByte *))UP(UP(c,0x18),8))(c+0x18))PCALL(0x6ebec0,void (*)(PByte *,PByte *,int64_t,uint32_t))(node,c+0x3620,100000,UINT32_MAX);
    PByte *species=uresolve(UP(p103.base,0x335a1e0),UU(leader,0xd4),0x10);if(!species)species=UP(p103.base,0x33580a8);
    PCALL(0x4966c0,void (*)(PByte *,PByte *,int64_t,uint32_t))(node,species+0x1d8,100000,UINT32_MAX);
    for(unsigned i=0;i<UU(leader,0x9dc);i++){
        PByte *src=UP(leader,0x9d0)+(size_t)i*32;unsigned enabled=UP(p103.base,0x3359b78)[0x988];
        uint32_t mask=enabled?PCALL(0x2c9ba0,uint32_t (*)(PByte *))(UP(src,0))&UU(src,0x18):UINT32_MAX;
        PCALL(0x6ee240,void (*)(PByte *,PByte *,PByte *,int64_t,uint32_t))(node+0x50,src,node+0x150,100000,UINT32_MAX);
        if(enabled)PCALL(0x2d2d30,void (*)(PByte *,uint32_t))(node,mask&UU(node,0xfc));
    }
    if(p){papply(node,p,0,0);punpin(s,f);}
    if(fixed){*(uint32_t *)(leader+0x8f0)=0;return;}int64_t value=0;
    int64_t *got=PCALL(0x2d4bc0,int64_t *(*)(PByte *,int64_t *,uint32_t))(leader+0x2e8,&value,0x120);
    int32_t options=(int32_t)((uint32_t)(*got/100000)+UU(p103.base,0x335ac90));*(int32_t *)(leader+0x8f0)=options<0?0:options;
}
__declspec(dllexport) void paragons_transfer(PByte *leader,PByte **node,PByte *scope){
    PKey k;PSlot *s;unsigned f;PPacket *p;
    if(OFF85||!node||!*node||!scope||!pkey(&k,leader,1,0)){fixed124_transfer_fallback(leader,node,scope);return;}
    k.extra[7]=UU(*node,0xf8);
    PByte *colony=uresolve(UP(p103.base,0x335a388),leader[0x110]==1?UU(leader,0x118):UINT32_MAX,0x10);
    if(!colony)colony=UP(p103.base,0x3359b88);
    if(leader[0x110]==1){PByte *target=PCALL(0x42fea0,PByte *(*)(PByte *))(scope);
        if(((uint8_t (*)(PByte *))UP(UP(target,8),8))(target+8)&&UU(target,0x10)==UU(colony,0x10))k.target|=1;}
    if((int8_t)colony[0x10fc]==(int8_t)leader[0x6c8]&&((int8_t)leader[0x6c8]==-1||UU(colony,0x10f8)==UU(leader,0x6c4)))k.target|=2;
    if(UQ(scope,8)==0x40)k.target|=4;else if(UQ(scope,8)==0x200)k.target|=8;
    if(!(p=pprepare(&k,&s,&f,0))){fixed124_transfer_fallback(leader,node,scope);return;}papply(*node,p,0,0);punpin(s,f);
}
static int psimple_scope(PByte *s){
    if(!s||UQ(s,0x14)||UQ(s,0x1c))return 0;
    if(UP(s,0)==p103.base+0x255ddf8)return 1;
    if(UP(s,0)!=p103.base+0x255ddb8)return 0;
    for(unsigned o=0x30;o<=0x40;o+=8)if(UP(s,o)!=s)return 0;
    for(unsigned o=0x48;o<=0x60;o+=8)if(UP(s,o))return 0;return 1;
}
/* Conditional packets are keyed by the leader and by the receiver, never
 * shared across different THIS/FROM objects. Complex scripted contexts and
 * auxiliary script contexts use the unmodified evaluator. Native source
 * descriptions retain their own references and refresh names on demand. */
__declspec(dllexport) void paragons_conditional(PByte *trait,PByte *dst,PByte *sources,PByte *scope,PByte *list,PByte *label){
    PKey k;PSlot *s;unsigned f;PPacket *p;PByte *leader=0,*from=0;
    if(scope&&UQ(scope,8)==0x100&&fixed124_leader(uresolve(UP(p103.base,0x335a358),UU(scope,0x10),0x20)))return;
    if(OFF85)goto native;
    if(!list||!UU(list,0x14))return;
    if(!pworld()||!dst||!scope||UP(scope,0)!=p103.base+0x255ddb8||UQ(scope,8)!=0x100||
       UQ(scope,0x14)||UQ(scope,0x1c)||UP(scope,0x30)!=scope||UP(scope,0x40)!=scope)goto native;
    for(unsigned o=0x48;o<=0x60;o+=8)if(UP(scope,o))goto native;
    from=UP(scope,0x38);if(from!=scope&&!psimple_scope(from))goto native;
    leader=uresolve(UP(p103.base,0x335a358),UU(scope,0x10),0x20);if(!pkey(&k,leader,2,0))goto native;
    unsigned found=0;for(unsigned i=0;i<k.count;i++)if(k.traits[i]==(uintptr_t)trait)found=1;if(!found)goto native;
    static const unsigned offsets[]={0x1ac8,0x1ae0,0x1af8,0x1b58,0x1b70,0x1b88,0x1ba0,0x1bb8,0x1bd0,0x1be8,0x1c00,0x1c18,0x1c30};
    found=0;for(unsigned i=0;i<sizeof(offsets)/sizeof(offsets[0]);i++)if(list==trait+offsets[i])found=1;
    if(!found||UU(list,0x14)>P103_SOURCES||!UP(list,8))goto native;
    k.extra[0]=(uintptr_t)list;k.extra[1]=UQ(list,8);k.extra[2]=UU(list,0x14);
    k.extra[3]=UQ(from,8);k.extra[4]=UU(from,0x10);k.extra[5]=UU(from,0x24);
    k.extra[6]=(uintptr_t)trait;k.extra[7]=UU(dst,0xa8);
    k.target=(uint32_t)((uintptr_t)list>>3)^UU(from,0x10)^(uint32_t)UQ(from,8);
    if(!(p=pprepare(&k,&s,&f,scope)))goto native;papply(dst,p,sources,1);punpin(s,f);return;
native:p103.conditional(trait,dst,sources,scope,list,label);
}
/* No persistent XP cache: current coefficients, country scaling, promotions
 * and events remain fresh. Keep simple native-order first-match searches. */
static int64_t pproduct(int64_t a,int64_t b){
    if(a>=-3037000499LL&&a<=3037000499LL&&b>=-3037000499LL&&b<=3037000499LL)
        return (int64_t)((uint64_t)a*(uint64_t)b)/100000;
    int64_t hi=a>b?a:b,lo=a>b?b:a;
    return (int64_t)((uint64_t)((int64_t)((uint64_t)(hi%100000)*(uint64_t)lo)/100000)+(uint64_t)(hi/100000)*(uint64_t)lo);
}
static int64_t pxp_value(PByte *leader,uint32_t id,unsigned count){
    uint32_t *keys=(uint32_t *)UP(leader,0x2f8);
    for(unsigned i=0;i<count;i++)if(keys[i]==id){
        int64_t v=(int64_t)UQ(UP(leader,0x320),i*16);
        if(UU(UP(p103.base,0x2a42d50),(size_t)id*0xb0+0xa8)&32)v=v<0?0:v>100000?100000:v;
        return v;
    }
    return 0;
}
__declspec(dllexport) void paragons_experience(PByte *leader,int64_t amount){
    if(fixed124_leader(leader))return;
    if(OFF85){p103.experience(leader,amount);return;}
    if(!amount)return;
    if(amount<0){*(uint64_t *)(leader+0xf0)+=(uint64_t)amount;return;}
    int32_t count=(int32_t)UU(leader,0x304);
    if(count<0||count>65536||!UP(leader,0xe0)||(count&&(!UP(leader,0x2f8)||!UP(leader,0x320)))){p103.experience(leader,amount);return;}
    if((int32_t)UU(leader,0x928)==PCALL(0x9aad40,int32_t (*)(PByte *))(leader))return;
    unsigned council=PCALL(0x998000,uint8_t (*)(PByte *))(leader);
    uint32_t ids[4]={0xe3,UU(UP(leader,0xe0),0x2c0),0xe4,0};unsigned n=council?4:2;
    if(council)ids[3]=UU(PCALL(0x996c30,PByte *(*)(PByte *))(leader),0x5c8);
    uint64_t sum=100000+(uint64_t)pxp_value(leader,ids[0],(unsigned)count)+(uint64_t)pxp_value(leader,ids[1],(unsigned)count);
    if(n==4)sum+=(uint64_t)pxp_value(leader,ids[2],(unsigned)count)+(uint64_t)pxp_value(leader,ids[3],(unsigned)count);
    int64_t factor=(int64_t)sum<0?0:(int64_t)sum,local=0;
    int64_t scaled=pproduct(amount,factor);
    PByte *country=PCALL(0x995440,PByte *(*)(PByte *))(leader);
    PCALL(0x81e890,void (*)(PByte *,int64_t *,PByte *))(country,&local,UP(leader,0xe0));
    *(uint64_t *)(leader+0xf0)+=(uint64_t)pproduct(scaled,local);
    int32_t old=(int32_t)UU(leader,0x928),level=old;
    while(level<PCALL(0x9aad40,int32_t (*)(PByte *))(leader)){
        int32_t next=(int32_t)((uint32_t)level+1),first=(int32_t)UU(p103.base,0x335ac2c);uint64_t threshold=0;
        if(first<next){
            uint64_t terms=(uint32_t)next-(uint32_t)first,step=UQ(p103.base,0x3397798),offset=UQ(p103.base,0x3397790);
            threshold=terms*((uint64_t)(int64_t)first*step+offset)+(terms*(terms-1)/2)*step;
        }
        if((int64_t)UQ(leader,0xf0)<(int64_t)threshold)break;
        PCALL(0x9a22d0,void (*)(PByte *,int32_t))(leader,1);level=(int32_t)UU(leader,0x928);
    }
    if(old!=(int32_t)UU(leader,0x928))PCALL(0x858a40,void (*)(PByte *))(leader);
}
/* Legitimacy already uses annual faction inputs from system99. Read the same
 * current values directly instead of allocating/copying the ID list per query. */
__declspec(dllexport) int64_t *paragons_legitimacy(PByte *government,int64_t *out,PByte *tooltip){
    if(OFF85||!government||!out||tooltip)return p103.legitimacy(government,out,tooltip);
    PByte *country=UP(government,8);
    uint32_t cid=country?UU(country,0x20):UINT32_MAX;
    PByte *module=country?f155_manager(p103.base,country,cid):0;
    PByte *world=module?UP(p103.base,0x3359b98):0;
    uint64_t epoch=__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE);
    if(!module||!UP(module,0)||!UP(UP(module,0),0x88)||
       !((uint8_t (*)(PByte *))UP(UP(module,0),0x88))(module))return p103.legitimacy(government,out,tooltip);
    if(epoch!=__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE)||UP(p103.base,0x3359b98)!=world||
       f155_manager(p103.base,country,cid)!=module||UP(government,8)!=country)
        return p103.legitimacy(government,out,tooltip);
    uint32_t count=UU(module,0x34);PByte *ids=UP(module,0x28);
    if(count>65536||(count&&!ids)||((uintptr_t)out>=(uintptr_t)ids&&(uintptr_t)out<(uintptr_t)ids+(size_t)count*4))return p103.legitimacy(government,out,tooltip);
    uint64_t total=0;
    for(unsigned i=0;i<count;i++){
        PByte *f=uresolve(UP(p103.base,0x335a210),UU(ids,i*4),8);
        if(!f||f[0x18]||UU(f,0x28)!=UU(country,0x20))return p103.legitimacy(government,out,tooltip);
        total+=(uint64_t)pproduct((int64_t)UQ(f,0x48),(int64_t)UQ(f,0x58));
    }
    *out=(int64_t)total;return out;
}
/* Recipes include leader scope and current numeric modifier bytes. Counters,
 * stockpiles and actual transfers stay native; only prepared recipe output is
 * retained for up to a year. Tooltips and unknown output containers delegate. */
static void presource(PByte *subject,PByte *out,int64_t scale,PByte *tooltip,unsigned kind){
    PResource original=kind==3?p103.produce:p103.upkeep;if(OFF85){original(subject,out,scale,tooltip);return;}PKey k;PSlot *s;unsigned f;PPacket *p;
    PByte *db=UP(p103.base,0x3357ad8),*array=out?UP(out,0):0;
    if(!subject||tooltip||!db||!array||!pkey(&k,subject-0x28,kind,0))goto native;
    uint32_t count=UU(db,0x64),mods=UU(subject-0x28,0x304);PByte *leader=subject-0x28;
    if(count>P103_ROWS||UU(array,0xc)!=count||UU(array,8)<count||(count&&!UP(array,0))||mods>65536||(mods&&(!UP(leader,0x2f8)||!UP(leader,0x320))))goto native;
    PByte *sink=UP(array,16);
    if(!sink||UP(sink,0)!=p103.base+0x25366a0||UP(sink,8)!=UP(array,0)||UU(sink,16)!=count)goto native;
    /* Original category multipliers may also scale an existing destination.
     * Cache only the normal empty temporary used by both economy jobs. */
    for(unsigned i=0;i<count;i++)if(UQ(UP(array,0),i*8))goto native;
    uint64_t hash=1469598103934665603ULL;
    for(unsigned i=0;i<mods;i++){
        hash=(hash^UU(UP(leader,0x2f8),i*4))*1099511628211ULL;
        hash=(hash^UQ(UP(leader,0x320),i*16))*1099511628211ULL;
    }
    k.extra[0]=(uint64_t)scale;k.extra[1]=(uintptr_t)db;k.extra[2]=count;k.extra[3]=hash;k.extra[4]=mods;
    if(!(p=pprepare(&k,&s,&f,0)))goto native;
    uint64_t *dest=(uint64_t *)UP(array,0),*prepared=(uint64_t *)p->row;
    for(unsigned i=0;i<count;i++)dest[i]+=prepared[i];punpin(s,f);return;
native:original(subject,out,scale,tooltip);
}
__declspec(dllexport) void paragons_produce(PByte *p,PByte *out,int64_t scale,PByte *tooltip){presource(p,out,scale,tooltip,3);}
__declspec(dllexport) void paragons_upkeep(PByte *p,PByte *out,int64_t scale,PByte *tooltip){presource(p,out,scale,tooltip,4);}

/* Corporate planning and exact economy work. Extends the existing country
 * system; no independent loader, timer, worker, diagnostic counter or I/O. */
typedef uint8_t (*MCriminal)(UByte *,UByte *);
typedef int64_t *(*MNumber)(UByte *,int64_t *,uint32_t);
typedef struct {uint32_t version,size;UByte *base;UOne plan,buy,sell;MCriminal criminal;MNumber number;} MBindings;
static MBindings m104;static unsigned m104_ready;
static PAi m104_plan[1024],m104_buy[1024],m104_sell[1024];
#define MCALL(r,t) ((t)(m104.base+(r)))
static UByte *mworld(void){if(!m104_ready||m104.base[0x339b42b])return 0;UByte *w=UP(m104.base,0x3359b98);return w&&w[0xa0]==1?w:0;}
__declspec(dllexport) unsigned megacorp_configure(const MBindings *b){
    if(m104_ready||!b||b->version!=1||b->size!=sizeof(*b)||!b->base||!b->plan||!b->buy||!b->sell||!b->criminal||!b->number)return 0;
    m104=*b;m104_ready=1;return 1;
}
__declspec(dllexport) void megacorp_plan(UByte *ai){pai(ai,m104_plan,m104.plan,1);}
/* The one native caller ignores the historical buy return register. */
__declspec(dllexport) void megacorp_buy(UByte *ai){pai(ai,m104_buy,m104.buy,1);}
__declspec(dllexport) void megacorp_sell(UByte *ai){pai(ai,m104_sell,m104.sell,1);}

/* A required positive civic that is absent cannot make this AND true. Retain
 * the full native validity/potential/authority evaluation when it is present.
 * No retained result: government reforms and civic changes are seen next call.
 * Loaded rule shape, negation, scope redirection and leaf types are checked. */
__declspec(dllexport) uint8_t megacorp_criminal(UByte *manager,UByte *country){
    if(!mworld()||!manager||!ucountry(country))goto original;
    if(!(UQ(m104.base,0x3350420)&(1ULL<<13)))return 0;
    UByte *rule=MCALL(0x64bb90,UByte *(*)(UByte *,uint32_t))(manager+0x30,0x48);
    if(!rule||UU(rule,0)!=0x48)goto original;
    UByte **root=uchildren(rule+8,0x2534830,2);if(!root)goto original;
    UByte **either=uchildren(root[0],0x275d760,2);
    if(!either||!unode(either[0],0x2767ae8)||!unode(either[1],0x27551e0)||!unode(root[1],0x27551e0))goto original;
    UByte *required=UP(root[1],0x78),*government=UP(country,0x1db0);
    if(!required||!government)goto original;
    uint32_t n=UU(government,0x34);UByte **civics=(UByte **)UP(government,0x28);
    if(n>1024||(n&&!civics))goto original;
    for(unsigned i=0;i<n;i++)if(civics[i]==required)goto original;
    return 0;
original:return m104.criminal(manager,country);
}

static int mtable(UByte *p){uint32_t n=UU(p,0x1c);return n<=65536&&(!n||(UP(p,0x10)&&UP(p,0x38)));}
static int64_t mclamp(uint64_t value,uint32_t key){
    if(UU(UP(m104.base,0x2a42d50),(size_t)key*0xb0+0xa8)&32){
        if((int64_t)value<0)return 0;if(value>100000)return 100000;
    }
    return (int64_t)value;
}
/* One stable-order scan, including native first-match semantics for duplicate
 * keys. Only two small outputs are retained on the caller's stack. */
#include <emmintrin.h>
static void mpair(UByte *table,uint32_t a,uint32_t b,int64_t *x,int64_t *y){
    uint32_t n=UU(table,0x1c),found=0;uint32_t *keys=(uint32_t *)UP(table,0x10);UByte *rows=UP(table,0x38);
    *x=0;*y=0;
    unsigned i=0;
    if(n>=4){
        __m128i aa=_mm_set1_epi32((int)a),bb=_mm_set1_epi32((int)b);
        for(;i+4<=n;i+=4){
            __m128i v=_mm_loadu_si128((const __m128i *)(keys+i));
            unsigned ma=(unsigned)_mm_movemask_ps(_mm_castsi128_ps(_mm_cmpeq_epi32(v,aa)));
            unsigned mb=(unsigned)_mm_movemask_ps(_mm_castsi128_ps(_mm_cmpeq_epi32(v,bb)));
            if(ma&&!(found&1)){*x=mclamp(UQ(rows,(size_t)(i+__builtin_ctz(ma))*16),a);found|=1;}
            if(mb&&!(found&2)){*y=mclamp(UQ(rows,(size_t)(i+__builtin_ctz(mb))*16),b);found|=2;}
            if(found==3)return;
        }
    }
    for(;i<n;i++){
        uint32_t key=keys[i];
        if(key==a&&!(found&1)){*x=mclamp(UQ(rows,(size_t)i*16),a);found|=1;}
        else if(key==b&&!(found&2)){*y=mclamp(UQ(rows,(size_t)i*16),b);found|=2;}
        if(found==3)break;
    }
}
__declspec(dllexport) int64_t *megacorp_pact(UByte *table,int64_t *out,uint32_t key){
    if(key==0x223&&mtable(table)&&UP(m104.base,0x2a42d50))mpair(table,0x223,0x224,out,out+1);
    else{m104.number(table,out,0x223);m104.number(table,out+1,0x224);}
    return out+1;
}
/* Definition catalogues are immutable after loading. Publish a stable subset,
 * preserving order and duplicates; every price/availability/weight check stays
 * in the original planner. Never recycle published storage while a native loop
 * may retain it. After 32 distinct lifetime keys, use the native catalogue. */
#define M104_CATALOGS 32u
#define M104_DEFINITIONS 4096u
typedef struct {uint32_t ready,pad;uint64_t world,epoch,db,source;uint32_t count,pad2;UByte view[0x70];UByte *rows[M104_DEFINITIONS];} MCatalog;
static MCatalog m104_catalogs[M104_CATALOGS];static uint32_t m104_catalog_lock;
__declspec(dllexport) UByte *megacorp_buildings(void){
    UByte *db=UP(m104.base,0x3357a48),*w=mworld();if(!w||!db)return db;
    uint32_t n=UU(db,0x64);UByte **rows=(UByte **)UP(db,0x58);
    if(n>M104_DEFINITIONS||(n&&!rows))return db;
    uint64_t epoch=__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE);
    for(unsigned i=0;i<M104_CATALOGS;i++){
        MCatalog *c=&m104_catalogs[i];if(__atomic_load_n(&c->ready,__ATOMIC_ACQUIRE)==2&&c->world==(uintptr_t)w&&c->epoch==epoch&&c->db==(uintptr_t)db&&c->source==(uintptr_t)rows&&c->count==n)return c->view;
    }
    if(!ulock(&m104_catalog_lock))return db;
    MCatalog *c=0;
    for(unsigned i=0;i<M104_CATALOGS;i++){
        MCatalog *v=&m104_catalogs[i];if(v->ready==2&&v->world==(uintptr_t)w&&v->epoch==epoch&&v->db==(uintptr_t)db&&v->source==(uintptr_t)rows&&v->count==n){uunlock(&m104_catalog_lock);return v->view;}
        if(!v->ready&&!c)c=v;
    }
    if(!c){uunlock(&m104_catalog_lock);return db;}
    unsigned count=0;for(unsigned i=0;i<n;i++){
        if(!rows[i]){uunlock(&m104_catalog_lock);return db;}
        if(UU(rows[i],0x1a68)==1)c->rows[count++]=rows[i];
    }
    c->world=(uintptr_t)w;c->epoch=epoch;c->db=(uintptr_t)db;c->source=(uintptr_t)rows;c->count=n;
    *(UByte ***)(c->view+0x58)=c->rows;*(uint32_t *)(c->view+0x64)=count;
    __atomic_store_n(&c->ready,2,__ATOMIC_RELEASE);uunlock(&m104_catalog_lock);return c->view;
}

/* Federation political planning and prepared member summaries, exact4.6.0.
 * Calendar changes are deliberately aggressive. Numeric summaries retain the
 * native formula. No borrowed game pointer is returned to a caller. */
#define F105_MEMBERS 128u
#define F105_ETHICS 16u
#define F105_SLOTS 64u
#define F105_PLANS 16384u
#define F105_WEIGHTS 4096u
typedef UByte FByte;
typedef void (*FPlan)(uint32_t *,uint32_t *,int32_t,FByte *,uint32_t,FByte *);
typedef void (*FBatch)(FByte *,FByte *,uint32_t,FByte *);
typedef uint64_t (*FWeight)(FByte *,FByte *);
typedef int64_t *(*FEthics)(FByte *,int64_t *,FByte *);
typedef struct {uint32_t version,size;FByte *base;FPlan plan;FBatch batch;FWeight weight;FEthics ethics;} FBindings;
static FBindings f105;
static unsigned f105_configured;
static uint32_t f105_batch_lock;
static uint64_t f105_serial,f105_phase;
typedef struct {uint32_t busy,valid;uint64_t epoch,world,registry,a,b;uint32_t aid,bid,kind,day;} FCalendar;
static FCalendar f105_calendar[F105_PLANS];
typedef struct {uintptr_t object,axis;uint32_t id,axis_id,side,pad;} FEthic;
typedef struct {uintptr_t object,ethics;uint32_t id,count,human,pad;FEthic row[F105_ETHICS];} FMember;
typedef struct {
 uint64_t epoch,world,registry,federations,phase;uintptr_t object,progress,source,edb,adb;
 uint32_t id,count,ecount,acount,valid,all_ai,day,pad;int64_t diverse,opposing;int32_t allowed;uint32_t pad2;
 int64_t ethics_value;FMember member[F105_MEMBERS];
} FPacket;
typedef struct {uint32_t busy,front,readers[2];FPacket packet[2];} FSlot;
static FSlot f105_packets[F105_SLOTS];
typedef struct {uint32_t busy,valid;uint64_t phase,epoch,world,law,country,from,value;uint32_t id,other;} FValue;
static FValue f105_weights[F105_WEIGHTS];

static FByte *fworld(void){
 if(!f105_configured||f105.base[0x339b42b])return 0;
 FByte *w=UP(f105.base,0x3359b98);return w&&w[0xa0]==1?w:0;
}
static uint64_t fphase(void){
 /* Native cabba0 brackets a read-only parallel decision batch and joins every
  * task before return. Only that bracket permits a constant-time snapshot hit. */
 if(!f105.base[0x2a42688])return 0;
 return __atomic_load_n(&f105_phase,__ATOMIC_ACQUIRE);
}
static unsigned fkind(int32_t k){
 switch(k){
 case 0x2ebd:case 0x2ebe:case 0x2ebf:case 0x2ec0:
 case 0x3719:case 0x371a:case 0x371b:case 0x371c:
 case 0x37d1:case 0x4135:case 0x4136:case 0x4138:return 1;
 default:return 0;
 }
}
__declspec(dllexport) unsigned federations_configure(const FBindings *b){
 if(f105_configured||!b||b->version!=1||b->size!=sizeof(*b)||!b->base||!b->plan||!b->batch||!b->weight||!b->ethics)return 0;
 f105=*b;f105_configured=1;return 1;
}
__declspec(dllexport) void federations_plan(uint32_t *a,uint32_t *b,int32_t kind,FByte *output,uint32_t value,FByte *lock){
 FByte *w=fworld(),*reg=w?UP(f105.base,0x335a1e8):0,*ca=0,*cb=0;
 if(w&&a&&b&&fkind(kind)&&(ca=uresolve(reg,*a,0x20))&&(cb=uresolve(reg,*b,0x20))){
  unsigned both=policy_country159(ca)&&policy_country159(cb);
  uint32_t key=(uint32_t)kind|(both?0x80000000u:0),period=both?1800u:360u;
  uint32_t day=UU(w,0xc4);uint64_t epoch=__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE);
  uint32_t h=(*a*2654435761u+*b*2246822519u+(uint32_t)kind*3266489917u)&(F105_PLANS-1);
  for(unsigned n=0;n<16;n++){
   FCalendar *e=&f105_calendar[(h+n)&(F105_PLANS-1)];if(!ulock(&e->busy))continue;
   int same=e->valid&&e->world==(uintptr_t)w&&e->registry==(uintptr_t)reg&&e->epoch==epoch&&e->a==(uintptr_t)ca&&e->b==(uintptr_t)cb&&e->aid==*a&&e->bid==*b&&(e->kind&0x7fffffffu)==(uint32_t)kind;
   int skip=same&&e->kind==key&&day>=e->day&&day-e->day<period;
   if(skip){uunlock(&e->busy);return;}
   if(same||!e->valid||e->world!=(uintptr_t)w||e->epoch!=epoch||day<e->day||day-e->day>=((e->kind&0x80000000u)?1800u:360u)){
    e->valid=1;e->world=(uintptr_t)w;e->registry=(uintptr_t)reg;e->epoch=epoch;e->a=(uintptr_t)ca;e->b=(uintptr_t)cb;e->aid=*a;e->bid=*b;e->kind=key;e->day=day;uunlock(&e->busy);break;
   }
   uunlock(&e->busy);
  }
 }
 f105.plan(a,b,kind,output,value,lock);
}
__declspec(dllexport) void federations_batch(FByte *a,FByte *b,uint32_t c,FByte *d){
 int owned=ulock(&f105_batch_lock);
 if(!owned){ /* Unexpected nesting disables reuse for the rest of this batch. */
  __atomic_store_n(&f105_phase,0,__ATOMIC_RELEASE);f105.batch(a,b,c,d);return;
 }
 uint64_t phase=__atomic_add_fetch(&f105_serial,1,__ATOMIC_ACQ_REL);
 if(!phase)phase=__atomic_add_fetch(&f105_serial,1,__ATOMIC_ACQ_REL);
 __atomic_store_n(&f105_phase,phase,__ATOMIC_RELEASE);
 f105.batch(a,b,c,d);
 __atomic_store_n(&f105_phase,0,__ATOMIC_RELEASE);uunlock(&f105_batch_lock);
}
static int fheader(FPacket *p,FByte *fed,FByte *w){
 FByte *reg=UP(f105.base,0x335a1e8),*fr=UP(f105.base,0x335a218);
 return p->valid&&p->world==(uintptr_t)w&&p->epoch==__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE)&&
  p->registry==(uintptr_t)reg&&p->federations==(uintptr_t)fr&&p->object==(uintptr_t)fed&&
  p->id==UU(fed,8)&&uresolve(fr,p->id,8)==fed&&p->progress==UQ(fed,0x80)&&
  p->source==UQ(fed,0x98)&&p->count==UU(fed,0xa4)&&p->day<=UU(w,0xc4)&&
  p->edb==UQ(f105.base,0x3357ac8)&&p->adb==UQ(f105.base,0x3357ae0)&&
  p->diverse==(int64_t)UQ(f105.base,0x3397648)&&p->opposing==(int64_t)UQ(f105.base,0x3397658)&&p->allowed==(int32_t)UU(f105.base,0x335ab90);
}
static int fmembers_equal(FPacket *p){
 FByte *reg=(FByte *)(uintptr_t)p->registry,*ids=(FByte *)p->source;
 if(p->ecount!=UU((FByte *)p->edb,0x64)||p->acount!=UU((FByte *)p->adb,0x64))return 0;
 for(unsigned i=0;i<p->count;i++){
  FMember *m=&p->member[i];uint32_t id=UU(ids,i*4);FByte *c=uresolve(reg,id,0x20);
  if(!c||id!=m->id||(uintptr_t)c!=m->object||UU(c,0x1a3c)!=m->count||UQ(c,0x1a30)!=m->ethics||UU(c,0x361c)!=m->human)return 0;
  for(unsigned j=0;j<m->count;j++){
   FByte *e=UP((FByte *)m->ethics,j*8);FEthic *r=&m->row[j];
   if(!e||(uintptr_t)e!=r->object||UU(e,8)!=r->id||UQ(e,0x528)!=r->axis||e[0x160]!=r->side||UU((FByte *)r->axis,8)!=r->axis_id)return 0;
  }
 }
 return 1;
}
static FPacket *fpin(FSlot *s,FByte *fed,FByte *w,unsigned *which){
 unsigned f=__atomic_load_n(&s->front,__ATOMIC_SEQ_CST)&1;
 __atomic_fetch_add(&s->readers[f],1,__ATOMIC_SEQ_CST);FPacket *p=&s->packet[f];uint64_t phase=fphase();
 if(f==(__atomic_load_n(&s->front,__ATOMIC_SEQ_CST)&1)&&fheader(p,fed,w)&&
    (phase?p->phase==phase:fmembers_equal(p))){*which=f;return p;}
 __atomic_fetch_sub(&s->readers[f],1,__ATOMIC_SEQ_CST);return 0;
}
static void funpin(FSlot *s,unsigned f){__atomic_fetch_sub(&s->readers[f],1,__ATOMIC_SEQ_CST);}
static int fbuild(FPacket *p,FByte *fed,FByte *w){
 p->valid=0;FByte *reg=UP(f105.base,0x335a1e8),*fr=UP(f105.base,0x335a218),*progress=UP(fed,0x80);
 uint32_t id=UU(fed,8),count=UU(fed,0xa4);
 FByte *edb=UP(f105.base,0x3357ac8),*adb=UP(f105.base,0x3357ae0),*ids=UP(fed,0x98);
 if(uresolve(fr,id,8)!=fed||!progress||UP(progress,0x198)!=fed||count>F105_MEMBERS||(count&&!ids)||!edb||!adb)return 0;
 unsigned en=UU(edb,0x64),an=UU(adb,0x64);if(en>4096||an>4096)return 0;
 p->world=(uintptr_t)w;p->epoch=__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE);p->registry=(uintptr_t)reg;p->federations=(uintptr_t)fr;
 p->phase=fphase();p->object=(uintptr_t)fed;p->progress=(uintptr_t)progress;p->source=(uintptr_t)ids;p->id=id;p->count=count;p->edb=(uintptr_t)edb;p->adb=(uintptr_t)adb;p->ecount=en;p->acount=an;p->all_ai=1;p->day=UU(w,0xc4);
 p->diverse=(int64_t)UQ(f105.base,0x3397648);p->opposing=(int64_t)UQ(f105.base,0x3397658);p->allowed=(int32_t)UU(f105.base,0x335ab90);
 for(unsigned i=0;i<count;i++){
  FMember *m=&p->member[i];m->id=UU(ids,i*4);FByte *c=uresolve(reg,m->id,0x20);if(!c)return 0;
  m->object=(uintptr_t)c;m->count=UU(c,0x1a3c);m->ethics=UQ(c,0x1a30);m->human=UU(c,0x361c);
  if(m->human)p->all_ai=0;if(m->count>F105_ETHICS||(m->count&&!m->ethics))return 0;
  for(unsigned j=0;j<m->count;j++){
   FByte *e=UP((FByte *)m->ethics,j*8),*axis=e?UP(e,0x528):0;if(!e||!axis)return 0;
   FEthic r={(uintptr_t)e,(uintptr_t)axis,UU(e,8),UU(axis,8),e[0x160],0};
   if(r.id>=en||r.axis_id>=an||r.axis_id>=en)return 0;m->row[j]=r;
  }
 }
 f105.ethics(progress,&p->ethics_value,0);
 if(p->epoch!=__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE)||!fmembers_equal(p))return 0;
 p->valid=1;return 1;
}
static FPacket *fprepare(FByte *fed,FByte *w,FSlot **slot,unsigned *which){
 if(!fed||uresolve(UP(f105.base,0x335a218),UU(fed,8),8)!=fed)return 0;
 FSlot *s=&f105_packets[(UU(fed,8)*2654435761u)&(F105_SLOTS-1)];*slot=s;
 FPacket *p=fpin(s,fed,w,which);if(p)return p;if(!ulock(&s->busy))return 0;
 unsigned back=(__atomic_load_n(&s->front,__ATOMIC_SEQ_CST)^1)&1;
 if(__atomic_load_n(&s->readers[back],__ATOMIC_SEQ_CST)||!fbuild(&s->packet[back],fed,w)){uunlock(&s->busy);return 0;}
 __atomic_store_n(&s->front,back,__ATOMIC_SEQ_CST);p=fpin(s,fed,w,which);uunlock(&s->busy);return p;
}
__declspec(dllexport) int64_t *federations_ethics(FByte *progress,int64_t *out,FByte *tooltip){
 /* Cross-batch retained-summary validation did not show a robust benefit.
  * Restrict reuse to the proven native read-only bracket. */
 if(tooltip||!fphase())return f105.ethics(progress,out,tooltip);
 FByte *w=fworld();FSlot *s;unsigned f;FPacket *p;
 FByte *fed=progress?UP(progress,0x198):0;
 if(!tooltip&&w&&progress&&out&&(p=fprepare(fed,w,&s,&f))){
  if(p->progress==(uintptr_t)progress){*out=p->ethics_value;funpin(s,f);return out;}funpin(s,f);
 }
 return f105.ethics(progress,out,tooltip);
}
/* The only memoized scripted weights are plain country/from-country contexts
 * within the current native read-only AI batch. UI/commands, rich contexts,
 * profiler mode and unknown objects always execute the original. */
static FByte *fscope(FByte *s){
 if(!s||UP(s,0)!=f105.base+0x255ddb8||UQ(s,8)!=4||UQ(s,0x14)||UQ(s,0x1c)||UU(s,0x24)!=UINT32_MAX||
  UP(s,0x30)!=s||UP(s,0x40)!=s||UP(s,0x48)||UP(s,0x50)||UP(s,0x58)||UP(s,0x60))return 0;
 return uresolve(UP(f105.base,0x335a1e8),UU(s,0x10),0x20);
}
__declspec(dllexport) uint64_t federations_weight(FByte *law,FByte *scope){
 FByte *w=fworld();uint64_t phase=w?fphase():0;FByte *c=phase?fscope(scope):0,*from=c?fscope(UP(scope,0x38)):0;
 FSlot *slot;unsigned which;FPacket *p;
 if(!c||!from||!law||!UP(law,0)||UP(UP(law,0),8)!=f105.base+0x1cbad0||law[0x71])return f105.weight(law,scope);
 FByte *fed=uresolve(UP(f105.base,0x335a218),UU(c,0x20b8),8);
 if(!(p=fprepare(fed,w,&slot,&which)))return f105.weight(law,scope);
 uint32_t id=UU(c,0x20),other=UU(from,0x20);uint64_t epoch=p->epoch;funpin(slot,which);
 if(phase!=fphase())return f105.weight(law,scope);
 uint32_t h=(id*2654435761u+other*2246822519u+(uint32_t)((uintptr_t)law>>4))&(F105_WEIGHTS-1),hint=UINT32_MAX;
 for(unsigned n=0;n<8;n++){
  FValue *e=&f105_weights[(h+n)&(F105_WEIGHTS-1)];if(!ulock(&e->busy))continue;
  int fresh=e->valid&&e->phase==phase&&e->epoch==epoch&&e->world==(uintptr_t)w;
  if(fresh&&e->law==(uintptr_t)law&&e->country==(uintptr_t)c&&e->from==(uintptr_t)from&&e->id==id&&e->other==other){uint64_t v=e->value;uunlock(&e->busy);return v;}
  if(!fresh&&hint==UINT32_MAX)hint=(h+n)&(F105_WEIGHTS-1);uunlock(&e->busy);
 }
 uint64_t result=f105.weight(law,scope);
 if(hint!=UINT32_MAX&&phase==fphase()&&epoch==__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE)){
  FValue *e=&f105_weights[hint];if(ulock(&e->busy)){
   e->valid=1;e->phase=phase;e->epoch=epoch;e->world=(uintptr_t)w;e->law=(uintptr_t)law;e->country=(uintptr_t)c;e->from=(uintptr_t)from;e->id=id;e->other=other;e->value=result;uunlock(&e->busy);
  }
 }
 return result;
}

/* Nomads 4.6: bounded calendars, live numeric snapshots and mission queues.
 * No game allocation, extra thread, diagnostic counter or retained game view. */
#define N106_SLOTS 64u
#define N106_REMOVE 1024u
typedef PByte NByte;
typedef void (*NBonus)(NByte *,NByte *);
typedef struct {uint32_t version,size;NByte *base;UOne mission,abandon;NBonus bonus;UOne cleanup;} NBindings;
static NBindings n106;static unsigned n106_configured;
static PAi n106_pickup[1024],n106_abandon[1024];
#define NCALL(r,t) ((t)(n106.base+(r)))
static NByte *nworld(void){return n106_configured?pworld():0;}
__declspec(dllexport) unsigned nomads_configure(const NBindings *b){
 if(n106_configured||!b||b->version!=1||b->size!=sizeof(*b)||!b->base||!b->mission||!b->abandon||!b->bonus||!b->cleanup)return 0;
 n106=*b;n106_configured=1;return 1;
}
/* 2 means retain the native random branch. An admitted scheduled pass bypasses
 * its former 3.3%-per-day lottery, rather than waiting ~30 years per attempt. */
__declspec(dllexport) unsigned nomads_contract_due(NByte *ai){
 NByte *w=nworld(),*c=w&&ai?p103.country(ai):0;
 if(!c||UP(c,0x18)!=n106.base+0x258c168||uresolve(UP(n106.base,0x335a1e8),UU(c,0x20),0x20)!=c)return 2;
 uint32_t id=UU(c,0x20),day=UU(w,0xc4);uintptr_t epoch=__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE);PAi *e=&n106_pickup[id&1023];
 if(!ulock(&e->busy))return 2;
 unsigned period=(1u&&policy_country159(c))?1800u:360u;
 int same=e->valid&&e->period==period&&e->world==(uintptr_t)w&&e->epoch==epoch&&e->ai==(uintptr_t)ai&&e->country==(uintptr_t)c&&e->id==id;
 int skip=same&&day>=e->day&&day-e->day<period;
 if(!skip){e->valid=1;e->period=period;e->world=(uintptr_t)w;e->epoch=epoch;e->ai=(uintptr_t)ai;e->country=(uintptr_t)c;e->id=id;e->day=day;}
 uunlock(&e->busy);return !skip;
}
__declspec(dllexport) void nomads_abandon(NByte *ai){pai(ai,n106_abandon,n106.abandon,1);}
__declspec(dllexport) void nomads_mission(NByte *m){
 NByte *w=nworld(),*d=m?UP(m,0x18):0,*e=d?d+0x2c0:0;
 if(!w||!m||UU(m,0x258)!=1||!d||UP(d,0)!=n106.base+0x2571b78||
    !e||UP(e,0)!=n106.base+0x2532c30||UU(e,0x1c)||e[0x90]||UP(e,0xb8)||
    n106.base[0x2a42688]||n106.base[0x339b062]||n106.base[0x339b063]||
    (int32_t)UU(m,0x1b0)==0||(int32_t)UU(m,0x1b0)==1){n106.mission(m);return;}
 int32_t remaining=(int32_t)UU(m,0x1b0);if(remaining>0)*(int32_t *)(m+0x1b0)=remaining-1;
 if(NCALL(0x86ecd0,uint8_t (*)(NByte *))(m))return;
 /* Four scope seeds belong to the original deterministic RNG stream even
  * when no daily child effect exists. Keep their order before modifier flush. */
 const unsigned lines[4]={0x141,0x142,0x144,0x147};
 for(unsigned i=0;i<4;i++)NCALL(0x1c3e010,uint32_t (*)(const char *,unsigned))("MyLitleOPT mission daily",lines[i]);
 uint32_t old=UU(n106.base,0x2a4268c);*(uint32_t *)(n106.base+0x2a4268c)=0x40000;
 NCALL(0x33d380,void (*)(NByte *))(UP(n106.base,0x3359b78));*(uint32_t *)(n106.base+0x2a4268c)=old;
 if(NCALL(0xb4fae0,uint8_t (*)(NByte *))(m+0x230))NCALL(0x871940,void (*)(NByte *,NByte *,unsigned))(m,UP(m,0x18)+0x440,2);
}
/* Native queue destructors run before inspecting the current membership. Only
 * pure, constant-valid mission objects enter the indexed compaction. */
__declspec(dllexport) void nomads_cleanup(NByte *manager){
 if(!manager||UU(manager,0xe4)<8||UU(manager,0xe4)>N106_REMOVE||UU(manager,0xcc)<64||(uint64_t)UU(manager,0xe4)*UU(manager,0xcc)<2048||!nworld()){n106.cleanup(manager);return;}
 NCALL(0x1c7060,void (*)(NByte *))(manager+0x70);NCALL(0x1c7060,void (*)(NByte *))(manager+0xa0);
 uint32_t count=UU(manager,0xe4),n=UU(manager,0xcc);uint32_t *pending=(uint32_t *)UP(manager,0xd8),*ids=(uint32_t *)UP(manager,0xc0);
 if(!count||count>N106_REMOVE||!pending||(n&&!ids)){n106.cleanup(manager);return;}
 NByte *objects[N106_REMOVE];uint32_t keys[N106_REMOVE*2]={0};uint8_t used[N106_REMOVE*2]={0};
 for(unsigned i=0;i<count;i++){
  NByte *m=uresolve(UP(n106.base,0x335a260),pending[i],8);if(!m)m=UP(n106.base,0x33599e8);
  NByte *method=m&&UP(m,0)?UP(UP(m,0),8):0;
  if(method==n106.base+0x1c9600)objects[i]=m;
  else if(method>=n106.base+0x1000&&method<n106.base+0x2000000&&
    (method[0]==0x30||method[0]==0x31||method[0]==0x32||method[0]==0x33)&&method[1]==0xc0&&method[2]==0xc3)objects[i]=0;
  else{n106.cleanup(manager);return;}
  unsigned h=(pending[i]*2654435761u)&(N106_REMOVE*2-1);while(used[h]&&keys[h]!=pending[i])h=(h+1)&(N106_REMOVE*2-1);used[h]=1;keys[h]=pending[i];
 }
 unsigned out=0;
 for(unsigned i=0;i<n;i++){
  uint32_t id=ids[i];unsigned h=(id*2654435761u)&(N106_REMOVE*2-1);while(used[h]&&keys[h]!=id)h=(h+1)&(N106_REMOVE*2-1);
  if(!used[h])ids[out++]=id;
 }
 *(uint32_t *)(manager+0xcc)=out;for(unsigned i=0;i<count;i++)if(objects[i])objects[i][0x25c]=1;*(uint32_t *)(manager+0xe4)=0;
}
typedef struct {uintptr_t descriptor,vtable,values,ids;uint64_t scale;uint32_t count,rows,keys,first,firstkey,mask;} NSource;
typedef struct {
 uint64_t world,epoch,metadata;uintptr_t list,items;uint32_t count,valid,rawrows,rawkeys;
 NSource raw[P103_SOURCES];PRow row[P103_ROWS];uint32_t ids[P103_ROWS];PPacket prepared;
} NPacket;
typedef struct {uint32_t busy,front,readers[2];NPacket packet[2];} NSlot;
static NSlot n106_bonus[N106_SLOTS];
static int ndesc(NByte *d){return d&&UP(d,0)&&UP(UP(d,0),0x40)==n106.base+0x2d7dd0;}
static int nmatch(const NPacket *p,NByte *list,NByte *w){
 if(!p->valid||p->world!=(uintptr_t)w||p->epoch!=__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE)||p->metadata!=UQ(n106.base,0x2a42d50)||p->list!=(uintptr_t)list||p->items!=UQ(list,8)||p->count!=UU(list,0x14))return 0;
 NByte *items=UP(list,8),*meta=UP(n106.base,0x2a42d50);
 for(unsigned i=0;i<p->count;i++){
  const NSource *s=&p->raw[i];NByte *e=items+i*24,*d=UP(e,16);
  if(s->count!=*(uint16_t *)(e+2))return 0;if(!s->count)continue;
  if(s->descriptor!=(uintptr_t)d||s->scale!=UQ(e,8)||!ndesc(d)||s->vtable!=UQ(d,0)||s->rows!=UU(d,0x44)||s->keys!=UU(d,0x1c)||s->values!=UQ(d,0x38)||s->ids!=UQ(d,0x10))return 0;
  for(unsigned j=0;j<s->keys;j++)if(UU(UP(d,0x10),j*4)!=p->ids[s->firstkey+j])return 0;
  for(unsigned j=0;j<s->rows;j++){PRow a=((PRow *)UP(d,0x38))[j],b=p->row[s->first+j];if(a.value!=b.value||a.id!=b.id)return 0;}
 }
 return 1;
}
static int nbuild(NPacket *p,NByte *list,NByte *w){
 p->valid=0;p->rawrows=0;p->rawkeys=0;p->prepared.sources=0;p->prepared.rows=0;
 unsigned n=UU(list,0x14);NByte *items=UP(list,8),*meta=UP(n106.base,0x2a42d50);
 if(n>P103_SOURCES||(n&&!items)||!meta)return 0;
 p->world=(uintptr_t)w;p->epoch=__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE);p->metadata=(uintptr_t)meta;p->list=(uintptr_t)list;p->items=(uintptr_t)items;p->count=n;p->prepared.key.metadata=(uintptr_t)meta;
 for(unsigned i=0;i<n;i++){
  NByte *e=items+i*24,*d=UP(e,16);NSource *s=&p->raw[i];*s=(NSource){0};s->count=*(uint16_t *)(e+2);if(!s->count)continue;
  if(!ndesc(d))return 0;unsigned rows=UU(d,0x44),keys=UU(d,0x1c);
  if(rows>P103_ROWS-p->rawrows||keys>P103_ROWS-p->rawkeys||(rows&&!UP(d,0x38))||(keys&&!UP(d,0x10)))return 0;
  s->descriptor=(uintptr_t)d;s->vtable=UQ(d,0);s->values=UQ(d,0x38);s->ids=UQ(d,0x10);s->scale=UQ(e,8);s->rows=rows;s->keys=keys;s->first=p->rawrows;s->firstkey=p->rawkeys;
  for(unsigned j=0;j<keys;j++){uint32_t id=UU(UP(d,0x10),4*j);if(id>=65536)return 0;p->ids[p->rawkeys++]=id;}
  int64_t scale=pproduct((int64_t)s->scale,(int64_t)s->count*100000);
  for(unsigned j=0;j<rows;j++){
   PRow r=((PRow *)UP(d,0x38))[j];if(r.id>=65536)return 0;p->row[p->rawrows++]=r;
   int64_t value=pproduct(r.value,scale);unsigned at=0;
   while(at<p->prepared.rows&&p->prepared.row[at].id!=r.id)at++;
   if(at==p->prepared.rows){p->prepared.ids[at]=r.id;p->prepared.row[at]=(PRow){0,r.id,0};p->prepared.rows++;}
   p->prepared.row[at].value=(int64_t)((uint64_t)p->prepared.row[at].value+(uint64_t)value);
  }
 }
 p->prepared.sources=1;p->prepared.source[0]=(PSource){0,p->prepared.rows,0,0,0,0,100000};
 p->valid=1;return nmatch(p,list,w);
}
static NPacket *npin(NSlot *s,NByte *list,NByte *w,unsigned *which){
 unsigned f=__atomic_load_n(&s->front,__ATOMIC_SEQ_CST)&1;__atomic_fetch_add(&s->readers[f],1,__ATOMIC_SEQ_CST);
 if(f==(__atomic_load_n(&s->front,__ATOMIC_SEQ_CST)&1)&&nmatch(&s->packet[f],list,w)){*which=f;return &s->packet[f];}
 __atomic_fetch_sub(&s->readers[f],1,__ATOMIC_SEQ_CST);return 0;
}
__declspec(dllexport) void nomads_bonus(NByte *list,NByte *node){
 NByte *w=nworld();if(!w||!list||!node||UU(node,0xf8)||!UP(n106.base,0x3359b78)||UP(n106.base,0x3359b78)[0x988]||UU(list,0x14)<2||UU(list,0x14)>P103_SOURCES){n106.bonus(list,node);return;}
 NSlot *s=&n106_bonus[((uintptr_t)list>>4)&(N106_SLOTS-1)];unsigned f=0;NPacket *p=npin(s,list,w,&f);
 if(!p&&ulock(&s->busy)){
  unsigned back=(__atomic_load_n(&s->front,__ATOMIC_SEQ_CST)^1)&1;
  if(!__atomic_load_n(&s->readers[back],__ATOMIC_SEQ_CST)&&nbuild(&s->packet[back],list,w)){
   __atomic_store_n(&s->front,back,__ATOMIC_SEQ_CST);p=npin(s,list,w,&f);
  }uunlock(&s->busy);
 }
 if(!p){n106.bonus(list,node);return;}
 papply(node,&p->prepared,0,0);__atomic_fetch_sub(&s->readers[f],1,__ATOMIC_SEQ_CST);
}

/* Ship auto-design: pending annual AI work and per-build input results.
 * No game project, slot or temporary context is retained between invocations. */
#define D107_THREADS 64u
#define D107_ROWS 4096u
#define D107_CALENDARS 2048u
typedef PByte DByte;
typedef void (*DBuild)(DByte *,unsigned,uint8_t,unsigned);
typedef void (*DDaily)(DByte *,unsigned,uint8_t);
typedef uint8_t (*DEligible)(DByte *,DByte *,unsigned);
typedef struct {uint32_t version,size;DByte *base;DBuild build;DEligible eligible;CbThread thread;} DBindings;
static DBindings d107;static unsigned d107_configured;
#define DCALL(r,t) ((t)(d107.base+(r)))
typedef struct {uintptr_t component;uint32_t generation;uint8_t value;uint8_t pad[3];} DRow;
typedef struct {DByte *country,*world,*database;uint64_t epoch;uint32_t kind,day,count,valid,generation;DRow row[D107_ROWS];} DPacket;
typedef struct {
 uint32_t owner,front,active,depth,automatic,pending,request;
 DPacket packet[2];
} DThread;
typedef struct {uint32_t busy,valid,id,kind,day;uintptr_t world,epoch,country,list;} DCalendar;
typedef struct {uint32_t busy,valid,id,day,pending;uintptr_t world,epoch,country;} DPending;
static DThread d107_threads[D107_THREADS];
static DCalendar d107_calendar[D107_CALENDARS];
static DPending d107_pending[1024];
static uint32_t d107_active;
static DByte *dworld(void){return d107_configured?pworld():0;}
static int dcountry(DByte *c){return c&&UP(c,0x18)==d107.base+0x258c168&&uresolve(UP(d107.base,0x335a1e8),UU(c,0x20),0x20)==c;}
static DThread *dthread(uint32_t tid,int claim,int *owned){
 *owned=0;unsigned start=(tid*2654435761u)&(D107_THREADS-1);
 for(unsigned i=0;i<8;i++){DThread *t=&d107_threads[(start+i)&(D107_THREADS-1)];if(__atomic_load_n(&t->owner,__ATOMIC_ACQUIRE)==tid)return t;}
 if(!claim)return 0;
 for(unsigned i=0;i<8;i++){
  DThread *t=&d107_threads[(start+i)&(D107_THREADS-1)];uint32_t who=__atomic_load_n(&t->owner,__ATOMIC_ACQUIRE);
  if(!who&&claim){uint32_t zero=0;if(__atomic_compare_exchange_n(&t->owner,&zero,tid,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED)){*owned=1;return t;}}
 }return 0;
}
static void drelease(DThread *t,int owned){if(owned){t->active=0;t->automatic=0;t->depth=0;__atomic_store_n(&t->owner,0,__ATOMIC_RELEASE);}}
__declspec(dllexport) unsigned design_configure(const DBindings *b){
 if(d107_configured||!b||b->version!=1||b->size!=sizeof(*b)||!b->base||!b->build||!b->eligible||!b->thread)return 0;
 d107=*b;d107_configured=1;return 1;
}
/* Only technology AND/OR/level tests are prepared ahead of their uses. A
 * mod's arbitrary valid_for_country condition always follows the engine. */
static int dprereq(DByte *p,unsigned depth,unsigned *budget){
 if(!p||!depth||!*budget)return 0;--*budget;
 DByte *vt=UP(p,0);
 if(vt==d107.base+0x25acca8)return UP(p,0x18)!=0;
 if(vt!=d107.base+0x2560cb8&&vt!=d107.base+0x25acc68)return 0;
 unsigned n=UU(p,0x1c);DByte *items=UP(p,0x10);if(n>*budget||(n&&!items))return 0;
 for(unsigned i=0;i<n;i++)if(!dprereq(UP(items,i*8),depth-1,budget))return 0;
 return 1;
}
static int dpure(DByte *component){
 if(!component||UU(component,0x984))return 0;
 unsigned budget=64;return dprereq(component+0x2d0,8,&budget);
}
static unsigned dhash(uintptr_t p){p^=p>>17;p*=UINT64_C(0x9e3779b97f4a7c15);return (unsigned)(p>>16)&(D107_ROWS-1);}
static DRow *drow(DPacket *p,DByte *component,int insert){
 unsigned start=dhash((uintptr_t)component);
 for(unsigned i=0;i<32;i++){
  DRow *r=&p->row[(start+i)&(D107_ROWS-1)];
  if(r->generation!=p->generation)return insert?r:0;
  if(r->component==(uintptr_t)component)return r;
 }return 0;
}
static int dprepare(DPacket *p,DByte *c,unsigned kind,DByte *w){
 p->valid=0;p->count=0;DByte *db=UP(d107.base,0x3357490);if(!db)return 0;
 if(!++p->generation){for(unsigned i=0;i<D107_ROWS;i++)p->row[i].generation=0;p->generation=1;}
 p->country=c;p->kind=kind;p->world=w;p->day=UU(w,0xc4);p->epoch=__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE);p->database=db;
 p->valid=p->epoch==__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE)&&w==dworld()&&p->day==UU(w,0xc4);return p->valid;
}
__declspec(dllexport) uint8_t design_eligible(DByte *component,DByte *country,unsigned kind){
 if(__atomic_load_n(&d107_active,__ATOMIC_ACQUIRE)){
  int owned;DThread *t=dthread(d107.thread(),0,&owned);
  if(t&&t->active){DPacket *p=&t->packet[__atomic_load_n(&t->front,__ATOMIC_ACQUIRE)&1];
   if(p->valid&&p->country==country&&p->kind==kind&&p->epoch==__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE)){
    DRow *r=drow(p,component,1);if(r&&r->generation==p->generation)return r->value;
    if(r&&dpure(component)){
     /* This buffer is owned by this thread. A complete scalar result is
      * published only after the original query returns; nested builders use
      * the other buffer. No result survives the enclosing build invocation. */
     uint8_t value=d107.eligible(component,country,kind);
     if(p->epoch==__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE)){r->value=value;r->component=(uintptr_t)component;r->generation=p->generation;p->count++;}
     return value;
    }
   }
  }
 }return d107.eligible(component,country,kind);
}
static DCalendar *dcalendar(DByte *c,DByte *list,unsigned kind,DByte *w){
 uint32_t id=UU(c,0x20);uintptr_t epoch=__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE);
 unsigned start=(dhash((uintptr_t)list)^id^(kind*977u))&(D107_CALENDARS-1);
 for(unsigned i=0;i<16;i++){
  DCalendar *e=&d107_calendar[(start+i)&(D107_CALENDARS-1)];if(!ulock(&e->busy))continue;
  if(!e->valid||e->world!=(uintptr_t)w||e->epoch!=epoch||(e->list==(uintptr_t)list&&e->kind==kind)){
   if(e->world!=(uintptr_t)w||e->epoch!=epoch||e->country!=(uintptr_t)c||e->id!=id||e->kind!=kind||e->list!=(uintptr_t)list)e->valid=0;
   e->world=(uintptr_t)w;e->epoch=epoch;e->country=(uintptr_t)c;e->list=(uintptr_t)list;e->kind=kind;e->id=id;return e;
  }uunlock(&e->busy);
 }return 0;
}
__declspec(dllexport) void design_build(DByte *country,unsigned mode,uint8_t force,unsigned kind){
 DByte *w=dworld();if(OFF61||!w||!dcountry(country)||kind>2){d107.build(country,mode,force,kind);return;}
 int owned=0;DThread *t=dthread(d107.thread(),1,&owned);
 if(!t){d107.build(country,mode,force,kind);return;}
 if(t->depth>=2){unsigned saved=t->active;t->active=0;d107.build(country,mode,force,kind);t->active=saved;drelease(t,owned);return;}
 DCalendar *e=0;unsigned day=UU(w,0xc4);
 if(!t->depth&&t->automatic&&!DCALL(0x7dfde0,uint8_t (*)(DByte *,unsigned))(country,kind)){
  DByte *list=DCALL(0x7dfce0,DByte *(*)(DByte *,unsigned))(country,kind);
  if(list)e=dcalendar(country,list,kind|(!UU(country,0x361c)?0x80000000u:0),w);
  if(e&&e->valid&&day>=e->day&&day-e->day<period159(UU(country,0x361c))&&UU(list,0x1c)){
   if(e->day<t->request)t->pending=1;
   uunlock(&e->busy);drelease(t,owned);return;
  }
 }
 unsigned saved_front=t->front,saved_active=t->active;t->depth++;t->active=0;unsigned back=(t->front^1)&1;
 if(DCALL(0x7dfce0,DByte *(*)(DByte *,unsigned))(country,kind)&&dprepare(&t->packet[back],country,kind,w)){
  __atomic_store_n(&t->front,back,__ATOMIC_RELEASE);t->active=1;__atomic_fetch_add(&d107_active,1,__ATOMIC_RELEASE);
 }
 d107.build(country,mode,force,kind);
 if(t->active){t->active=0;__atomic_fetch_sub(&d107_active,1,__ATOMIC_RELEASE);}t->depth--;
 if(t->depth){__atomic_store_n(&t->front,saved_front,__ATOMIC_RELEASE);t->active=saved_active;}
 if(e){e->day=day;e->valid=1;uunlock(&e->busy);}drelease(t,owned);
}
/* Replaces the daily CALL plus its dirty-bit clear. A deferred request keeps
 * the engine's bit set until every requested context has actually been served. */
__declspec(dllexport) void design_daily(DByte *country,unsigned mode,uint8_t force){
 if(!country||country==UP(d107.base,0x3358118))return;
 uint32_t cid=UU(country,0x20);DByte *world=UP(d107.base,0x3359b98);
 if(cid==UINT32_MAX)return;
 DByte *w=dworld();int owned=0;DThread *t=0;DPending *p=0;unsigned day=w?UU(w,0xc4):0;
 if(w&&dcountry(country)&&mode==1&&!force){
  t=dthread(d107.thread(),1,&owned);
  if(t&&!t->automatic&&!t->depth){
   uint32_t id=UU(country,0x20);p=&d107_pending[id&1023];
   if(ulock(&p->busy)){
    uintptr_t epoch=__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE);
    if(!p->valid||p->id!=id||p->world!=(uintptr_t)w||p->epoch!=epoch||p->country!=(uintptr_t)country||day<p->day){p->pending=0;p->day=day;}
    if(!p->pending)p->day=day;
    p->valid=1;p->id=id;p->world=(uintptr_t)w;p->epoch=epoch;p->country=(uintptr_t)country;
    t->automatic=1;t->pending=0;t->request=p->day;
   }else p=0;
  }
 }
 DCALL(0x7b73b0,DDaily)(country,mode,force);
 /* The daily call can destroy the country or reuse this slot. */
 int current=world&&UP(d107.base,0x3359b98)==world&&uresolve(UP(d107.base,0x335a1e8),cid,0x20)==country;
 if(p){p->pending=t->pending;t->automatic=0;if(!current)p->valid=0;}
 if(current&&(!p||!p->pending))*(uint32_t *)(country+0x2f30)&=~0x1000u;
 if(p)uunlock(&p->busy);
 if(t)drelease(t,owned);
}

/* Exact IsMegastructureType virtual evaluator. Other condition types retain
 * their original dispatch. No state, object cache, allocation or scheduling. */
typedef unsigned char M110Byte;
typedef M110Byte (*M110Eval)(M110Byte *,M110Byte *);
typedef struct {uint32_t version,size;M110Byte *base;M110Eval original;} M110Bindings;
static M110Bindings m110;
#define M110P(p,o) (*(M110Byte *const *)((const M110Byte *)(p)+(o)))
#define M110Q(p,o) (*(const uint64_t *)((const M110Byte *)(p)+(o)))
__declspec(dllexport) unsigned mega110_configure(const M110Bindings *b){
    if(m110.base||!b||b->version!=1||b->size!=sizeof(*b)||!b->base||!b->original)return 0;
    m110=*b;return 1;
}
__declspec(dllexport) M110Byte mega110_type(M110Byte *leaf,M110Byte *ctx){
    if(!m110.base[0x339b42b]&&!leaf[8]&&!M110P(leaf,0x30)&&ctx&&
       M110Q(ctx,8)==1&&M110P(ctx,0)&&M110P(M110P(ctx,0),0x38)==m110.base+0x428f70){
        M110Byte *mega=((M110Byte *(*)(M110Byte *))(m110.base+0x427f90))(ctx);
        /* The native context validator calls this exact constant-true method
         * after resolving the same object. Unknown/invalid objects stay native. */
        if(mega&&M110P(mega,0)&&M110P(M110P(mega,0),8)==m110.base+0x1c9600)
            return M110P(mega,0x178)==M110P(leaf,0x78);
    }
    return m110.original(leaf,ctx);
}

/* Annual aggregate ship upkeep. Intentional 360-day gameplay snapshot.
 * The existing country subsystem supplies op_epoch and its world reset hooks.
 * No ship/engine-owned allocation is retained. No counters, threads or timers. */
#include <stdint.h>
#include <stddef.h>
#define L119_API __declspec(dllexport)
#define L119_MAX_COUNTRIES 16384u
#define L119_MAX_AXIS 4096u
#define L119_BUDGET (UINT64_C(64)*1024*1024)
typedef unsigned char L119Byte;
typedef struct {void *vtable;void *data;int32_t capacity,count;} L119Vec;
typedef struct {L119Vec general,categories;} L119Accum;
typedef struct {uint32_t country;uint16_t category,resource;uint64_t amount;} L119Cell;
typedef void (*L119Phase)(void **);
typedef void *(*L119Alloc)(void *,uint32_t,uintptr_t);
typedef int (*L119Free)(void *,uint32_t,void *);
typedef struct {
    L119Byte **world;uint32_t **ids,*id_count;
    L119Byte **resources,**categories;
    L119Phase original;void *heap;L119Alloc alloc;L119Free free;
    const L119Byte *profiling;
} L119Bindings;
typedef struct {
    uintptr_t world,resources,categories;uint64_t epoch;
    uint32_t day,resources_count,categories_count;
} L119Key;
typedef struct {L119Cell *cells;uint32_t count,valid;L119Key key;} L119Bank;
typedef struct {L119Vec header;void *memory;uint32_t *ids;} L119Capture;
static L119Bindings l119_api;
static L119Bank l119_bank;
static uint32_t l119_busy;
_Static_assert(sizeof(L119Vec)==24 && sizeof(L119Accum)==48 && sizeof(L119Cell)==16,"Native snapshot layout");
L119_API unsigned levy119_configure(void *const *args,unsigned count){
    if(l119_api.original||!args||count!=10)return 0;
    for(unsigned i=0;i<10;i++)if(!args[i])return 0;
    l119_api.world=args[0];l119_api.ids=args[1];l119_api.id_count=args[2];
    l119_api.resources=args[3];l119_api.categories=args[4];
    l119_api.original=(L119Phase)args[5];l119_api.heap=args[6];
    l119_api.alloc=(L119Alloc)args[7];l119_api.free=(L119Free)args[8];l119_api.profiling=args[9];
    return 1;
}
static uint32_t l119_u32(const void *p){return *(const uint32_t *)p;}
static int l119_vector(const L119Vec *v,uint32_t maximum){
    return v && (uint32_t)v->count<=maximum && v->capacity>=v->count &&
        (!v->count || (v->data && !((uintptr_t)v->data&7u)));
}
static int l119_key(L119Key *key){
    L119Byte *world=*l119_api.world,*r=*l119_api.resources,*c=*l119_api.categories;
    if(!world||world[0xa0]!=1||!r||!c||*l119_api.profiling)return 0;
    uint32_t hours=l119_u32(world+0xc0);
    if(hours<43800000u+2199u*360u*24u||hours>=43800000u+4001u*360u*24u)return 0;
    uint32_t nr=l119_u32(r+0x64),nc=l119_u32(c+0x64);
    if(nr>L119_MAX_AXIS||nc>L119_MAX_AXIS)return 0;
    key->world=(uintptr_t)world;key->resources=(uintptr_t)r;key->categories=(uintptr_t)c;
    key->resources_count=nr;key->categories_count=nc;key->day=(hours-43800000u)/24u;
    key->epoch=__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE);
    return 1;
}
static int l119_same_world(const L119Key *a,const L119Key *b){
    return a->world==b->world&&a->resources==b->resources&&a->categories==b->categories&&
        a->resources_count==b->resources_count&&a->categories_count==b->categories_count&&a->epoch==b->epoch;
}
static int l119_fresh(const L119Key *key){
    return l119_bank.valid&&l119_same_world(key,&l119_bank.key)&&key->day>=l119_bank.key.day&&key->day-l119_bank.key.day<360u;
}
static int l119_size(const L119Vec *header,uint64_t *size){
    if(!l119_vector(header,L119_MAX_COUNTRIES))return 0;
    uint64_t bytes=(uint64_t)(uint32_t)header->count*48u;
    bytes+=((uint64_t)(uint32_t)header->count*4u+7u)&~UINT64_C(7);
    L119Accum *a=header->data;
    for(int32_t i=0;i<header->count;i++){
        if(!l119_vector(&a[i].general,L119_MAX_AXIS)||!l119_vector(&a[i].categories,L119_MAX_AXIS))return 0;
        bytes+=(uint64_t)(uint32_t)a[i].general.count*8u+(uint64_t)(uint32_t)a[i].categories.count*24u;
        L119Vec *cats=a[i].categories.data;
        for(int32_t j=0;j<a[i].categories.count;j++){
            if(!l119_vector(&cats[j],L119_MAX_AXIS))return 0;
            bytes+=(uint64_t)(uint32_t)cats[j].count*8u;
        }
        if(bytes>L119_BUDGET)return 0;
    }
    *size=bytes?bytes:8u;return 1;
}
static L119Byte *l119_clone_row(L119Vec *out,const L119Vec *in,L119Byte *cursor){
    *out=*in;out->data=cursor;out->capacity=in->count;
    return cursor+(uintptr_t)(uint32_t)in->count*8u;
}
static int l119_capture(const L119Vec *header,L119Capture *capture){
    uint64_t size;
    if(!l119_size(header,&size))return 0;
    void *memory=l119_api.alloc(l119_api.heap,8,(uintptr_t)size); /* HEAP_ZERO_MEMORY */
    if(!memory)return 0;
    capture->memory=memory;capture->header=*header;capture->header.data=memory;capture->header.capacity=header->count;
    L119Accum *dest=memory,*source=header->data;
    capture->ids=(uint32_t *)((L119Byte *)memory+(uintptr_t)(uint32_t)header->count*48u);
    L119Byte *cursor=(L119Byte *)capture->ids+(((uintptr_t)(uint32_t)header->count*4u+7u)&~(uintptr_t)7);
    uint32_t count=*l119_api.id_count,*ids=*l119_api.ids;
    for(uint32_t i=0;i<(uint32_t)header->count;i++){
        capture->ids[i]=(i<count&&ids)?ids[i]:UINT32_MAX;
        cursor=l119_clone_row(&dest[i].general,&source[i].general,cursor);
        dest[i].categories=source[i].categories;dest[i].categories.data=cursor;
        dest[i].categories.capacity=source[i].categories.count;
        L119Vec *out=(L119Vec *)cursor,*in=source[i].categories.data;
        cursor+=(uintptr_t)(uint32_t)source[i].categories.count*24u;
        for(int32_t j=0;j<source[i].categories.count;j++)cursor=l119_clone_row(&out[j],&in[j],cursor);
    }
    return 1;
}
static L119Vec *l119_row(L119Accum *country,uint32_t category){
    return category==UINT16_MAX?&country->general:&((L119Vec *)country->categories.data)[category];
}
static uint32_t l119_nonzero(const L119Capture *capture){
    uint64_t count=0;L119Accum *data=capture->header.data;
    for(uint32_t i=0;i<(uint32_t)capture->header.count;i++){
        if(capture->ids[i]==UINT32_MAX||(capture->ids[i]&0xffffffu)!=i)continue;
        for(int32_t j=-1;j<data[i].categories.count;j++){
            L119Vec *row=l119_row(&data[i],j<0?UINT16_MAX:(uint32_t)j);
            uint64_t *values=row->data;
            for(int32_t k=0;k<row->count;k++)count+=values[k]!=0;
        }
        if(count>L119_BUDGET/sizeof(L119Cell))return UINT32_MAX;
    }
    return (uint32_t)count;
}
static int l119_pack(const L119Capture *capture,L119Bank *bank){
    uint32_t count=l119_nonzero(capture);
    if(count==UINT32_MAX)return 0;
    L119Cell *cells=count?l119_api.alloc(l119_api.heap,0,(uintptr_t)count*sizeof(L119Cell)):0;
    if(count&&!cells)return 0;
    uint32_t at=0;L119Accum *data=capture->header.data;
    for(uint32_t i=0;i<(uint32_t)capture->header.count;i++){
        if(capture->ids[i]==UINT32_MAX||(capture->ids[i]&0xffffffu)!=i)continue;
        for(int32_t j=-1;j<data[i].categories.count;j++){
            L119Vec *row=l119_row(&data[i],j<0?UINT16_MAX:(uint32_t)j);uint64_t *values=row->data;
            for(int32_t k=0;k<row->count;k++)if(values[k]){
                cells[at].country=capture->ids[i];cells[at].category=j<0?UINT16_MAX:(uint16_t)j;
                cells[at].resource=(uint16_t)k;cells[at++].amount=values[k];
            }
        }
    }
    bank->cells=cells;bank->count=count;bank->valid=1;return 1;
}
/* Preflight the entire publication before the first write. New/deleted countries
 * are skipped, not used as a reason to recalculate everyone else's annual bill. */
static int l119_publish(const L119Bank *bank,L119Vec *output){
    if(!l119_vector(output,L119_MAX_COUNTRIES))return 0;
    uint32_t n=*l119_api.id_count,*ids=*l119_api.ids;
    if(n&&!ids)return 0;
    L119Accum *countries=output->data;
    for(uint32_t i=0;i<bank->count;i++){
        const L119Cell *cell=&bank->cells[i];uint32_t slot=cell->country&0xffffffu;
        if(slot>=n||ids[slot]!=cell->country)continue;
        if(slot>=(uint32_t)output->count)return 0;
        L119Accum *country=&countries[slot];
        if(cell->category!=UINT16_MAX&&(!l119_vector(&country->categories,L119_MAX_AXIS)||cell->category>=(uint32_t)country->categories.count))return 0;
        L119Vec *row=l119_row(country,cell->category);
        if(!l119_vector(row,L119_MAX_AXIS)||cell->resource>=(uint32_t)row->count)return 0;
    }
    for(uint32_t i=0;i<bank->count;i++){
        const L119Cell *cell=&bank->cells[i];uint32_t slot=cell->country&0xffffffu;
        if(slot>=n||ids[slot]!=cell->country)continue;
        L119Vec *row=l119_row(&countries[slot],cell->category);
        __atomic_fetch_add(&((uint64_t *)row->data)[cell->resource],cell->amount,__ATOMIC_RELAXED);
    }
    return 1;
}
static void l119_dense_add(const L119Capture *capture,L119Vec *output){
    L119Accum *a=capture->header.data,*b=output->data;
    for(int32_t i=0;i<capture->header.count;i++)for(int32_t j=-1;j<a[i].categories.count;j++){
        uint32_t cat=j<0?UINT16_MAX:(uint32_t)j;
        L119Vec *src=l119_row(&a[i],cat),*dst=l119_row(&b[i],cat);uint64_t *values=src->data;
        for(int32_t k=0;k<src->count;k++)if(values[k])__atomic_fetch_add(&((uint64_t *)dst->data)[k],values[k],__ATOMIC_RELAXED);
    }
}
static void l119_drop(L119Bank *bank){
    if(bank->cells)l119_api.free(l119_api.heap,0,bank->cells);
    bank->cells=0;bank->count=0;bank->valid=0;
}
static void l119_rebuild(void **args,const L119Key *key){
    L119Capture capture;L119Vec *output=args[1];L119Bank next={0};
    l119_bank.valid=0;
    if(!l119_capture(output,&capture)){l119_api.original(args);return;}
    void *isolated[2]={args[0],&capture.header};
    l119_api.original(isolated); /* Native phase joins all its children before returning. */
    L119Key after;
    int stable=l119_key(&after)&&l119_same_world(key,&after)&&key->day==after.day;
    if(stable&&l119_pack(&capture,&next)&&l119_publish(&next,output)){
        next.key=*key;l119_drop(&l119_bank);l119_bank=next;
    }else{
        l119_drop(&next);l119_dense_add(&capture,output);
    }
    l119_api.free(l119_api.heap,0,capture.memory);
}
L119_API void levy119_phase(void **args){
    if(OFF62){l119_api.original(args);return;}
    uint32_t unlocked=0;
    if(!__atomic_compare_exchange_n(&l119_busy,&unlocked,1,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED)){
        l119_api.original(args);return;
    }
    L119Key key;
    if(!args||!args[1]||!l119_key(&key)){
        l119_bank.valid=0;l119_api.original(args);
    }else if(!l119_fresh(&key)||!l119_publish(&l119_bank,args[1])){
        l119_rebuild(args,&key);
    }
    __atomic_store_n(&l119_busy,0,__ATOMIC_RELEASE);
}


/* Appended to the existing design/country component. Rare script commands
 * refresh projects and complete native refits in the peaceful eight-year cycle.
 * Only IDs are snapshotted. Native upgrade callbacks may destroy or transfer
 * objects; every next ship and its owner are therefore resolved again. */
typedef DByte R127Byte;
#define R127_API __declspec(dllexport)
#define R127_Q(p,o) (*(int64_t *)((R127Byte *)(p)+(o)))
static int r127_equal(const char *a,const char *b){
    if(!a)return 0;while(*a&&*a==*b){a++;b++;}return *a==*b;
}
static const char *r127_key(uint16_t key){
    R127Byte *rows=UP(d107.base,0x2ad97b8);
    if(!rows||key>=UU(d107.base,0x2ad97c4))return 0;
    R127Byte *s=rows+(size_t)key*48+16;
    return UQ(s,24)>15?(const char *)UP(s,0):(const char *)s;
}
static uint32_t r127_find(const char *name){
    unsigned n=UU(d107.base,0x2ad97c4);if(n>65535)return UINT32_MAX;
    for(unsigned i=0;i<n;i++)if(r127_equal(r127_key((uint16_t)i),name))return i;
    return UINT32_MAX;
}
static int64_t r127_value(R127Byte *map,uint32_t key){
    int64_t v=0;if(key!=UINT32_MAX)DCALL(0x8923b0,int64_t *(*)(R127Byte *,int64_t *,uint16_t))(map,&v,(uint16_t)key);
    return v;
}
static void r127_write(R127Byte *map,const char *name,int64_t v){
    R127Byte s[48]={0};size_t len=0;while(name[len])len++;
    *(const char **)(s+16)=name;R127_Q(s,32)=len;R127_Q(s,40)=len>15?len:16;
    DCALL(0x892700,void (*)(R127Byte *,R127Byte *,int64_t))(map,s,v);
}
static R127Byte *r127_resolve(unsigned rva,uint32_t id,unsigned off){return uresolve(UP(d107.base,rva),id,off);}
static int r127_ai(R127Byte *country){
    if(!d107_configured||!dcountry(country)||country[0x361c])return 0;
    R127Byte *def=UP(country,0x2f28);if(!def)return 0;
    R127Byte *name=def+0x20;
    return UQ(name,16)==7&&r127_equal(UQ(name,24)>15?(const char *)UP(name,0):(const char *)name,"default");
}
static int r127_live(void){R127Byte *w=d107_configured?UP(d107.base,0x3359b98):0;return w&&w[0xa0]==1;}
static R127Byte *r127_owner(R127Byte *fleet){
    if(!fleet||r127_resolve(0x3357ba0,UU(fleet,0x30),0x30)!=fleet||
       !(UU(fleet,0x1268)&0x200)||UU(fleet,0x448)!=UU(fleet,0x44c))return 0;
    R127Byte *country=r127_resolve(0x335a1e8,UU(fleet,0x448),0x20);
    return r127_ai(country)?country:0;
}
/* A shared/federation/GDF project must not be taken over by the personal-fleet
 * policy. The AI callers already supply their mobile military candidates. */
static int r127_personal(R127Byte *fleet){
    unsigned n=UU(fleet,0x32c);R127Byte *ids=UP(fleet,0x320);if(!n||!ids)return 0;
    R127Byte *ship=r127_resolve(0x335a1c8,UU(ids,0),0x18);
    R127Byte *project=ship?r127_resolve(0x3359b10,UU(ship,0xa48),0x10):0;
    return project&&UU(project,0x12c)==0;
}
R127_API uint8_t refit127_needed(R127Byte *fleet){
    if(!OFF59&&r127_live()&&r127_owner(fleet)&&r127_personal(fleet))return 0;
    return DCALL(0xd33220,uint8_t (*)(R127Byte *))(fleet);
}
static int r127_ship(R127Byte *ship,R127Byte *country,uint32_t promoted){
    if(!ship||R127_Q(ship,0xb00)<=0)return 0;
    R127Byte *fleet=r127_resolve(0x3357ba0,UU(ship,0xa58),0x30);
    if(r127_owner(fleet)!=country||UU(fleet,0x7b4)||r127_value(ship+0x278,promoted)==100000)return 0;
    R127Byte *old=r127_resolve(0x3359b10,UU(ship,0xa48),0x10);
    return old&&!UU(old,0x12c);
}
static void r127_complete(R127Byte *country,uint32_t country_id,int64_t day){
    R127Byte *db=UP(d107.base,0x335a1c8);
    if(!db||!l119_api.alloc||!l119_api.free)return;
    unsigned capacity=UU(db,0x20);if(!capacity||capacity>1048576)return;
    uint32_t *ids=l119_api.alloc(l119_api.heap,0,(size_t)capacity*sizeof(*ids));if(!ids)return;
    unsigned count=0;R127Byte *rows=UP(db,0x18);
    uint32_t promoted=r127_find("mlopt127_class_promoted");
    for(unsigned i=0;i<capacity;i++){
        R127Byte *s=UP(rows,(size_t)i*16+8);
        if(s&&(UU(s,0x18)&0xffffff)==i&&r127_ship(s,country,promoted))ids[count++]=UU(s,0x18);
    }
    /* A saved receipt precedes callbacks: reloads and repeated events cannot
     * apply the same cycle again. Allocation failure consumes no receipt. */
    r127_write(country+0x1f18,"mlopt127_refit_day",(day+1)*100000);
    for(unsigned i=0;i<count;i++){
        country=r127_resolve(0x335a1e8,country_id,0x20);
        if(!r127_ai(country)||UU(country,0x307c))break;
        R127Byte *s=r127_resolve(0x335a1c8,ids[i],0x18);if(!r127_ship(s,country,promoted))continue;
        R127Byte *old=r127_resolve(0x3359b10,UU(s,0xa48),0x10);
        int stage=(int)UU(s,0xa44);
        if(stage<0||stage>=(int)UU(old,0x2c)||!UP(old,0x20))continue;
        /* A ship may still point at an older intermediate upgrade project.
         * Use the same native reset as refit completion, then resolve against
         * the freshly rebuilt country catalog rather than following that link. */
        if(!UP(s,0x518)||UP(UP(s,0x518),0x40)!=d107.base+0x2a0310)continue;
        DCALL(0x2a0310,void (*)(R127Byte *))(s+0x518);
        R127Byte *next=DCALL(0xdcf870,R127Byte *(*)(R127Byte *))(s);
        if(!next||r127_resolve(0x3359b10,UU(next,0x10),0x10)!=next||
           UU(next,0x12c)||stage>=(int)UU(next,0x2c)||!UP(next,0x20))continue;
        /* Refit never changes biological age or class; those are handled by
         * the compression/growth steps immediately before this event. */
        if(UP(UP(old,0x20),(size_t)stage*0x110+8)!=UP(UP(next,0x20),(size_t)stage*0x110+8))continue;
        if(!DCALL(0xf3c190,uint8_t (*)(R127Byte *,R127Byte *,int,R127Byte *))(next,country,stage,0))continue;
        DCALL(0xdcf940,void (*)(R127Byte *,R127Byte *,uint8_t))(s,next,0);
        /* No dereference of s/next after on_ship_upgraded callbacks. */
    }
    l119_api.free(l119_api.heap,0,ids);
}
R127_API void refit127_command(R127Byte *map,uint16_t key,int64_t value){
    DCALL(0x8924f0,void (*)(R127Byte *,uint16_t,int64_t))(map,key,value);
    if(value==100000&&r127_equal(r127_key(key),"mlopt130_annual_command")&&r127_live()){
        R127Byte *db=UP(d107.base,0x335a1e8);
        if(db&&UU(db,0x20)<=65536)for(unsigned i=0;i<UU(db,0x20);i++){
            R127Byte *c=UP(UP(db,0x18),(size_t)i*16+8);
            if(c&&map==c+0x1f18&&i130_ai(c)&&i130_get(map,"mlopt130_enabled")==100000){ideology130_annual();break;}
        }
        return;
    }
    if(OFF59||(value!=100000&&value!=200000)||!r127_equal(r127_key(key),"mlopt127_refit_command")||!r127_live())return;
    R127Byte *db=UP(d107.base,0x335a1e8),*country=0;
    if(!db||UU(db,0x20)>65536)return;
    for(unsigned i=0;i<UU(db,0x20);i++){
        R127Byte *p=UP(UP(db,0x18),(size_t)i*16+8);
        if(p&&map==p+0x1f18&&(UU(p,0x20)&0xffffff)==i){country=p;break;}
    }
    if(!r127_ai(country)||UU(country,0x307c))return;
    R127Byte *w=UP(d107.base,0x3359b98);int64_t hours=(int64_t)(int32_t)UU(w,0xc0)-43800000;if(hours<0)return;
    int64_t day=hours/24;
    int64_t prepared=r127_value(map,r127_find("mlopt127_refit_prepared"))/100000-1;
    if(value==100000){
        if(prepared>=0&&(day<prepared||day-prepared<2880))return;
        r127_write(map,"mlopt127_refit_prepared",(day+1)*100000);
        design_build(country,1,0,0); /* same mode as automatic design update */
    }else{
        int64_t done=r127_value(map,r127_find("mlopt127_refit_day"))/100000-1;
        if(prepared<0||day<prepared||day-prepared>40||done>=prepared)return;
        r127_complete(country,UU(country,0x20),day);
    }
}

/* MyLitleOPT130. Annual AI ideology census. No new threads or frame polling.
 * Read the completed native reach map, prepare every group, then publish.
 * Population/species/ethics and all player calculations are left to their owners.
 */
#define I130_MAX_IDEOLOGIES 256u
#define I130_MAX_GROUPS 65536u
typedef R127Byte IByte;
typedef struct {uint32_t group,colony,owner,total,published;uint64_t before;uint32_t counts[I130_MAX_IDEOLOGIES+1];} IPlan;
static void *i130_original[2];
static unsigned i130_configured,i130_busy;
static int i130_ai(IByte *country){return !OFF81&&r127_live()&&r127_ai(country);}
typedef struct {IByte *world,*country;uint64_t epoch;uint32_t cid;} I155Scope;
static I155Scope i155_scope(IByte *country,uint32_t cid){
    return (I155Scope){UP(d107.base,0x3359b98),country,__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE),cid};
}
static int i155_current(const I155Scope *s){
    return __atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE)==s->epoch&&
        UP(d107.base,0x3359b98)==s->world&&r127_live()&&
        r127_resolve(0x335a1e8,s->cid,0x20)==s->country&&i130_ai(s->country);
}
/* A real, empty registry is legal when creating the first faction. */
static int i155_registry(void){
    IByte *db=UP(d107.base,0x335a210);
    return db&&(!UU(db,0x20)||UP(db,0x18));
}
static int i130_dlc(void){return d107_configured&&(UQ(d107.base,0x3350420)&(UINT64_C(1)<<35));}
static int64_t i130_get(IByte *map,const char *name){
    static struct {const char *name;uint32_t key;} keys[]={
        {"mlopt130_population",UINT32_MAX},
        {"mlopt130_enabled",UINT32_MAX},{"mlopt130_day",UINT32_MAX},
        {"mlopt130_owner",UINT32_MAX},{"mlopt130_reach",UINT32_MAX}};
    for(unsigned i=0;i<sizeof(keys)/sizeof(keys[0]);i++)if(r127_equal(keys[i].name,name)){
        uint32_t key=__atomic_load_n(&keys[i].key,__ATOMIC_ACQUIRE);
        if(key==UINT32_MAX||!r127_equal(r127_key((uint16_t)key),name)){
            key=r127_find(name);__atomic_store_n(&keys[i].key,key,__ATOMIC_RELEASE);
        }
        return r127_value(map,key);
    }
    return r127_value(map,r127_find(name));
}
static IByte *i130_colony(uint32_t id){return r127_resolve(0x335a388,id,0x10);}
static IByte *i130_carrier(IByte *colony){return colony?DCALL(0xdeb860,IByte *(*)(uint64_t))(UQ(colony,0x10f8)):0;}
static IByte *i130_owner(IByte *colony){
    IByte *carrier=i130_carrier(colony);uint32_t id=UINT32_MAX;
    if(carrier)((uint32_t *(*)(IByte *,uint32_t *))UP(UP(carrier,0),0x58))(carrier,&id);
    return r127_resolve(0x335a1e8,id,0x20);
}
static IByte *i130_ideology(uint32_t id){IByte *p=r127_resolve(0x335a390,id,8);return p&&!p[0x318]&&UP(p,0x18)?p:0;}
static int i130_due(IByte *map,uint32_t day){
    int64_t last=i130_get(map,"mlopt130_day")/100000-1;
    /* Calendar-year pulse: a first load in February must not skip the following
     * January and postpone the next update for almost two years. */
    return last<0||day<(uint64_t)last||day/360u>(uint64_t)last/360u;
}
static int i130_faction_ai(IByte *f){if(OFF79)return 0;
    return f&&r127_resolve(0x335a210,UU(f,8),8)==f&&!f[0x18]&&
        r127_live()&&r127_ai(r127_resolve(0x335a1e8,UU(f,0x28),0x20));
}
static int i130_module_ai(IByte *m){return m&&UP(m,0x10)&&UP(UP(m,0x10),0x2f60)==m&&i130_ai(UP(m,0x10));}
static int64_t *i130_support(IByte *f,int64_t *out){
    IByte *country=r127_resolve(0x335a1e8,UU(f,0x28),0x20);
    int64_t total=i130_get(country+0x1f18,"mlopt130_population")/100000;
    int64_t count=(int32_t)UU(f,0x230);if(count<0)count=0;if(count>total)count=total;
    out[0]=total>0?count*100000/total:0;
    /* Second native result is scaled political power, not a population count.
     * AI has no political power or unity budget in this mode. */
    out[1]=0;return out;
}
/* Integer apportionment, including neutral residents. The first n entries
 * are ideologies; the last is unaffiliated. Conversion replaces membership,
 * never adds population. Four fifths retain their present affiliation.
 */
R127_API unsigned ideology130_blend(uint32_t total,const uint32_t *old,const uint32_t *weights,unsigned n,uint32_t *out){
    if(!old||!weights||!out||!n||n>I130_MAX_IDEOLOGIES+1||total>INT32_MAX)return 0;
    uint64_t have=0,sum=0;for(unsigned i=0;i<n;i++){have+=old[i];sum+=weights[i];}
    if(have!=total||!sum||sum>UINT32_MAX/5u)return 0;
    uint64_t denom=5*sum,rem[I130_MAX_IDEOLOGIES+1];uint32_t used=0;
    for(unsigned i=0;i<n;i++){
        uint64_t numerator=(uint64_t)old[i]*4*sum+(uint64_t)total*weights[i];
        out[i]=(uint32_t)(numerator/denom);rem[i]=numerator%denom;used+=out[i];
    }
    while(used<total){unsigned best=0;for(unsigned i=1;i<n;i++)if(rem[i]>rem[best])best=i;
        out[best]++;rem[best]=0;used++;
    }
    return 1;
}
static unsigned i130_slot(const uint32_t *ids,unsigned n,uint32_t id){
    for(unsigned i=0;i<n;i++)if(ids[i]==id)return i;return n;
}
static uint64_t i130_membership_stamp(IByte *g){
    unsigned n=UU(g,0x22c);IByte *ids=UP(g,0x220),*values=UP(g,0x200);
    if(n>4096||UU(g,0x20c)!=n||(n&&(!ids||!values)))return 0;
    uint64_t h=UINT64_C(0xcbf29ce484222325);
    uint64_t total=0;
    for(unsigned i=0;i<n;i++){
        uint32_t id=UU(ids,4*i),value=UU(values,4*i);
        /* Transfers may leave valid foreign members. Only the neutral
         * marker lacks a reverse link. A stale non-neutral ID cannot be
         * passed through native clear, even with an unchanged checksum. */
        if(id!=UINT32_MAX){
            IByte *f=r127_resolve(0x335a210,id,8);
            if(!f||f[0x18])return 0;
        }
        total+=value;
        if(value>INT32_MAX||total>UU(g,0x3d0))return 0;
        h=(h^id)*UINT64_C(0x100000001b3);h=(h^value)*UINT64_C(0x100000001b3);
    }
    return h;
}
/* Fold a group's membership once, using the same ordered fields for the
 * publication stamp and its faction census. Nothing survives this pulse.
 * Fresh publication still calls i130_membership_stamp after callbacks.
 * The caller owns i130_busy: only compare COMPLETE numeric inputs within
 * that read-only pulse. Handles, owner checks and plans are never reused. */
typedef struct {
    uint32_t size,total;
    uint32_t old[I130_MAX_IDEOLOGIES+1],weight[I130_MAX_IDEOLOGIES+1],counts[I130_MAX_IDEOLOGIES+1];
} I180Entry;
typedef struct {I180Entry slot[8];} I180Groups;
static I180Groups groups180;
static void i180_open_groups(void){
    for(unsigned i=0;i<8;i++)groups180.slot[i].size=0;
}
static unsigned i180_blend(uint32_t total,const uint32_t *old,const uint32_t *weight,unsigned size,uint32_t *out){
    if(!size||size>I130_MAX_IDEOLOGIES+1)return 0;
    I180Entry *e=groups180.slot+((total*2654435761u)>>29);
    if(e->size==size&&e->total==total){
        unsigned i=0;
        for(;i<size;i++)if(e->old[i]!=old[i]||e->weight[i]!=weight[i])break;
        if(i==size){
            for(i=0;i<size;i++)out[i]=e->counts[i];
            return 1;
        }
    }
    if(!ideology130_blend(total,old,weight,size,out))return 0;
    for(unsigned i=0;i<size;i++){e->old[i]=old[i];e->weight[i]=weight[i];e->counts[i]=out[i];}
    e->total=total;e->size=size;
    return 1;
}
static int i130_snapshot_group(IByte *g,IPlan *p,const uint32_t *ids,unsigned n,const uint32_t *weight){
    unsigned rows=UU(g,0x22c);IByte *keys=UP(g,0x220),*values=UP(g,0x200);
    uint32_t total=UU(g,0x3d0);
    if(n>I130_MAX_IDEOLOGIES||rows>4096||UU(g,0x20c)!=rows||(rows&&(!keys||!values))||total>INT32_MAX)return 0;
    uint32_t old[I130_MAX_IDEOLOGIES+1];
    for(unsigned i=0;i<=n;i++)old[i]=0;
    uint64_t sum=0,h=UINT64_C(0xcbf29ce484222325);
    int valid=1;
    for(unsigned j=0;j<rows;j++){
        uint32_t count=UU(values,4*j);sum+=count;if(sum>total)return 0;
        uint32_t id=UU(keys,4*j);
        IByte *f=id!=UINT32_MAX?r127_resolve(0x335a210,id,8):0;
        unsigned slot=n;
        if(f&&!f[0x18])slot=i130_slot(ids,n,UU(f,0x2c));
        else if(id!=UINT32_MAX)valid=0; /* Preserve rejection at publication. */
        old[slot]+=count;
        h=(h^id)*UINT64_C(0x100000001b3);h=(h^count)*UINT64_C(0x100000001b3);
    }
    old[n]+=(uint32_t)(total-sum);p->total=total;p->group=UU(g,0x10);p->colony=UU(g,0x1a8);
    p->before=valid?h:0;
    return i180_blend(total,old,weight,n+1,p->counts);
}
/* Use actual native registrations. Faction politics stays disabled for AI;
 * these minimal records let DLC, saves and population transfers see followers.
 */
static IByte *i130_faction(IByte *country,IByte *ideology){
    if(!country||!ideology||!r127_live())return 0;
    uint32_t cid=UU(country,0x20),iid=UU(ideology,8);
    I155Scope scope=i155_scope(country,cid);
    IByte *m=f155_manager(d107.base,country,cid);
    if(!m||!i155_current(&scope)||!i155_registry()||i130_ideology(iid)!=ideology)return 0;
    IByte *created=0;
    for(unsigned attempt=0;attempt<2;attempt++){
        uint32_t id=UINT32_MAX;
        DCALL(0x93fd60,uint32_t *(*)(IByte *,uint32_t *,uint32_t))(ideology,&id,cid);
        if(!i155_current(&scope)||!i155_registry()||f155_manager(d107.base,country,cid)!=m||
           i130_ideology(iid)!=ideology)return 0;
        IByte *f=r127_resolve(0x335a210,id,8);
        if(f&&!f[0x18]&&UU(f,0x28)==cid&&UU(f,0x2c)==iid)return !created||f==created?f:0;
        if(attempt||id!=UINT32_MAX)return 0;
        IByte *def=UP(UP(ideology,0x18),0x120);if(!def)return 0;
        created=DCALL(0x754d80,IByte *(*)(IByte *,IByte *,unsigned char,uint32_t))(m,def,0,iid);
        /* Don't read the event result until it is independently registered. */
        if(!created||!i155_current(&scope)||!i155_registry()||f155_manager(d107.base,country,cid)!=m||
           i130_ideology(iid)!=ideology)return 0;
    }
    return 0;
}
static int i130_publish_group(const IPlan *p,const uint32_t *ids,unsigned n){
    uint32_t faction[I130_MAX_IDEOLOGIES];
    if(!p||n>I130_MAX_IDEOLOGIES||(n&&!ids)||!p->before||p->total>INT32_MAX)return 0;
    uint64_t assigned=0;
    for(unsigned i=0;i<n;i++){assigned+=p->counts[i];if(assigned>p->total)return 0;}
    IByte *country=r127_resolve(0x335a1e8,p->owner,0x20);if(!i130_ai(country))return 0;
    I155Scope scope=i155_scope(country,p->owner);
    IByte *initial_group=r127_resolve(0x335a1d0,p->group,0x10),*initial_colony=i130_colony(p->colony);
    if(!initial_group||!initial_colony||i130_owner(initial_colony)!=country||!i155_current(&scope)||
       i130_colony(p->colony)!=initial_colony||r127_resolve(0x335a1d0,p->group,0x10)!=initial_group||
       UU(initial_group,0x1a8)!=p->colony||UU(initial_group,0x3d0)!=p->total||
       !p->before||i130_membership_stamp(initial_group)!=p->before||!f155_manager(d107.base,country,p->owner))return 0;
    for(unsigned i=0;i<n;i++){
        faction[i]=UINT32_MAX;if(!p->counts[i])continue;
        IByte *ideology=i130_ideology(ids[i]);if(!ideology)return 0;
        IByte *f=i130_faction(country,ideology);if(!f)return 0;faction[i]=UU(f,8);
        if(r127_resolve(0x335a1e8,p->owner,0x20)!=country||!i130_ai(country)||
           i130_colony(p->colony)!=initial_colony||i130_owner(initial_colony)!=country||!i155_current(&scope)||
           r127_resolve(0x335a1d0,p->group,0x10)!=initial_group||UU(initial_group,0x1a8)!=p->colony||
           UU(initial_group,0x3d0)!=p->total||i130_membership_stamp(initial_group)!=p->before)return 0;
    }
    /* Faction-created events may run arbitrary scripts: revalidate after them. */
    IByte *g=r127_resolve(0x335a1d0,p->group,0x10),*c=i130_colony(p->colony);
    if(g!=initial_group||c!=initial_colony||i130_owner(c)!=country||!i155_current(&scope)||
       i130_colony(p->colony)!=c||r127_resolve(0x335a1d0,p->group,0x10)!=g||
       !f155_manager(d107.base,country,p->owner)||UU(g,0x1a8)!=p->colony||
       UU(g,0x3d0)!=p->total||i130_membership_stamp(g)!=p->before)return 0;
    for(unsigned i=0;i<n;i++)if(p->counts[i]){
        IByte *f=r127_resolve(0x335a210,faction[i],8);
        if(!f||f[0x18]||UU(f,0x28)!=p->owner||UU(f,0x2c)!=ids[i])return 0;
    }
    IByte *stat=g+0x1f0;
    /* Native clear/set maintain faction->group reverse links and vector shape. */
    if(!UP(stat,0)||!UP(UP(stat,0),0x30))return 0;
    ((void (*)(IByte *))UP(UP(stat,0),0x30))(stat);
    for(unsigned i=0;i<n;i++)if(p->counts[i]){
        if(!i155_current(&scope)||r127_resolve(0x335a1d0,p->group,0x10)!=g||
           UU(g,0x1a8)!=p->colony||UU(g,0x3d0)!=p->total)return 0;
        IByte *f=r127_resolve(0x335a210,faction[i],8);
        if(!f||f[0x18]||UU(f,0x28)!=p->owner||UU(f,0x2c)!=ids[i])return 0;
        DCALL(0x74d030,uint64_t (*)(IByte *,int,uint32_t))(stat,(int)p->counts[i],faction[i]);
    }
    if(!i155_current(&scope)||r127_resolve(0x335a1d0,p->group,0x10)!=g||
       UU(g,0x1a8)!=p->colony||UU(g,0x3d0)!=p->total)return 0;
    DCALL(0x7477d0,void (*)(IByte *))(g); /* fills only the unaffiliated remainder */
    return 1;
}
static int i130_culture_job(IByte *def){
    if(!def)return 0;IByte *name=def+0x20;const char *s=UQ(name,24)>15?(const char *)UP(name,0):(const char *)name;
    return r127_equal(s,"priest")||r127_equal(s,"high_priest")||r127_equal(s,"telepath")||
        r127_equal(s,"coordinator")||r127_equal(s,"manager")||r127_equal(s,"culture_worker")||
        r127_equal(s,"entertainer")||r127_equal(s,"death_priest");
}
static int64_t i130_infrastructure(IByte *colony){
    unsigned n=UU(colony,0x44);IByte *ids=UP(colony,0x38);if(n>4096||(n&&!ids))return 0;
    int64_t result=0;
    for(unsigned i=0;i<n;i++){
        IByte *j=r127_resolve(0x335a238,UU(ids,4*i),0x10);
        if(!j||UU(j,0x218)!=UU(colony,0x10)||!i130_culture_job(UP(j,0x18)))continue;
        int64_t raw=0,cap=0;
        DCALL(0xf03f80,int64_t *(*)(IByte *,int64_t *,IByte *))(colony,&raw,UP(j,0x18));
        DCALL(0x91b4d0,int64_t *(*)(IByte *,int64_t *,int64_t,IByte *))(j,&cap,raw,colony+0x170);
        if(cap>0&&cap<(int64_t)INT32_MAX*100000)result+=cap/10;
    }
    return result;
}
/* Small durable scalar values are saved on the existing carrier/country.
 * No raw pointers are saved, and a new human owner uses native queries at once.
 */
static int i130_totals(IByte *country){
    if(!country||!r127_live())return 0;
    I155Scope scope=i155_scope(country,UU(country,0x20));
    if(!i155_current(&scope))return 0;
    uint64_t total=0;unsigned n=UU(country,0x2b8c);IByte *ids=UP(country,0x2b80);
    if(n>65536||(n&&!ids))return 0;IByte *m=UP(country,0x2f88);uint32_t adopted=m?UU(m,0x20):UINT32_MAX;
    for(unsigned i=0;i<n;i++){
        if(!i155_current(&scope)||UU(country,0x2b8c)!=n||UP(country,0x2b80)!=ids)return 0;
        uint32_t colony_id=UU(ids,4*i);
        IByte *c=i130_colony(colony_id);if(!c||i130_owner(c)!=country)continue;
        if(!i155_current(&scope)||i130_colony(colony_id)!=c)return 0;
        unsigned ng=UU(c,0x2c);IByte *gs=UP(c,0x20);if(ng>65536||(ng&&!gs))continue;
        uint64_t local=0,follow=0;
        for(unsigned j=0;j<ng;j++){
            IByte *g=r127_resolve(0x335a1d0,UU(gs,4*j),0x10);if(!g||UU(g,0x1a8)!=UU(c,0x10))continue;
            local+=UU(g,0x3d0);
            if(adopted!=UINT32_MAX)follow+=DCALL(0x74a190,unsigned (*)(IByte *,uint32_t))(g,adopted);
        }
        total+=local;IByte *carrier=i130_carrier(c);if(!carrier)continue;
        int64_t reach=(int64_t)follow*2500+i130_infrastructure(c);
        if(!i155_current(&scope)||i130_colony(colony_id)!=c||i130_carrier(c)!=carrier)return 0;
        r127_write(carrier+0x238,"mlopt130_reach",reach);
        if(!i155_current(&scope)||i130_colony(colony_id)!=c||i130_owner(c)!=country||
           !i155_current(&scope)||i130_colony(colony_id)!=c||i130_carrier(c)!=carrier)return 0;
        r127_write(carrier+0x238,"mlopt130_owner",((int64_t)scope.cid+1)*100000);
    }
    if(!i155_current(&scope))return 0;
    if(OFF79)return 1;
    r127_write(country+0x1f18,"mlopt130_population",(int64_t)total*100000);
    /* Required DLC history/galaxy counters, once after publication. Not politics. */
    if(!i155_current(&scope))return 0;
    IByte *module=f155_manager(d107.base,country,scope.cid);
    if(module&&i130_original[1])((void (*)(IByte *))i130_original[1])(module);
    return i155_current(&scope);
}
/* Private to the existing, read-only annual planning pass. Fill alongside
 * its country scan. No answers from this table may reach publication.
 * Re-resolve the carrier, owner and AI status for every population. */
enum { I171_SLOTS=128 };
typedef struct {IByte *object;uint32_t id,eligible;} Owner171;
static inline int eligible171(IByte *country,uint32_t day){
    return i130_get(country+0x1f18,"mlopt130_enabled")==100000&&i130_due(country+0x1f18,day);
}
static inline int record171(Owner171 *owners,unsigned slot,IByte *c,uint32_t day,unsigned covered){
    int allowed=i130_ai(c);
    int answer=allowed&&eligible171(c,day);
    if(slot<covered){
        Owner171 *v=owners+slot;
        v->object=allowed?c:0;v->id=allowed?UU(c,0x20):UINT32_MAX;v->eligible=answer;
    }
    return answer;
}
static inline int lookup171(const Owner171 *owners,unsigned n,IByte *c,uint32_t day){
    uint32_t id=UU(c,0x20),slot=id&0xffffffu;
    if(slot<n){
        const Owner171 *v=owners+slot;
        if(v->object==c&&v->id==id)return v->eligible;
    }
    return eligible171(c,day);
}

/* Read-only after membership publication. This set only rules out misses.
 * A slot or generation collision always runs the exact comparison. */
typedef struct { uint64_t bits[64]; } Failed171;
static inline void pending171(Failed171 *fail,const IPlan *p,unsigned used,unsigned published){
    if(used==published)return;
    for(unsigned i=0;i<64;i++)fail->bits[i]=0;
    for(unsigned i=0;i<used;i++)if(!p[i].published){
        uint32_t owner=p[i].owner;
        fail->bits[(owner>>6)&63]|=UINT64_C(1)<<(owner&63);
    }
}
static inline int blocked171(const Failed171 *fail,const IPlan *p,unsigned used,unsigned published,uint32_t id){
    if(used==published||!(fail->bits[(id>>6)&63]&(UINT64_C(1)<<(id&63))))return 0;
    for(unsigned i=0;i<used;i++)if(p[i].owner==id&&!p[i].published)return 1;
    return 0;
}

R127_API unsigned ideology130_annual(void){
    if(!i130_configured||!i130_dlc()||!r127_live()||!l119_api.alloc||!l119_api.free)return 0;
    unsigned zero=0;if(!__atomic_compare_exchange_n(&i130_busy,&zero,1,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED))return 0;
    i180_open_groups();
    union { Owner171 owners[I171_SLOTS]; Failed171 failure; } local171;
    Owner171 *expanded171=0;
    unsigned done=0,n=0,used=0;IPlan *plans=0;uint32_t *reach_map=0,ids[I130_MAX_IDEOLOGIES];
    IByte *world=UP(d107.base,0x3359b98),*db=UP(d107.base,0x335a390),*groups=UP(d107.base,0x335a1d0);
    if(!db||!groups||!UP(db,0x18)||!UP(groups,0x18)||UU(db,0x20)>65536||UU(groups,0x20)>I130_MAX_GROUPS)goto end;
    uint32_t day=UU(world,0xc4);if(day>UINT32_MAX-360)goto end;
    IByte *countries=UP(d107.base,0x335a1e8);unsigned due=0;
    if(!countries||!UP(countries,0x18)||UU(countries,0x20)>65536)goto end;
    unsigned owner_count=UU(countries,0x20);
    unsigned covered=owner_count>2048?2048:owner_count;
    if(covered>I171_SLOTS&&!OFF79)
        expanded171=l119_api.alloc(l119_api.heap,0,(size_t)covered*sizeof(*expanded171));
    if(!expanded171&&covered>I171_SLOTS)covered=I171_SLOTS;
    Owner171 *owners=expanded171?expanded171:local171.owners;
    IByte *owner_data=UP(countries,0x18);
    for(unsigned i=0;i<owner_count;i++){
        if(UP(d107.base,0x335a1e8)!=countries||UP(countries,0x18)!=owner_data||
           UU(countries,0x20)!=owner_count)goto end;
        IByte *c=UP(UP(countries,0x18),(size_t)i*16+8);
        due+=record171(owners,i,c,day,covered);
    }
    if(!due)goto end;
    if(!OFF79){
    for(unsigned i=0;i<UU(db,0x20);i++){
        IByte *p=UP(UP(db,0x18),(size_t)i*16+8);if(!p||(UU(p,8)&0xffffff)!=i||p[0x318])continue;
        if(n==I130_MAX_IDEOLOGIES)goto end;ids[n++]=UU(p,8);
    }
    IByte *systems=UP(d107.base,0x335a398);unsigned system_n=systems?UU(systems,0x20):0;
    if(system_n>65536)goto end;
    if(n&&system_n){
        reach_map=l119_api.alloc(l119_api.heap,8,(size_t)n*system_n*sizeof(uint32_t));if(!reach_map)goto end;
        for(unsigned i=0;i<n;i++){
            IByte *ideology=i130_ideology(ids[i]);if(!ideology)goto end;
            unsigned nr=UU(ideology,0x38c);IByte *rs=UP(ideology,0x380);if(nr>262144||(nr&&!rs))goto end;
            for(unsigned r=0;r<nr;r++){
                uint32_t sid=UU(rs,(size_t)r*40+8),slot=sid&0xffffff;
                if(slot>=system_n||!r127_resolve(0x335a398,sid,8))continue;
                int64_t reach=R127_Q(rs,(size_t)r*40+32);
                if(reach>0){uint64_t w=(uint64_t)reach/100000+1;reach_map[(size_t)i*system_n+slot]=(uint32_t)(w>1000?1000:w);}
            }
        }
    }
    /* Bounded staging exists only for this pulse. No per-frame retained matrix. */
    unsigned capacity=UU(groups,0x20);if(!capacity)goto end;
    plans=l119_api.alloc(l119_api.heap,0,(size_t)capacity*sizeof(*plans));if(!plans)goto end;
    for(unsigned k=0;k<capacity;k++){
        IByte *g=UP(UP(groups,0x18),(size_t)k*16+8);if(!g||(UU(g,0x10)&0xffffff)!=k||!UU(g,0x3d0))continue;
        IByte *colony=i130_colony(UU(g,0x1a8)),*country=i130_owner(colony),*carrier=i130_carrier(colony);
        if(!i130_ai(country)||!carrier)continue;
        if(UP(d107.base,0x3359b98)!=world||UU(world,0xc4)!=day||UP(d107.base,0x335a1e8)!=countries||
           UP(countries,0x18)!=owner_data||UU(countries,0x20)!=owner_count)goto end;
        if(!lookup171(owners,covered,country,day))continue;
        if(!i130_due(g+0x490,day)&&i130_get(g+0x490,"mlopt130_owner")==((int64_t)UU(country,0x20)+1)*100000)continue;
        if(!DCALL(0x941320,unsigned char (*)(IByte *))(country))continue; /* native gestalt affiliation */
        uint32_t weights[I130_MAX_IDEOLOGIES+1]={0};weights[n]=100;
        IByte *module=UP(country,0x2f88);uint32_t own=module?UU(module,0x20):UINT32_MAX;
        IByte *system=((IByte *(*)(IByte *))UP(UP(carrier,0),0x80))(carrier);
        uint32_t sid=system?UU(system,8):UINT32_MAX;
        int mapped=n&&reach_map&&(sid&0xffffff)<system_n&&r127_resolve(0x335a398,sid,8)==system;
        for(unsigned i=0;i<n;i++){
            weights[i]=ids[i]==own?200:0;
            if(mapped)
                weights[i]+=reach_map[(size_t)i*system_n+(sid&0xffffff)];
        }
        plans[used].owner=UU(country,0x20);plans[used].published=0;
        if(!i130_snapshot_group(g,&plans[used],ids,n,weights))goto end;
        used++;
    }
    /* Complete plans precede any membership mutation. Native event callbacks
     * can invalidate one plan; its identity checks then leave that group alone. */
    for(unsigned i=0;i<used;i++){
        if(UP(d107.base,0x3359b98)!=world)goto end;
        if(!i130_publish_group(&plans[i],ids,n))continue;
        if(UP(d107.base,0x3359b98)!=world)goto end;
        IByte *g=r127_resolve(0x335a1d0,plans[i].group,0x10);
        IByte *owner=r127_resolve(0x335a1e8,plans[i].owner,0x20);
        if(!g||!i130_ai(owner)||UU(g,0x1a8)!=plans[i].colony||
           i130_owner(i130_colony(plans[i].colony))!=owner)continue;
        r127_write(g+0x490,"mlopt130_day",((int64_t)day+1)*100000);
        r127_write(g+0x490,"mlopt130_owner",((int64_t)plans[i].owner+1)*100000);
        plans[i].published=1;done++;
    }
    } /* joint 79 + 81 membership only */
    pending171(&local171.failure,plans,used,done);
    db=UP(d107.base,0x335a1e8);
    if(db&&UP(db,0x18)&&UU(db,0x20)<=65536)for(unsigned i=0;i<UU(db,0x20);i++){
        IByte *country=UP(UP(db,0x18),(size_t)i*16+8);
        if(!i130_ai(country)||i130_get(country+0x1f18,"mlopt130_enabled")!=100000||!i130_due(country+0x1f18,day))continue;
        if(blocked171(&local171.failure,plans,used,done,UU(country,0x20)))continue;
        uint32_t cid=UU(country,0x20);
        int totals_ok=i130_totals(country);
        if(UP(d107.base,0x3359b98)!=world||UP(d107.base,0x335a1e8)!=db||
           !UP(db,0x18)||UU(db,0x20)>65536)goto end;
        if(!totals_ok||r127_resolve(0x335a1e8,cid,0x20)!=country||!i130_ai(country))continue;
        r127_write(country+0x1f18,"mlopt130_day",((int64_t)day+1)*100000);
        __atomic_add_fetch(&i130_generation,1,__ATOMIC_RELEASE);
    }
end:if(expanded171)l119_api.free(l119_api.heap,0,expanded171);
    if(plans)l119_api.free(l119_api.heap,0,plans);if(reach_map)l119_api.free(l119_api.heap,0,reach_map);
    __atomic_store_n(&i130_busy,0,__ATOMIC_RELEASE);return done;
}
R127_API int64_t *ideology130_reach_value(IByte *type,int64_t *out,IByte *ctx,unsigned char preview){
    if(out&&ctx&&i130_dlc()&&UP(ctx,0)==d107.base+0x255ddb8&&UQ(ctx,8)==(UINT64_C(1)<<40)){
        IByte *colony=i130_colony(UU(ctx,0x10)),*country=i130_owner(colony),*carrier=i130_carrier(colony);
        if(i130_ai(country)&&carrier&&i130_get(country+0x1f18,"mlopt130_enabled")==100000){
            *out=i130_get(carrier+0x238,"mlopt130_owner")==((int64_t)UU(country,0x20)+1)*100000?
                i130_get(carrier+0x238,"mlopt130_reach"):0;return out;
        }
    }
    return ((int64_t *(*)(IByte *,int64_t *,IByte *,unsigned char))i130_original[0])(type,out,ctx,preview);
}
R127_API void ideology130_faction_census(IByte *module){
    if(f155_unavailable(d107.base,module))return;
    if(!OFF79&&i130_module_ai(module))return;
    ((void (*)(IByte *))i130_original[1])(module);
}
R127_API unsigned ideology130_configure(void **originals,unsigned count){
    if(i130_configured||!originals||count!=2||!originals[0]||!originals[1])return 0;
    for(unsigned i=0;i<2;i++)i130_original[i]=originals[i];i130_configured=1;return 1;
}

/* Owned incremental country knowledge. Engine algorithms remain the oracle.
 * Snapshots are collected once at the joined daily phase, never by unscheduled
 * background readers. Full IDs and exact byte comparisons, not hash equality.
 * Only zero-action results can be reused: discovery/loss queues stay native.
 * Appended to community_diplomacy, sharing its existing world epoch. */
#include <stdint.h>
#include <stddef.h>
#define K134_API __declspec(dllexport)
#define K_COUNTRIES 2048u
#define K_SYSTEMS 16384u
#define K_PLANETS 65536u
#define K_OBJECTS 262144u
#define K_KEY_MAX (2u*1024u*1024u)
#define K_TOTAL_MAX (UINT64_C(256)*1024*1024)
typedef unsigned char KByte;
typedef struct {KByte *p;uint32_t n,cap;} KBlob;
typedef struct {void *v;void *p;uint32_t cap,n;void *stack;uint64_t stack_flag;} KWrap;
typedef struct {
 uint32_t version,size;
 KByte *base;
 void (*phase)(void *,void *,uint32_t);
 void (*country)(KByte *);
 void (*system)(uintptr_t *,uint32_t);
 unsigned char (*special)(KByte *);
 KByte *(*spatial)(uint64_t);
 unsigned char (*filter)(KByte *);
 void (*sources)(KByte *,KWrap *);
 uint32_t *(*access)(KByte *,uint32_t *,KByte *);
 void *(*alloc)(void *,size_t,uint32_t,uint32_t);
 int (*release)(void *,size_t,uint32_t);
 uint32_t (*thread)(void);
} KBindings;
typedef struct {
 uintptr_t spatial,vtable,parent,linked;
 uint32_t id,type,owner,controller,parent_owner,filtered,record_id,record_type;
} KFact;
typedef struct {
 uint64_t serial,version;uintptr_t object;
 uint32_t id,special,stations,start,count,valid;
} KSystem;
typedef struct {uint64_t serial,version;uintptr_t object;uint32_t id,valid;KFact fact;} KPlanet;
typedef struct {uint64_t serial,version;uintptr_t object;uint32_t id,valid;KBlob bytes;} KSensor;
typedef struct {
 uint64_t serial,epoch;uintptr_t world,systems,planets,objects,countries;
 uint32_t day,system_count,planet_count,map_size;
 KBlob facts;
 KSystem systems_data[K_SYSTEMS];KPlanet planets_data[K_PLANETS];KSensor sensors[K_COUNTRIES];
} KBank;
typedef struct {
 uint64_t version,knowledge;
 uint32_t system,partner;uint8_t flags[8];uint8_t value,valid;uint16_t pad;
} KCell;
typedef struct {
 uint32_t busy,id,valid,front,day,full_day,have_full,map_size;
 uint64_t serial,epoch,knowledge_version;uintptr_t object;
 KBlob key[2],result[2],base[2],sensor_key[2],knowledge,cells,sources;
 uint32_t active,force_full,key_ready,mode,thread,base_ready,why;
 uint64_t stats_serial,system_calls,system_hits,system_misses,system_oracle;
} KCountry;
typedef struct {KBlob *blob;uint32_t n;int ok;} KWriter;
typedef struct {
 uint64_t phases,snapshot_failures,countries,full_rebuilds,dirty_rebuilds,country_hits;
 uint64_t system_calls,system_hits,system_misses,actions,oracle_checks,mismatches;
 uint64_t fallback,bytes,system_changes,planet_changes,sensor_changes;
} KStats;
static KBindings k_b;static uint32_t k_configured,k_busy,k_front,k_mode=2,k_disabled;
static uint64_t k_serial,k_version=1,k_bytes;
static KBank k_banks[2];static KBank *k_active;
static KCountry k_countries[K_COUNTRIES];static KStats k_stats;
static uint64_t k_failures[12];
static void k_inc(uint64_t *p){__atomic_add_fetch(p,1,__ATOMIC_RELAXED);}
static uint32_t ku(const void *p){return *(const uint32_t *)p;}
static uint64_t kq(const void *p){return *(const uint64_t *)p;}
static KByte *kp(const void *p){return *(KByte *const *)p;}
static void kc(void *to,const void *from,size_t n){KByte *d=to;const KByte *s=from;for(size_t i=0;i<n;i++)d[i]=s[i];}
static void kz(void *p,size_t n){KByte *d=p;for(size_t i=0;i<n;i++)d[i]=0;}
/* SSE2 is in the Windows x64 baseline. Never read over either vector's end.
   These functions only compare captured bytes and merge the existing maps.
   Sensor range, sharing, permissions and cloaking remain game-owned. */
#include <emmintrin.h>
static inline int ke(const void *a,const void *b,size_t n){
 const KByte *x=a,*y=b;
 while(n>=16){
  __m128i p=_mm_loadu_si128((const __m128i *)x),q=_mm_loadu_si128((const __m128i *)y);
  if(_mm_movemask_epi8(_mm_cmpeq_epi8(p,q))!=65535)return 0;
  x+=16;y+=16;n-=16;
 }
 for(size_t i=0;i<n;i++)if(x[i]!=y[i])return 0;
 return 1;
}
static inline void max_sensor180(KByte *dst,const KByte *src,uint32_t n){
 uint32_t i=0;
 for(;n-i>=16;i+=16){
  __m128i p=_mm_loadu_si128((const __m128i *)(dst+i));
  __m128i q=_mm_loadu_si128((const __m128i *)(src+i));
  _mm_storeu_si128((__m128i *)(dst+i),_mm_max_epu8(p,q));
 }
 for(;i<n;i++)if(dst[i]<src[i])dst[i]=src[i];
}

static int k_reserve(KBlob *b,uint32_t n){
 if(n<=b->cap)return 1;if(n>K_KEY_MAX*32u)return 0;
 uint32_t cap=4096;while(cap<n)cap*=2;
 uint64_t old=__atomic_fetch_add(&k_bytes,cap,__ATOMIC_ACQ_REL);
 if(old+cap>K_TOTAL_MAX){__atomic_sub_fetch(&k_bytes,cap,__ATOMIC_ACQ_REL);return 0;}
 KByte *p=k_b.alloc(0,cap,0x3000,4);
 if(!p){__atomic_sub_fetch(&k_bytes,cap,__ATOMIC_ACQ_REL);return 0;}
 if(b->n)kc(p,b->p,b->n);
 if(b->p){k_b.release(b->p,0,0x8000);__atomic_sub_fetch(&k_bytes,b->cap,__ATOMIC_ACQ_REL);}
 b->p=p;b->cap=cap;return 1;
}
static void k_drop(KBlob *b){if(b->p){k_b.release(b->p,0,0x8000);__atomic_sub_fetch(&k_bytes,b->cap,__ATOMIC_ACQ_REL);}*b=(KBlob){0};}
static void kw(KWriter *w,const void *p,uint32_t n){
 if(!w->ok)return;if(n>K_KEY_MAX-w->n||(!p&&n)||!k_reserve(w->blob,w->n+n)){w->ok=0;return;}
 if(n)kc(w->blob->p+w->n,p,n);w->n+=n;w->blob->n=w->n;
}
static void kw32(KWriter *w,uint32_t n){kw(w,&n,4);}
static void kw64(KWriter *w,uint64_t n){kw(w,&n,8);}
static int k_array(KByte *p,size_t offset,uint32_t stride,uint32_t maximum,KByte **data,uint32_t *count){
 uint32_t n=ku(p+offset+12),cap=ku(p+offset+8);KByte *d=kp(p+offset);
 if(n>maximum||cap<n||(!d&&n)||(stride&&n>UINT32_MAX/stride))return 0;
 *data=d;*count=n;return 1;
}
static KByte *kr(uintptr_t reg,uint32_t id,size_t offset){
 KByte *r=(KByte *)reg;if(!r||id==UINT32_MAX||(id&0xffffff)>=ku(r+0x20))return 0;
 KByte *s=kp(r+0x18);if(!s)return 0;KByte *p=kp(s+(size_t)(id&0xffffff)*16+8);
 return p&&ku(p+offset)==id?p:0;
}
static KByte *k_slot(uintptr_t reg,uint32_t i,size_t offset){
 KByte *r=(KByte *)reg,*s=r?kp(r+0x18):0;if(!s||i>=ku(r+0x20))return 0;
 KByte *p=kp(s+(size_t)i*16+8);return p&&(ku(p+offset)&0xffffff)==i?p:0;
}
static uint64_t k_next(void){return __atomic_add_fetch(&k_version,1,__ATOMIC_RELAXED);}
static int k_fact(KBank *b,KByte *sp,KFact *out){
 if(!sp||!kp(sp))return 0;KByte *v=kp(sp);*out=(KFact){0};
 uint32_t type=ku(sp+0xb4),id;
 if(type==0)id=ku(sp-8);else if(type==1)id=ku(sp-0x68);else if(type==2)id=ku(sp-0x28);else return 0;
 uint32_t temp=0;uint32_t *(*ref)(KByte *,uint32_t *);
 ref=(void *)kp(v+0x58);if(!ref)return 0;uint32_t owner=*ref(sp,&temp);
 ref=(void *)kp(v+0x60);if(!ref)return 0;uint32_t controller=*ref(sp,&temp);
 KByte *(*parent)(KByte *)=(void *)kp(v+0x80);if(!parent)return 0;KByte *p=parent(sp);if(!p)return 0;
 uint32_t (*getid)(KByte *)=(void *)kp(v+0x100),(*gettype)(KByte *)=(void *)kp(v+0x128);
 if(!getid||!gettype)return 0;
 KByte *linked=kr(b->planets,ku(sp+0xc0),0x10);
 if(!linked)linked=kp(k_b.base+0x3359b88);if(!linked)return 0;
 /* The native filter may resolve its spatial reference; reject invalid tags
    rather than calling its assertion branch on an unrelated unused object. */
 KByte *lv=kp(linked+8);if(!lv||!kp(lv+8))return 0;
 unsigned char live=((unsigned char(*)(KByte *))kp(lv+8))(linked+8);
 /* Uncolonized bodies resolve to the invalid colony sentinel. The native
    predicate returns false before touching its absent spatial reference. */
 if(live&&(uint8_t)(kq(linked+0x10f8)>>32)==255)return 0;
 *out=(KFact){(uintptr_t)sp,(uintptr_t)v,(uintptr_t)p,(uintptr_t)linked,
 id,type,owner,controller,ku(p+0x1598),live&&k_b.filter(linked)!=0,getid(sp),gettype(sp)};
 return 1;
}
static int k_prepare(KBank *b,const KBank *old){
 KByte *w=kp(k_b.base+0x3359b98);if(!w||w[0xa0]!=1)return 0;
 uint32_t hours=ku(w+0xc0);if(hours<43800000u+2199u*8640u||hours>=43800000u+4001u*8640u)return 0;
 b->world=(uintptr_t)w;b->epoch=__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE);b->day=(hours-43800000u)/24u;
 b->systems=kq(k_b.base+0x335a398);b->planets=kq(k_b.base+0x335a388);
 b->objects=kq(k_b.base+0x335a360);b->countries=kq(k_b.base+0x335a1e8);
 if(!b->systems||!b->planets||!b->objects||!b->countries||!kp(w+0x750))return 0;
 b->system_count=ku((KByte *)b->systems+0x20);b->planet_count=ku((KByte *)b->planets+0x20);
 b->map_size=ku(kp(w+0x750)+0x10dc)+1u;
 uint32_t nc=ku((KByte *)b->countries+0x20);
 if(!b->map_size||b->map_size>K_SYSTEMS||b->system_count>K_SYSTEMS||b->planet_count>K_PLANETS||nc>K_COUNTRIES)return 0;
 int same=old->serial&&old->epoch==b->epoch&&old->world==b->world&&old->systems==b->systems&&old->planets==b->planets&&old->objects==b->objects&&old->countries==b->countries&&b->day>=old->day;
 b->serial=++k_serial;b->facts.n=0;
 for(uint32_t i=0;i<b->system_count;i++){
  KSystem *s=&b->systems_data[i];const KSystem *p=&old->systems_data[i];*s=(KSystem){0};
  KByte *obj=k_slot(b->systems,i,8);if(!obj)continue;
  s->serial=b->serial;s->object=(uintptr_t)obj;s->id=ku(obj+8);s->stations=ku(obj+0x57c);
  KByte *ids;uint32_t n;if(!k_array(obj,0x558,4,K_OBJECTS,&ids,&n))continue;
  if(n>(K_OBJECTS-b->facts.n/sizeof(KFact))||!k_reserve(&b->facts,b->facts.n+n*sizeof(KFact)))return 0;
  s->start=b->facts.n;s->count=n;s->valid=1;
  /* Do not call the engine's first-starbase query on an empty list. */
  KByte *stars;uint32_t ns;if(!k_array(obj,0x630,4,K_OBJECTS,&stars,&ns)||!ns){s->valid=0;continue;}
  s->special=k_b.special(obj)!=0;
  for(uint32_t j=0;j<n;j++){
   KFact *f=(KFact *)(b->facts.p+b->facts.n);*f=(KFact){0};
   KByte *o=kr(b->objects,ku(ids+j*4),0x18);
   if(!o||!k_fact(b,o+0x20,f))s->valid=0;
   b->facts.n+=sizeof(KFact);
  }
  if(same&&p->serial==old->serial&&s->valid&&p->valid&&s->object==p->object&&s->id==p->id&&s->special==p->special&&s->stations==p->stations&&s->count==p->count&&ke(b->facts.p+s->start,old->facts.p+p->start,n*sizeof(KFact)))s->version=p->version;
  else{s->version=k_next();k_inc(&k_stats.system_changes);}
 }
 for(uint32_t i=0;i<b->planet_count;i++){
  KPlanet *p=&b->planets_data[i];const KPlanet *q=&old->planets_data[i];*p=(KPlanet){0};
  KByte *obj=k_slot(b->planets,i,0x10);if(!obj)continue;
  p->serial=b->serial;p->object=(uintptr_t)obj;p->id=ku(obj+0x10);
  uint64_t spatial=kq(obj+0x10f8);if((uint8_t)(spatial>>32)==255)continue;
  p->valid=k_fact(b,k_b.spatial(spatial),&p->fact);
  if(same&&q->serial==old->serial&&p->valid&&q->valid&&p->object==q->object&&p->id==q->id&&ke(&p->fact,&q->fact,sizeof(KFact)))p->version=q->version;
  else{p->version=k_next();k_inc(&k_stats.planet_changes);}
 }
 for(uint32_t i=0;i<nc;i++){
  KSensor *s=&b->sensors[i];const KSensor *p=&old->sensors[i];s->valid=0;s->serial=b->serial;
  KByte *c=k_slot(b->countries,i,0x20);if(!c)continue;
  KByte *data;uint32_t n;if(!k_array(c,0x48,1,K_SYSTEMS,&data,&n)||!k_reserve(&s->bytes,n))continue;
  s->id=ku(c+0x20);s->object=(uintptr_t)c;
  int equal=same&&p->serial==old->serial&&p->valid&&p->id==s->id&&p->object==s->object&&p->bytes.n==n&&ke(data,p->bytes.p,n);
  kc(s->bytes.p,data,n);s->bytes.n=n;s->valid=1;
  if(equal)s->version=p->version;else{s->version=k_next();k_inc(&k_stats.sensor_changes);}
 }
 return b->epoch==__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE)&&b->world==kq(k_b.base+0x3359b98);
}
static int k_knowledge(KCountry *c,KByte *country,KWriter *w){
 uint32_t begin=w->n;KByte *data,*owner=kp(country+0x2f28),*known=kp(country+0x2cc8);uint32_t n;
 if(!owner||!known)return 0;
 kw32(w,ku(owner+0x80));kw64(w,kq(country+0x18));kw32(w,k_b.base[0x2a4320a]);
 if(!k_array(country,0x1e18,16,K_KEY_MAX/16,&data,&n))return 0;
 kw32(w,n);kw(w,data,n*16);
 if(!k_array(known,0x50,4,K_SYSTEMS,&data,&n))return 0;
 kw32(w,n);kw(w,data,n*4);if(!w->ok)return 0;
 uint32_t bytes=w->n-begin;
 if(c->knowledge.n!=bytes||!ke(c->knowledge.p,w->blob->p+begin,bytes)){
  if(!k_reserve(&c->knowledge,bytes))return 0;
  kc(c->knowledge.p,w->blob->p+begin,bytes);c->knowledge.n=bytes;c->knowledge_version=k_next();
 }
 return 1;
}
static int k_key(KBank *b,KCountry *c,KByte *country,KBlob *key){
 KWriter w={key,0,1};KByte *owner=kp(country+0x2f28);
 c->why=1;
 if(!owner||k_b.base[0x2a431fc]||(ku(owner+0x80)&(1u<<22)))return 0;
 KByte *v=kp(country+0x18);if(!v||!kp(v+8)||!((unsigned char(*)(KByte *))kp(v+8))(country+0x18))return 0;
 kw64(&w,b->epoch);kw64(&w,b->world);kw64(&w,(uintptr_t)country);kw32(&w,ku(country+0x20));kw32(&w,b->map_size);kw32(&w,ku(country+0x361c));
 c->why=2;if(!k_knowledge(c,country,&w))return 0;
 c->why=3;
 KByte *rows;uint32_t n;if(!k_array(country,0x3120,0x70,K_COUNTRIES,&rows,&n))return 0;kw32(&w,n);
 for(uint32_t i=0;i<n;i++){
  c->why=4;KByte *row=rows+i*0x70;uint32_t id=ku(row);KByte *other=kr(b->countries,id,0x20);
  /* Relations retain references to extinct countries. Match the engine's
     sentinel object instead of rejecting an otherwise valid empire. The
     original access predicate still decides whether that row contributes. */
  if(!other)other=kp(k_b.base+0x3358118);if(!other)return 0;
  kw32(&w,id);kw64(&w,(uintptr_t)other);uint32_t active=ku(other+0x1f88)&(1u<<11);kw32(&w,active);if(!active)continue;
  uint32_t access=8;if(other!=country)access=*k_b.access(other,&access,country)&8;kw32(&w,access);if(!access)continue;
  kw64(&w,kq(row+0x40));kw64(&w,kq(row+0x68));
  c->why=5;KByte *ids;uint32_t m;if(!k_array(other,0x3370,4,K_SYSTEMS,&ids,&m))return 0;kw32(&w,m);
  for(uint32_t j=0;j<m;j++){
   c->why=6;uint32_t sid=ku(ids+j*4),slot=sid&0xffffff;if(slot>=b->system_count)return 0;KSystem *s=&b->systems_data[slot];
   if(s->serial!=b->serial||!s->valid||s->id!=sid)return 0;kw32(&w,sid);kw64(&w,s->version);
  }
  c->why=7;if(!k_array(other,0x2bc8,4,K_PLANETS,&ids,&m))return 0;kw32(&w,m);
  for(uint32_t j=0;j<m;j++){
   c->why=8;uint32_t pid=ku(ids+j*4),slot=pid&0xffffff;if(slot>=b->planet_count)return 0;KPlanet *p=&b->planets_data[slot];
   if(p->serial!=b->serial||!p->valid||p->id!=pid)return 0;kw32(&w,pid);kw64(&w,p->version);
  }
 }
 /* Match the native preallocated wrapping-array ABI. It can contain no more
    than one pointer per registered country. The native implementation dedupes. */
 c->why=9;KByte *sources[K_COUNTRIES];KWrap a={(void *)(k_b.base+0x25835b0),sources,K_COUNTRIES,0,sources,1};
 k_b.sources(country,&a);
 if(a.p!=sources||a.n>K_COUNTRIES||!k_reserve(&c->sources,a.n*sizeof(uintptr_t)))return 0;
 KWriter sensors={&c->sensor_key[c->front^1],0,1};kw32(&sensors,a.n);
 for(uint32_t j=0;j<a.n;j++){
  c->why=10;KByte *p=sources[j];if(!p)return 0;uint32_t id=ku(p+0x20),slot=id&0xffffff;if(slot>=K_COUNTRIES)return 0;
  KSensor *s=&b->sensors[slot];if(s->serial!=b->serial||!s->valid||s->id!=id||s->object!=(uintptr_t)p)return 0;
  ((uintptr_t *)c->sources.p)[j]=(uintptr_t)p;
  kw32(&sensors,id);kw64(&sensors,s->version);
 }
 c->sources.n=a.n*sizeof(uintptr_t);
 c->why=11;key->n=w.n;return w.ok&&sensors.ok;
}
static KCountry *k_country(KBank *b,KByte *p){
 if(!b||!p)return 0;uint32_t id=ku(p+0x20),slot=id&0xffffff;
 if(slot>=K_COUNTRIES||kr(b->countries,id,0x20)!=p)return 0;return &k_countries[slot];
}
K134_API void knowledge134_sources(KByte *country,KWrap *out){
 KBank *b=__atomic_load_n(&k_active,__ATOMIC_ACQUIRE);KCountry *c=k_country(b,country);
 if(c&&c->active&&c->key_ready&&c->thread==k_b.thread()&&c->serial==b->serial){
  KBlob *base=&c->base[c->front^1];uint32_t n=ku(country+0x6c);
  if(n==b->map_size&&kp(country+0x60)&&k_reserve(base,n)){
   kc(base->p,kp(country+0x60),n);base->n=n;c->base_ready=1;
  }else c->base_ready=0;
  uint32_t count=c->sources.n/sizeof(uintptr_t);
  if(out&&out->p&&out->n==0&&out->cap>=count){kc(out->p,c->sources.p,c->sources.n);out->n=count;return;}
 }
 k_b.sources(country,out);
}
static int k_merge(KBank *b,KCountry *c){
 KBlob *old=&c->base[c->front],*out=&c->result[c->front^1],*base=&c->base[c->front^1];uint32_t n=b->map_size;
 if(old->n!=n||!k_reserve(out,n)||!k_reserve(base,n))return 0;
 kc(base->p,old->p,n);base->n=n;out->n=n;
 KBlob *before=&c->sensor_key[c->front],*after=&c->sensor_key[c->front^1];
 if(c->result[c->front].n==n&&before->n==after->n&&ke(before->p,after->p,after->n)){
  kc(out->p,c->result[c->front].p,n);return 1;
 }
 kc(out->p,old->p,n);
 for(uint32_t j=0;j<c->sources.n/sizeof(uintptr_t);j++){
  KByte *p=(KByte *)((uintptr_t *)c->sources.p)[j];uint32_t id=ku(p+0x20),slot=id&0xffffff;
  if(slot>=K_COUNTRIES)return 0;KSensor *s=&b->sensors[slot];
  if(!s->valid||s->serial!=b->serial||s->id!=id||s->object!=(uintptr_t)p)return 0;
  uint32_t m=s->bytes.n<n?s->bytes.n:n;
  max_sensor180(out->p,s->bytes.p,m);
 }
 return 1;
}
static void k_native_country(KCountry *c,KByte *p,KBank *b){
 uint32_t next=c->front^1,need=b->map_size;KBlob *out=&c->result[next];
 if(!k_reserve(out,need)){c->valid=0;k_b.country(p);return;}
 uint32_t before_add=ku(p+0x164),before_remove=ku(p+0x17c);
 KByte *engine=kp(p+0x60);uint32_t capacity=ku(p+0x68),count=ku(p+0x6c);
 int scratch=engine&&capacity>=need&&count<=capacity;
 if(scratch){*(KByte **)(p+0x60)=out->p;*(uint32_t *)(p+0x68)=out->cap;*(uint32_t *)(p+0x6c)=need;}
 c->base_ready=0;k_b.country(p);
 uint32_t actual=ku(p+0x6c);
 if(scratch){
  /* Eligibility and capacity were validated before the native call. No growth
     or release of this buffer is reachable on the guarded normal branch. */
  int valid=kp(p+0x60)==out->p&&actual==need&&ku(p+0x68)==out->cap;
  *(KByte **)(p+0x60)=engine;*(uint32_t *)(p+0x68)=capacity;*(uint32_t *)(p+0x6c)=valid?actual:count;
  if(!valid){c->valid=0;__atomic_store_n(&k_disabled,1,__ATOMIC_RELEASE);k_b.country(p);return;}
  kc(engine,out->p,actual);
 }else{
  if(actual!=need||!kp(p+0x60)){c->valid=0;return;}
  kc(out->p,kp(p+0x60),actual);
 }
 out->n=actual;
 c->valid=c->base_ready&&c->key_ready&&!before_add&&!before_remove&&!ku(p+0x164)&&!ku(p+0x17c)&&b->epoch==__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE);
 if(ku(p+0x164)!=before_add||ku(p+0x17c)!=before_remove)k_inc(&k_stats.actions);
 c->front=next;c->day=b->day;c->map_size=actual;
}
K134_API void knowledge134_country(KByte *country){
 if(omni136_try_country(country))return;
 if(OFF72){k_b.country(country);return;}
 KBank *b=__atomic_load_n(&k_active,__ATOMIC_ACQUIRE);KCountry *c=k_country(b,country);uint32_t zero=0;
 if(!c||!__atomic_compare_exchange_n(&c->busy,&zero,1,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED)){k_inc(&k_stats.fallback);k_b.country(country);return;}
 k_inc(&k_stats.countries);
 uint32_t id=ku(country+0x20);
 if(c->id!=id||c->object!=(uintptr_t)country||c->epoch!=b->epoch||b->day<c->day){c->valid=0;c->have_full=0;c->cells.n=0;c->knowledge.n=0;c->knowledge_version=k_next();}
 c->id=id;c->object=(uintptr_t)country;c->epoch=b->epoch;c->serial=b->serial;c->mode=__atomic_load_n(&k_mode,__ATOMIC_ACQUIRE);
 if(c->stats_serial!=b->serial){c->stats_serial=b->serial;c->system_calls=0;c->system_hits=0;c->system_misses=0;c->system_oracle=0;}
 c->thread=k_b.thread();c->active=1;c->force_full=!c->have_full||(!ku(country+0x361c)&&b->day-c->full_day>=360u);
 c->key_ready=!__atomic_load_n(&k_disabled,__ATOMIC_ACQUIRE)&&k_key(b,c,country,&c->key[c->front^1]);
 if(!c->key_ready){if(c->why<12)k_inc(&k_failures[c->why]);c->valid=0;c->active=0;k_inc(&k_stats.fallback);k_b.country(country);goto done;}
 uint32_t next=c->front^1;
 int hit=c->valid&&!c->force_full&&c->key[c->front].n==c->key[next].n&&ke(c->key[c->front].p,c->key[next].p,c->key[next].n)&&
  c->result[c->front].n==b->map_size&&ku(country+0x68)>=b->map_size&&kp(country+0x60)&&!ku(country+0x164)&&!ku(country+0x17c);
 if(hit)hit=k_merge(b,c);
 if(hit){
  k_inc(&k_stats.country_hits);
  if(c->mode==2){
   c->force_full=1;k_inc(&k_stats.oracle_checks);k_b.country(country);
   if(ku(country+0x6c)!=b->map_size||!ke(kp(country+0x60),c->result[next].p,b->map_size)||ku(country+0x164)||ku(country+0x17c)){
    k_inc(&k_stats.mismatches);__atomic_store_n(&k_disabled,1,__ATOMIC_RELEASE);c->valid=0;
   }
  }else{if(!ke(kp(country+0x60),c->result[next].p,b->map_size))kc(kp(country+0x60),c->result[next].p,b->map_size);*(uint32_t *)(country+0x6c)=b->map_size;}
  c->front=next;c->day=b->day;
 }else{
  if(c->force_full){k_inc(&k_stats.full_rebuilds);c->full_day=b->day;c->have_full=1;}else k_inc(&k_stats.dirty_rebuilds);
  k_native_country(c,country,b);
 }
done:
 c->active=0;__atomic_store_n(&c->busy,0,__ATOMIC_RELEASE);
}
K134_API void knowledge134_system(uintptr_t *ctx,uint32_t id){
 KBank *b=__atomic_load_n(&k_active,__ATOMIC_ACQUIRE);
 KByte *country=ctx?(KByte *)ctx[3]:0;KCountry *c=k_country(b,country);uint32_t slot=id&0xffffff;
 if(!c||ctx[0]!=(uintptr_t)(country+0x58)||!c->active||c->thread!=k_b.thread()||!c->key_ready||c->serial!=b->serial||slot>=b->system_count||slot>=b->map_size||__atomic_load_n(&k_disabled,__ATOMIC_ACQUIRE)){k_b.system(ctx,id);return;}
 c->system_calls++;
 KSystem *s=&b->systems_data[slot];if(!s->valid||s->serial!=b->serial||s->id!=id){k_b.system(ctx,id);return;}
 uint32_t bytes=b->system_count*sizeof(KCell);if(!k_reserve(&c->cells,bytes)){k_b.system(ctx,id);return;}
 if(c->cells.n<bytes){kz(c->cells.p+c->cells.n,bytes-c->cells.n);c->cells.n=bytes;}
 KCell *e=((KCell *)c->cells.p)+slot,key={0};key.version=s->version;key.knowledge=c->knowledge_version;key.system=id;key.partner=ku((void *)ctx[7]);
 for(uint32_t i=0;i<6;i++)key.flags[i]=*(uint8_t *)ctx[(uint32_t[]){1,2,4,5,6,1}[i]];
 uintptr_t *pair=(uintptr_t *)ctx[8];if(!pair||!pair[0]||!pair[1]){k_b.system(ctx,id);return;}
 key.flags[6]=*(uint8_t *)((uintptr_t *)pair[0])[1];key.flags[7]=*(uint8_t *)((uintptr_t *)pair[1])[1];
 KByte *map=kp((KByte *)ctx[0]+8);uint32_t add=ku(country+0x164),remove=ku(country+0x17c);
 int hit=!c->force_full&&e->valid&&ke(e,&key,offsetof(KCell,value));
 if(hit&&c->mode!=2){map[slot]=e->value;c->system_hits++;return;}
 if(hit)c->system_oracle++;else c->system_misses++;
 k_b.system(ctx,id);
 if(hit){
  c->system_hits++;
  if(map[slot]!=e->value||add!=ku(country+0x164)||remove!=ku(country+0x17c)){k_inc(&k_stats.mismatches);__atomic_store_n(&k_disabled,1,__ATOMIC_RELEASE);}
 }
 key.value=map[slot];key.valid=add==ku(country+0x164)&&remove==ku(country+0x17c);*e=key;
}
K134_API void knowledge134_phase(void *a,void *b,uint32_t n){
 uint32_t zero=0;if(!__atomic_compare_exchange_n(&k_busy,&zero,1,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED)){
  __atomic_store_n(&k_disabled,1,__ATOMIC_RELEASE);k_b.phase(a,b,n);return;
 }
 if(boundary169()){
  k_banks[0].serial=0;k_banks[1].serial=0;
  for(unsigned i=0;i<K_COUNTRIES;i++)k_countries[i].valid=0;
 }
 k_inc(&k_stats.phases);KBank *next=&k_banks[k_front^1],*old=&k_banks[k_front];
 int omitted=OFF72||omni136_skip_snapshot();
 int ready=!omitted&&!__atomic_load_n(&k_disabled,__ATOMIC_ACQUIRE)&&k_prepare(next,old);
 if(ready)__atomic_store_n(&k_active,next,__ATOMIC_RELEASE);else if(!omitted)k_inc(&k_stats.snapshot_failures);
 k_b.phase(a,b,n);__atomic_store_n(&k_active,0,__ATOMIC_RELEASE);
 if(ready){
  /* The engine has joined every task. Aggregate diagnostics here, avoiding a
     shared atomic cache line on every system visited by different workers. */
  uint64_t calls=0,hits=0,misses=0,oracle=0;
  for(uint32_t i=0;i<K_COUNTRIES;i++){KCountry *c=&k_countries[i];if(c->stats_serial==next->serial){calls+=c->system_calls;hits+=c->system_hits;misses+=c->system_misses;oracle+=c->system_oracle;}}
  __atomic_add_fetch(&k_stats.system_calls,calls,__ATOMIC_RELAXED);__atomic_add_fetch(&k_stats.system_hits,hits,__ATOMIC_RELAXED);
  __atomic_add_fetch(&k_stats.system_misses,misses,__ATOMIC_RELAXED);__atomic_add_fetch(&k_stats.oracle_checks,oracle,__ATOMIC_RELAXED);
 }
 if(ready)k_front^=1;else{k_banks[0].serial=0;k_banks[1].serial=0;}
 __atomic_store_n(&k_busy,0,__ATOMIC_RELEASE);
}
K134_API unsigned knowledge134_configure(const KBindings *b){
 if(k_configured||!b||b->version!=1||b->size!=sizeof(*b))return 0;
 const uintptr_t *p=(const uintptr_t *)((const KByte *)b+8);for(unsigned i=0;i<12;i++)if(!p[i])return 0;
 k_b=*b;k_configured=1;return 1;
}
K134_API unsigned knowledge134_mode(unsigned mode){
 if(mode<1||mode>2||__atomic_load_n(&k_busy,__ATOMIC_ACQUIRE)||__atomic_load_n(&k_disabled,__ATOMIC_ACQUIRE))return 0;
 __atomic_store_n(&k_mode,mode,__ATOMIC_RELEASE);return 1;
}
K134_API const KStats *knowledge134_stats(void){k_stats.bytes=__atomic_load_n(&k_bytes,__ATOMIC_ACQUIRE);return &k_stats;}
K134_API const uint64_t *knowledge134_failures(void){return k_failures;}

/* AI effective vision only. Actual sensor coverage/detection, diplomatic
 * permissions and survey state are engine-owned. No shared engine pointers,
 * background readers, timers or persistent object references are introduced. */
typedef struct {
 uint32_t version,size;
 KByte *base;
 void (*country)(KByte *);
 unsigned char (*fleet)(KByte *,KByte *,unsigned char);
 unsigned char (*cloaked)(KByte *,KByte *);
 void (*reserve)(KByte *,uint32_t);
 uint32_t *(*system)(uint32_t *,KByte *);
 void (*detect)(KByte *);
 void (*roster)(KByte *);
} OBindings;
typedef struct {uint64_t country_skips,snapshot_skips,control_refreshes;} OStats;
static OBindings o_b;static uint32_t o_ready;static OStats o_stats;
static KByte o_full[K_SYSTEMS];
static int o_live_country(KByte *c){
 KByte *w=kp(o_b.base+0x3359b98);
 return w&&w[0xa0]==1&&!o_b.base[0x339b42b]&&c&&
  kr(kq(o_b.base+0x335a1e8),ku(c+0x20),0x20)==c&&
  vs_known(c,0x18,8);
}
static int omni136_ai(KByte *c){return o_ready&&sight169()&&o_live_country(c)&&!ku(c+0x361c);}
static int omni136_try_country(KByte *c){
 if(!omni136_ai(c))return 0;
 KByte *def=kp(c+0x2f28),*w=kp(o_b.base+0x3359b98);
 if(!def||o_b.base[0x2a431fc]||(ku(def+0x80)&(1u<<22))||!kp(w+0x750))return 0;
 uint32_t n=ku(kp(w+0x750)+0x10dc)+1u;
 if(!n||n>K_SYSTEMS||ku(c+0x6c)>ku(c+0x68)||(!kp(c+0x60)&&ku(c+0x68)))return 0;
 /* Each country retains its own engine-allocated vector. The common source
  * is immutable and cannot leak into native sensor-sharing vectors at +40. */
 if(ku(c+0x68)<n)o_b.reserve(c+0x58,n);
 if(ku(c+0x68)<n||!kp(c+0x60))return 0;
 kc(kp(c+0x60),o_full,n);*(uint32_t *)(c+0x6c)=n;
 __atomic_add_fetch(&o_stats.country_skips,1,__ATOMIC_RELAXED);return 1;
}
static int omni136_skip_snapshot(void){
 if(!o_ready||!sight169())return 0;KByte *w=kp(o_b.base+0x3359b98),*r=kp(o_b.base+0x335a1e8);
 if(!w||w[0xa0]!=1||o_b.base[0x339b42b]||!r||!kp(r+0x18)||ku(r+0x20)>K_COUNTRIES)return 0;
 /* Human control is checked each phase, including observe/play and reload.
  * Unknown types can still use the original method without the134 snapshot. */
 for(uint32_t i=0;i<ku(r+0x20);i++){KByte *c=k_slot((uintptr_t)r,i,0x20);if(c&&ku(c+0x361c))return 0;}
 __atomic_add_fetch(&o_stats.snapshot_skips,1,__ATOMIC_RELAXED);return 1;
}
__declspec(dllexport) void omniscience136_country(KByte *c){
 if(!omni136_try_country(c))o_b.country(c);
}
/* A native cloak query always remains native when a human owns the target.
 * The detector map at +1768 is untouched, including native sharing/exceptions. */
__declspec(dllexport) unsigned char omniscience136_cloaked(KByte *f,KByte *c){
 if(omni136_ai(c)&&f&&vs_known(f,0x18,0x20)){
  KByte *owner=kr(kq(o_b.base+0x335a1e8),ku(f+0x448),0x20);
  if(omni136_ai(owner))return 0;
 }
 return o_b.cloaked(f,c);
}
__declspec(dllexport) unsigned char omniscience136_fleet(KByte *c,KByte *f,unsigned char arg){
 if(!omni136_ai(c)||!f||!vs_known(f,0x18,0x20))return o_b.fleet(c,f,arg);
 if(vs_i32(f+0x32c)<=vs_i32(f+0x1340)||(ku(f+0x1268)&0x20))return 0;
 KByte *owner=kr(kq(o_b.base+0x335a1e8),ku(f+0x448),0x20);
 if(!owner)return o_b.fleet(c,f,arg);
 if((ku(f+0x1268)&0x2000)&&!omni136_ai(owner))return o_b.fleet(c,f,arg);
 uint32_t sid=UINT32_MAX;o_b.system(&sid,f);
 KByte *s=kr(kq(o_b.base+0x335a398),sid,8);
 if(!s||!vs_known(s,0,8))return o_b.fleet(c,f,arg);
 return 1;
}
static void omni136_control(uint32_t before,uint32_t after){
 if(!o_ready||!sight169())return;
 uint32_t ids[2]={before,after};
 for(unsigned i=0;i<2;i++){
  KByte *c=kr(kq(o_b.base+0x335a1e8),ids[i],0x20);if(!o_live_country(c))continue;
  /* The native controller has completed its transfer before these calls.
   * Restoring human vision must not wait until tomorrow's country phase. */
  omniscience136_country(c);o_b.detect(c+0x1768);o_b.roster(c);
  __atomic_add_fetch(&o_stats.control_refreshes,1,__ATOMIC_RELAXED);
 }
}
__declspec(dllexport) unsigned omniscience136_configure(const OBindings *b){
 if(o_ready||!b||b->version!=1||b->size!=sizeof(*b))return 0;
 const uintptr_t *p=(const uintptr_t *)((const KByte *)b+8);
 for(unsigned i=0;i<8;i++)if(!p[i])return 0;
 o_b=*b;for(unsigned i=0;i<K_SYSTEMS;i++)o_full[i]=4;o_ready=1;return 1;
}
__declspec(dllexport) const OStats *omniscience136_stats(void){return &o_stats;}

/* 148. AI economic tables in community_diplomacy, sharing its load epoch.
 * Three economic parents, percentage and scaled additive consumers. No stored context,
 * live-object dereference from a worker, resource balance or building template.
 */
#include <stdint.h>
#include <stddef.h>
#define E138_API __declspec(dllexport)
#define E138_RESOURCES 128u
#define E149_WIDE 8192u
/* One generation and one producer per slot. Months with repeated
 * AI production and upkeep keys should not evict the price working set. */
#define PRICE153 16384u
#define CARRY153 65536u
#define E149_SMALL (PRICE153+CARRY153)
#define E149_WAYS 4u
#define E149_LIFE 30u
#define E149_WINDOW 0u
#define E138_SLOTS (E149_WIDE+E149_SMALL)
_Static_assert((PRICE153&(PRICE153-1))==0 && (CARRY153&(CARRY153-1))==0 &&
   E149_WAYS==4 && PRICE153%E149_WAYS==0 && CARRY153%E149_WAYS==0,"independent AI sets");
_Static_assert(E149_WINDOW<E149_LIFE && E149_LIFE<=360 && E149_WINDOW<=30,"lifetime");
#define E138_PROBES 8u
#define E138_LANES 64u
#define E138_CHUNK 16u
#define E138_CELLS (2*E138_RESOURCES+1)
#define E138_WORDS ((E138_CELLS+63)/64)
#define E138_YEAR 360u
#define E138_PREPARE 30u
typedef unsigned char E138Byte;
#define E138_P(p,o) (*(E138Byte **)((E138Byte *)(p)+(o)))
#define E138_U(p,o) (*(uint32_t *)((E138Byte *)(p)+(o)))
#define E138_Q(p,o) (*(uint64_t *)((E138Byte *)(p)+(o)))
typedef void (*E138Parent)(uint64_t,void *,void *,void *,int64_t,void *,void *,void *);
typedef void (*E138Scalar)(uint64_t,void *,void *,void *,uint64_t *,void *);
typedef void (*E138Resource)(uint64_t,void *,void *,void *,void *,uint64_t *,void *);
typedef void (*E138Flat)(uint64_t,void *,void *,void *,void *,int64_t,uint64_t *,void *);
typedef struct {E138Parent parent;E138Flat flat;E138Scalar scalar;E138Resource resource;} E138Group;
typedef struct {
    uint32_t version,size;
    E138Byte *base;
    uint32_t (*thread_id)(void);
    E138Group group[3];
} E138Bindings;
typedef struct {
    uintptr_t world,countries,resources,categories,country,category,definition,object,modifier;
    uint64_t epoch,control;
    uint64_t kind,scale;
    uint32_t country_id,resources_count,object_id,group;
} E138Key;
typedef struct {
    uint64_t present[E138_WORDS];
    uint32_t first_day,count,ready,nonzero172;
    uint64_t padding148;
} E138Bank;
_Static_assert(sizeof(E138Bank)==64,"bank mask metadata");
typedef struct {
    uint32_t busy,valid,active,last_day;
    uint64_t epoch146,control146;
    uint64_t generation;
    uint64_t producer;
    uint32_t producer_day,pad;
    uint64_t used;
} E138Entry;
_Static_assert(sizeof(E138Entry)==64,"one header per cache line");
typedef struct {E138Key key;uint32_t prepared_day,prepared_today;} E146Body;
typedef struct E138Stats E138Stats;
static const uint64_t zeros172[E138_CELLS];
typedef struct E138Frame {
    struct E138Frame *outer,**slot146;
    E138Byte *category,*context,*modifier,*country,*resource_db;
    uint64_t epoch,control;
    uint32_t count,cached,group,invalid148,nonzero172;const uint64_t *read172;MU *month_ref;
    int64_t scale;
    E138Entry *entry;
    const E138Key *key;
    uint64_t token;
    uint32_t day,cold,budget,used_cache;
    uint32_t captures,flats,resources;
    E138Stats *stats147;
    uint64_t values[E138_CELLS];
    uint64_t present[E138_WORDS],pending[E138_WORDS];
    uint64_t captured_values[E138_CELLS];
} E138Frame;
/* Different game workers frequently push and pop at the same time. */
typedef struct {_Alignas(64) uint32_t tid;uint32_t pad;E138Frame *frame;} E138Lane;
_Static_assert(sizeof(E138Lane)==64,"worker slot");
typedef struct E138Stats {
    uint64_t parents,eligible,cached,scalar_hits,resource_hits,prepared,published;
    uint64_t unsupported,contention,expired,discarded;
    uint64_t flat_hits,by_group[3],eligible_group[3],cached_group[3];
    uint64_t evicted,cold_fills,deadline_fills;
    uint64_t captured;
} E138Stats;
static E138Bindings e138;
static uint32_t e138_configured,e138_mode,e138_diagnostics=1;
static uint64_t e138_control_epoch=1;
static _Alignas(64) E138Entry e138_entries[E138_SLOTS];
static _Alignas(64) E146Body details146[E138_SLOTS];
static inline E146Body *detail146(E138Entry *e){return details146+(e-e138_entries);}
static _Alignas(64) E138Bank e138_banks[E149_WIDE][2];
/* Keep the small, frequently accessed prefix contiguous. On large
 * resource sets the value index selects the tail. No overlap between
 * sides or slots. Runs of eight never cross a mask word. */
static _Alignas(64) uint64_t first148[2][E149_WIDE][64];
/* Resource counts 1..31 only ever address cells 0..62. All other
 * supported counts use 8192 full-sized slots and masks. */
static _Alignas(64) uint64_t rest148[2][E149_WIDE][E138_CELLS-64];
static inline uint64_t *word148(const E138Bank *bank,unsigned w){
    size_t i=((uintptr_t)bank-(uintptr_t)e138_banks)/sizeof(E138Bank);
    return w?&rest148[i&1][i>>1][(w-1)*64]:first148[i&1][i>>1];
}
/* 149.1. No refresh window in the small class. While a producer is out
 * of the lock, readers can see only an expired set and must use native.
 * All inputs and masks are copied during a single critical section. No
 * stored game object, callback, or caller retains a pointer to a cell. */
_Static_assert(E149_WINDOW==0&&E149_LIFE==30,"reducing banks requires cold renewals");
#define E151_INLINE 6u
typedef struct {
    uint64_t present;
    uint32_t first_day,ready;
    uint64_t compact[E151_INLINE];
 } Small151;
_Static_assert(sizeof(Small151)==16+8*E151_INLINE,"small packet allocation");
static _Alignas(64) Small151 packets151[E149_SMALL];
static _Alignas(64) uint64_t values151[E149_SMALL][64-E151_INLINE];
static E138Lane e138_lanes[E138_LANES];
/* 147. Each registered lane has exactly one synchronous writer. Worker
 * statistics do not synchronize application state. Row zero preserves the
 * non-owner path and the infrequent fallback diagnostics. Only aligned
 * counters are exposed; no references or mutable game state are published. */
typedef union {_Alignas(64) E138Stats s;uint64_t words[32];} Row147;
_Static_assert(sizeof(E138Stats)==25*8 && sizeof(Row147)==256,"counter format 147");
static Row147 rows147[E138_LANES+1];
static Row147 aggregate147;
#define e138_stats (rows147[0].s)
static inline void add147(uint64_t *p,uint64_t n){
    uint64_t prior=__atomic_load_n(p,__ATOMIC_RELAXED);
    __atomic_store_n(p,prior+n,__ATOMIC_RELAXED);
}
static inline void inc147(uint64_t *p){
    if(__atomic_load_n(&e138_diagnostics,__ATOMIC_RELAXED))add147(p,1);
}
/* Diagnostic extension in the seven unused words of the same aligned
 * 256-byte row. The original 25-field aggregate and row stride are unchanged.
 * 25 invalidated victim, 26..28 live victims by group, 29 victim last used today,
 * 30 full-key repeat after 30 days, 31 impossible refresh suppressed.
 * Counters are local to the registering thread. No per-key trace is persisted. */
static inline void count148(E138Stats *s,unsigned index){
    if(s&&__atomic_load_n(&e138_diagnostics,__ATOMIC_RELAXED))
        add147(&((Row147 *)(void *)s)->words[index],1);
}
static void e138_inc(uint64_t *p){if(__atomic_load_n(&e138_diagnostics,__ATOMIC_RELAXED))__atomic_add_fetch(p,1,__ATOMIC_RELAXED);}
/* 148. Preserve the sliding window, hash and recency order of 147.1.
 * Eight consecutive slots touch two or three blocks of four.
 * Contention never waits. Only the block containing the selected slot is
 * retained on exit. The caller releases it before every native callback. */
typedef struct {_Alignas(64) uint32_t busy;uint64_t clock;} Block148;
_Static_assert(E138_PROBES==8 && E149_WIDE==8192 && sizeof(Block148)==64,"block geometry");
static Block148 blocks148[E149_WIDE/E138_PROBES+E149_SMALL/E149_WAYS];
static inline Block148 *group148(E138Entry *e){
    size_t i=(size_t)(e-e138_entries);
    return blocks148+(i<E149_WIDE ? i/E138_PROBES : E149_WIDE/E138_PROBES+(i-E149_WIDE)/E149_WAYS);
}
static inline int e138_lock(E138Entry *e){
    uint32_t zero=0;
    return __atomic_compare_exchange_n(&group148(e)->busy,&zero,1,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED);
}
static inline void e138_unlock(E138Entry *e){
    __atomic_store_n(&group148(e)->busy,0,__ATOMIC_RELEASE);
}

/* Disjoint eight-slot wide sets and four-slot small sets. A worker
   leases only its own set. Recency is compared only inside that set.
   Never wait for another worker and never observe a neighbor's clock. */
static inline void touch148(E138Entry *e){e->used=++group148(e)->clock;}
static uint64_t e138_mix(uint64_t x){x^=x>>30;x*=UINT64_C(0xbf58476d1ce4e5b9);x^=x>>27;x*=UINT64_C(0x94d049bb133111eb);return x^(x>>31);}
static uint32_t e138_hash(const E138Key *k){
    if(k->kind==UINT64_C(0x8000000000)&&!k->object_id&&k->scale==100000&&k->group==0)
        return (uint32_t)e138_mix(k->country_id^e138_mix(k->category)^e138_mix(k->definition)^
               e138_mix(k->object)^e138_mix(100000)^e138_mix(k->modifier)^e138_mix(UINT64_C(0x8000000000)));
    return (uint32_t)e138_mix(k->country_id^e138_mix(k->category)^e138_mix(k->definition)^e138_mix(k->object)^e138_mix(k->scale)^e138_mix(k->group)^e138_mix(k->modifier)^e138_mix(k->kind)^e138_mix(k->object_id));}
/* The key contains exactly 13 64-bit and four 32-bit fields and no
 * padding. Compare the first 112 bytes in pairs, then the final eight.
 * No assumed stack alignment and no read outside the complete key. */
_Static_assert(sizeof(E138Key)==120&&offsetof(E138Key,group)==116,"key layout");
static inline int e138_same(const E138Key *a,const E138Key *b){
    typedef uint64_t Pair148 __attribute__((vector_size(16)));
    Pair148 mismatch={0,0};
    for(unsigned i=0;i<7;i++){
        Pair148 x,y;
        __builtin_memcpy(&x,(const unsigned char *)a+16*i,16);
        __builtin_memcpy(&y,(const unsigned char *)b+16*i,16);
        mismatch|=x^y;
    }
    return !(mismatch[0]|mismatch[1])&&a->object_id==b->object_id&&a->group==b->group;
}
_Static_assert(E138_LANES==64,"thread id bucket width");
static __attribute__((always_inline)) inline E138Lane *e138_lane(void){
    uint32_t tid=e138.thread_id(),start=(tid*UINT32_C(2654435761))>>26;
    if(!tid)return 0;
    E138Lane *direct=e138_lanes+start;
    if(__atomic_load_n(&direct->tid,__ATOMIC_ACQUIRE)==tid)return direct;
    for(unsigned i=0;i<4;i++){
        E138Lane *l=&e138_lanes[(start+i)&(E138_LANES-1)];
        uint32_t owner=__atomic_load_n(&l->tid,__ATOMIC_ACQUIRE);
        if(owner==tid)return l;
        if(!owner&&__atomic_compare_exchange_n(&l->tid,&owner,tid,0,__ATOMIC_ACQ_REL,__ATOMIC_RELAXED))return l;
    }
    return 0;
}
static int e138_bare(E138Byte *c){
    return c&&E138_P(c,0)==e138.base+0x255ddb8&&E138_P(c,0x30)==c&&E138_P(c,0x40)==c&&
      !E138_P(c,0x48)&&!E138_P(c,0x50)&&!E138_P(c,0x58)&&!E138_P(c,0x60)&&
      E138_P(c,0x70)==e138.base+0x25294c8&&E138_P(c,0x78)==c+0x88&&E138_Q(c,0x80)==4&&
      !*(uint16_t *)(c+0x168);
}
static E138Byte *e138_object(size_t registry,uint32_t id,size_t id_offset){
    E138Byte *db=E138_P(e138.base,registry);uint32_t i=id&0xffffffu;
    if(id==UINT32_MAX||!db||i>=E138_U(db,0x20)||!E138_P(db,0x18))return 0;
    E138Byte *p=E138_P(E138_P(db,0x18),(size_t)i*16+8);
    return p&&E138_U(p,id_offset)==id?p:0;
}
/* b007e0/de4540 are lazy CREATE-or-find operations. Admission must never
 * invoke them: even a shadow lookup on a worker could create a colony.
 * Read the existing association, checking both full IDs and the reverse link. */
static E138Byte *e138_existing_colony(uint64_t kind,uint32_t id){
    if(kind!=2&&kind!=8)return 0;
    unsigned tag=kind==8;
    E138Byte *spatial=e138_object(tag?0x335a1c8:0x335a360,id,0x18);
    if(!spatial)return 0;
    E138Byte *carrier=spatial+(tag?0x40:0x20);
    E138Byte *colony=e138_object(0x335a388,E138_U(carrier,0xc0),0x10);
    if(!colony||E138_U(colony,0x10f8)!=id||colony[0x10fc]!=tag)return 0;
    return colony;
}
static E138Byte *e138_owner(E138Byte *colony){
    if(!colony||colony==E138_P(e138.base,0x3359b88))return 0;
    unsigned tag=colony[0x10fc];if(tag>1)return 0;
    E138Byte *spatial=e138_object(tag?0x335a1c8:0x335a360,E138_U(colony,0x10f8),0x18);
    if(!spatial)return 0;
    E138Byte *carrier=spatial+(tag?0x40:0x20),*vft=E138_P(carrier,0);
    if(!vft||E138_U(carrier,0xc0)!=E138_U(colony,0x10))return 0;
    uint32_t id;
    if(!tag){
        if(E138_P(vft,0x58)!=e138.base+0x2c99d0)return 0;
        id=E138_U(carrier,0xb0);
    }else{
        if(E138_P(vft,0x58)!=e138.base+0x1cad70)return 0;
        E138Byte *owner_record=e138_object(0x3357ba0,E138_U(carrier,0xa18),0x30);
        if(!owner_record)return 0;
        id=E138_U(owner_record,0x44c);
    }
    return e138_object(0x335a1e8,id,0x20);
}
static int e138_key(unsigned group,int64_t scale,E138Byte *category,E138Byte *context,E138Byte *modifier,
                    void *tooltip,E138Key *k,uint32_t *day){
    if(!e138_configured||tooltip||!category||!modifier||e138.base[0x339b42b]||!e138_bare(context))return 0;
    uint64_t kind=E138_Q(context,8);uint32_t object_id=E138_U(context,0x10);
    if(E138_Q(context,0x14)||E138_U(context,0x24)!=UINT32_MAX)return 0;
    int recipe=kind==UINT64_C(0x8000000000);
    if(recipe?(!E138_Q(context,0x1c)||object_id):E138_Q(context,0x1c)!=0)return 0;
    E138Byte *from=E138_P(context,0x38);
    if(!e138_bare(from)||E138_P(from,0x38)!=from||E138_Q(from,8)!=4||E138_Q(from,0x14)||
       E138_Q(from,0x1c)||E138_U(from,0x24)!=UINT32_MAX)return 0;
    E138Byte *world=E138_P(e138.base,0x3359b98),*countries=E138_P(e138.base,0x335a1e8);
    E138Byte *resources=E138_P(e138.base,0x3357ad8),*categories=E138_P(e138.base,0x3357ad0);
    if(!world||world[0xa0]!=1||!countries||!resources||!categories)return 0;
    uint32_t id=E138_U(from,0x10),index=id&0xffffffu,n=E138_U(resources,0x64),cat=E138_U(category,8);
    if(id==UINT32_MAX||index>=E138_U(countries,0x20)||!n||n>E138_RESOURCES||cat>=E138_U(categories,0x64))return 0;
    E138Byte *slots=E138_P(countries,0x18),*defs=E138_P(categories,0x58);
    if(!slots||!defs||!E138_P(resources,0x58)||E138_P(defs,(size_t)cat*8)!=category)return 0;
    E138Byte *country=E138_P(slots,(size_t)index*16+8);
    if(!country||E138_U(country,0x20)!=id||E138_U(country,0x361c))return 0;
    E138Byte *object=country,*colony=0;
    if(kind==4){if(object_id!=id)return 0;}
    else if(kind==0x20){
        object=e138_object(0x335a1d0,object_id,0x10);if(!object)return 0;
        colony=e138_object(0x335a388,E138_U(object,0x1a8),0x10);
    }else if(kind==UINT64_C(0x10000000000)){
        object=colony=e138_object(0x335a388,object_id,0x10);
    }else if(kind==2||kind==8){
        colony=e138_existing_colony(kind,object_id);object=colony;
    }else if(!recipe)return 0;
    if(!recipe&&kind!=4){
        if(!colony||colony==E138_P(e138.base,0x3359b88)||
           e138_object(0x335a388,E138_U(colony,0x10),0x10)!=colony||e138_owner(colony)!=country)return 0;
    }
    if(modifier!=country+0x3670&&(!colony||modifier!=colony+0x170)&&
       (kind!=0x20||modifier!=object+0x68))return 0;
    k->world=(uintptr_t)world;k->countries=(uintptr_t)countries;k->resources=(uintptr_t)resources;
    k->categories=(uintptr_t)categories;k->country=(uintptr_t)country;k->category=(uintptr_t)category;
    k->definition=E138_Q(context,0x1c);k->country_id=id;k->resources_count=n;
    k->kind=kind;k->object=(uintptr_t)object;k->object_id=object_id;
    k->modifier=(uintptr_t)modifier;k->group=group;k->scale=(uint64_t)scale;
    k->epoch=__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE);
    k->control=__atomic_load_n(&e138_control_epoch,__ATOMIC_ACQUIRE);
    *day=E138_U(world,0xc4);return 1;
}
static int e138_current(const E138Key *k){
    if(!(k->epoch==__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE)&&
      k->control==__atomic_load_n(&e138_control_epoch,__ATOMIC_ACQUIRE)&&
      k->world==(uintptr_t)E138_P(e138.base,0x3359b98)&&
      ((E138Byte *)k->world)[0xa0]==1&&!e138.base[0x339b42b]&&
      k->countries==(uintptr_t)E138_P(e138.base,0x335a1e8)&&
      k->resources==(uintptr_t)E138_P(e138.base,0x3357ad8)&&
      k->categories==(uintptr_t)E138_P(e138.base,0x3357ad0)&&
      k->resources_count==E138_U((E138Byte *)k->resources,0x64)&&
      E138_P((E138Byte *)k->resources,0x58)&&
      e138_object(0x335a1e8,k->country_id,0x20)==(E138Byte *)k->country&&
      !E138_U((E138Byte *)k->country,0x361c)))return 0;
    if(k->kind==4||k->kind==UINT64_C(0x8000000000))return 1;
    E138Byte *object=(E138Byte *)k->object,*colony=object;
    if(k->kind==0x20){
        if(e138_object(0x335a1d0,k->object_id,0x10)!=object)return 0;
        colony=e138_object(0x335a388,E138_U(object,0x1a8),0x10);
    }
    if((k->kind==2||k->kind==8)&&e138_existing_colony(k->kind,k->object_id)!=colony)return 0;
    return colony&&e138_object(0x335a388,E138_U(colony,0x10),0x10)==colony&&
      e138_owner(colony)==(E138Byte *)k->country;
}
/* The original caller can return without a coefficient request. Retain
 * only the date of that observation, as in 147.1. No cell is valid merely
 * because a parent ran. Real calls in the meantime remain native. */
enum { E148_BUILDING=0, E148_VALUES=1, E148_NO_DEMAND=2 };
static int e138_fresh(const E138Bank *b,uint32_t day,unsigned life){return b->ready&&day>=b->first_day&&day-b->first_day<life;}
static int e138_has(const uint64_t *bits,unsigned cell){return (bits[cell/64]>>(cell%64))&1u;}
static void e138_mark(uint64_t *bits,unsigned cell){bits[cell/64]|=UINT64_C(1)<<(cell%64);}
static void e138_clear(E138Bank *bank){
    bank->count=bank->ready=bank->nonzero172=0;
    for(unsigned i=0;i<E138_WORDS;i++)bank->present[i]=0;
}
static int e138_covers(const uint64_t *next,const uint64_t *active){
    for(unsigned i=0;i<E138_WORDS;i++)if((next[i]&active[i])!=active[i])return 0;
    return 1;
}
static E138Entry *chooseWide149(const E138Key *key,uint32_t day,E138Stats *stats,uint32_t hash,int *hit){
    uint32_t start=hash&(E149_WIDE-E138_PROBES),tag=hash|1u;
    E138Entry *first=e138_entries+start,*chosen=0;
    if(!e138_lock(first)){e138_inc(&e138_stats.contention);return 0;}
    for(unsigned i=0;i<E138_PROBES;i++){
        E138Entry *e=first+i;
        if(e->producer&&(e->epoch146!=key->epoch||e->control146!=key->control||e->producer_day!=day))e->producer=0;
        if(e->valid==tag&&e138_same(&detail146(e)->key,key)){
            if(day>=e->last_day&&day-e->last_day==E138_PREPARE)count148(stats,30);
            *hit=1;touch148(e);return e;
        }
    }
    for(unsigned i=0;i<E138_PROBES;i++){
        E138Entry *e=first+i;
        if(e->producer)continue;
        if(!e->valid||e->epoch146!=key->epoch||e->control146!=key->control||day<e->last_day){chosen=e;break;}
        if(!chosen||e->used<chosen->used)chosen=e;
    }
    if(!chosen){e138_unlock(first);e138_inc(&e138_stats.contention);}
    return chosen;
}

/* Nonblocking single-set placement for small registries. A successful
 * hit touches the slot before returning it, as does the wide path. */
static E138Entry *chooseSmall149(const E138Key *key,uint32_t day,E138Stats *stats,uint32_t hash,int *hit){
    if(key->group>=3)return 0;
    uint32_t start=E149_WIDE+(key->group?PRICE153+(hash&(CARRY153-E149_WAYS)):(hash&(PRICE153-E149_WAYS))),tag=hash|1u;
    E138Entry *first=e138_entries+start,*chosen=0;
    if(!e138_lock(first)){e138_inc(&e138_stats.contention);return 0;}
    for(unsigned i=0;i<E149_WAYS;i++){
        E138Entry *e=first+i;
        if(e->valid==tag&&e138_same(&detail146(e)->key,key)){
            if(e->producer&&(e->epoch146!=key->epoch||e->control146!=key->control||e->producer_day!=day))e->producer=0;
            if(day>=e->last_day&&day-e->last_day==E138_PREPARE)count148(stats,30);
            *hit=1;touch148(e);return e;
        }
    }
    for(unsigned i=0;i<E149_WAYS;i++){
        E138Entry *e=first+i;
        if(e->producer&&(e->epoch146!=key->epoch||e->control146!=key->control||e->producer_day!=day))e->producer=0;
        if(e->producer)continue;
        if(!e->valid||e->epoch146!=key->epoch||e->control146!=key->control||day<e->last_day){chosen=e;break;}
        if(!chosen||e->used<chosen->used)chosen=e;
    }
    if(!chosen){
        e138_unlock(first);e138_inc(&e138_stats.contention);return 0;
    }
    return chosen;
}
static E138Entry *find148(const E138Key *key,uint32_t day,E138Stats *stats){
    uint32_t hash=e138_hash(key),tag=hash|1u;
    int small=key->resources_count<=31,hit=0;
    E138Entry *chosen=small?chooseSmall149(key,day,stats,hash,&hit):chooseWide149(key,day,stats,hash,&hit);
    if(!chosen)return 0;
    if(small!=((size_t)(chosen-e138_entries)>=E149_WIDE)){
        e138_unlock(chosen);inc147(&stats->discarded);return 0;
    }
    if(hit)return chosen;
    if(chosen->valid){
        if(stats)inc147(&stats->evicted);else e138_inc(&e138_stats.evicted);
        if(chosen->epoch146!=key->epoch||chosen->control146!=key->control||day<chosen->last_day)
            count148(stats,25);
        else{
            count148(stats,26+detail146(chosen)->key.group);
            if(day==chosen->last_day)count148(stats,29);
        }
    }
    detail146(chosen)->key=*key;
    chosen->epoch146=key->epoch;chosen->control146=key->control;
    chosen->valid=tag;chosen->active=0;chosen->last_day=day;
    if(small)packets151[chosen-e138_entries-E149_WIDE].ready=0;
    else for(unsigned j=0;j<2;j++)e138_clear(&e138_banks[chosen-e138_entries][j]);
    detail146(chosen)->prepared_today=0;detail146(chosen)->prepared_day=day;chosen->producer=0;
    touch148(chosen);return chosen;
}
static __attribute__((always_inline)) inline void e138_copy(E138Frame *frame,const E138Bank *bank,uint32_t n){
    if(bank->ready!=E148_VALUES||!bank->count)return;
    if(!bank->nonzero172){
        for(unsigned w=0;w<E138_WORDS;w++)frame->present[w]=bank->present[w];
        frame->read172=zeros172;frame->cached=1;return;
    }
    /* Scalar=0 and resources lie entirely within [0,2*n]. */
    frame->present[0]=bank->present[0];
    /* Scalar and a few resource adjustments form most price hits. */
    if(n<=31){
        uint64_t bits=bank->present[0];uint64_t *src=word148(bank,0);
        if(bits&1){frame->values[0]=src[0];bits^=1;}
        while(bits){
            unsigned i=(unsigned)__builtin_ctzll(bits);
            if((bits>>i&255u)==255u){
                __builtin_memcpy(frame->values+i,src+i,64);
                bits&=~(UINT64_C(255)<<i);
            }else{
                frame->values[i]=src[i];bits&=bits-1;
            }
        }
        frame->cached=1;return;
    }
    for(unsigned i=1;i<E138_WORDS;i++)frame->present[i]=bank->present[i];
    for(unsigned w=0;w<=2*n/64;w++){
        uint64_t bits=bank->present[w];
        if(bits==UINT64_MAX && w<4){
            uint64_t *src=word148(bank,w);
            for(unsigned a=0;a<64;a+=8)__builtin_memcpy(frame->values+64*w+a,src+a,64);
            continue;
        }
        while(bits){
            unsigned i=w*64+(unsigned)__builtin_ctzll(bits);
            if(((bits>>(i&63u))&255u)==255u){
                __builtin_memcpy(frame->values+i,word148(bank,w)+(i&63u),8*sizeof(uint64_t));
                bits&=~(UINT64_C(255)<<(i&63u));
            }else{
                frame->values[i]=word148(bank,w)[i&63u];bits&=bits-1;
            }
        }
    }
    frame->cached=1;
}
/* Called while owning the four-way set. E138Entry.generation is never
 * reset on eviction. A late commit must match both generation and key. */
/* Only a complete, verified zero flat vector can use this tag.
 * The demand mask is still authoritative. No resource/scalar bit is
 * inferred and a published tag never extends itself on a reader hit. */
enum { ZERO_FLAT150=3 };
#define FLAT150 UINT64_C(0x7ffffff0000000)
/* Each engine worker owns its E138Frame for the parent callback. No work
   waits on another thread. Before taking a shared lease compact the native
   observations into the private scratch (cold frames cannot serve old data).
   A missing bit is not a zero. Discarding an unpublished draft is safe. */
enum { ZERO_PACKET172=4 };
/* 180: only contiguous demand is eligible for the bulk path. The shift
 * is bounded by the validated small-class mask (highest valid cell 62).
 * Entries keep the original mask, packing, freshness and ownership rules. */
static inline unsigned dense180(uint64_t bits,unsigned *first){
    if(!bits)return 0;
    unsigned lo=(unsigned)__builtin_ctzll(bits);
    uint64_t run=bits>>lo;
    if(run<255 || (run&(run+1)) || (bits>>63))return 0;
    *first=lo;
    return 64u-(unsigned)__builtin_clzll(run);
}
/* Constant-sized chunks avoid a dependency on an external memcpy. Never
 * read past the actual run, and never cross compact/tail packet storage. */
static inline void copy180(uint64_t *to,const uint64_t *from,unsigned n){
    while(n>=8){__builtin_memcpy(to,from,64);to+=8;from+=8;n-=8;}
    if(n&4){__builtin_memcpy(to,from,32);to+=4;from+=4;}
    if(n&2){__builtin_memcpy(to,from,16);to+=2;from+=2;}
    if(n&1)*to=*from;
}
static inline unsigned prepare172(E138Frame *frame){
    /* Each actual capture ORs nonzero172. Only a cold small packet ever
     * reaches this code. An all-zero vector still publishes its exact mask. */
    if(!frame->nonzero172)return 0;
    uint64_t bits=frame->pending[0],any=0;
    if(frame->group==2){
        unsigned first,n=dense180(bits,&first);
        if(n){copy180(frame->values,frame->captured_values+first,n);return n;}
    }
    unsigned n=0;
    while(bits){
        unsigned cell=(unsigned)__builtin_ctzll(bits);
        uint64_t v=frame->captured_values[cell];
        frame->values[n++]=v;any|=v;
        bits&=bits-1;
    }
    return any ? n : 0;
}
static inline void publish172(E138Entry *e,E138Frame *frame,unsigned n){
    size_t idx=(size_t)(e-e138_entries)-E149_WIDE;
    Small151 *p=packets151+idx;
    uint64_t bits=frame->pending[0];
    const unsigned same=(p->ready==E148_VALUES && p->present==bits);
    /* A valid token covers the whole key including generation, resource DB,
       rule set and scale. Never compare stale cells on key or mask change. */
    if(n){
        unsigned i=0;
        for(;i<n && i<E151_INLINE;i++)
            if(!same || p->compact[i]!=frame->values[i])p->compact[i]=frame->values[i];
        for(;i<n;i++){
            uint64_t *to=values151[idx]+(i-E151_INLINE);
            if(!same || *to!=frame->values[i])*to=frame->values[i];
        }
    }
    p->present=bits;p->first_day=frame->day;
    p->ready=n?E148_VALUES:(!bits?E148_NO_DEMAND:
        ((bits==FLAT150 && frame->group && frame->count==27)?ZERO_FLAT150:ZERO_PACKET172));
    inc147(&frame->stats147->published);
}

static inline void access151(E138Entry *e,uint32_t day,E138Frame *frame){
    size_t idx=(size_t)(e-e138_entries)-E149_WIDE;
    Small151 *packet=packets151+idx;
    if(day<e->last_day){
        packet->ready=0;e->producer=0;inc147(&frame->stats147->discarded);
    }
    e->last_day=day;
    if(e->producer&&e->producer_day!=day)e->producer=0;
    /* Forecast by persistence from the last native observation. A hit
     * never renews it, including on the following month's first visit.
     * The owner, mode, resources, epoch, date and demand checks stay live. */
    /* 159. Raw AI estimates only. Never renew on a hit. Wide tables
     * retain their former policy. Owner, full ID, mask and epoch gates
     * still run. These values never issue a payment to the treasury. */
    const uint32_t deadline=1800u;
    if(packet->ready&&day>=packet->first_day&&day-packet->first_day<deadline){
        if(packet->ready==E148_NO_DEMAND){e138_unlock(e);return;}
        uint64_t bits=packet->present;
        if(packet->ready==ZERO_PACKET172){
            frame->present[0]=bits;
            e138_unlock(e);
            /* Only the copied mask is used after release. */
            frame->read172=zeros172;
            frame->cached=1;return;
        }
        if(packet->ready==ZERO_FLAT150){
            if(frame->count!=27||!frame->group||bits!=FLAT150){
                packet->ready=0;e138_unlock(e);return;
            }
            frame->present[0]=bits;
            frame->read172=zeros172;
            frame->cached=1;e138_unlock(e);return;
        }
        frame->present[0]=bits;
        /* Dense upkeep snapshots are commonly one vector of flat cells.
         * Copy directly from the packed representation while the same
         * set is locked. No stale address survives the unlock. */
        if(frame->group==2){
            unsigned first,n=dense180(bits,&first);
            if(n){
                __builtin_memcpy(frame->values+first,packet->compact,sizeof(packet->compact));
                copy180(frame->values+first+E151_INLINE,values151[idx],n-E151_INLINE);
                frame->cached=1;e138_unlock(e);return;
            }
        }
        unsigned j=0;
        while(bits&&j<E151_INLINE){
            unsigned i=(unsigned)__builtin_ctzll(bits);
            frame->values[i]=packet->compact[j++];bits&=bits-1;
        }
        if(bits){
            uint64_t *src=values151[idx];
            j=0;
            do{
                unsigned i=(unsigned)__builtin_ctzll(bits);
                frame->values[i]=src[j++];bits&=bits-1;
            }while(bits);
        }
        frame->cached=1;e138_unlock(e);return;
    }
    inc147(&frame->stats147->expired);
    if(!e->producer){
        inc147(packet->ready?&frame->stats147->deadline_fills:&frame->stats147->cold_fills);
        frame->pending[0]=0;frame->cold=1;frame->entry=e;
        if(!++e->generation)++e->generation;
        frame->token=e->generation;
        e->producer=frame->token;e->producer_day=day;
    }
    e138_unlock(e);
}

/* Predict from actual AI price/production/upkeep observations only.
   Values expire after their destination month. No forecast feeds another. */
#define M_CAP 4096
typedef struct {
    E138Key key;
    MQ bits[E138_WORDS],values[E138_CELLS];MU zero;
} MRow;
static int m_prepare(MRow *r,MU day){
    (void)day;MU count=0;MQ any=0;uint16_t index[E138_CELLS];
    /* Production and price vectors still use the same worker, ownership,
       exact mask and original arithmetic. A single packed run can be
       relocated in reverse without materializing a list of positions. */
    if(r->key.resources_count<=31){
        unsigned first,n=dense180(r->bits[0],&first);
        if(n){
            if(first+n>2*r->key.resources_count+1)return 0;
            for(MU w=1;w<E138_WORDS;w++)if(r->bits[w])return 0;
            for(MU j=n;j--;){
                MQ value=r->values[j];any|=value;r->values[first+j]=value;
            }
            r->zero=(any==0);return 1;
        }
    }
    /* A full wide upkeep request is already in final order. Keep the
       background validation and zero detection, avoiding the index array
       and the reverse self-copy. Only complete, in-range masks qualify. */
    if(r->key.group==2&&r->key.resources_count>31&&r->key.resources_count<=E138_RESOURCES){
        MU n=2*r->key.resources_count+1,w=n/64;
        if(r->bits[w]==((UINT64_C(1)<<(n&63))-1)){
            MU i=0;
            while(i<w&&r->bits[i]==UINT64_MAX)i++;
            if(i==w){
                for(i=w+1;i<E138_WORDS;i++)if(r->bits[i])return 0;
                for(i=0;i<n;i++)any|=r->values[i];
                r->zero=(any==0);return 1;
            }
        }
    }
    for(MU w=0;w<E138_WORDS;w++){
        MQ bits=r->bits[w];
        while(bits){
            MU idx=w*64+__builtin_ctzll(bits);bits&=bits-1;
            if(count>=E138_CELLS||idx>r->key.resources_count*2)return 0;
            index[count]=(uint16_t)idx;any|=r->values[count++];
        }
    }
    r->zero=(any==0);
    /* Unpack in reverse. The destination of element j is always >=j.
       The presence bits are the only authority for absent resources. */
    if(any)for(MU j=count;j--;)r->values[index[j]]=r->values[j];
    return count!=0;
}
/* MRow contains only copied data. Slots cannot be reused until the old
   callback relinquishes ownership. Empty -> filling -> queued -> working
   -> published -> leased -> published. No wait on simulation threads. */
enum { MFree=0, MUse=1, MQueued=2, MReady=3, MBanks=M_CAP*2, MLanes=4 };
_Static_assert(M_CAP>=128 && !(M_CAP&(M_CAP-1)) && M_CAP<=8192,"monthly bounds");
typedef struct {
    /* Private row. Align the row, not each of its four scalar fields.
       Keep the identity and the ownership word on the same cache line. */
    _Alignas(64) MU state;
    MU month,tag,day;
    MQ world,epoch;
    MRow row;
} MCell;
typedef struct { _Alignas(64) MQ dirty,parts[MBanks/(64*MLanes)]; MU running; } MLane;
static MCell m_cells[MBanks];
static MLane m_lanes[MLanes];
/* 181. A compact, advisory directory avoids acquiring a large row when the
 * requested month/hash is absent. A match is never authoritative. Readers
 * still lease the row, compare the complete key and validate the generation.
 * The tag is written before the Ready/Queued release and may outlive a
 * declined submission. Such a stale match costs only a failed lookup. */
static _Alignas(64) MQ m_index181[MBanks];
static inline MQ m_stamp181(MU month,MU tag){return ((MQ)(month+1)<<32)|tag;}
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

MX MQ *month173_epoch(void){return op_configured?&op_epoch:0;}
static inline MU m_ehash(const E138Key *k){
    return m_hash(k->country_id^((MQ)k->object_id<<21)^k->category^(k->modifier<<7)^k->definition^((MQ)k->group<<53)^k->scale);
}
/* Hard's M146, M039 only. One independent secondary location for a small
 * fully known packet rejected by a different primary owner. This is a
 * bounded reserve. No price or production slot is ever displaced. All
 * fields copied from a key are identity tokens, never dereferenced.
 * A reserve hit expires with its original destination month. */
enum { MReserve181=1024, MRest181=2*MReserve181 };
typedef struct {
    _Alignas(64) MU state;
    MU month,tag,day;
    E138Key key;
    MQ bits,values[63];
    MU zero;
} MSaved181;
static MSaved181 m_saved181[MRest181];
static _Alignas(64) MQ m_hint181[MRest181];
static inline MU m_slot181(MU month,MU tag){
    return (month&1)*MReserve181+((tag>>12)&(MReserve181-1));
}
/* A contiguous vector needs no pack followed by a worker-side expansion.
 * The case of a full flat vector plus sparse scalar/resource coefficients
 * also has a known destination. Never read unrequested prefix cells. */
static inline int m_direct181(const E138Frame *f,MU *first,MU *len){
    if(f->group!=2 || f->count>31 || !f->count)return 0;
    MQ bits=f->pending[0];
    if(!bits || (bits>>(2*f->count+1)))return 0;
    *first=*len=0;
    if(!f->nonzero172)return 1;
    *len=dense180(bits,first);
    if(*len)return 1;
    if(f->count<8 || (bits>>(f->count+1))!=((UINT64_C(1)<<f->count)-1))return 0;
    *first=f->count+1;*len=f->count;
    return 1;
}
static inline void m_copy181(MQ *out,const E138Frame *f,MU first,MU len){
    if(!len)return;
    copy180(out+first,f->captured_values+first,len);
    MQ prefix=f->pending[0]&((UINT64_C(1)<<first)-1);
    while(prefix){
        MU i=__builtin_ctzll(prefix);prefix&=prefix-1;
        out[i]=f->captured_values[i];
    }
}
static void m_save181(const E138Frame *f,const MNow *n,MU tag,MU first,MU len){
    MU month=n->month+1,idx=m_slot181(month,tag);
    MSaved181 *p=m_saved181+idx;
    MU state=MLOAD(p->state);
    if((state!=MFree&&state!=MReady)||!m_take(&p->state,state))return;
    if(state==MReady&&p->month==month&&p->key.epoch==n->epoch&&
       p->key.world==n->world&&p->day<=n->day){
        MSTORE(p->state,MReady);return;
    }
    p->month=month;p->day=n->day;p->tag=tag;p->key=*f->key;
    p->bits=f->pending[0];p->zero=!len;
    m_copy181(p->values,f,first,len);
    MSTORE(m_hint181[idx],m_stamp181(month,tag));
    m_inc(0);m_inc(1);MSTORE(p->state,MReady);
}
static int m_restore181(E138Frame *f,const E138Key *key,const MNow *n,MU tag){
    MU idx=m_slot181(n->month,tag);
    if(MLOAD(m_hint181[idx])!=m_stamp181(n->month,tag))return 0;
    MSaved181 *p=m_saved181+idx;
    MU state=MLOAD(p->state);
    if(state<MReady||state>=MReady+1024||
       !__atomic_compare_exchange_n(&p->state,&state,state+1,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED))return 0;
    if(p->month!=n->month||p->day>=n->day||p->tag!=tag||!e138_same(&p->key,key)){
        __atomic_fetch_sub(&p->state,1,__ATOMIC_RELEASE);return 0;
    }
    f->present[0]=p->bits;
    for(MU w=1;w<E138_WORDS;w++)f->present[w]=0;
    if(p->zero){
        f->read172=zeros172;__atomic_fetch_sub(&p->state,1,__ATOMIC_RELEASE);
    }else{
        f->read172=p->values;f->month_ref=&p->state;
    }
    f->cached=1;m_inc(3);return 1;
}
/* Ready + number of readers. No locks or waiting around a game call.
   Nested reads are independent. Producers accept only unleased cells.
   An interrupted parent can at worst lose the slot, never reuse live data. */
static inline void m_eend(E138Frame *f){
    if(f->month_ref){
        __atomic_fetch_sub(f->month_ref,1,__ATOMIC_RELEASE);
        f->month_ref=0;
    }
}
static int m_eget(E138Key *k,E138Frame *f){
    MNow n;if(!m_now(&n)||k->epoch!=n.epoch||k->world!=n.world)return 0;
    MU tag=m_ehash(k);MCell *c=m_at(n.month,tag);
    MQ stamp=MLOAD(m_index181[c-m_cells]);
    if(stamp!=m_stamp181(n.month,tag)){
        if(k->group==2&&k->resources_count<=31&&(MU)(stamp>>32)==n.month+1)
            return m_restore181(f,k,&n,tag);
        return 0;
    }
    MU state=MLOAD(c->state);
    if(state<MReady||state>=MReady+1024||
       !__atomic_compare_exchange_n(&c->state,&state,state+1,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED))return 0;
    f->month_ref=&c->state;
    const MRow *r=&c->row;
    if(c->month!=n.month||c->tag!=tag||c->epoch!=n.epoch||c->world!=n.world||
       c->day>=n.day||!e138_same(&r->key,k)){m_eend(f);return 0;}
    for(MU w=0;w<E138_WORDS;w++)f->present[w]=r->bits[w];
    if(r->zero){f->read172=zeros172;m_eend(f);}
    else f->read172=r->values;
    m_inc(3);f->cached=1;return 1;
}
static void m_eput(const E138Frame *f){
    const E138Key *k=f->key;MNow n;
    if(!k->resources_count||k->resources_count>E138_RESOURCES||
       k->resources_count!=f->count||k->group!=f->group||k->group>2)return;
    if(!m_now(&n)||k->epoch!=n.epoch||k->world!=n.world)return;
    MU tag=m_ehash(k),first,len;
    MCell *c=m_offer(&n,tag);
    if(!c){
        if(m_direct181(f,&first,&len)){
            MQ stamp=MLOAD(m_index181[m_at(n.month+1,tag)-m_cells]);
            if((MU)(stamp>>32)==n.month+2&&(MU)stamp!=tag)
                m_save181(f,&n,tag,first,len);
        }
        return;
    }
    MRow *r=&c->row;r->key=*k;MU count=0;
    if(m_direct181(f,&first,&len)){
        r->bits[0]=f->pending[0];r->zero=!len;
        for(MU w=1;w<E138_WORDS;w++)r->bits[w]=0;
        m_copy181(r->values,f,first,len);
        MSTORE(m_index181[c-m_cells],m_stamp181(n.month+1,tag));
        m_inc(0);m_inc(1);MSTORE(c->state,MReady);return;
    }
    if(k->resources_count<=31&&(len=dense180(f->pending[0],&first))!=0){
        if(first+len>2*k->resources_count+1){MSTORE(c->state,MFree);return;}
        r->bits[0]=f->pending[0];
        for(MU w=1;w<E138_WORDS;w++)r->bits[w]=0;
        copy180(r->values,f->captured_values+first,len);
        MSTORE(m_index181[c-m_cells],m_stamp181(n.month+1,tag));
        m_send(c);return;
    }
    for(MU w=0;w<E138_WORDS;w++){
        MQ bits=r->bits[w]=(w<=2*k->resources_count/64?f->pending[w]:0);
        if(k->group==2&&bits==UINT64_MAX&&(w+1)*64<=2*k->resources_count+1&&
           count<=E138_CELLS-64&&w<E138_CELLS/64){
            copy180(r->values+count,f->captured_values+w*64,64);count+=64;continue;
        }
        while(bits){
            MU idx=w*64+__builtin_ctzll(bits);bits&=bits-1;
            if(count==E138_CELLS||idx>2*k->resources_count){MSTORE(c->state,MFree);return;}
            r->values[count++]=f->captured_values[idx];
        }
    }
    if(count){
        MSTORE(m_index181[c-m_cells],m_stamp181(n.month+1,tag));m_send(c);
    }else MSTORE(c->state,MFree);
}

static void e138_table(E138Key *key,uint32_t day,E138Frame *frame){
    const unsigned life=key->resources_count<=31?E149_LIFE:E138_YEAR;
    const unsigned window=key->resources_count<=31?E149_WINDOW:E138_PREPARE;
    frame->month_ref=0;frame->entry=0;frame->token=0;frame->key=key;frame->day=day;
    frame->read172=frame->values;frame->nonzero172=frame->cold=frame->budget=frame->used_cache=frame->invalid148=0;
    if(m_base&&m_eget(key,frame))return;
    E138Entry *e=find148(key,day,frame->stats147);if(!e)return;
    /* find148 verified that the slot belongs to this resource class. */
    if(key->resources_count<=31){access151(e,day,frame);return;}
    if(day<e->last_day){
        for(unsigned j=0;j<2;j++)e138_clear(&e138_banks[e-e138_entries][j]);
        e->producer=0;inc147(&frame->stats147->discarded);
    }
    e->last_day=day;
    /* A lost nonblocking commit, exception or interrupted producer must not
     * reserve a slot forever. Tokens reject any late result after this reset. */
    if(e->producer&&e->producer_day!=day)e->producer=0;
    E138Bank *active=&e138_banks[e-e138_entries][e->active],*next=&e138_banks[e-e138_entries][e->active^1];
    if(active->ready&&day>=active->first_day&&day-active->first_day<life-window){
        e138_copy(frame,active,key->resources_count);e138_unlock(e);return;
    }
    /* A complete bank may wait for a sparse caller beyond the preparation
     * window. Only unfinished builds have their own coherence deadline. */
    if(next->count&&(day<next->first_day||day-next->first_day>=
       (next->ready?life:window+1))){
        e138_clear(next);e->producer=0;inc147(&frame->stats147->discarded);
    }
    int fresh=e138_fresh(active,day,life);
    if(!fresh&&next->ready){
        e->active^=1;active=&e138_banks[e-e138_entries][e->active];next=&e138_banks[e-e138_entries][e->active^1];
        e138_clear(next);fresh=e138_fresh(active,day,life);inc147(&frame->stats147->published);
    }
    if(fresh)e138_copy(frame,active,key->resources_count);else inc147(&frame->stats147->expired);
    int prepare=!active->ready||!fresh||day-active->first_day>=life-window;
    if(!prepare||next->ready||e->producer){e138_unlock(e);return;}
    /* A cold or expired packet learns from this parent's real helper calls.
     * There is no speculative resource scan and no extra cold helper work. */
    if(!fresh){
        if(next->count)inc147(&frame->stats147->discarded);
        e138_clear(next);next->first_day=day;frame->cold=1;
        inc147(active->ready?&frame->stats147->deadline_fills:&frame->stats147->cold_fills);
    }else{
        if(detail146(e)->prepared_day!=day){
            detail146(e)->prepared_day=day;detail146(e)->prepared_today=0;
        }
        /* Count the OLD demand still missing. A fresh, active cell
         * requires one refresh budget unit. Even a daily visitor cannot
         * cover a larger mask before expiry. Never change the native path
         * for unobserved values, extend the year or publish partial data. */
        const unsigned remaining=life-(day-active->first_day);
        if(remaining*E138_CHUNK<active->count){
            unsigned need=0;
            for(unsigned w=0;w<E138_WORDS;w++)
                need+=(unsigned)__builtin_popcountll(active->present[w]&~next->present[w]);
            if(need>remaining*E138_CHUNK){
                count148(frame->stats147,31);
                e138_unlock(e);return;
            }
        }
        if(!next->count)next->first_day=day;
        frame->budget=E138_CHUNK-detail146(e)->prepared_today;
        detail146(e)->prepared_today=E138_CHUNK; /* reserve before releasing the lock */
    }
    frame->pending[0]=next->present[0];
    if(key->resources_count>31)
        for(unsigned i=1;i<E138_WORDS;i++)frame->pending[i]=next->present[i];
    frame->entry=e;/* Generation belongs to this slot for its entire lifetime, including
       eviction, day rewind and control changes. Zero is never a producer. */
    if(!++e->generation)++e->generation;
    frame->token=e->generation;
    e->producer=frame->token;e->producer_day=day;e138_unlock(e);
}
static __attribute__((always_inline)) inline void e138_capture(E138Frame *frame,unsigned cell,uint64_t value,int extra){
    if(!frame||!frame->token||e138_has(frame->pending,cell))return;
    frame->captured_values[cell]=value;frame->nonzero172|=value!=0;e138_mark(frame->pending,cell);
    if(!extra&&__atomic_load_n(&e138_diagnostics,__ATOMIC_RELAXED))frame->captures++;
}
static __attribute__((always_inline)) inline int e138_refresh(E138Frame *frame,unsigned cell){
    if(__builtin_expect(!frame->budget,1)||!frame->token||e138_has(frame->pending,cell))return 0;
    if(!__atomic_load_n(&e138_mode,__ATOMIC_ACQUIRE))return 0;
    frame->budget--;inc147(&frame->stats147->prepared);return 1;
}
static void e138_commit(E138Frame *frame){
    E138Entry *e=frame->entry;
    if(!e||!frame->token)return;
    unsigned prepared=0;
    if(frame->count<=31 && frame->cold && !frame->invalid148)prepared=prepare172(frame);
    if(!e138_lock(e))return;
    int forecast=0;
    if(e->producer==frame->token){
        e->producer=0;
        const E138Key *k=frame->key;
        if(((frame->count<=31)==((size_t)(e-e138_entries)>=E149_WIDE))&&!frame->invalid148&&e138_same(&detail146(e)->key,k)&&e138_current(k)&&
           E138_U((E138Byte *)k->world,0xc4)==frame->day&&
           E138_Q(frame->context,8)==k->kind&&E138_U(frame->context,0x10)==k->object_id&&
           E138_Q(frame->context,0x1c)==k->definition&&
           E138_P(frame->context,0x38)&&E138_U(E138_P(frame->context,0x38),0x10)==k->country_id){
            if(frame->count<=31){
                if(frame->cold)publish172(e,frame,prepared);
                e138_unlock(e);
                if(m_base&&frame->cold)m_eput(frame);
                return;
            }
            forecast=frame->cold;
            E138Bank *active=&e138_banks[e-e138_entries][e->active],*next=&e138_banks[e-e138_entries][e->active^1];
            for(unsigned w=0;w<=2*frame->count/64;w++){
                /* Only this token could append to the inactive bank.
                 * Previously present bits have no value in this frame. */
                uint64_t bits=frame->pending[w]&~next->present[w];
                if(!bits)continue;
                next->nonzero172|=frame->nonzero172;
                next->count+=(unsigned)__builtin_popcountll(bits);
                next->present[w]|=bits;
                /* Copies only initialized cells. Each iteration copies a
                 * consecutive group of eight or a single sparse value.
                 * The final word may have only one bit. */
                while(bits){
                    unsigned shift=(unsigned)__builtin_ctzll(bits);
                    unsigned cell=w*64+shift;
                    if((bits>>shift&255u)==255u){
                        uint64_t *at=word148(next,w)+shift;
                        const uint64_t *from=frame->captured_values+cell;
                        uint64_t delta=0;
                        for(unsigned u=0;u<8;u++)delta|=at[u]^from[u];
                        if(delta)__builtin_memcpy(at,from,8*sizeof(uint64_t));
                        bits&=~(UINT64_C(255)<<shift);
                    }else{
                        uint64_t *at=word148(next,w)+shift;
                        if(*at!=frame->captured_values[cell])*at=frame->captured_values[cell];
                        bits&=bits-1;
                    }
                }
            }
            /* A cold packet contains every cell observed in a full original
             * parent invocation. Warm packets cover the old demand mask before
             * publication; incomplete refreshes never leak to readers. */
            next->ready=(frame->cold||e138_covers(next->present,active->present))?
                        (next->count?E148_VALUES:E148_NO_DEMAND):E148_BUILDING;
            if(next->ready&&!e138_fresh(active,frame->day,frame->count<=31?E149_LIFE:E138_YEAR)){
                e->active^=1;e138_clear(&e138_banks[e-e138_entries][e->active^1]);inc147(&frame->stats147->published);
            }
        }
    }
    e138_unlock(e);
    if(m_base&&forecast)m_eput(frame);
}
E138_API unsigned economy138_configure(const E138Bindings *b){
    if(e138_configured||!b||b->version!=3||b->size!=sizeof(*b)||!b->base||!b->thread_id)return 0;
    for(unsigned i=0;i<3;i++)if(!b->group[i].parent||!b->group[i].flat||!b->group[i].scalar||!b->group[i].resource)return 0;
    e138=*b;e138_configured=1;return 1;
}
E138_API unsigned economy138_mode(unsigned mode){
    if(mode>1)return 0;__atomic_add_fetch(&e138_control_epoch,1,__ATOMIC_ACQ_REL);
    __atomic_store_n(&e138_mode,mode,__ATOMIC_RELEASE);return 1;
}
E138_API unsigned economy138_diagnostics(unsigned on){if(on>1)return 0;__atomic_store_n(&e138_diagnostics,on,__ATOMIC_RELEASE);return 1;}
static void economy138_control(uint32_t before,uint32_t after){
    if(before!=after)__atomic_add_fetch(&e138_control_epoch,1,__ATOMIC_ACQ_REL);
}
/* Preserve totals and field order on each diagnostic call. As before,
 * a consistent snapshot requires quiescence. Observers sample 147 rows
 * directly and fold off the game threads without a callback. */
E138_API const E138Stats *economy138_stats(void){
    for(unsigned c=0;c<25;c++){
        uint64_t v=0;
        for(unsigned j=0;j<=E138_LANES;j++)v+=__atomic_load_n(&rows147[j].words[c],__ATOMIC_RELAXED);
        __atomic_store_n(&aggregate147.words[c],v,__ATOMIC_RELAXED);
    }
    return &aggregate147.s;
}
E138_API const Row147 *economy147_rows(void){return rows147;}
E138_API unsigned economy138_memory(void){return sizeof(packets151)+sizeof(values151)+sizeof(blocks148)+sizeof(rows147)+sizeof(aggregate147)+sizeof(e138_entries)+sizeof(details146)+sizeof(first148)+sizeof(rest148)+sizeof(e138_banks)+sizeof(e138_lanes);}
static __attribute__((noinline)) void e138_active180(unsigned group,uint64_t unused,void *category,void *context,void *modifier,
                               int64_t scale,void *produced,void *multipliers,void *tooltip){
    E138Lane *lane=e138_configured?e138_lane():0;
    E138Stats *st=lane?&rows147[1+(lane-e138_lanes)].s:0;
    if(st){inc147(&st->parents);inc147(&st->by_group[group]);}
    else{e138_inc(&e138_stats.parents);e138_inc(&e138_stats.by_group[group]);}
    E138Frame frame;frame.month_ref=0;frame.flats=frame.resources=frame.captures=0;frame.cached=0;frame.entry=0;frame.token=0;frame.outer=lane?lane->frame:0;
    if(lane)lane->frame=0; /* Recursive unsupported parents cannot inherit a bank. */
    E138Key key;uint32_t day;
    if(!(plain169&(OFFBIT37<<group))&&lane&&e138_key(group,scale,category,context,modifier,tooltip,&key,&day)){
        frame.stats147=st;inc147(&st->eligible);inc147(&st->eligible_group[group]);
        frame.category=category;frame.context=context;frame.modifier=modifier;
        frame.country=(E138Byte *)key.country;frame.resource_db=(E138Byte *)key.resources;
        frame.count=key.resources_count;frame.epoch=key.epoch;frame.control=key.control;
        frame.group=group;frame.scale=scale;
        e138_table(&key,day,&frame);
        if((frame.cached||frame.token)&&e138_current(&key)&&E138_U((E138Byte *)key.world,0xc4)==day){frame.slot146=&lane->frame;lane->frame=&frame;}
    }else if(st)inc147(&st->unsupported);else e138_inc(&e138_stats.unsupported);
    e138.group[group].parent(unused,category,context,modifier,scale,produced,multipliers,tooltip);
    if(lane)lane->frame=frame.outer;
    /* Flush local helper totals once, even on a lost publication. Recursive
       parents have independent frames. No thread-local registry to drain. */
    if(frame.captures)add147(&st->captured,frame.captures);
    if(frame.flats)add147(&st->flat_hits,frame.flats);
    if(frame.resources)add147(&st->resource_hits,frame.resources);
    m_eend(&frame);
    if(frame.entry)e138_commit(&frame);
}
/* Do not allocate an E138Frame, touch the lane registry, build keys, or
 * queue any forecast while M036 is off. A reentrant toggle changes the
 * control epoch before new readers can reuse a frame from the old mode.
 * The active path still clears the outer frame for unsupported groups.
 * The counter ABI is unchanged. Parent totals count active requests. */
static inline void e138_parent(unsigned group,uint64_t unused,void *category,void *context,void *modifier,
                               int64_t scale,void *produced,void *multipliers,void *tooltip){
    if(!__atomic_load_n(&e138_mode,__ATOMIC_ACQUIRE)){
        e138.group[group].parent(unused,category,context,modifier,scale,produced,multipliers,tooltip);
        return;
    }
    e138_active180(group,unused,category,context,modifier,scale,produced,multipliers,tooltip);
}
static __attribute__((always_inline)) inline E138Frame *e138_frame(unsigned group,void *category,void *context,void *modifier,void *tooltip){
    if(!__atomic_load_n(&e138_mode,__ATOMIC_ACQUIRE)||!e138_configured||tooltip)return 0;
    E138Lane *lane=e138_lane();E138Frame *f=lane?lane->frame:0;
    return f&&!f->invalid148&&f->group==group&&f->category==category&&f->context==context&&f->modifier==modifier&&
      f->epoch==__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE)&&
      f->control==__atomic_load_n(&e138_control_epoch,__ATOMIC_ACQUIRE)&&
      f->resource_db==E138_P(e138.base,0x3357ad8)&&E138_P(f->resource_db,0x58)&&
      f->count==E138_U(f->resource_db,0x64)&&!E138_U(f->country,0x361c)?f:0;
}
/* Valid only for the current helper invocation. A game callback can
 * reenter a different parent or reset the world. Check the original stack
 * top and every mutable guard again. The immutable call arguments were
 * checked at entry and cannot be changed by a nested parent. There is no
 * entry to this check with a frame copied from a foreign worker. */
static inline int same146(const E138Frame *f){
    return f&&!f->invalid148&&*f->slot146==f&&
      f->epoch==__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE)&&
      f->control==__atomic_load_n(&e138_control_epoch,__ATOMIC_ACQUIRE)&&
      f->key->world==(uintptr_t)E138_P(e138.base,0x3359b98)&&
      E138_U((E138Byte *)f->key->world,0xc4)==f->day&&
      !E138_U(f->country,0x361c);
}
/* An extra native callback can reenter a different scope. Keep a changed
 * frame out of the remainder of this invocation, including publication. */
static int renewed148(E138Frame *f){
    if(same146(f)&&e138_current(f->key)&&
       __atomic_load_n(&e138_mode,__ATOMIC_ACQUIRE))return 1;
    f->invalid148=1;
    return 0;
}
static __attribute__((always_inline)) inline int e138_cached(E138Frame *f,unsigned cell){
    /* e138_frame already checked the mode on entry. Refreshes and all
       three consumers check again just before use, including on reentry. */
    return f&&f->cached&&e138_has(f->present,cell);
}
static __attribute__((always_inline)) inline void e138_hit(E138Frame *f,uint64_t *counter){
    if(__atomic_load_n(&e138_diagnostics,__ATOMIC_RELAXED)){
        if(counter==&e138_stats.flat_hits)f->flats++;
        else if(counter==&e138_stats.resource_hits)f->resources++;
        else add147(&f->stats147->scalar_hits,1);
    }
    if(!f->used_cache){
        f->used_cache=1;inc147(&f->stats147->cached);inc147(&f->stats147->cached_group[f->group]);
    }
}
static __attribute__((always_inline)) inline void e138_scalar(unsigned group,uint64_t unused,void *category,void *context,void *modifier,uint64_t *out,void *tooltip){
    E138Frame *f=e138_frame(group,category,context,modifier,tooltip);
    if(e138_cached(f,0)){
        if(e138_refresh(f,0)){
            uint64_t value=0;e138.group[group].scalar(unused,category,context,modifier,&value,tooltip);
            if(renewed148(f))e138_capture(f,0,value,1);
        }
        if(same146(f)&&__atomic_load_n(&e138_mode,__ATOMIC_ACQUIRE)){
            *out+=f->read172[0];e138_hit(f,&e138_stats.scalar_hits);return;
        }
    }
    if(!f||!f->token){e138.group[group].scalar(unused,category,context,modifier,out,tooltip);return;}
    uint64_t before=*out;
    e138.group[group].scalar(unused,category,context,modifier,out,tooltip);
    if(same146(f))e138_capture(f,0,*out-before,0);
}
static __attribute__((always_inline)) inline void e138_resource(unsigned group,uint64_t unused,void *category,void *context,void *resource,void *modifier,uint64_t *out,void *tooltip){
    E138Frame *f=e138_frame(group,category,context,modifier,tooltip);unsigned cell=0;
    if(f&&resource){
        uint32_t id=E138_U(resource,8);
        if(id<f->count&&E138_P(E138_P(f->resource_db,0x58),(size_t)id*8)==resource)cell=id+1;
    }
    if(!cell)f=0;
    if(e138_cached(f,cell)){
        if(e138_refresh(f,cell)){
            uint64_t value=0;e138.group[group].resource(unused,category,context,resource,modifier,&value,tooltip);
            if(renewed148(f))e138_capture(f,cell,value,1);
        }
        if(same146(f)&&__atomic_load_n(&e138_mode,__ATOMIC_ACQUIRE)){
            *out+=f->read172[cell];e138_hit(f,&e138_stats.resource_hits);return;
        }
    }
    if(!f||!f->token){e138.group[group].resource(unused,category,context,resource,modifier,out,tooltip);return;}
    uint64_t before=*out;
    e138.group[group].resource(unused,category,context,resource,modifier,out,tooltip);
    if(same146(f))e138_capture(f,cell,*out-before,0);
}
static __attribute__((always_inline)) inline void e138_flat(unsigned group,uint64_t unused,void *category,void *context,void *resource,void *modifier,int64_t scale,uint64_t *out,void *tooltip){
    E138Frame *f=e138_frame(group,category,context,modifier,tooltip);unsigned cell=0;
    if(f&&resource&&f->scale==scale){
        uint32_t id=E138_U(resource,8);
        if(id<f->count&&E138_P(E138_P(f->resource_db,0x58),(size_t)id*8)==resource)cell=f->count+id+1;
    }
    if(!cell)f=0;
    if(e138_cached(f,cell)){
        if(e138_refresh(f,cell)){
            uint64_t value=0;e138.group[group].flat(unused,category,context,resource,modifier,scale,&value,tooltip);
            if(renewed148(f))e138_capture(f,cell,value,1);
        }
        if(same146(f)&&__atomic_load_n(&e138_mode,__ATOMIC_ACQUIRE)){
            *out+=f->read172[cell];e138_hit(f,&e138_stats.flat_hits);return;
        }
    }
    if(!f||!f->token){e138.group[group].flat(unused,category,context,resource,modifier,scale,out,tooltip);return;}
    uint64_t before=*out;
    e138.group[group].flat(unused,category,context,resource,modifier,scale,out,tooltip);
    if(same146(f))e138_capture(f,cell,*out-before,0);
}
#define E138_EXPORTS(suffix,index) \
 E138_API void economy138_parent##suffix(uint64_t u,void*c,void*x,void*m,int64_t s,void*p,void*v,void*t){e138_parent(index,u,c,x,m,s,p,v,t);} \
 E138_API void economy138_scalar##suffix(uint64_t u,void*c,void*x,void*m,uint64_t*o,void*t){e138_scalar(index,u,c,x,m,o,t);} \
 E138_API void economy138_resource##suffix(uint64_t u,void*c,void*x,void*r,void*m,uint64_t*o,void*t){e138_resource(index,u,c,x,r,m,o,t);} \
 E138_API void economy138_flat##suffix(uint64_t u,void*c,void*x,void*r,void*m,int64_t s,uint64_t*o,void*t){e138_flat(index,u,c,x,r,m,s,o,t);}
E138_EXPORTS(,0)
E138_EXPORTS(_production,1)
E138_EXPORTS(_upkeep,2)

/* 160.0, single-player laboratory. Each real CalcProduces invocation contributes
 * ONCE to its caller's budget, never to the stockpile. Original objects, upkeep,
 * UpdateResources and the game's own task barrier stay in place. */
#define P160_GROUPS 23u
#define P160_LIMIT 2048u
#define P160_CELLS 16384u
#define P160_TOTAL (UINT64_C(192)<<20)
#define P160_DAYS 360u
typedef void (*P160Phase)(void *,L119Vec *);
typedef void (*P160Producer)(void *,L119Accum *,uintptr_t,uintptr_t);
typedef void (*P160Task)(void *,void *);
typedef int (*P160Submit)(P160Task,void *,void *);
enum { P160_EMPTY, P160_RUNNING, P160_READY, P160_FAILED };
typedef struct {
    /* All pointers inside this capture refer to one private allocation.
     * No engine callbacks, world, player, source or vector vtables. */
    L119Capture copy;
    L119Free release; void *heap; uint64_t bytes;
    uint32_t status,n;
    L119Cell cells[P160_CELLS];
} P160Job;
typedef struct {
    uint32_t busy,active,count,last,valid;
    L119Key key;
    uint32_t id[P160_LIMIT],human[P160_LIMIT];
    uint8_t mask[P160_LIMIT];
    uint16_t eligible[P160_LIMIT];uint32_t eligible_n;
    L119Accum view[P160_LIMIT];
    P160Phase phase; P160Producer work;
    uint64_t cold,warm,late,pass,rejected,posted,paid;
    P160Job job;
} P160State;
static P160State p160_all[P160_GROUPS];
static P160Submit p160_submit;
static UByte *p160_base;
static uint64_t p160_reserved;
L119_API unsigned production160_configure(UByte *base,void *const *targets,P160Submit submit,unsigned count){
    if(!base||!targets||!submit||p160_base||count!=P160_GROUPS||!l119_api.original||
       (void *)l119_api.world!=base+0x3359b98||(void *)l119_api.ids!=base+0x2aca000||
       (void *)l119_api.id_count!=base+0x2aca00c||(void *)l119_api.resources!=base+0x3357ad8||
       (void *)l119_api.categories!=base+0x3357ad0||l119_api.profiling!=base+0x339b42b)return 0;
    for(unsigned i=0;i<2*count;i++)if(!targets[i])return 0;
    for(unsigned i=0;i<count;i++){
        p160_all[i].phase=(P160Phase)targets[2*i];
        p160_all[i].work=(P160Producer)targets[2*i+1];
    }
    p160_base=base;p160_submit=submit;return 1;
}
static int shared_play161(UByte *b,L119Key *key){
    UByte *app=UP(b,0x335a3d8);
    return app&&!app[0x180]&&!b[0x33502e0]&&!b[0x2a431f3]&&!b[0x2a43205]&&b[0x2a431f2]&&
        UP(b,0x335a1e8)&&*l119_api.ids&&*l119_api.id_count&&l119_key(key)&&key->resources_count&&key->categories_count;
}
static uint32_t shared_owner161(UByte *b,uint32_t id,uint32_t slot,uint32_t now){
    if(id==UINT32_MAX||(id&0xffffffu)!=slot)return 0;
    UByte *c=uresolve(UP(b,0x335a1e8),id,0x20);
    if(!c||c==UP(b,0x3358118)||UP(c,0)!=b+0x258c188||UP(c,0x18)!=b+0x258c168||UU(c,0x361c))return 0;
    UByte *t=UP(c,0x2f28);
    if(!t||UQ(t,0x30)!=7||UQ(t,0x38)!=15||UQ(t,0x20)!=UINT64_C(0x00746c7561666564)||!(UU(t,0xc4)&1))return 0;
    uint32_t h=UU(c,0x18a0);
    return h>=43800000u&&h<=now&&now-h>=8640u?h:0;
}
static int p160_play(L119Key *key){return shared_play161(p160_base,key);}
static uint32_t p160_owner(uint32_t id,uint32_t slot,uint32_t now){return shared_owner161(p160_base,id,slot,now);}
static void p160_release(P160Job *j){
    j->release(j->heap,0,j->copy.memory);
    j->copy.memory=0;j->copy.ids=0;j->copy.header.data=0;
    __atomic_sub_fetch(&p160_reserved,j->bytes,__ATOMIC_RELAXED);
}
static void p160_pack(void *unused,void *opaque){
    (void)unused;P160Job *j=(P160Job *)opaque;
    L119Accum *a=j->copy.header.data;uint32_t count=0,done=P160_READY;
    for(int32_t i=0;i<j->copy.header.count;i++){
        uint32_t id=j->copy.ids[i];
        if(id==UINT32_MAX)continue;
        for(int32_t k=-1;k<a[i].categories.count;k++){
            uint16_t cat=k<0?UINT16_MAX:(uint16_t)k;
            L119Vec *row=l119_row(a+i,cat);uint64_t *v=row->data;
            for(int32_t r=0;r<row->count;r++)if(v[r]){
                if(count==P160_CELLS){done=P160_FAILED;goto finish;}
                j->cells[count++]=(L119Cell){id,cat,(uint16_t)r,v[r]};
            }
        }
    }
finish:
    j->n=done==P160_READY?count:0;
    p160_release(j);
    __atomic_store_n(&j->status,done,__ATOMIC_RELEASE);
}
/* Give each producer group its own address range. Re-entrant native calls
 * and unrelated jobs see different destinations and cannot consume this mask. */
static inline void p160_object(P160State *s,void *obj,L119Accum *out,uintptr_t scale,uintptr_t fourth){
    uintptr_t distance=(uintptr_t)out-(uintptr_t)s->view;
    if(distance<sizeof(s->view)&&distance%sizeof(*out)==0&&__atomic_load_n(&s->active,__ATOMIC_ACQUIRE)
       &&s->mask[distance/sizeof(*out)])return;
    s->work(obj,out,scale,fourth);
}
static void p160_clear(P160State *s,uint32_t count){
    for(uint32_t i=0;i<count;i++){
        L119Accum *v=s->view+i;
        v->general.data=v->general.vtable=v->categories.data=v->categories.vtable=0;
    }
}
static int p160_rows(P160State *s,L119Vec *out,int hot){
    uint32_t *ids=*l119_api.ids,n=*l119_api.id_count,now=UU(*l119_api.world,0xc0);
    uint32_t allowed=0,nrows=hot?s->eligible_n:(uint32_t)out->count;
    if(!hot)for(uint32_t j=0;j<s->eligible_n;j++)s->mask[s->eligible[j]]=0;
    for(uint32_t j=0;j<nrows;j++){
        uint32_t i=hot?s->eligible[j]:j;
        if(i>=(uint32_t)out->count){s->mask[i]=0;continue;}
        uint32_t id=i<n?ids[i]:UINT32_MAX;
        uint32_t h=(!hot||s->id[i]==id)?p160_owner(id,i,now):0;
        if(hot&&h!=s->human[i])h=0;
        if(hot&&h){s->eligible[allowed++]=(uint16_t)i;continue;}
        s->id[i]=h?id:UINT32_MAX;s->human[i]=h;s->mask[i]=h!=0;
        if(h)s->eligible[allowed++]=(uint16_t)i;
    }
    s->eligible_n=allowed;
    return allowed!=0;
}
/* 161.0: the native monthly budget remains the only writer to inventory.
 * Signed per-channel contribution; never treat a calculation as a transfer.
 * Local state belongs to this implementation, never shared across segments. */
/* 167.0. The game freezes definitions before opening a world. Each channel
 * owns its own mapping under P160State.busy. Never send game objects to pack.
 * 27 is an allocation hint for the scratch arena, not the resource axis.
 * 4.6.2: CStrategicResourceDatabase lookup uses +58/+64 and string +20,
 * size +30, capacity +38, inactive +71. Caller checks the exact build. */
#define A167_POOL_WIDTH 27u
static const char *const names167[] = { "energy", "minerals", "food", "consumer_goods", "alloys", "volatile_motes", "exotic_gases", "rare_crystals", "sr_living_metal", "sr_zro", "sr_dark_matter", "nanites", "unity" };
enum { N167=sizeof(names167)/sizeof(*names167) };
_Static_assert(N167==13 && L119_MAX_AXIS<=65535,"resource schema");
typedef struct {
    UByte **items;
    UByte *refs[L119_MAX_AXIS];
    uint16_t slot[N167];
    uint64_t bits[(L119_MAX_AXIS+63)/64];
} Resources167;
static Resources167 catalogs167[P160_GROUPS];
static inline Resources167 *map167(P160State *s){return catalogs167+(s-p160_all);}
static inline int a161_material(const Resources167 *map,unsigned r){
    return r<L119_MAX_AXIS && ((map->bits[r>>6]>>(r&63u))&1u);
}
static inline int a161_due(uint32_t day){return day%360u<30u;}
static int name167(const UByte *item){
    uint64_t len=UQ(item,0x30),cap=UQ(item,0x38);
    if(!len||len>1024||cap<len||cap>1048576u||cap<15)return -1;
    const UByte *p=cap<16?item+0x20:UP(item,0x20);
    if(!p||p[len])return -1;
    for(unsigned t=0;t<N167;t++){
        const char *name=names167[t];
        unsigned k=0;
        while(k<len && name[k] && (UByte)name[k]==p[k])k++;
        if(k==len&&!name[k])return item[0x71]?-1:(int)t;
    }
    return N167;
}
static int anchors167(const Resources167 *m,const UByte *db){
    return m->items[m->slot[0]]==UP(db,0x98) && m->items[m->slot[1]]==UP(db,0xb0)
        && m->items[m->slot[2]]==UP(db,0xa8) && m->items[m->slot[4]]==UP(db,0xb8)
        && m->items[m->slot[N167-1]]==UP(db,0xe8);
}
static int schema167(P160State *s,const L119Key *key,int check){
    Resources167 *m=map167(s);
    uint32_t n=key->resources_count;
    if(n<N167||n>L119_MAX_AXIS)return 0;
    UByte *db=(UByte *)key->resources;
    UByte **items=(UByte **)UP(db,0x58);
    if(!items)return 0;
    /* A same-epoch mutation rejects the current call. A subsequent cold
     * request will resolve the complete catalogue before applying anything. */
    if(check||(s->valid&&l119_same_world(key,&s->key)&&key->day>=s->last&&key->day/360u==s->key.day/360u)){
        if(m->items!=items)return 0;
        for(uint32_t i=0;i<n;i++)
            if(items[i]!=m->refs[i]||UU(items[i],8)!=i)return 0;
        for(unsigned t=0;t<N167;t++)if(items[m->slot[t]][0x71])return 0;
        return anchors167(m,db);
    }
    m->items=items;
    for(uint32_t i=0;i<(n+63u)/64u;i++)m->bits[i]=0;
    unsigned seen=0;
    for(uint32_t i=0;i<n;i++){
        UByte *p=items[i];
        if(!p||UU(p,8)!=i)return 0;
        m->refs[i]=p;
        int t=name167(p);
        if(t<0)return 0;
        if(t==N167)continue;
        if(seen&(1u<<t))return 0;
        seen|=1u<<t;
        m->slot[t]=(uint16_t)i;
        if(t!=N167-1)m->bits[i>>6]|=UINT64_C(1)<<(i&63u);
    }
    return seen==((1u<<N167)-1u)&&anchors167(m,db);
}

/* Work only on private numeric rows after join. Validate every value before
 * changing the first one. A rejected projection is published unscaled once.
 * Nonmaterial columns are untouched, including research and influence. */
static int a161_project(P160State *s,const L119Key *key,L119Capture *capture,int due){
    L119Accum *a=capture->header.data;
    const int64_t bound=INT64_MAX/(12*P160_GROUPS);
    for(int write=0;write<2;write++){
        for(int32_t i=0;i<capture->header.count;i++){
            if(capture->ids[i]==UINT32_MAX)continue;
            for(int32_t k=-1;k<a[i].categories.count;k++){
                L119Vec *row=l119_row(a+i,k<0?UINT16_MAX:(uint16_t)k);
                if(row->count<0||(uint32_t)row->count>key->resources_count)return 0;
                uint64_t *v=row->data;
                for(int32_t r=0;r<row->count;r++)if(a161_material(map167(s),(unsigned)r)&&v[r]){
                    int64_t amount=(int64_t)v[r];
                    if(!write){
                        if(amount>bound||amount< -bound)return 0;
                    }else v[r]=due?(uint64_t)(amount*12):0;
                }
            }
        }
    }
    return 1;
}
/* Drop annual entries once at the first successful warm call after January.
 * No object references, waiting, extra worker or change to the shared ABI. */
static void a161_retire(P160State *s){
    if(s->valid!=2||a161_due(s->last))return;
    P160Job *j=&s->job;
    uint32_t kept=0;
    for(uint32_t k=0;k<j->n;k++){
        L119Cell v=j->cells[k];
        if(!a161_material(map167(s),v.resource))j->cells[kept++]=v;
    }
    j->n=kept;
    s->valid=1;
}

/* 161.1: one private work area for a synchronous cold pass.
 * No global waits. If already borrowed or too small, use the separate
 * 161.0 capture and its worker. No live engine pointer survives release. */
#define A161_ROWS 16384u
typedef struct {
    uint32_t busy;
    L119Vec cats[A161_ROWS];
    uint64_t numbers[A161_ROWS*A167_POOL_WIDTH];
} A161Area;
static A161Area a161_area;

static inline int a161_store_row(const L119Key *key,A161Area *pool,L119Vec *dst,const L119Vec *src,uint32_t *next){
    if(!l119_vector(src,key->resources_count))return -1;
    if((uint32_t)src->count>A161_ROWS*A167_POOL_WIDTH-*next)return 0;
    *dst=*src;
    dst->capacity=dst->count;
    dst->data=pool->numbers+*next;
    *next+=(uint32_t)dst->count;
    return 1;
}
static inline uint64_t a161_any27(const uint64_t *v){
    /* All 27 elements are in the verified row. Do not read its padding. */
    uint64_t mask=0;
    #pragma clang loop unroll(full)
    for(unsigned i=0;i<27u;i++)mask|=v[i];
    return mask;
}
static inline int a161_collect(P160State *s,P160Job *job,uint32_t id,uint16_t cat,const L119Vec *row){
    const uint64_t *v=row->data;
    if(row->count==27&&!a161_any27(v))return 1;
    const int64_t bound=INT64_MAX/(12*P160_GROUPS);
    for(int32_t r=0;r<row->count;r++)if(v[r]){
        int64_t amount=(int64_t)v[r];
        if(job->n>=P160_CELLS||(a161_material(map167(s),(uint32_t)r)&&(amount>bound||amount< -bound)))return 0;
        job->cells[job->n++]=(L119Cell){id,cat,(uint16_t)r,v[r]};
    }
    return 1;
}
static int a161_fast(P160State *s,void *input,L119Vec *out,const L119Key *key){
    A161Area *pool=&a161_area;
    if(!ulock(&pool->busy))return 0;
    uint32_t used=0,rows=0;
    int result=0;
    L119Accum *a=out->data;
    L119Vec filtered=*out;filtered.data=s->view;filtered.capacity=out->count;
    P160Job *j=&s->job;
    for(int32_t i=0;i<out->count;i++){
        L119Accum *v=s->view+i;
        if(!s->mask[i]){*v=a[i];continue;}
        L119Vec *cats=&a[i].categories;
        if(!l119_vector(cats,L119_MAX_AXIS)){result=-1;goto release;}
        if((uint32_t)cats->count>A161_ROWS-rows){result=0;goto release;}
        result=a161_store_row(key,pool,&v->general,&a[i].general,&used);
        if(result!=1)goto release;
        v->categories=*cats;v->categories.capacity=cats->count;
        v->categories.data=pool->cats+rows;
        L119Vec *src=cats->data;
        for(int32_t k=0;k<cats->count;k++){
            result=a161_store_row(key,pool,pool->cats+rows,src+k,&used);
            if(result!=1)goto release;
            rows++;
        }
    }
    j->n=0;
    __atomic_store_n(&j->status,P160_EMPTY,__ATOMIC_RELEASE);
    s->phase(input,&filtered);s->cold++;
    L119Key end;
    result=1;
    if(!p160_play(&end)||!l119_same_world(key,&end)||end.day!=key->day||!schema167(s,&end,1))goto raw;
    for(uint32_t k=0;k<s->eligible_n;k++){
        uint32_t i=s->eligible[k];
        L119Accum *v=s->view+i;
        if(!a161_collect(s,j,s->id[i],UINT16_MAX,&v->general))goto raw;
        L119Vec *cs=v->categories.data;
        for(int32_t n=0;n<v->categories.count;n++)
            if(!a161_collect(s,j,s->id[i],(uint16_t)n,cs+n))goto raw;
    }
    /* Every row is private, all amounts preflighted. Only now touch the
     * destination. Restore the all-zero invariant by clearing dirty cells. */
    int due=a161_due(key->day);
    uint32_t kept=0;
    for(uint32_t n=0;n<j->n;n++){
        L119Cell cell=j->cells[n];
        uint32_t i=cell.country&0xffffffu;
        uint64_t *src=l119_row(s->view+i,cell.category)->data;
        src[cell.resource]=0;
        if(a161_material(map167(s),cell.resource)){
            if(!due)continue;
            cell.amount=(uint64_t)((int64_t)cell.amount*12);
        }
        uint64_t *dst=l119_row(a+i,cell.category)->data;
        __atomic_fetch_add(dst+cell.resource,cell.amount,__ATOMIC_RELAXED);
        j->cells[kept++]=cell;
    }
    j->n=kept;
    s->key=*key;s->last=key->day;s->count=(uint32_t)out->count;s->valid=due?2u:1u;
    __atomic_store_n(&j->status,P160_READY,__ATOMIC_RELEASE);
    goto release;
raw:
    /* The real phase has already completed. Publish its unmodified AI
     * contribution once, leaving the directly computed player rows alone. */
    for(uint32_t m=0;m<s->eligible_n;m++){
        uint32_t i=s->eligible[m];
        for(int32_t k=-1;k<s->view[i].categories.count;k++){
            uint16_t cat=k<0?UINT16_MAX:(uint16_t)k;
            L119Vec *row=l119_row(s->view+i,cat);
            uint64_t *v=row->data,*dst=l119_row(a+i,cat)->data;
            for(int32_t r=0;r<row->count;r++)if(v[r])__atomic_fetch_add(dst+r,v[r],__ATOMIC_RELAXED);
        }
    }
    for(uint32_t k=0;k<used;k++)((volatile uint64_t *)pool->numbers)[k]=0;
    j->n=0;s->valid=0;s->rejected++;
release:
    for(uint32_t k=0;k<rows;k++)pool->cats[k].vtable=pool->cats[k].data=0;
    if(result!=1)p160_clear(s,(uint32_t)out->count);
    uunlock(&pool->busy);
    return result;
}

static int p160_capture(P160State *s,void *input,L119Vec *out,const L119Key *key){
    int result=a161_fast(s,input,out,key);
    if(result)return result>0;
    L119Vec filtered=*out;L119Accum *a=out->data;
    P160Job *j=&s->job;
    filtered.data=s->view;filtered.capacity=out->count;
    /* Only eligible rows need private numeric storage. */
    for(int32_t i=0;i<out->count;i++){
        if(s->mask[i])s->view[i]=a[i];
        else {s->view[i].general.capacity=s->view[i].general.count=0;
              s->view[i].categories.capacity=s->view[i].categories.count=0;}
    }
    uint64_t bytes=0;
    if(!l119_size(&filtered,&bytes))return 0;
    if(__atomic_add_fetch(&p160_reserved,bytes,__ATOMIC_RELAXED)>P160_TOTAL||!l119_capture(&filtered,&j->copy)){
        __atomic_sub_fetch(&p160_reserved,bytes,__ATOMIC_RELAXED);return 0;
    }
    j->bytes=bytes;j->release=l119_api.free;j->heap=l119_api.heap;
    L119Accum *copy=j->copy.header.data;
    for(int32_t i=0;i<out->count;i++){
        if(s->mask[i])s->view[i]=copy[i];else s->view[i]=a[i];
        j->copy.ids[i]=s->id[i];
    }
    s->phase(input,&filtered);s->cold++;
    /* Native jobs have joined. Apply this month's exact numbers before
     * submission. From here on a failure can only discard a future result. */
    L119Key end;
    int due=a161_due(key->day);
    if(!p160_play(&end)||!l119_same_world(key,&end)||end.day!=key->day||
       !schema167(s,&end,1)||!a161_project(s,key,&j->copy,due)){
        l119_dense_add(&j->copy,out);
        p160_release(j);s->rejected++;return 1;
    }
    l119_dense_add(&j->copy,out);
    j->copy.header.vtable=0;
    for(int32_t i=0;i<out->count;i++){
        copy[i].general.vtable=copy[i].categories.vtable=0;
        L119Vec *c=copy[i].categories.data;
        for(int32_t k=0;k<copy[i].categories.count;k++)c[k].vtable=0;
    }
    s->key=*key;s->last=key->day;s->count=(uint32_t)out->count;s->valid=due?2u:1u;
    __atomic_store_n(&j->status,P160_RUNNING,__ATOMIC_RELEASE);
    if(!p160_submit(p160_pack,j,0)){
        p160_release(j);s->valid=0;s->rejected++;
        __atomic_store_n(&j->status,P160_EMPTY,__ATOMIC_RELEASE);
    }else s->posted++;
    return 1;
}
static int p160_apply(P160State *s,void *input,L119Vec *out){
    L119Accum *a=out->data;P160Job *j=&s->job;
    /* Preflight ALL destinations first. Never partially apply then retry. */
    for(uint32_t k=0;k<j->n;k++){
        L119Cell v=j->cells[k];uint32_t i=v.country&0xffffffu;
        if(i>=s->count)return 0;
        if(!s->mask[i])continue;
        if(s->id[i]!=v.country)return 0;
        if(v.category!=UINT16_MAX&&(!l119_vector(&a[i].categories,L119_MAX_AXIS)
          ||v.category>=(uint32_t)a[i].categories.count))return 0;
        L119Vec *r=l119_row(a+i,v.category);
        if(!l119_vector(r,L119_MAX_AXIS)||v.resource>=(uint32_t)r->count)return 0;
    }
    L119Vec header=*out;header.capacity=out->count;header.data=s->view;
    /* Each unfiltered destination is a real row pointing to the caller's
     * numeric vectors. Borrow only until the group's synchronous join. */
    for(int32_t i=0;i<out->count;i++)s->view[i]=a[i];
    __atomic_store_n(&s->active,1,__ATOMIC_RELEASE);
    s->phase(input,&header);
    __atomic_store_n(&s->active,0,__ATOMIC_RELEASE);
    p160_clear(s,(uint32_t)out->count);
    uint32_t paid=0;
    for(uint32_t k=0;k<j->n;k++){
        L119Cell v=j->cells[k];uint32_t i=v.country&0xffffffu;
        if(!s->mask[i])continue;
        L119Vec *r=l119_row(a+i,v.category);
        __atomic_fetch_add((uint64_t *)r->data+v.resource,v.amount,__ATOMIC_RELAXED);
        paid++;
    }
    s->paid+=paid;s->warm++;return 1;
}
/* The first production pass of a world / year seals a single mode across
 * all 23 channels. A UI change must neither pay the same year twice nor
 * suppress the remaining monthly income. No pointer or lock in this latch. */
static _Alignas(8) uint64_t payment168;
static unsigned annual168(uint64_t epoch,uint32_t day){
    if(!epoch||epoch>=(UINT64_C(1)<<50)||day/360u>=8192u)return 0;
    uint64_t key=epoch<<14|((uint64_t)(day/360u)<<1);
    uint64_t prev=__atomic_load_n(&payment168,__ATOMIC_ACQUIRE);
    for(;;){
        if((prev&~UINT64_C(1))==key)return (unsigned)prev&1u;
        if(prev>key)return 0;
        uint64_t next=key|on168(5);
        if(__atomic_compare_exchange_n(&payment168,&prev,next,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))
            return (unsigned)next&1u;
    }
}
__declspec(dllexport) unsigned mlo168_year(void){
    uint64_t value=__atomic_load_n(&payment168,__ATOMIC_ACQUIRE);
    if(!value||(value>>14)!=__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE))return 2;
    return (unsigned)value&1u;
}

static void p160_run(P160State *s,void *input,L119Vec *out){
    if(!ulock(&s->busy)){s->phase(input,out);return;}
    L119Key key;
    uint32_t status=__atomic_load_n(&s->job.status,__ATOMIC_ACQUIRE);
    int ok=input&&l119_vector(out,P160_LIMIT)&&out->count>0&&p160_play(&key)&&annual168(key.epoch,key.day)&&schema167(s,&key,0);
    int fresh=ok&&s->valid&&l119_same_world(&key,&s->key)
        &&key.day>=s->last&&key.day/P160_DAYS==s->key.day/P160_DAYS&&key.day>=s->key.day;
    if(!fresh)s->valid=0;
    if(!ok||status==P160_RUNNING){
        if(status==P160_RUNNING)s->late++;
        if(fresh)s->last=key.day;
        goto native;
    }
    if(status==P160_FAILED){
        s->valid=0;s->rejected++;
        __atomic_store_n(&s->job.status,P160_EMPTY,__ATOMIC_RELEASE);
        goto native;
    }
    int hot=fresh&&status==P160_READY;
    if(!p160_rows(s,out,hot))goto discard;
    if(hot){
        s->last=key.day;
        a161_retire(s);
        if(!p160_apply(s,input,out))goto discard;
    }else{
        s->valid=0;
        if(!p160_capture(s,input,out,&key))goto discard;
        p160_clear(s,(uint32_t)out->count);
    }
    uunlock(&s->busy);return;
discard:
    p160_clear(s,(uint32_t)out->count);s->valid=0;s->rejected++;
native:
    s->pass++;s->phase(input,out);uunlock(&s->busy);
}
#define P160_DECL(N) \
L119_API void production160_phase##N(void *src,L119Vec *dst){p160_run(&p160_all[N],src,dst);} \
L119_API void production160_object##N(void *x,L119Accum *r,uintptr_t a,uintptr_t b){p160_object(&p160_all[N],x,r,a,b);}
P160_DECL(0) P160_DECL(1) P160_DECL(2) P160_DECL(3) P160_DECL(4) P160_DECL(5)
P160_DECL(6) P160_DECL(7) P160_DECL(8) P160_DECL(9) P160_DECL(10) P160_DECL(11)
P160_DECL(12) P160_DECL(13) P160_DECL(14) P160_DECL(15) P160_DECL(16)
P160_DECL(17) P160_DECL(18) P160_DECL(19) P160_DECL(20) P160_DECL(21) P160_DECL(22)
#undef P160_DECL

/* 160.1. No cached vote or pending game command. First eligible visit runs
 * the complete native branch. Only an elapsed calendar interval can repeat it.
 * The application clock and population recovery remain independent. */
typedef struct {
    uintptr_t world;
    uint64_t epoch;
    uint32_t first,second,stamp_a,stamp_b,began,seen,revision;
} D161Record;
typedef struct {uint32_t busy;D161Record ways[4];} D161Set;
typedef uint8_t (*D161Science)(UByte *,void *,uintptr_t,uintptr_t);
typedef void (*D161Colony)(UByte *,UByte *);
static D161Science d161_science;
static D161Colony d161_colony;
static UByte *d161_sbase,*d161_cbase;
static D161Set d161_pairs[8192],d161_sites[4096];
static int d161_ready(UByte *base){
    return base&&l119_api.original&&(void *)l119_api.world==base+0x3359b98&&
        (void *)l119_api.resources==base+0x3357ad8&&(void *)l119_api.categories==base+0x3357ad0&&
        l119_api.profiling==base+0x339b42b;
}
L119_API unsigned science1601_configure(UByte *base,D161Science f){
    if(d161_science||!d161_ready(base)||!f)return 0;
    d161_sbase=base;d161_science=f;return 1;
}
L119_API unsigned designation1601_configure(UByte *base,D161Colony f){
    if(d161_colony||!d161_ready(base)||!f)return 0;
    d161_cbase=base;d161_colony=f;return 1;
}
static inline uint32_t d161_hash(uint32_t a,uint32_t b){
    uint32_t v=a*0x85ebca6bu+b*0x9e3779b1u;
    v^=v>>16;v*=0xc2b2ae35u;return v^(v>>16);
}
static int d161_wait(D161Set *set,L119Key *k,uint32_t a,uint32_t b,uint32_t h1,uint32_t h2,uint32_t age){
    if(!ulock(&set->busy))return 0;
    D161Record *slot=0;int skip=0;unsigned rev=(unsigned)(read168()>>32);
    for(unsigned i=0;i<4;i++){
        D161Record *r=set->ways+i;
        int valid=r->revision==rev&&k->world==r->world&&k->epoch==r->epoch&&k->day>=r->seen&&k->day-r->began<age;
        if(r->first==a&&r->second==b){
            slot=r;
            skip=valid&&h1==r->stamp_a&&h2==r->stamp_b;
            break;
        }
        if(!slot&&!valid)slot=r;
    }
    if(__atomic_load_n(&op_epoch,__ATOMIC_ACQUIRE)!=k->epoch)skip=0;
    else if(skip)slot->seen=k->day;
    else if(slot)*slot=(D161Record){k->world,k->epoch,a,b,h1,h2,k->day,k->day,rev};
    uunlock(&set->busy);
    return skip;
}
/* This one call is before should_ai_propose, reverse evaluation, direct
 * evaluation and both technology comparisons. AL=0 selects the next action.
 * The weekly iterator and the queue for existing proposals are untouched. */
L119_API uint8_t science1601_visit(UByte *action,void *context,uintptr_t r8,uintptr_t r9){
    UByte *base=d161_sbase;L119Key k;
    if(on168(6)&&action&&!context&&UP(action,0)==base+0x25a9740&&shared_play161(base,&k)){
        uint32_t a=UU(action,0x20),b=UU(action,0x24),now=UU(*l119_api.world,0xc0);
        uint32_t h1=shared_owner161(base,a,a&0xffffffu,now);
        uint32_t h2=h1&&a!=b?shared_owner161(base,b,b&0xffffffu,now):0;
        if(h2&&d161_wait(d161_pairs+(d161_hash(a,b)&8191u),&k,a,b,h1,h2,360u))return 0;
    }
    return d161_science(action,context,r8,r9);
}
/* Ordinary planets only. CPlanet's carrier getters at +0x58 and +0x60
 * return the full IDs at +0xb0 and +0x520 relative to its +0x20 subobject.
 * Occupations, other carriers and player-controlled automation stay native. */
static int d161_postpone(UByte *colony){
    UByte *base=d161_cbase;L119Key k;
    if(!colony||!shared_play161(base,&k))return 0;
    uint32_t id=UU(colony,0x10);
    if(uresolve(UP(base,0x335a388),id,0x10)!=colony||colony[0x10fc])return 0;
    uint32_t planet=UU(colony,0x10f8);
    UByte *p=uresolve(UP(base,0x335a360),planet,0x18);
    if(!p||p==UP(base,0x3357ec0)||UP(p,0x20)!=base+0x25d0de8)return 0;
    uint32_t owner=UU(p,0xd0),controller=UU(p,0x540),now=UU(*l119_api.world,0xc0);
    uint32_t h=owner==controller?shared_owner161(base,owner,owner&0xffffffu,now):0;
    if(!h)return 0;
    uint32_t last=UU(colony,0x114);
    if(last>now)return 0;
    if(last>=43800000u&&now-last<1800u*24u)return 1;
    /* Key by colony and planet. Owner changes replace the stamp so a
     * formerly held colony never borrows its pre-transfer eligibility. */
    return d161_wait(d161_sites+(d161_hash(id,planet)&4095u),&k,id,planet,owner,h,1800u);
}
L119_API void designation1601_visit(UByte *minister,UByte *colony){
    if(!on168(7)||!minister||!d161_postpone(colony))d161_colony(minister,colony);
}
