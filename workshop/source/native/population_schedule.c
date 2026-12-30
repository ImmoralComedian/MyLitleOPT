/* Own exact-build call adapters. No telemetry, worker threads or saved-game data. */
#include <stdint.h>
#include <stddef.h>
typedef unsigned char Byte;
#define EXPORT __declspec(dllexport)
#define U32(p,o) (*(const uint32_t *)((const Byte *)(p)+(o)))
#define I32(p,o) (*(const int32_t *)((const Byte *)(p)+(o)))
#define PTR(p,o) (*(Byte *const *)((const Byte *)(p)+(o)))
#define FN(r,t) ((t)(image+(r)))
static Byte *image;
static unsigned aggregate_configure(Byte *base);
static int virtual_colony(Byte *colony);
static int ai130_membership_disabled(Byte *country);
static void p130_remap(Byte *group);
static void p130_queue(Byte *group);
static Byte *registry(uint32_t r,uint32_t id);
static int assignments_deferred(Byte *colony);
typedef void (*One)(Byte *);
typedef void (*Two)(Byte *,Byte *);
typedef Byte (*Apply)(Byte *,Byte *);
typedef int64_t *(*Rate)(Byte *,int64_t *);

EXPORT unsigned configure(Byte *base) {
    if(image && image!=base) return 0;
    image=base;
    return aggregate_configure(base);
}

/* Set once before simulation. All world/ledger transitions keep the
 * original recovery paths, including virtual-colony and assignment checks. */
static unsigned ordinary169,politics169;
EXPORT unsigned configure169(Byte *base,unsigned ordinary) {
    if(image || !base || ordinary>3 || !configure(base))return 0;
    ordinary169=ordinary&1;politics169=ordinary&2;
    return 1;
}
static Byte *active_world(void) {
    Byte *w=PTR(image,0x3359b98);
    if(!w || w[0xa0]!=1 || image[0x339b42b]) return 0;
    return w;
}

/* Stellaris uses 360-day years. Existing staging is cleared before these calls.
 * Outside the live monthly phase use the original single-month operation. */
static unsigned months(void) {
    if(ordinary169)return 1;
    Byte *w=active_world();
    if(!w) return 1;
    uint32_t day=U32(w,0xc4);
    if(day%30) return 1;
    return day%180 ? 0 : 6;
}

static int64_t six(int64_t n) {
    const int64_t cap=(int64_t)INT32_MAX*100000;
    if(n<=0) return n;
    return n>cap/6 ? cap : n*6;
}

static void scale_rows(Byte *rows,int count) {
    for(int i=0;i<count;i++) {
        int64_t *values=(int64_t *)(rows+(uintptr_t)i*24+8);
        values[0]=six(values[0]); values[1]=six(values[1]);
    }
}

EXPORT void prepare_demography(Byte *manager,uint32_t seed,Byte *stage) {
    if(virtual_colony(manager-0x1100))return;
    unsigned m=months();
    if(!m) return;
    FN(0xf8b270,void (*)(Byte *,uint32_t,Byte *))(manager,seed,stage);
    if(m!=6) return;
    scale_rows(PTR(stage,8),I32(stage,0x14));
    scale_rows(PTR(stage,0x20),I32(stage,0x2c));
    int32_t n=I32(stage,0x34);
    if(n>0) *(int32_t *)(stage+0x34)=n>INT32_MAX/6 ? INT32_MAX : n*6;
}

EXPORT void procreate(Byte *ctx,Byte *groups,uintptr_t c,uintptr_t d) {
    if(months()) FN(0xf707b0,void (*)(Byte *,Byte *,uintptr_t,uintptr_t))(ctx,groups,c,d);
}
EXPORT void prepare_migration(Byte *colony) {
    if(virtual_colony(colony))return;
    if(months()) FN(0xee2480,One)(colony);
}
EXPORT int64_t *migration_budget(Byte *ctx,int64_t *out,Byte *modifiers) {
    FN(0xee1a60,int64_t *(*)(Byte *,int64_t *,Byte *))(ctx,out,modifiers);
    if(months()==6) *out=six(*out);
    return out;
}
EXPORT void colonization(Byte *colony,uint32_t seed) {
    if(months()) FN(0xeea0a0,void (*)(Byte *,uint32_t))(colony,seed);
}
static int64_t *rate(Byte *colony,int64_t *out,uintptr_t target) {
    FN(target,Rate)(colony,out);
    if(months()==6) *out=six(*out);
    return out;
}
EXPORT int64_t *colonization_rate(Byte *colony,int64_t *out) {return rate(colony,out,0xee4890);}
EXPORT int64_t *colonization_loss(Byte *colony,int64_t *out) {return rate(colony,out,0xefa670);}
EXPORT Byte apply_growth(Byte *colony,Byte *stage) {return months() ? FN(0xee8070,Apply)(colony,stage) : 0;}
EXPORT Byte apply_assembly(Byte *colony,Byte *stage) {return months() ? FN(0xee8ac0,Apply)(colony,stage) : 0;}
EXPORT Byte apply_decline(Byte *colony,Byte *stage) {return months() ? FN(0xee8f40,Apply)(colony,stage) : 0;}

/* The4.6 periodic faction loops no longer call IsValid. Their two obsolete
   interception sites are retired; the new native faction/leader lifecycle remains
   authoritative. Population membership uses its separate annual360-day schedule. */
typedef struct {
    Byte *object,*world,*category;
    uint32_t id,owner,species,colony,size,flags,last_day;
} MemberStamp;
static MemberStamp members[65536];

static unsigned membership_due(Byte *pop,Byte *stage,Byte *country,Byte *w) {
    (void)stage;
    uint32_t id=U32(pop,0x10),index=id&0xffffff,day=U32(w,0xc4);
    if(index>=65536) return 1;
    MemberStamp next={pop,w,PTR(pop,0x1a0),id,U32(country,0x20),U32(pop,0x198),
        U32(pop,0x1a8),U32(pop,0x3d0),*(uint16_t *)(pop+0x188),day};
    MemberStamp *s=&members[index];
    unsigned due=s->object!=pop || s->world!=w || s->id!=id || s->owner!=next.owner ||
        s->category!=next.category || s->species!=next.species || s->colony!=next.colony ||
        day<=s->last_day ||
        (day+next.colony)%360==0;
    *s=next;
    return due;
}
EXPORT void membership(Byte *pop,Byte *stage,uint32_t day,uintptr_t random,Byte *colony,Byte *country) {
    Byte *w=active_world();
    if(!politics169&&w&&ai130_membership_disabled(country)){uint32_t slot=U32(pop,0x10)&0xffffff;if(slot<65536)members[slot].object=0;return;}
    if(!politics169 && w && !membership_due(pop,stage,country,w)) return;
    FN(0x73b0a0,void (*)(Byte *,Byte *,uint32_t,uintptr_t,Byte *,Byte *))(pop,stage,day,random,colony,country);
}

/* Only the four periodic calls enter here. The game's b2ae00 itself owns one
 * global workspace and is sequential. Both passes retain the same selected
 * colonies; clearing their native dirty bit in pass one must not skip pass two.
 * Forced b2b4b0 calls and scripts/console keep their original path. */
typedef struct {Byte *object,*world;uint32_t id,last_day,selected_day;} JobStamp;
static JobStamp jobs_seen[65536];
static uint32_t selected[65536];

static Byte *colony_for(uint32_t id) {
    Byte *db=PTR(image,0x335a388);uint32_t index=id&0xffffff;
    if(!db || index>=U32(db,0x20)) return 0;
    Byte *colony=PTR(PTR(db,0x18),(uintptr_t)index*16+8);
    return colony && U32(colony,0x10)==id ? colony : 0;
}
static unsigned job_due(uint32_t id,Byte *w) {
    uint32_t index=id&0xffffff,day=U32(w,0xc4);Byte *colony=colony_for(id);
    if(index>=65536 || !colony) return 1;
    if(assignments_deferred(colony))return 0;
    if(ordinary169)return 1;
    JobStamp *s=&jobs_seen[index];
    unsigned due=s->object!=colony || s->world!=w || s->id!=id || day<s->last_day ||
        s->selected_day==day || day%90==0 || (U32(colony,0x1210)&16);
    s->object=colony;s->world=w;s->id=id;s->last_day=day;
    if(due) s->selected_day=day;
    return due;
}
EXPORT void jobs(Byte *date, const uint32_t **range) {
    Byte *w=active_world();
    uintptr_t bytes=(uintptr_t)range[1]-(uintptr_t)range[0];
    if(!w || bytes>sizeof(selected) || bytes%4) {
        FN(0xc37d30,void (*)(Byte *,const uint32_t **))(date,range);return;
    }
    unsigned count=0;
    for(const uint32_t *p=range[0];p!=range[1];p++) if(job_due(*p,w)) selected[count++]=*p;
    if(count) {
        const uint32_t *filtered[2]={selected,selected+count};
        FN(0xc37d30,void (*)(Byte *,const uint32_t **))(date,filtered);
    }
}

int native_entry(void *module,unsigned reason,void *reserved) {(void)module;(void)reason;(void)reserved;return 1;}

/* AI aggregate economy122: own saved sparse ledger and native adapters. */
#define LEDGER_EMBEDDED
#undef FN
/* MyLitleOPT experimental sparse population ledger. Own arithmetic only.
 * Storage and lifecycle adapters must validate native identities separately.
 * A row is a preserved (species, ethic) count, never a live game pointer. */
#include <stdint.h>
#include <stddef.h>
#define API __declspec(dllexport)
#define LIMIT INT32_MAX
typedef struct { uint32_t species,ethic; int64_t count; } Row;

static int valid(const Row *rows,uint32_t n,int64_t *total) {
    if(n>65536 || (n && !rows))return 0;
    int64_t sum=0;
    for(uint32_t i=0;i<n;i++) {
        if(rows[i].count<0 || rows[i].count>LIMIT-sum)return 0;
        sum+=rows[i].count;
    }
    *total=sum;return 1;
}
API int ledger_total(const Row *rows,uint32_t n,int64_t *total) {
    return total && valid(rows,n,total);
}

/* Prefix apportionment conserves the total exactly, with <1 person error for
 * each prefix. Stable saved row order makes repeated runs deterministic.
 * Transactional: all input validation occurs before the first write. */
API int ledger_resize(Row *rows,uint32_t n,int64_t target) {
    int64_t total;
    if(target<0 || target>LIMIT || !valid(rows,n,&total))return 0;
    if(!total)return target==0;
    int64_t prefix=0,previous=0;
    for(uint32_t i=0;i<n;i++) {
        prefix+=rows[i].count;
        int64_t next=prefix*target/total;
        rows[i].count=next-previous;previous=next;
    }
    return 1;
}

/* Take a real departure out of the saved composition. Output and source may
 * not alias; the caller must reserve output before committing the transaction. */
API int ledger_take(Row *rows,Row *out,uint32_t n,int64_t amount) {
    int64_t total;
    if(!valid(rows,n,&total)||amount<0||amount>total||(n&&!out))return 0;
    uintptr_t a=(uintptr_t)rows,b=(uintptr_t)out,bytes=(uintptr_t)n*sizeof(Row);
    if(n && (a<=b ? b-a<bytes : a-b<bytes))return 0;
    if(!total) {
        for(uint32_t i=0;i<n;i++)out[i]=rows[i];
        return 1;
    }
    int64_t prefix=0,previous=0;
    for(uint32_t i=0;i<n;i++) {
        prefix+=rows[i].count;
        int64_t next=prefix*amount/total;
        out[i]=(Row){rows[i].species,rows[i].ethic,next-previous};
        rows[i].count-=out[i].count;previous=next;
    }
    return 1;
}

/* One known arrival, coalesced with the matching row. Capacity refusal is
 * explicit and leaves the ledger unchanged. Never silently discard a species. */
API int ledger_add(Row *rows,uint32_t *n,uint32_t capacity,Row arrival) {
    int64_t total;
    if(!n||capacity>65536||*n>capacity||!valid(rows,*n,&total)||
       arrival.count<0||arrival.count>LIMIT-total)return 0;
    if(!arrival.count)return 1;
    if(!rows)return 0;
    for(uint32_t i=0;i<*n;i++)if(rows[i].species==arrival.species&&rows[i].ethic==arrival.ethic) {
        rows[i].count+=arrival.count;return 1;
    }
    if(*n==capacity)return 0;
    rows[(*n)++]=arrival;return 1;
}

/* Treaty share is part of annual growth. Carry is saved by the colony so
 * small colonies still receive exactly 10% over multiple annual pulses.
 * With no eligible partner all growth remains domestic and carry is unchanged. */
API int ledger_migration_share(int64_t growth,unsigned partner,unsigned *carry,int64_t *foreign) {
    if(!carry||!foreign||*carry>=10||growth<0||growth>LIMIT)return 0;
    if(!partner){*foreign=0;return 1;}
    *foreign=(growth+*carry)/10;*carry=(unsigned)((growth+*carry)%10);return 1;
}

/* User-selected neutral 3% annual growth; fractional people survive reloads. */
API int ledger_annual_growth(int64_t population,unsigned *carry,int64_t *growth){
    if(!carry||!growth||population<0||population>LIMIT||*carry>=100)return 0;
    int64_t numerator=population*3+*carry;
    *growth=numerator/100;*carry=(unsigned)(numerator%100);
    if(*growth>LIMIT-population){*growth=LIMIT-population;*carry=0;}
    return 1;
}

/* Saved absolute deadline; no backfilling years after occupation/loading and
 * no restart-dependent cache lifetime. Callers must store next after success. */
API int ledger_due(int64_t day,int64_t next,int64_t interval,int64_t *following) {
    if(!following||day<0||day>INT32_MAX||next<0||interval<=0||interval>INT32_MAX)return -1;
    if(day<next)return 0;
    if(day>INT32_MAX-interval)return -1;
    *following=day+interval;return 1;
}
#ifndef LEDGER_EMBEDDED
int native_entry(void *module,unsigned reason,void *reserved){(void)module;(void)reason;(void)reserved;return 1;}
#endif

/* Candidate-only exact-build adapter for restoring saved population ethics.
   Own code; native helpers perform container allocation and sorting. */
#include <stdint.h>
#include <stddef.h>
typedef unsigned char B;
#define API __declspec(dllexport)
#define P(p,o) (*(B **)((B *)(p)+(o)))
#define U(p,o) (*(uint32_t *)((B *)(p)+(o)))
#define I64(p,o) (*(int64_t *)((B *)(p)+(o)))
#define FN(r,t) ((t)(base+(r)))
static B *base;
/* Use the encoded game date, also read by the external clock. Delayed colony
   events can run in a different daily phase from the initial country event. */
static uint32_t simulation_day(B *w){
 if(!w)return UINT32_MAX;
 int64_t hours=(int64_t)(int32_t)U(w,0xc0)-43800000;
 return hours<0?UINT32_MAX:(uint32_t)(hours/24);
}
static uint32_t mode_key=UINT32_MAX;

static int reset_runtime_buffers(void);
static int resize_saved_template(B *group);
static B *colony_of(B *group);
static B *colony_map(B *colony);
static int register_ethic(B *ethic,int index);
static int compact_colony(B *colony);
static int normalize_colony(B *colony);
static int migration_command(B *group,int command);

static B *proxy_category;
static int annual_tick(B *group);
static void init_annual_deadline(B *group);
static int capture_colony(B *proxy);

static int admit_capture(B *group);
static int prepare_restore(B *group);
static int restore_colony(B *colony);
static void native_transfer132(B *dest,B *source,int amount,const B *reason);
static void named_write(B *map,const char *name,int64_t value);
static unsigned aggregate_configure(B *b){if(!b||(base&&base!=b))return 0;base=b;return 1;}
static int equal(const char *a,const char *b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static int service_group(B *group){
 B *category=P(group,0x1a0);if(!category)return 0;
 const char *name=I64(category,0x38)>15?(const char *)P(category,0x20):(const char *)(category+0x20);
 return name&&equal(name,"mlopt122_transition_buffer");
}
static uint32_t key(const char *name,uint32_t *saved){
 uint32_t cached=__atomic_load_n(saved,__ATOMIC_ACQUIRE);
 B *rows=P(base,0x2ad97b8);uint32_t n=U(base,0x2ad97c4);
 if(!rows||n>65535)return UINT32_MAX;
 if(cached<n){B *r=rows+(size_t)cached*48;const char *s=*(uint64_t *)(r+40)>15?(const char *)P(r,16):(const char *)(r+16);if(s&&equal(s,name))return cached;}
 for(uint32_t i=0;i<n;i++){
  B *r=rows+(size_t)i*48;const char *s=(const char *)(r+16);
  if(*(uint64_t *)(r+40)>15)s=(const char *)P(r,16);
  if(s&&equal(s,name)){__atomic_store_n(saved,i,__ATOMIC_RELEASE);return i;}
 }
 return UINT32_MAX;
}
static int64_t map_value(B *map,const char *name,uint32_t *saved){
 uint32_t id=key(name,saved);if(id==UINT32_MAX)return 0;
 if(!FN(0x892460,unsigned char (*)(B *,uint16_t))(map,(uint16_t)id))return 0;
 int64_t value=0;FN(0x8923b0,int64_t *(*)(B *,int64_t *,uint16_t))(map,&value,(uint16_t)id);
 return value;
}
static int64_t value_of(B *group,const char *name,uint32_t *saved){return map_value(group+0x490,name,saved);}
#define marked(g,n,k) (value_of(g,n,k)==100000)

static const char *key_name(uint16_t id){
 if(id>=U(base,0x2ad97c4))return 0;
 B *r=P(base,0x2ad97b8)+(size_t)id*48;
 return *(uint64_t *)(r+40)>15?(const char *)P(r,16):(const char *)(r+16);
}
static int is_template(const char *s){
 const char *prefix="mlopt122_t";
 if(!s)return 0;
 while(*prefix)if(*prefix++!=*s++)return 0;
 if(s[0]=='n'&&s[1]=='o'&&s[2]=='n'&&s[3]=='e')s+=4;
 else { if(*s<'0'||*s>'9')return 0;while(*s>='0'&&*s<='9')s++; }
 if(*s++!='_')return 0;
 if(*s<'0'||*s>'9')return 0;
 while(*s>='0'&&*s<='9')s++;
 return *s==0;
}
static B *colony_id(uint32_t id){
 uint32_t i=id&0xffffff;B *db=P(base,0x335a388);
 if(!db||id==UINT32_MAX||i>=U(db,0x20)||!P(db,0x18))return 0;
 B *c=P(P(db,0x18),(size_t)i*16+8);
 return c&&U(c,0x10)==id?c:0;
}
static B *colony_of(B *g){return colony_id(U(g,0x1a8));}
static B *colony_map(B *c){B *carrier=FN(0xdeb860,B *(*)(uint64_t))(*(uint64_t *)(c+0x10f8));return carrier?carrier+0x238:0;}
static int virtual_colony(B *c){
 static uint32_t virtual_key=UINT32_MAX;
 if(!c||colony_id(U(c,0x10))!=c)return 0;
 B *map=colony_map(c);return map&&map_value(map,"mlopt122_virtual",&virtual_key)==100000;
}
static int assignments_deferred(B *c){
 static uint32_t restoring_key=UINT32_MAX;
 B *map=c?colony_map(c):0;
 return virtual_colony(c)||(map&&map_value(map,"mlopt122_restoring",&restoring_key)==100000);
}

/* All four code callers use this append-only builder. The two additional DATA
   xrefs in .rdata are relative exception records, not task function pointers.
   Preserve native order and workspace indices without shared scratch storage. */
API void aggregate_collect_jobs(const uint32_t **range,B *workspace){
 const uint32_t *p=range[0],*end=range[1];
 while(p!=end){
  while(p!=end&&assignments_deferred(colony_id(*p)))p++;
  const uint32_t *start=p;
  while(p!=end&&!assignments_deferred(colony_id(*p)))p++;
  if(start!=p){const uint32_t *part[2]={start,p};FN(0xc40730,void (*)(const uint32_t **,B *))(part,workspace);}
 }
}

typedef struct {B *colony,*world;uint32_t id,owner,day;uint32_t recover;} BudgetStamp;
static BudgetStamp budgets[65536];
static void invalidate_budget(B *c){
 uint32_t i=U(c,0x10)&0xffffff;if(i<65536)budgets[i]=(BudgetStamp){0};
}
static int budget_enabled(B *c){
 static uint32_t budget_key=UINT32_MAX;
 return virtual_colony(c)&&map_value(colony_map(c),"mlopt122_budget",&budget_key)==100000;
}
static B *job_id(uint32_t id){
 B *db=P(base,0x335a238);uint32_t i=id&0xffffff;
 if(!db||i>=U(db,0x20))return 0;
 B *p=P(P(db,0x18),(size_t)i*16+8);return p&&U(p,0x10)==id?p:0;
}
static unsigned fill_jobs(B *c,int commit){
 uint32_t n=U(c,0x44);B *ids=P(c,0x38);
 int64_t capacities[4096];
 if(n>4096||(n&&!ids))return 0;
 /* Validate all identities before modifying any job. */
 for(uint32_t i=0;i<n;i++){B *j=job_id(U(ids,(size_t)i*4));if(!j||!P(j,0x18)||U(j,0x218)!=U(c,0x10))return 0;}
 for(uint32_t i=0;i<n;i++){
  B *j=job_id(U(ids,(size_t)i*4)),*def=P(j,0x18);int64_t cap=0;
  if(def[0x960]&1){
   int64_t raw=0;FN(0xf03f80,int64_t *(*)(B *,int64_t *,B *))(c,&raw,def);
   FN(0x91b4d0,int64_t *(*)(B *,int64_t *,int64_t,B *))(j,&cap,raw,c+0x170);
   if(cap<0)cap=0;
   if(cap>(int64_t)INT32_MAX*100000)return 0;
  }
  capacities[i]=cap;
 }
 if(!commit)return 1;
 for(uint32_t i=0;i<n;i++){
  B *j=job_id(U(ids,(size_t)i*4));int64_t cap=capacities[i];
  /* F0 is AUTOMATED workforce, charged through category automation_resources.
     Our infrastructure budget supplies neutral ordinary workforce, not paid
     automation. 100 is capacity,110 the ordinary limit,118 the auto limit;
     128/130/138 are the native publication snapshots. */
  I64(j,0xf0)=0;I64(j,0xf8)=cap;I64(j,0x100)=cap;I64(j,0x108)=0;
  I64(j,0x110)=cap;I64(j,0x118)=0;
  I64(j,0x128)=cap;I64(j,0x130)=0;I64(j,0x138)=0;
  FN(0x91a6d0,void (*)(B *))(j);
 }
 return 1;
}
static void retain_budget(B *c){
 FN(0x465e90,void (*)(B *,B *))(c+0xf90,c+0x1000);
 FN(0x465e90,void (*)(B *,B *))(c+0xfb0,c+0x1020);
 FN(0x465e90,void (*)(B *,B *))(c+0xfd0,c+0x1040);
}
static int normalize_colony(B *c){
 if(!c)return 0;
 uint32_t i=U(c,0x10)&0xffffff;
 int recover=i<65536&&budgets[i].colony==c&&budgets[i].world==P(base,0x3359b98)&&
  budgets[i].id==U(c,0x10)&&__atomic_load_n(&budgets[i].recover,__ATOMIC_ACQUIRE);
 if(!recover&&compact_colony(c))return 1;
 /* The ordinary annual/script phase owns population mutations. An economic
    worker only requests this fallback and retains the last published budget. */
 if(restore_colony(c)){named_write(colony_map(c),"mlopt122_unsupported",100000);return 1;}
 return 0;
}
API void aggregate_budget(B *ctx,uint32_t id){
 B *c=colony_id(id),*w=P(base,0x3359b98);uint32_t index=id&0xffffff;
 if(!w||w[0xa0]!=1||base[0x339b42b]||index>=65536||!budget_enabled(c)){
  FN(0xf70350,void (*)(B *,uint32_t))(ctx,id);return;
 }
 B *carrier=FN(0xdeb860,B *(*)(uint64_t))(*(uint64_t *)(c+0x10f8));uint32_t owner=UINT32_MAX;
 ((void (*)(B *,uint32_t *))P(P(carrier,0),0x58))(carrier,&owner);
 uint32_t day=U(w,0xc4);BudgetStamp *s=&budgets[index];
 if(owner==UINT32_MAX||(U(c,0x1210)&4)){FN(0xf70350,void (*)(B *,uint32_t))(ctx,id);return;}
 if(s->colony!=c||s->world!=w||s->id!=id||s->owner!=owner||day<s->day)*s=(BudgetStamp){0};
 if(__atomic_load_n(&s->recover,__ATOMIC_ACQUIRE)){retain_budget(c);return;}
 if(!s->colony||day-s->day>=720){
  if(!fill_jobs(c,1)){
   s->colony=c;s->world=w;s->id=id;s->owner=owner;s->day=day;
   __atomic_store_n(&s->recover,1,__ATOMIC_RELEASE);
   retain_budget(c);return;
  }
  FN(0xf70350,void (*)(B *,uint32_t))(ctx,id);
  s->colony=c;s->world=w;s->id=id;s->owner=owner;s->day=day;
  
 }else{
  retain_budget(c);
  
 }
}

API int aggregate_group_economy_disabled(B *economic){
 return budget_enabled(colony_of(economic-0x18));
}
API unsigned char restore_can_change(B *group){
 int command=(int)(value_of(group,"mlopt122_restore_mode",&mode_key)/100000);
 if(command==3){proxy_category=P(group,0x1a0);init_annual_deadline(group);return 0;}
 if(command==4||command==5||command==6||command==7||command==10||command==11||command==12||command==13||command==15||command==16||command==20)return 1;
 return command?0:FN(0x749100,unsigned char (*)(B *))(group);
}
API int restore_ethic(B *group,B *ethic,int amount){
 int command=(int)(value_of(group,"mlopt122_restore_mode",&mode_key)/100000);
 switch(command){
  case 4:return register_ethic(ethic,amount);
  case 5:{
   B *c=colony_of(group);named_write(group+0x490,"mlopt122_restore_mode",0);
   return normalize_colony(c);
  }
  case 6:case 7:return migration_command(group,command);
  case 10:return annual_tick(group);
  case 11:named_write(group+0x490,"mlopt122_restore_mode",0);return prepare_restore(group);
  case 12:return admit_capture(group);
  case 13:{
   named_write(group+0x490,"mlopt122_restore_mode",0);
   int ok=capture_colony(group);
   if(!ok&&!U(group,0x3d0)){
    B *c=colony_of(group);if(c&&service_group(group)){FN(0xed7ab0,void (*)(B *,B *))(c,group);*(uint16_t *)(group+0x188)|=1;}
   }
   return ok;
  }
  case 15:named_write(group+0x490,"mlopt122_restore_mode",0);return restore_colony(colony_of(group));
  case 16:{
   B *c=colony_of(group),*map=c?colony_map(c):0;
   if(!map)return 0;named_write(map,"mlopt122_native_ready",1221600000);return 1;
  }
  case 20:named_write(group+0x490,"mlopt122_restore_mode",0);return reset_runtime_buffers();
  default:return command?0:FN(0x749460,int (*)(B *,B *,int))(group,ethic,amount);
 }
}

static B *ethic_ptrs[25];
typedef struct {B *ethic;int64_t count;} NativeEthic;
static int native_ethics(B *group,NativeEthic *rows,uint32_t *count);
static int merge_native_ethic(NativeEthic *rows,uint32_t *count,B *ethic,int64_t amount);
static void publish_native_ethics(B *group,const NativeEthic *rows,uint32_t count);
static B *worker_category(void);
typedef struct {B country[40],species[40];uint32_t country_seed[2],species_seed[2];uint16_t country_flags,species_flags;} HostNotice;
typedef struct Movement {Row source[4096],take[4096],dest[4096];B *targets[4096];NativeEthic ethics[4096];B created[4096];struct Movement *parent;uint32_t thread,event_count,remap_count,remap_ids[4096];HostNotice events[4096];uint16_t head180[256],prev180[4096];} Movement;
static Movement primary_movement;
static Movement *active_movement;
static uint32_t movement_owner;
static uint32_t (*movement_thread)(void);
static void flush_host_notices(Movement *movement);
static _Alignas(8) B movement_cs[40];
static void (*movement_lock)(void *),(*movement_unlock)(void *);
static void *(*movement_alloc)(void *,uint32_t,size_t);
static int (*movement_free)(void *,uint32_t,void *);
static void *movement_heap;
static unsigned movement_depth,movement_ready;
/* A native transfer can invoke on_host_new_species. Each recursive operation
   gets its own workspace; another OS thread waits rather than losing a move. */
API unsigned configure_transactions(void **fn){
 if(movement_ready)return 1;
 if(!fn)return 0;for(unsigned i=0;i<7;i++)if(!fn[i])return 0;
 if(!((int (*)(void *,uint32_t,uint32_t))fn[0])(movement_cs,0,0))return 0;
 movement_lock=(void (*)(void *))fn[1];movement_unlock=(void (*)(void *))fn[2];
 movement_heap=((void *(*)(void))fn[3])();
 movement_alloc=(void *(*)(void *,uint32_t,size_t))fn[4];movement_free=(int (*)(void *,uint32_t,void *))fn[5];
 movement_thread=(uint32_t (*)(void))fn[6];
 if(!movement_heap)return 0;movement_ready=1;return 1;
}
static Movement *movement_enter(void){
 if(!movement_ready)return 0;
 movement_lock(movement_cs);
 Movement *m=movement_depth?(Movement *)movement_alloc(movement_heap,0,sizeof(Movement)):&primary_movement;
 if(!m){movement_unlock(movement_cs);return 0;}
 if(!movement_depth)__atomic_store_n(&movement_owner,movement_thread(),__ATOMIC_RELEASE);
 m->parent=active_movement;m->thread=movement_thread();m->event_count=0;m->remap_count=0;active_movement=m;
 movement_depth++;return m;
}
static void movement_leave(Movement *m){
 active_movement=m->parent;
 /* The native counts, sparse ledger and exact ethics are now committed.
    Listeners may start a fresh recursive operation with independent storage. */
 flush_host_notices(m);
 for(unsigned i=0;i<m->remap_count;i++)p130_remap(registry(0x335a1d0,m->remap_ids[i]));
 movement_depth--;if(m!=&primary_movement)movement_free(movement_heap,0,m);
 if(!movement_depth)__atomic_store_n(&movement_owner,0,__ATOMIC_RELEASE);
 movement_unlock(movement_cs);
}

static int register_ethic(B *e,int i){if(i<0||i>=25||!e)return 0;ethic_ptrs[i]=e;return 1;}
static B *registry(uint32_t r,uint32_t id){
 B *db=P(base,r);uint32_t i=id&0xffffff;
 if(!db||id==UINT32_MAX||i>=U(db,0x20)||!P(db,0x18))return 0;
 B *p=P(P(db,0x18),(size_t)i*16+8);return p&&U(p,0x10)==id?p:0;
}
static void named_write(B *map,const char *name,int64_t value){
 B s[48]={0};size_t len=0;while(name[len])len++;
 P(s,16)=(B *)name;I64(s,32)=(int64_t)len;I64(s,40)=(int64_t)(len>15?len:16);
 FN(0x892700,void (*)(B *,B *,int64_t))(map,s,value);
}
static char *decimal(char *p,uint32_t v){char tmp[10];unsigned n=0;do{tmp[n++]=(char)('0'+v%10);v/=10;}while(v);while(n)*p++=tmp[--n];return p;}
static void row_name(char out[48],uint32_t species,uint32_t ethic){
 const char *prefix="mlopt122_t";char *p=out;while(*prefix)*p++=*prefix++;
 if(ethic==25){*p++='n';*p++='o';*p++='n';*p++='e';}else p=decimal(p,ethic);
 *p++='_';p=decimal(p,species);*p=0;
}
static uint16_t intern_name(const char *name){
 B s[48]={0};size_t len=0;while(name[len])len++;
 P(s,16)=(B *)name;I64(s,32)=len;I64(s,40)=len>15?len:16;
 uint16_t id=UINT16_MAX;FN(0x1c405e0,uint16_t *(*)(uint16_t *,B *))(&id,s);return id;
}
static int prepare_ledger(const Row *rows,uint32_t n){
 if(n>4096)return 0;
 int64_t total;if(!ledger_total(rows,n,&total))return 0;
 /* The common case needs no registry scan. Near the uint16 limit, count only
    absent names; previously interned ledgers must remain writable when full. */
 uint32_t used=U(base,0x2ad97c4);if(used>65535)return 0;
 if(n>(65535-used)/2){
  uint32_t missing=0;uint32_t catalogued[4096],catalogue_n=0;
  for(uint32_t i=0;i<n;i++){
   char name[48];row_name(name,rows[i].species,rows[i].ethic);uint32_t cache=UINT32_MAX;
   if(key(name,&cache)==UINT32_MAX)missing++;
   if(!rows[i].count)continue;
   uint32_t j=0;while(j<catalogue_n&&catalogued[j]!=rows[i].species)j++;
   if(j<catalogue_n)continue;catalogued[catalogue_n++]=rows[i].species;
   const char *prefix="mlopt122_catalog";char *p=name;while(*prefix)*p++=*prefix++;p=decimal(p,rows[i].species);*p=0;
   cache=UINT32_MAX;if(key(name,&cache)==UINT32_MAX)missing++;
  }
  if(missing>65535-used)return 0;
 }
 B *w=P(base,0x3359b98);if(!w)return 0;
 uint32_t seen[2048]={0};
 for(uint32_t i=0;i<n;i++){
  char name[48];row_name(name,rows[i].species,rows[i].ethic);
  if(intern_name(name)==UINT16_MAX)return 0;
  if(!rows[i].count)continue;
  uint32_t id=rows[i].species,index=id&0xffffff;
  if(index<65536){uint32_t bit=1u<<(index%32);if(seen[index/32]&bit)continue;seen[index/32]|=bit;}
  if(!registry(0x335a1e0,id))return 0;
  const char *prefix="mlopt122_catalog";char *p=name;while(*prefix)*p++=*prefix++;p=decimal(p,id);*p=0;
  uint16_t keyid=intern_name(name);if(keyid==UINT16_MAX)return 0;
  B scope[48]={0};P(scope,0)=base+0x2529468;I64(scope,8)=0x800;U(scope,0x10)=id;U(scope,0x24)=UINT32_MAX;
  FN(0x30bfe0,void (*)(B *,uint16_t,B *))(w+0x138,keyid,scope);
 }
 return 1;
}
static int parse_row(const char *s,Row *out){
 if(!is_template(s))return 0;s+=10;uint32_t ethic=0,species=0;
 if(*s=='n'){ethic=25;s+=4;}else while(*s!='_')ethic=ethic*10+(unsigned)(*s++-'0');
 s++;while(*s){uint32_t d=(unsigned)(*s++-'0');if(species>(UINT32_MAX-d)/10)return 0;species=species*10+d;}
 if(ethic>25||!registry(0x335a1e0,species))return 0;
 out->species=species;out->ethic=ethic;return 1;
}
static int read_ledger(B *c,Row *rows,uint32_t *n){
 B *map=colony_map(c),*table=map?P(map,0x10):0;*n=0;
 if(!table)return 0;uint32_t last=U(map,0x1c)+map[0x20]+1;if(last>1048576)return 0;
 for(uint32_t i=0;i<last;i++){
  B *slot=table+(size_t)i*24;if(!slot[4]||slot[4]==255)continue;
  const char *name=key_name(*(uint16_t *)(slot+8));if(!is_template(name))continue;
  int64_t v=I64(slot,16);if(v<0||v%100000)return 0;if(!v)continue;
  if(*n>=4096||!parse_row(name,&rows[*n]))return 0;
  rows[(*n)++].count=v/100000;
 }
 int64_t total;return ledger_total(rows,*n,&total);
}
static void write_ledger(B *c,const Row *rows,uint32_t n){
 B *map=colony_map(c);int64_t total=0;
 for(uint32_t i=0;i<n;i++){char name[48];row_name(name,rows[i].species,rows[i].ethic);named_write(map,name,rows[i].count*100000);total+=rows[i].count;}
 named_write(map,"mlopt122_total",total*100000);
}
static int group_rows(B *g,Row rows[26],uint32_t *n){
 B *stat=g+0x1d0;
 if(!P(stat,0)||!P(P(stat,0),0x38))return 0;
 B *keys=((B *(*)(B *))P(P(stat,0),0x38))(stat);
 uint32_t count=U(keys,0x14);B *values=P(stat,0x10),*ptrs=P(keys,8);*n=0;
 if(count>25)return 0;int64_t remaining=U(g,0x3d0);
 for(uint32_t i=0;i<count;i++){
  B *e=P(ptrs,(size_t)i*8);uint32_t index=0;while(index<25&&ethic_ptrs[index]!=e)index++;
  int32_t amount=(int32_t)U(values,(size_t)i*4);if(index==25||amount<0||amount>remaining)return 0;
  remaining-=amount;rows[(*n)++]=(Row){U(g,0x198),index,amount};
 }
 if(remaining)rows[(*n)++]=(Row){U(g,0x198),25,remaining};return 1;
}
static int admit_capture(B *group){
 B *c=colony_of(group);if(!c||virtual_colony(c))return 0;
 B *map=colony_map(c);if(!map)return 0;named_write(map,"mlopt122_capture_ready",0);
 uint32_t count=U(c,0x2c),n=0;int ok=0;
 if(!count||count>=4096||(U(c,0x10)&0xffffff)>=65536||!fill_jobs(c,0))return 0;
 Movement *movement=movement_enter();if(!movement)return 0;
 for(uint32_t i=0;i<count;i++){
  B *g=registry(0x335a1d0,U(P(c,0x20),(size_t)i*4));Row rows[26];uint32_t gn;
  if(!g||U(g,0x1a8)!=U(c,0x10)||!group_rows(g,rows,&gn))goto done;
  for(uint32_t j=0;j<gn;j++)if(!ledger_add(movement->dest,&n,4096,rows[j]))goto done;
 }
 int64_t total;if(!ledger_total(movement->dest,n,&total)||!total||!prepare_ledger(movement->dest,n))goto done;
 named_write(map,"mlopt122_capture_ready",100000);ok=1;
done:
 movement_leave(movement);return ok;
}
static int prepare_restore(B *group){
 B *c=colony_of(group);if(!c)return 0;B *map=colony_map(c);if(!map)return 0;
 named_write(map,"mlopt122_restore_ready",0);
 if(!virtual_colony(c))return 0;
 /* Restoration consumes the saved proxy directly. New real groups must not
    be forced through the fixed known-ethic ledger, especially modded arrivals. */
 named_write(map,"mlopt122_restore_ready",100000);return 1;
}
static int capture_colony(B *proxy){
 B *c=colony_of(proxy);if(!c||virtual_colony(c)||U(proxy,0x3d0))return 0;
 uint32_t count=U(c,0x2c),n=0;int result=0;
 if(count<2||count>4096)return 0;
 Movement *movement=movement_enter();if(!movement)return 0;
 for(uint32_t i=0;i<count;i++){
  B *g=registry(0x335a1d0,U(P(c,0x20),(size_t)i*4));
  if(!g||U(g,0x1a8)!=U(c,0x10))goto done;
  movement->targets[i]=g;if(g==proxy)continue;
  Row rows[26];uint32_t gn=0;if(!group_rows(g,rows,&gn))goto done;
  for(uint32_t j=0;j<gn;j++)if(!ledger_add(movement->dest,&n,4096,rows[j]))goto done;
 }
 int64_t total;if(!ledger_total(movement->dest,n,&total)||!total||!prepare_ledger(movement->dest,n))goto done;
 B *map=colony_map(c),*table=P(map,0x10);uint32_t last=U(map,0x1c)+map[0x20]+1;
 for(uint32_t i=0;i<last;i++){B *slot=table+(size_t)i*24;if(slot[4]&&slot[4]!=255&&is_template(key_name(*(uint16_t *)(slot+8))))I64(slot,16)=0;}
 write_ledger(c,movement->dest,n);
 static const B reason[48]={0};
 for(uint32_t i=0;i<count;i++){B *g=movement->targets[i];if(g!=proxy&&U(g,0x3d0))native_transfer132(proxy,g,(int)U(g,0x3d0),reason);}
 p130_queue(proxy);
 proxy_category=P(proxy,0x1a0);named_write(proxy+0x490,"mlopt122_proxy",100000);
 named_write(map,"mlopt122_virtual",100000);
 invalidate_budget(c);init_annual_deadline(proxy);
 result=1;
done:
 movement_leave(movement);return result;
}
static int proxy_group(B *g){
 static uint32_t proxy_key=UINT32_MAX;
 return marked(g,"mlopt122_proxy",&proxy_key)&&virtual_colony(colony_of(g));
}
static int compact_colony(B *c){
 if(!c||!virtual_colony(c)||!U(c,0x2c))return 0;
 uint32_t count=U(c,0x2c),n=0;B *keeper=0;int result=0;int64_t total=0;
 if(count>4096)return 0;
 Movement *movement=movement_enter();if(!movement)return 0;
 for(uint32_t i=0;i<count;i++){
  B *g=registry(0x335a1d0,U(P(c,0x20),(size_t)i*4));
  if(!g||U(g,0x1a8)!=U(c,0x10))goto done;
  movement->targets[i]=g;
  if(proxy_group(g)){if(keeper)goto done;keeper=g;}
 }
 if(!read_ledger(c,movement->dest,&n)||!ledger_total(movement->dest,n,&total))goto done;
 if(keeper){if(total!=U(keeper,0x3d0))goto done;}
 else {if(total||!proxy_category)goto done;}
 for(uint32_t i=0;i<count;i++){
  B *g=movement->targets[i];if(proxy_group(g))continue;
  Row rows[26];uint32_t gn=0;if(!group_rows(g,rows,&gn))goto done;
  for(uint32_t j=0;j<gn;j++)if(!ledger_add(movement->dest,&n,4096,rows[j]))goto done;
 }
 /* Pending real groups are not in the ledger until this commit. All native
    identities, totals and sparse capacity were checked before the first write. */
 if(!prepare_ledger(movement->dest,n))goto done;
 if(!keeper){
  B keybytes[24];for(unsigned j=0;j<24;j++)keybytes[j]=movement->targets[0][0x190+j];
  P(keybytes,16)=proxy_category;static const B reason[48]={0};
  keeper=FN(0xed77f0,B *(*)(B *,B *,int,const B *))(c,keybytes,0,reason);
  if(!keeper||keeper==P(base,0x3358888)||U(keeper,0x3d0))goto done;
 }
 write_ledger(c,movement->dest,n);
 named_write(keeper+0x490,"mlopt122_proxy",100000);
 static const B reason[48]={0};
 for(uint32_t i=0;i<count;i++){B *g=movement->targets[i];if(g==keeper)continue;
  int amount=(int)U(g,0x3d0);if(amount<=0){FN(0xed7ab0,void (*)(B *,B *))(c,g);*(uint16_t *)(g+0x188)|=1;}
  else native_transfer132(keeper,g,amount,reason);
 }
 p130_queue(keeper);
 named_write(colony_map(c),"mlopt122_dirty",0);result=1;
done:
 movement_leave(movement);return result;
}
static int transfer_population(B *dest,B *source,int amount,const B *reason);
/* A full sparse destination must become ordinary before accepting the move.
   Source counts have not been committed at this point. Never truncate a race
   or silently drop a legitimate arrival because our table is full. */
static int ordinary_receiver(B *dc,B *source,int amount,uint32_t species,const B *reason){
 uint32_t source_id=U(source,0x10);B *sc=colony_of(source),*category=worker_category();
 if(!category||!restore_colony(dc))return 0;
 named_write(colony_map(dc),"mlopt122_unsupported",100000);
 if(sc==dc)return 1; /* It was an internal consolidation, not immigration. */
 source=registry(0x335a1d0,source_id);if(!source)return 0;
 B groupkey[24]={0};P(groupkey,0)=base+0x25821d0;U(groupkey,8)=species;P(groupkey,16)=category;
 B *target=FN(0xed77f0,B *(*)(B *,B *,int,const B *))(dc,groupkey,0,reason);
 if(!target||target==P(base,0x3358888))return 0;
 return transfer_population(target,source,amount,reason);
}
static int transfer_population(B *dest,B *source,int amount,const B *reason){
 B *sc=colony_of(source),*dc=colony_of(dest);int sv=proxy_group(source),dv=proxy_group(dest);
 if((!sv&&!dv)||dest==source||amount<=0){native_transfer132(dest,source,amount,reason);return 1;}
 Movement *movement=movement_enter();if(!movement){return 0;}
 uint32_t sn=0,dn=0;int64_t st=0;int ok=0,allocated=0,committed=0;B *nested_proxy=0;
 if(sv){if(!read_ledger(sc,movement->source,&sn))goto done;}
 else {if(!group_rows(source,movement->source,&sn)){
  /* Unknown incoming ethics remain real. Materialize the receiver before the
     ordinary native transfer; never reject a legitimate refugee/arrival. */
  if(dv)ok=ordinary_receiver(dc,source,amount,U(source,0x198),reason);
  goto done;
 }}
 if(!ledger_total(movement->source,sn,&st)||st!=U(source,0x3d0))goto done;
 if(amount>st)amount=(int)st;
 if(!ledger_take(movement->source,movement->take,sn,amount))goto done;
 if(dv){
  if(!read_ledger(dc,movement->dest,&dn))goto done;
  
  for(uint32_t i=0;i<sn;i++)if(!ledger_add(movement->dest,&dn,4096,movement->take[i]))goto materialize_receiver;
  if(!prepare_ledger(movement->dest,dn))goto materialize_receiver;
  if(sv&&!prepare_ledger(movement->source,sn))goto done;
  write_ledger(dc,movement->dest,dn);
  if(sv)write_ledger(sc,movement->source,sn);
  native_transfer132(dest,source,amount,reason);
  p130_queue(dest);
  named_write(colony_map(dc),"mlopt122_dirty",100000);ok=1;
 }else{
  if(sv&&!prepare_ledger(movement->source,sn))goto done;
  /* Pre-create all destinations, before any source population is removed. */
  for(uint32_t i=0;i<sn;i++){movement->created[i]=0;movement->targets[i]=0;}
  allocated=1;
  for(uint32_t i=0;i<sn;i++){
   movement->targets[i]=0;if(!movement->take[i].count)continue;
   B keybytes[24];for(unsigned j=0;j<24;j++)keybytes[j]=dest[0x190+j];U(keybytes,8)=movement->take[i].species;
   B *g=FN(0xed7760,B *(*)(B *,B *))(dc,keybytes);
   if(!g||g==P(base,0x3358888)){g=FN(0xed77f0,B *(*)(B *,B *,int,const B *))(dc,keybytes,0,reason);movement->created[i]=1;}
   if(!g||g==P(base,0x3358888)||U(g,0x198)!=movement->take[i].species)goto done;
   movement->targets[i]=g;
  }
  /* No source count or saved row has changed yet. Every destination must be
     readable and fit before the first transfer; native transfer updates only
     its source/destination groups, so other validated species stay unchanged. */
  for(uint32_t i=0;i<sn;i++)if(movement->targets[i]){
   B *g=movement->targets[i];uint32_t bn=0;int64_t moved=0,existing=U(g,0x3d0);
   if(g==source||U(g,0x1a8)!=U(dc,0x10)||!native_ethics(g,movement->ethics,&bn))goto done;
   for(uint32_t j=0;j<sn;j++)if(movement->take[j].species==U(g,0x198))moved+=movement->take[j].count;
   if(moved>INT32_MAX-existing)goto done;
   for(uint32_t j=0;j<sn;j++)if(movement->take[j].species==U(g,0x198)&&movement->take[j].ethic<25)
    if(!merge_native_ethic(movement->ethics,&bn,ethic_ptrs[movement->take[j].ethic],movement->take[j].count))goto done;
   /* Bulk colony moves may choose an unmarked destination first, then resolve
      another species to the receiver's existing proxy. That target still needs
      its saved composition updated. Prepare it once, before either side commits. */
   if(proxy_group(g)){
    if(nested_proxy&&nested_proxy!=g)goto done;
    if(!nested_proxy){
     int64_t saved=0;
     if(!read_ledger(dc,movement->dest,&dn)||!ledger_total(movement->dest,dn,&saved)||saved!=existing)goto done;
     for(uint32_t j=0;j<sn;j++)if(movement->targets[j]==g)
      if(!ledger_add(movement->dest,&dn,4096,movement->take[j]))goto done;
     if(!prepare_ledger(movement->dest,dn))goto done;
     nested_proxy=g;
    }
   }
  }
  committed=1;
  if(nested_proxy)write_ledger(dc,movement->dest,dn);
  if(sv)write_ledger(sc,movement->source,sn);
  for(uint32_t i=0;i<sn;i++)if(movement->targets[i]){
   B *g=movement->targets[i];uint32_t species=movement->take[i].species;int moved=0;uint32_t bn=0;
   if(!native_ethics(g,movement->ethics,&bn))goto done;
   for(uint32_t j=i;j<sn;j++)if(movement->take[j].species==species){moved+=(int)movement->take[j].count;movement->targets[j]=0;}
   for(uint32_t j=0;j<sn;j++)if(movement->take[j].species==species&&movement->take[j].ethic<25)
    merge_native_ethic(movement->ethics,&bn,ethic_ptrs[movement->take[j].ethic],movement->take[j].count);
   native_transfer132(g,source,moved,reason);
   p130_queue(g);
   publish_native_ethics(g,movement->ethics,bn);
  }
  if(virtual_colony(dc))named_write(colony_map(dc),"mlopt122_dirty",100000);
  ok=1;
 }
 goto done;
materialize_receiver:
 for(uint32_t i=0;i<sn;i++)if(movement->take[i].count){ok=ordinary_receiver(dc,source,amount,movement->take[i].species,reason);break;}
done:
 if(allocated&&!committed&&!ok)for(uint32_t i=0;i<sn;i++)if(movement->created[i]&&movement->targets[i]&&!U(movement->targets[i],0x3d0)){
  FN(0xed7ab0,void (*)(B *,B *))(dc,movement->targets[i]);*(uint16_t *)(movement->targets[i]+0x188)|=1;
 }
 
 movement_leave(movement);return ok;
}
API void aggregate_transfer(B *dest,B *source,int amount,const B *reason){(void)transfer_population(dest,source,amount,reason);}
/* Colony ingress is shared by bombardment abduction, resettlement, passive
   migration, slave purchases and whole-colony evacuation. The caller normally
   copies the source category. A proxy category must never escape its colony. */
API B *aggregate_arrive(B *dc,const B *requested_key,B *source,int amount,const B *reason,int job_mode){
 B *sc=colony_of(source);int sv=proxy_group(source),dv=virtual_colony(dc);
 if((!sv&&!dv)||amount<=0||sc==dc)
  return FN(0xed78a0,B *(*)(B *,const B *,B *,int,const B *,int))(dc,requested_key,source,amount,reason,job_mode);
 B normal_key[24];for(unsigned i=0;i<24;i++)normal_key[i]=requested_key[i];
 if(sv){
  Movement *m=movement_enter();if(!m)return P(base,0x3358888);
  uint32_t n=0,first=UINT32_MAX;int64_t total=0;
  if(read_ledger(sc,m->source,&n)&&ledger_total(m->source,n,&total)&&total==U(source,0x3d0)){
   if(amount>total)amount=(int)total;
   if(ledger_take(m->source,m->take,n,amount))
    for(uint32_t i=0;i<n;i++)if(m->take[i].count){first=m->take[i].species;break;}
  }
  movement_leave(m);
  if(first==UINT32_MAX)return P(base,0x3358888);
  U(normal_key,8)=first;
  if(P(normal_key,16)==P(source,0x1a0)){
   B *category=worker_category();if(!category)return P(base,0x3358888);
   P(normal_key,16)=category;
  }
 }
 B route_key[24];for(unsigned i=0;i<24;i++)route_key[i]=normal_key[i];
 if(dv){
  B *keeper=0;uint32_t count=U(dc,0x2c);if(count>4096)return P(base,0x3358888);
  for(uint32_t i=0;i<count;i++){
   B *g=registry(0x335a1d0,U(P(dc,0x20),(size_t)i*4));
   if(!g||U(g,0x1a8)!=U(dc,0x10))return P(base,0x3358888);
   if(proxy_group(g)){if(keeper)return P(base,0x3358888);keeper=g;}
  }
  if(keeper)for(unsigned i=0;i<24;i++)route_key[i]=keeper[0x190+i];
 }
 B *received=FN(0xed78a0,B *(*)(B *,const B *,B *,int,const B *,int))(dc,route_key,source,amount,reason,job_mode);
 /* The transfer can materialize a full/unsupported virtual receiver. Its old
    proxy is then dead; return an actual ordinary group to the caller's event. */
 if(dv&&!virtual_colony(dc)){
  P(normal_key,16)=worker_category();
  if(!P(normal_key,16))return P(base,0x3358888);
  received=FN(0xed7760,B *(*)(B *,B *))(dc,normal_key);
 }
 return received;
}
API void aggregate_size_change(B *g,int delta,const B *reason){
 B *c=colony_of(g);
 if(!proxy_group(g)||!delta){FN(0x742f40,void (*)(B *,int,const B *))(g,delta,reason);return;}
 Movement *movement=movement_enter();if(!movement){return;}
 uint32_t n=0;int ok=0;int64_t total;
 if(!read_ledger(c,movement->dest,&n)||!ledger_total(movement->dest,n,&total))goto done;
 if(delta<0){if(delta<-(int)U(g,0x3d0))delta=-(int)U(g,0x3d0);if(!ledger_resize(movement->dest,n,total+delta))goto done;}
 else{
  Row incoming[26];uint32_t count=0;
  if(U(g,0x3d0)){if(!group_rows(g,incoming,&count)||!ledger_resize(incoming,count,delta))goto done;}
  else {incoming[0]=(Row){U(g,0x198),25,delta};count=1;}
  for(uint32_t i=0;i<count;i++)if(!ledger_add(movement->dest,&n,4096,incoming[i]))goto done;
 }
 if(!prepare_ledger(movement->dest,n))goto done;
 write_ledger(c,movement->dest,n);
 FN(0x742f40,void (*)(B *,int,const B *))(g,delta,reason);
 named_write(colony_map(c),"mlopt122_dirty",100000);ok=1;
done:
 
 movement_leave(movement);
}

static B *country_id(uint32_t id){
 B *db=P(base,0x335a1e8);uint32_t i=id&0xffffff;
 if(!db||id==UINT32_MAX||i>=U(db,0x20)||!P(db,0x18))return 0;
 B *p=P(P(db,0x18),(size_t)i*16+8);return p&&U(p,0x20)==id?p:0;
}
static B *colony_owner(B *c){
 if(!c)return 0;B *carrier=FN(0xdeb860,B *(*)(uint64_t))(*(uint64_t *)(c+0x10f8));
 if(!carrier)return 0;uint32_t id=UINT32_MAX;
 ((void (*)(B *,uint32_t *))P(P(carrier,0),0x58))(carrier,&id);return country_id(id);
}
static int live_ai(B *c){B *w=P(base,0x3359b98);return w&&w[0xa0]==1&&c&&country_id(U(c,0x20))==c&&!U(c,0x361c);}
/* A loaded affiliation vector may omit unaffiliated residents. The native
 * transfer scales its stored entries to the moved population, so complete the
 * neutral remainder first for our annual-AI census and virtual population.
 * This must also work during load, before world->live becomes true. Complete
 * vectors take only a bounded sum; no extra daily pass, worker or saved flag.
 */
static void native_transfer132(B *dest,B *source,int amount,const B *reason){
 if(amount>0&&source!=dest&&(*(uint64_t *)(base+0x3350420)&(UINT64_C(1)<<35))){
  unsigned n=U(source,0x22c);B *values=P(source,0x200);int64_t total=0;
  if(n<=4096&&U(source,0x20c)==n&&(!n||values)){
   for(unsigned i=0;i<n;i++){
    int32_t count=(int32_t)U(values,(size_t)i*4);
    if(count<0){total=-1;break;}total+=count;
   }
   if(total>=0&&total<U(source,0x3d0)){
    B *owner=colony_owner(colony_of(source));static uint32_t enabled=UINT32_MAX;
    if(proxy_group(source)||(owner&&!U(owner,0x361c)&&map_value(owner+0x1f18,"mlopt130_enabled",&enabled)==100000))
     FN(0x7477d0,void (*)(B *))(source);
   }
  }
 }
 FN(0x74bf30,void (*)(B *,B *,int,const B *))(dest,source,amount,reason);
}
static B *context_country(B *ctx){
 if(!ctx)return 0;uint64_t kind=*(uint64_t *)(ctx+8);uint32_t id=U(ctx,0x10);
 if(kind==4)return country_id(id);
 if(kind==0x20){B *g=registry(0x335a1d0,id);return g?colony_owner(colony_of(g)):0;}
 if(kind==2||kind==8||kind==0x10000000000ull){
  B *c=FN(0xb05220,B *(*)(B *))(ctx);return c==P(base,0x3359b88)?0:colony_owner(c);
 }
 return 0;
}
static B *context_owner(B *ctx){
 if(!ctx)return 0;
 B *c=context_country(ctx);if(c)return c;
 B *p=P(ctx,0x40);
 for(unsigned n=0;p&&p!=ctx&&n<16;n++){c=context_country(p);if(c)return c;B *next=P(p,0x40);if(next==p)break;p=next;}
 /* ROOT is+30; +38 is FROM and can be the foreign sender of a player's
    event. Do not prohibit a player's variant because that sender is an AI. */
 B *root=P(ctx,0x30);if(root&&root!=ctx){c=context_country(root);if(c)return c;}
 return 0;
}
static int cyberization132(B *country){
 static uint32_t gate=UINT32_MAX;
 return country&&map_value(country+0x1f18,"mlopt132_cyber_depth",&gate)>0;
}
API unsigned char aggregate_can_modify(B *rules,B *country,B *species,B *tooltip){
 if(live_ai(country)&&!cyberization132(country)){return 0;}
 return FN(0x62a410,unsigned char (*)(B *,B *,B *,B *))(rules,country,species,tooltip);
}
API B *aggregate_script_species(B *world,B *builder,uint32_t hint,B *ctx){
 B *parent=registry(0x335a1e0,U(builder,0x38));
 B *owner=context_owner(ctx);
 if(parent&&live_ai(owner)&&!cyberization132(owner)){U(world,0x208)=U(parent,0x10);return parent;}
 return FN(0x303e30,B *(*)(B *,B *,uint32_t,unsigned char))(world,builder,hint,0);
}
API B *aggregate_action_species(B *world,B *builder,uint32_t hint,unsigned char flag){
 B *country=country_id(U(builder,-8)),*parent=registry(0x335a1e0,U(builder,-4));
 if(parent&&live_ai(country)){U(world,0x208)=U(parent,0x10);return parent;}
 return FN(0x303e30,B *(*)(B *,B *,uint32_t,unsigned char))(world,builder,hint,flag);
}

typedef struct {B *world;uint32_t day,recipient,donor;} MigrationPair;
static MigrationPair migration_pair;

static int migration_command(B *group,int command){
 B *w=P(base,0x3359b98);if(!w||w[0xa0]!=1)return 0;
 if(command==7){migration_pair.world=w;migration_pair.day=simulation_day(w);migration_pair.recipient=U(group,0x10);migration_pair.donor=UINT32_MAX;return 1;}
 if(migration_pair.world!=w||migration_pair.day!=simulation_day(w))return 0;
 migration_pair.donor=U(group,0x10);return 1;
}
static uint32_t mix_seed(uint32_t x){x^=x>>16;x*=0x7feb352d;x^=x>>15;x*=0x846ca68b;x^=x>>16;return x;}
static uint32_t next_growth_key=UINT32_MAX,growth_carry_key=UINT32_MAX;

static void init_annual_deadline(B *group){
 B *c=colony_of(group),*w=P(base,0x3359b98);if(!c||!w||!proxy_group(group))return;
 B *map=colony_map(c);uint32_t id=key("mlopt122_next_growth_day",&next_growth_key);
 if(id!=UINT32_MAX&&FN(0x892460,unsigned char (*)(B *,uint16_t))(map,(uint16_t)id))return;
 named_write(map,"mlopt122_next_growth_day",((int64_t)simulation_day(w)+360)*100000);
}
static int annual_tick(B *group){
 B *c=colony_of(group),*w=P(base,0x3359b98);if(!c||!w||!virtual_colony(c)||!live_ai(colony_owner(c)))return 0;
 B *map=colony_map(c);int64_t next=map_value(map,"mlopt122_next_growth_day",&next_growth_key),following;

 if(next<0||next%100000||ledger_due(simulation_day(w),next/100000,360,&following)!=1)return 0;
 if(!compact_colony(c))return 0;
 group=registry(0x335a1d0,U(P(c,0x20),0));if(!group||!proxy_group(group))return 0;
 int64_t remainder=map_value(map,"mlopt122_growth_carry",&growth_carry_key),growth;
 if(remainder<0||remainder>=10000000||remainder%100000)return 0;
 unsigned carry=(unsigned)(remainder/100000);
 if(!ledger_annual_growth(U(group,0x3d0),&carry,&growth))return 0;
 named_write(group+0x490,"mlopt122_growth",growth*100000);
 if(!resize_saved_template(group))return 0;
 named_write(map,"mlopt122_growth_carry",carry*100000);
 named_write(map,"mlopt122_next_growth_day",following*100000);
 
 return 1;
}
static int resize_saved_template(B *group){
 static uint32_t growth_key=UINT32_MAX,carry_key=UINT32_MAX;
 B *c=colony_of(group),*w=P(base,0x3359b98);int64_t raw=value_of(group,"mlopt122_growth",&growth_key);
 
 if(!c||!w||raw<0||raw%100000||raw/100000>INT32_MAX)return 0;
 if(U(c,0x2c)>1&&!compact_colony(c))return 0;
 if(U(c,0x2c)!=1||!proxy_group(group))return 0;
 Movement *movement=movement_enter();if(!movement)return 0;
 uint32_t n=0,dn=0;int64_t total=0,donor_total=0,growth=raw/100000,foreign=0;int ok=0;
 B *donor=0;
 if(migration_pair.world==w&&migration_pair.day==simulation_day(w)&&migration_pair.recipient==U(group,0x10))donor=registry(0x335a1d0,migration_pair.donor);
 migration_pair=(MigrationPair){0};
 if(!read_ledger(c,movement->dest,&n)||!ledger_total(movement->dest,n,&total)||total!=U(group,0x3d0))goto done;
 
 if(donor&&donor!=group){
  B *dc=colony_of(donor);
  if(virtual_colony(dc)){if(!read_ledger(dc,movement->source,&dn))goto done;}
  else if(!group_rows(donor,movement->source,&dn)){
   /* New aggregate growth does not take living people from the donor. An
      unrecognized modded ethic must not cancel a whole year's growth. Keep
      its real species and leave the new person's ethic unspecified. */
   movement->source[0]=(Row){U(donor,0x198),25,U(donor,0x3d0)};dn=1;
  }
  if(!ledger_total(movement->source,dn,&donor_total))goto done;
 }
 int64_t saved_carry=map_value(colony_map(c),"mlopt122_migration_carry",&carry_key);
 if(saved_carry<0||saved_carry>900000||saved_carry%100000)goto done;
 unsigned carry=(unsigned)(saved_carry/100000);
 if(!ledger_migration_share(growth,donor_total>0,&carry,&foreign)||!ledger_resize(movement->dest,n,total+growth-foreign))goto done;
 if(foreign){
  uint64_t pick=mix_seed(simulation_day(w)^U(c,0x10)^U(donor,0x10));pick=pick%(uint64_t)donor_total;
  uint32_t species=0;for(uint32_t i=0;i<dn;i++){if(pick<(uint64_t)movement->source[i].count){species=movement->source[i].species;break;}pick-=(uint64_t)movement->source[i].count;}
  uint32_t selected=0;for(uint32_t i=0;i<dn;i++)if(movement->source[i].species==species)movement->take[selected++]=movement->source[i];
  if(!selected||!ledger_resize(movement->take,selected,foreign))goto done;
  for(uint32_t i=0;i<selected;i++)if(!ledger_add(movement->dest,&n,4096,movement->take[i]))goto done;
 }
 if(!prepare_ledger(movement->dest,n))goto done;
 write_ledger(c,movement->dest,n);named_write(colony_map(c),"mlopt122_migration_carry",carry*100000);
 static const B reason[48]={0};FN(0x742f40,void (*)(B *,int,const B *))(group,(int)growth,reason);
 ok=1;
done:
 
 movement_leave(movement);return ok;
}

static int reset_runtime_buffers(void){
 if(movement_depth)return 0;
 for(uint32_t i=0;i<65536;i++)budgets[i]=(BudgetStamp){0};
 migration_pair=(MigrationPair){0};proxy_category=0;
 for(unsigned i=0;i<25;i++)ethic_ptrs[i]=0;
 return 1;
}
static void synchronize_control(B *country){
 B *w=P(base,0x3359b98);if(!w||w[0xa0]!=1||base[0x339b42b]||!country||country_id(U(country,0x20))!=country)return;
 B *db=P(base,0x3357520);if(!db)return;
 const char *name="mlopt122_on_human";size_t len=0;while(name[len])len++;
 B s[48]={0};P(s,16)=(B *)name;I64(s,32)=len;I64(s,40)=len>15?len:16;
 B *slot=0;FN(0x297070,void (*)(B *,B **,B *))(db+0x68,&slot,s);
 if(!slot||slot[4]==255||!P(slot,0x38)||P(slot,0x38)[0x71])return;
 B context[368];FN(0x429770,void (*)(B *))(context);
 I64(context,8)=4;U(context,0x10)=U(country,0x20);
 FN(0x544ff0,uint64_t (*)(B *,B *,B *,unsigned,B *))(0,P(slot,0x38),context,0,0);
 FN(0x2d0040,void (*)(B *))(context+0x70);
 for(int offset=0x58;offset>=0x48;offset-=8){B *p=P(context,offset);if(p)((void (*)(B *,unsigned))P(P(p,0),0))(p,1);}
 FN(0x2cfa00,void (*)(B *))(P(context,0x60));
}
API void aggregate_set_player(B *player,B *country){
 uint32_t previous=player?U(player,0x5c):UINT32_MAX;
 FN(0x6195c0,void (*)(B *,B *))(player,country);
 if(!player||U(player,0x5c)==previous)return;
 synchronize_control(country_id(previous));
 synchronize_control(country_id(U(player,0x5c)));
}

static B *worker_category(void){
 B *db=P(base,0x33574d8);if(!db)return 0;
 uint32_t n=U(db,0x64);B *items=P(db,0x58);if(n>65536||(n&&!items))return 0;
 for(uint32_t i=0;i<n;i++){
  B *p=P(items,(size_t)i*8);if(!p||p[0x71]||I64(p,0x30)!=6)continue;
  const char *name=I64(p,0x38)>15?(const char *)P(p,0x20):(const char *)(p+0x20);
  if(name&&equal(name,"worker"))return p;
 }
 return 0;
}
static int native_ethics(B *g,NativeEthic *rows,uint32_t *n){
 B *stat=g+0x1d0;
 if(!P(stat,0)||!P(P(stat,0),0x38))return 0;
 B *keys=((B *(*)(B *))P(P(stat,0),0x38))(stat);
 if(!keys)return 0;
 uint32_t count=U(keys,0x14);B *values=P(stat,0x10),*ptrs=P(keys,8);*n=0;
 if(count>4096||(count&&(!values||!ptrs)))return 0;
 int64_t total=0;
 for(uint32_t i=0;i<count;i++){
  B *e=P(ptrs,(size_t)i*8);int64_t amount=(int32_t)U(values,(size_t)i*4);
  if(!e||U(e,0x10)==UINT32_MAX||amount<0||amount>(int64_t)U(g,0x3d0)-total)return 0;
  total+=amount;rows[(*n)++]=(NativeEthic){e,amount};
 }
 return 1;
}
static int merge_native_ethic(NativeEthic *rows,uint32_t *n,B *ethic,int64_t amount){
 if(!amount||!ethic)return 1;
 for(uint32_t i=0;i<*n;i++)if(rows[i].ethic==ethic){rows[i].count+=amount;return rows[i].count<=INT32_MAX;}
 if(*n>=4096)return 0;rows[(*n)++]=(NativeEthic){ethic,amount};return 1;
}
static void publish_native_ethics(B *g,const NativeEthic *rows,uint32_t n){
 B *stat=g+0x1d0;((void (*)(B *))P(P(stat,0),0x30))(stat);
 for(uint32_t i=0;i<n;i++)if(rows[i].count)FN(0x4964f0,int (*)(B *,int,B *))(stat,(int)rows[i].count,rows[i].ethic);
}

/* Reacquire by the full handle before using a destination from a previous
 * lookup. A registry slot may be recycled before the second species returns.
 * No object references escape this synchronous restoration. */
static int restore_target155(B *g,uint32_t id,uint32_t colony,uint32_t species){
 return g&&g!=P(base,0x3358888)&&registry(0x335a1d0,id)==g&&
        U(g,0x1a8)==colony&&U(g,0x198)==species;
}
static int restore_colony(B *c){
 if(!c||!virtual_colony(c))return 0;
 B *map=colony_map(c),*category=worker_category(),*proxy=0;
 uint32_t sn=0,count=U(c,0x2c);int64_t saved_total=0;int ok=0,barrier_set=0;
 if(!map||!category||count>4096||(count&&!P(c,0x20)))return 0;
 uint32_t target_ids[4096],cid=U(c,0x10),proxy_id=UINT32_MAX;
 B *world=P(base,0x3359b98);
 Movement *m=movement_enter();if(!m)return 0;
 if(!read_ledger(c,m->source,&sn)||!ledger_total(m->source,sn,&saved_total))goto done;
 for(uint32_t i=0;i<sn;i++){
  if(m->source[i].ethic<25&&!ethic_ptrs[m->source[i].ethic])goto done;
  m->targets[i]=0;m->created[i]=0;
 }
 for(uint32_t i=0;i<count;i++){
  B *g=registry(0x335a1d0,U(P(c,0x20),(size_t)i*4));
  if(!g||U(g,0x1a8)!=U(c,0x10))goto done;
  if(proxy_group(g)){if(proxy)goto done;proxy=g;proxy_id=U(g,0x10);}
  else {
   uint32_t nn=0;if(!native_ethics(g,m->ethics,&nn))goto done;
  }
 }
 if((proxy?(int64_t)U(proxy,0x3d0):0)!=saved_total)goto done;
 /* One destination per saved species. Preflight every existing destination;
    all zero-sized missing destinations are allocated before removing anyone. */
 for(uint32_t i=0;i<sn;i++){
  uint32_t j=0;while(j<i&&m->source[j].species!=m->source[i].species)j++;
  if(j<i)continue;
  B groupkey[24]={0};P(groupkey,0)=base+0x25821d0;U(groupkey,8)=m->source[i].species;P(groupkey,16)=category;
  B *g=FN(0xed7760,B *(*)(B *,B *))(c,groupkey);
  if(g==P(base,0x3358888))g=0;
  if(g){
   target_ids[i]=U(g,0x10);
   if(!restore_target155(g,target_ids[i],cid,m->source[i].species))goto done;
  }
  int64_t amount=0;for(uint32_t k=i;k<sn;k++)if(m->source[k].species==m->source[i].species)amount+=m->source[k].count;
  uint32_t gn=0;if(g&&(!native_ethics(g,m->ethics,&gn)||g==proxy||amount>INT32_MAX-(int64_t)U(g,0x3d0)))goto done;
  for(uint32_t k=i;k<sn;k++)if(m->source[k].species==m->source[i].species&&m->source[k].ethic<25)
   if(!merge_native_ethic(m->ethics,&gn,ethic_ptrs[m->source[k].ethic],m->source[k].count))goto done;
  m->targets[i]=g;
 }
 named_write(map,"mlopt122_restoring",100000);barrier_set=1;
 for(uint32_t i=0;i<sn;i++){
  uint32_t j=0;while(j<i&&m->source[j].species!=m->source[i].species)j++;
  if(j<i||m->targets[i])continue;
  B groupkey[24]={0};P(groupkey,0)=base+0x25821d0;U(groupkey,8)=m->source[i].species;P(groupkey,16)=category;
  static const B reason[48]={0};B *g=FN(0xed77f0,B *(*)(B *,B *,int,const B *))(c,groupkey,0,reason);
  if(!g||g==P(base,0x3358888)||U(g,0x3d0)||U(g,0x198)!=m->source[i].species)goto undo_empty;
  target_ids[i]=U(g,0x10);
  if(!restore_target155(g,target_ids[i],cid,m->source[i].species))goto undo_empty;
  m->targets[i]=g;m->created[i]=1;
 }
 /* Validate the WHOLE set before the first resident moves. Checking only at
    the current iteration could abandon a half-restored multi-species ledger. */
 if(P(base,0x3359b98)!=world||colony_id(cid)!=c||colony_map(c)!=map||
    (proxy&&(registry(0x335a1d0,proxy_id)!=proxy||U(proxy,0x1a8)!=cid||
             (int64_t)U(proxy,0x3d0)!=saved_total||!proxy_group(proxy))))goto undo_empty;
 for(uint32_t i=0;i<sn;i++)if(m->targets[i]){
  B *g=m->targets[i];
  if(!restore_target155(g,target_ids[i],cid,m->source[i].species)||g==proxy)goto undo_empty;
  /* A newly allocated destination can have no usable ethics table.
     Verify capacity and the complete native write interface for every
     destination, including the last one, before moving anyone. */
  uint32_t gn=0;
  if(!native_ethics(g,m->ethics,&gn)||!P(g+0x1d0,0)||!P(P(g+0x1d0,0),0x30))goto undo_empty;
  int64_t total=U(g,0x3d0);
  for(uint32_t k=i;k<sn;k++)if(m->source[k].species==m->source[i].species){
   total+=m->source[k].count;
   if(total>INT32_MAX)goto undo_empty;
   if(m->source[k].ethic<25&&(!ethic_ptrs[m->source[k].ethic]||
      !merge_native_ethic(m->ethics,&gn,ethic_ptrs[m->source[k].ethic],m->source[k].count)))goto undo_empty;
  }
 }
 for(uint32_t i=0;i<sn;i++)if(m->targets[i]){
  B *g=m->targets[i];uint32_t gn=0;int amount=0;
  /* No cross-colony hooks occur in these native same-colony transfers. */
  if(!native_ethics(g,m->ethics,&gn))goto done;
  for(uint32_t k=i;k<sn;k++)if(m->source[k].species==m->source[i].species){
   amount+=(int)m->source[k].count;
   if(m->source[k].ethic<25)merge_native_ethic(m->ethics,&gn,ethic_ptrs[m->source[k].ethic],m->source[k].count);
  }
  static const B reason[48]={0};native_transfer132(g,proxy,amount,reason);
  p130_queue(g);
  publish_native_ethics(g,m->ethics,gn);
 }
 named_write(map,"mlopt122_virtual",0);named_write(map,"mlopt122_budget",0);
 named_write(map,"mlopt122_restore_ready",0);invalidate_budget(c);U(c,0x1210)|=16;
 ok=1;goto done;
undo_empty:
 for(uint32_t i=0;i<sn;i++)if(m->created[i]&&P(base,0x3359b98)==world&&colony_id(cid)==c&&
    restore_target155(m->targets[i],target_ids[i],cid,m->source[i].species)&&!U(m->targets[i],0x3d0)){
  FN(0xed7ab0,void (*)(B *,B *))(c,m->targets[i]);
  if(P(base,0x3359b98)==world&&registry(0x335a1d0,target_ids[i])==m->targets[i])
   *(uint16_t *)(m->targets[i]+0x188)|=1;
 }
done:
 if(barrier_set&&P(base,0x3359b98)==world&&colony_id(cid)==c&&colony_map(c)==map)
  named_write(map,"mlopt122_restoring",0);
 movement_leave(m);return ok;
}

/* Only the exact on_host_new_species call in7C6970 is replaced. Its two
   contexts contain scopes/RNG and empty local-variable containers. Delay that
   notification until the current population operation commits, not a game day.
   Country species-cache maintenance remains in the original function. */

static int bare_notice_context(B *c){
 return c&&P(c,0)==base+0x255ddb8&&P(c,0x30)==c&&P(c,0x40)==c&&
  !P(c,0x48)&&!P(c,0x50)&&!P(c,0x58)&&!P(c,0x60)&&
  P(c,0x70)==base+0x25294c8&&P(c,0x78)==c+0x88&&I64(c,0x80)==4;
}
API uint64_t aggregate_host_notice(B *db,B *name,B *context,uint32_t mode,B *extra){
 Movement *m=__atomic_load_n(&movement_owner,__ATOMIC_ACQUIRE)==movement_thread()?active_movement:0;
 if(m&&m->thread==movement_thread()){
  B *from=P(context,0x38);
  if(m->event_count<4096&&!mode&&!extra&&bare_notice_context(context)&&bare_notice_context(from)&&
     I64(context,8)==4&&I64(from,8)==0x800&&P(from,0x38)==from){
   HostNotice *n=&m->events[m->event_count++];
   for(unsigned i=0;i<40;i++){n->country[i]=context[i];n->species[i]=from[i];}
   for(unsigned i=0;i<2;i++){n->country_seed[i]=U(context,0x68+4*i);n->species_seed[i]=U(from,0x68+4*i);}
   n->country_flags=*(uint16_t *)(context+0x168);n->species_flags=*(uint16_t *)(from+0x168);
   return 0;
  }
  
 }
 return FN(0x544f30,uint64_t (*)(B *,B *,B *,uint32_t,B *))(db,name,context,mode,extra);
}
static void destroy_notice_context(B *c){
 FN(0x2d0040,void (*)(B *))(c+0x70);
 for(int offset=0x58;offset>=0x48;offset-=8){B *p=P(c,offset);if(p)((void (*)(B *,unsigned))P(P(p,0),0))(p,1);}
 FN(0x2cfa00,void (*)(B *))(P(c,0x60));
}
static void flush_host_notices(Movement *m){
 for(uint32_t j=0;j<m->event_count;j++){
  HostNotice *n=&m->events[j];
  if(!country_id(U(n->country,0x10))||!registry(0x335a1e0,U(n->species,0x10))){continue;}
  B context[368],from[368];FN(0x429770,void (*)(B *))(context);FN(0x429770,void (*)(B *))(from);
  for(unsigned i=0;i<40;i++){context[i]=n->country[i];from[i]=n->species[i];}
  for(unsigned i=0;i<2;i++){U(context,0x68+4*i)=n->country_seed[i];U(from,0x68+4*i)=n->species_seed[i];}
  *(uint16_t *)(context+0x168)=n->country_flags;*(uint16_t *)(from+0x168)=n->species_flags;
  P(context,0x38)=from;
  const char *label="on_host_new_species";B name[48]={0};P(name,16)=(B *)label;I64(name,32)=19;I64(name,40)=19;
  FN(0x544f30,uint64_t (*)(B *,B *,B *,uint32_t,B *))(P(base,0x3357520),name,context,0,0);
  destroy_notice_context(context);destroy_notice_context(from);
 }
}

/* Preserve ideology affiliation when virtual residents move across empires.
 * Native population transfers already apportion counts. Only foreign faction
 * handles need remapping to the recipient's faction for the same ideology.
 */
static B *p130_resolve(uint32_t rva,uint32_t id,unsigned off){
 B *db=P(base,rva);unsigned slot=id&0xffffff;if(!db||id==UINT32_MAX||slot>=U(db,0x20)||!P(db,0x18))return 0;
 B *p=P(P(db,0x18),(size_t)slot*16+8);return p&&U(p,off)==id?p:0;
}
/* The game returns a non-null, read-only module for a country without
   factions. Never use a module as a write target on pointer truth alone. */
static B *p155_manager(B *country){
 B *m=P(country,0x2f60);
 return m&&m!=P(base,0x3358420)&&P(m,0x10)==country?m:0;
}
typedef struct {B *world,*country,*manager,*colony,*group;uint32_t cid,colid,gid;} P155Transfer;
static int p155_current(const P155Transfer *t){
 return P(base,0x3359b98)==t->world&&t->world[0xa0]==1&&country_id(t->cid)==t->country&&
        registry(0x335a1d0,t->gid)==t->group&&U(t->group,0x1a8)==t->colid&&
        colony_id(t->colid)==t->colony&&colony_owner(t->colony)==t->country&&
        p155_manager(t->country)==t->manager;
}
static B *p155_ideology(uint32_t id){
 B *p=p130_resolve(0x335a390,id,8);return p&&!p[0x318]?p:0;
}
static B *p155_local(uint32_t id,uint32_t country,uint32_t ideology){
 B *f=p130_resolve(0x335a210,id,8);
 return f&&!f[0x18]&&U(f,0x28)==country&&(ideology==UINT32_MAX||U(f,0x2c)==ideology)?f:0;
}
static void p130_remap(B *g){
 if(!g||!(*(uint64_t *)(base+0x3350420)&(UINT64_C(1)<<35)))return;
 B *world=P(base,0x3359b98),*colony=colony_of(g),*country=colony_owner(colony);
 if(!world||!country||registry(0x335a1d0,U(g,0x10))!=g)return;
 unsigned n=U(g,0x22c);B *ids=P(g,0x220),*values=P(g,0x200);
 if(!n||n>4096||n!=U(g,0x20c)||!ids||!values)return;
 struct {uint32_t faction,ideology,original,from_country,from_ideology;int count;} rows[4096];unsigned changed=0;
 uint32_t gid=U(g,0x10),cid=U(country,0x20),population=U(g,0x3d0);uint64_t total=0;
 P155Transfer t={world,country,p155_manager(country),colony,g,cid,U(colony,0x10),gid};
 if(population>INT32_MAX)return;
 for(unsigned i=0;i<n;i++){
  rows[i].original=rows[i].faction=U(ids,4*i);rows[i].count=(int)U(values,4*i);rows[i].ideology=UINT32_MAX;
  if(rows[i].count<0)return;total+=(unsigned)rows[i].count;if(total>population)return;
  if(rows[i].faction==UINT32_MAX||!rows[i].count)continue;
  B *f=p130_resolve(0x335a210,rows[i].faction,8);
  if(!f||f[0x18])return;
  rows[i].from_country=U(f,0x28);rows[i].from_ideology=U(f,0x2c);
  if(U(f,0x28)!=cid){
   /* Without a local manager the existing native remainder routine puts
      only these followers in the unaffiliated bucket. No population writes. */
   if(!t.manager)rows[i].faction=UINT32_MAX;
   else {rows[i].ideology=U(f,0x2c);if(!p155_ideology(rows[i].ideology))return;}
   changed++;
  }
 }
 if(!changed)return;
 for(unsigned i=0;i<n;i++)if(rows[i].ideology!=UINT32_MAX){
  B *ideology=p155_ideology(rows[i].ideology);if(!ideology||!p155_current(&t))return;
  uint32_t id=UINT32_MAX;
  FN(0x93fd60,uint32_t *(*)(B *,uint32_t *,uint32_t))(ideology,&id,cid);
  if(!p155_current(&t)||p155_ideology(rows[i].ideology)!=ideology)return;
  B *f=p155_local(id,cid,rows[i].ideology);
  if(!f){
   /* A stale or foreign handle is not proof of an empty faction slot. */
   B *db=P(base,0x335a210);
   if(id!=UINT32_MAX||!db||!P(db,0x18))return;
   B *type=P(ideology,0x18),*def=type?P(type,0x120):0;if(!def)return;
   B *created=FN(0x754d80,B *(*)(B *,B *,unsigned char,uint32_t))(t.manager,def,0,rows[i].ideology);
   /* The returned object may have been destroyed by an event. Compare by
      identity only, then use a fresh registration for all field reads. */
   if(!created||!p155_current(&t)||p155_ideology(rows[i].ideology)!=ideology)return;
   id=UINT32_MAX;
   FN(0x93fd60,uint32_t *(*)(B *,uint32_t *,uint32_t))(ideology,&id,cid);
   if(!p155_current(&t)||p155_ideology(rows[i].ideology)!=ideology||
      p155_local(id,cid,rows[i].ideology)!=created)return;
  }
  rows[i].faction=id;
 }
 /* Faction-created callbacks run only after the parent population transaction
  * has committed. If they change this group, never overwrite their result. */
 if(!p155_current(&t)||U(g,0x3d0)!=population||U(g,0x22c)!=n||U(g,0x20c)!=n)return;
 ids=P(g,0x220);values=P(g,0x200);
 if(!ids||!values||!P(g+0x1f0,0)||!P(P(g+0x1f0,0),0x30))return;
 for(unsigned i=0;i<n;i++){
  if(U(ids,4*i)!=rows[i].original||(int)U(values,4*i)!=rows[i].count)return;
  if(rows[i].count&&rows[i].original!=UINT32_MAX&&
     !p155_local(rows[i].original,rows[i].from_country,rows[i].from_ideology))return;
  if(rows[i].count&&rows[i].faction!=UINT32_MAX&&!p155_local(rows[i].faction,cid,rows[i].ideology))return;
 }
 /* From this point on the source identities are dead. Reuse these two
    fields as local chain links. Group by full destination ID in first-seen
    order. Do not retain any pointer or change the native write sequence. */
 if(n<16){
  for(unsigned i=0;i<n;i++)for(unsigned j=0;j<i;j++)if(rows[j].faction==rows[i].faction){
   if(rows[i].count>INT32_MAX-rows[j].count)return;
   rows[j].count+=rows[i].count;rows[i].count=0;break;
  }
 }else{
  for(unsigned i=0;i<n;i++)rows[i].from_country=UINT32_MAX;
  for(unsigned i=0;i<n;i++){
   uint32_t h=rows[i].faction*2654435761u;
   uint32_t bucket=(uint32_t)(((uint64_t)h*n)>>32);
   unsigned j=rows[bucket].from_country;
   while(j!=UINT32_MAX&&rows[j].faction!=rows[i].faction)j=rows[j].from_ideology;
   if(j==UINT32_MAX){
    rows[i].from_ideology=rows[bucket].from_country;
    rows[bucket].from_country=i;
   }else{
    if(rows[i].count>INT32_MAX-rows[j].count)return;
    rows[j].count+=rows[i].count;rows[i].count=0;
   }
  }
 }
 B *stat=g+0x1f0;((void (*)(B *))P(P(stat,0),0x30))(stat);
 for(unsigned i=0;i<n;i++)if(rows[i].count>0&&rows[i].faction!=UINT32_MAX)
  FN(0x74d030,uint64_t (*)(B *,int,uint32_t))(stat,rows[i].count,rows[i].faction);
 FN(0x7477d0,void (*)(B *))(g);
}
static void p130_queue(B *g){
 Movement *m=active_movement;if(!m||!g||!(*(uint64_t *)(base+0x3350420)&(UINT64_C(1)<<35)))return;
 uint32_t id=U(g,0x10);
 /* Keep the native publication order. A Movement is private to this
    transaction; nested operations get their own storage. Build the index
    lazily at the first 32 distinct groups. No hash match is authoritative. */
 if(m->remap_count>=4096)return;
 if(m->remap_count<32){
  for(unsigned i=0;i<m->remap_count;i++)if(m->remap_ids[i]==id)return;
  m->remap_ids[m->remap_count++]=id;
  if(m->remap_count==32){
   for(unsigned i=0;i<256;i++)m->head180[i]=0;
   for(unsigned i=0;i<32;i++){
    unsigned bucket=(m->remap_ids[i]*2654435761u)>>24;
    m->prev180[i]=m->head180[bucket];
    m->head180[bucket]=(uint16_t)(i+1);
   }
  }
  return;
 }
 unsigned bucket=(id*2654435761u)>>24;
 for(unsigned p=m->head180[bucket];p;p=m->prev180[p-1])
  if(m->remap_ids[p-1]==id)return;
 unsigned i=m->remap_count++;
 m->remap_ids[i]=id;
 m->prev180[i]=m->head180[bucket];
 m->head180[bucket]=(uint16_t)(i+1);
}

static int ai130_membership_disabled(Byte *country){
 if(!live_ai(country))return 0;Byte *def=PTR(country,0x2f28);if(!def)return 0;
 Byte *s=def+0x20;const char *name=*(uint64_t *)(s+24)>15?(const char *)PTR(s,0):(const char *)s;
 return equal(name,"default");
}
