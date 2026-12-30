#define M_CHANNEL 151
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

/* 159. Annual country AI order selection and planetary decision review. */
#include <stdint.h>
typedef unsigned char Byte;
#define EXPORT __declspec(dllexport)
#define PTR(p,n) (*(Byte **)((p)+(n)))
#define U32(p,n) (*(uint32_t *)((p)+(n)))
#define U64(p,n) (*(uint64_t *)((p)+(n)))
static Byte *base;
int native_entry(void *module,unsigned reason,void *reserved){return 1;}
EXPORT unsigned configure(Byte *image){
    if (!image || (base && image!=base)) return 0;
    base=image;
    return 1;
}

enum { FIRST_HOUR=43800000, HOURS=24, YEAR=360 };
/* 159. One issue per 360 elapsed days for each admitted channel.
 * Store identity tokens only. Never dereference a remembered game address.
 * Each physical channel has its own cooldown even if a command re-enters.
 * Out-of-range and colliding users retain native behavior. */
enum { N159=4096, SPACING159=360 };
typedef struct {
    uintptr_t world,db,minister,ai,country;
    uint32_t id,stamp,seen,human,revision,lock;
} Calendar159;
_Static_assert(sizeof(Calendar159)==64,"calendar stride");
static _Alignas(64) Calendar159 calendar159[2][N159];
/* Both calendars share eligibility but neither can advance the other's
   appointment. A forecast may skip only an appointment already deferred.
   The native call, its effects, and rescheduling stay on the original thread. */
#define M_CAP 1024
typedef struct {
    MU id,human,revision,deadline,weekly,flags,enabled,through;
    MQ country,minister,ai,db,type;
} MRow;
static int m_prepare(MRow *r,MU day){
    if(!(r->flags&1)||!(r->flags&(r->weekly?8u:0x20080u))||!r->enabled||
       r->deadline<=day+1u)return 0;
    /* Never skip the appointment or move it. The eligibility snapshot
       can be old, but the original date remains the last word. */
    MU span=r->deadline-day-1u;
    r->through=day+(span>180u?180u:span);
    return 1;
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

static void m_plan(MU weekly,MU id,MU human,MU rev,MU stamp,Byte *db,Byte *c,Byte *ai,Byte *minister){
    MNow n;if(!m_now(&n)||stamp<=n.day+1u)return;
    MCell *owner=m_offer(&n,m_hash(((MQ)id<<1)+weekly));if(!owner)return;
    MRow *r=&owner->row;Byte *type=PTR(c,0x2f28);
    r->id=id;r->human=human;r->revision=rev;r->deadline=stamp;r->weekly=weekly;
    r->flags=U32(type,0xc4);r->enabled=ai[0x378]&&ai[0x379];r->type=(uintptr_t)type;
    r->db=(uintptr_t)db;r->country=(uintptr_t)c;r->minister=(uintptr_t)minister;r->ai=(uintptr_t)ai;
    m_send(owner);
}
static int m_skip(MU weekly,MU id,Byte *db,Byte *c,Byte *ai,Byte *minister){
    MNow n;if(!m_now(&n)||id%0x1000000>=N159)return 0;
    MCell *owner=m_read(&n,m_hash(((MQ)id<<1)+weekly));if(!owner)return 0;
    const MRow *r=&owner->row;
    int skip=r->id==id&&r->weekly==weekly&&r->country==(uintptr_t)c&&r->db==(uintptr_t)db&&
        r->human==U32(c,0x18a0)&&r->revision==(MU)(read168()>>32)&&r->type==(uintptr_t)PTR(c,0x2f28)&&
        r->minister==(uintptr_t)minister&&r->ai==(uintptr_t)ai&&n.day<=r->through;
    if(skip)used174(owner,&n);else m_drop(owner);
    return skip;
}

static int wait159(unsigned weekly,uint32_t id,uint32_t human,uint32_t day,
                   Byte *world,Byte *db,Byte *minister,Byte *ai,Byte *country){
    uint32_t i=id&0xffffff;
    if(i>=N159||weekly>1)return 0;
    Calendar159 *s=&calendar159[weekly][i];
    if(__atomic_exchange_n(&s->lock,1,__ATOMIC_ACQUIRE))return 0;
    unsigned revision=(unsigned)(read168()>>32);
    int same=s->revision==revision&&s->world==(uintptr_t)world&&s->db==(uintptr_t)db&&
        s->minister==(uintptr_t)minister&&s->ai==(uintptr_t)ai&&s->country==(uintptr_t)country&&
        s->id==id&&s->human==human&&day>=s->seen;
    if(!same){
        /* Distribute first visits, otherwise every empire spikes on the
         * first day and again 360 days later. None waits more than a year. */
        uint32_t hash=id*UINT32_C(2654435769);
        if(weekly)hash=(hash<<13)|(hash>>19);
        s->id=id;s->human=human;s->stamp=day+(uint32_t)(((uint64_t)hash*346)>>32);s->revision=revision;
        s->minister=(uintptr_t)minister;s->world=(uintptr_t)world;s->ai=(uintptr_t)ai;
        s->country=(uintptr_t)country;s->db=(uintptr_t)db;
    }
    int skip=day<s->stamp;
    if(!skip)s->stamp=day+SPACING159;
    s->seen=day;
    uint32_t due=s->stamp;
    __atomic_store_n(&s->lock,0,__ATOMIC_RELEASE);
    if(weekly&&m_base)m_plan(weekly,id,human,revision,due,db,country,ai,minister);
    return skip;
}

static int postpone(Byte *minister, unsigned weekly){
    /* Both callers already use this minister, its AI and its live country.
     * Restrict to the exact identity getters. Do not invoke unknown getters. */
    if (!minister || PTR(minister,0)!=base+0x25c0d60) return 0;
    Byte *app=PTR(base,0x335a3d8);
    if (!app || app[0x180]) return 0;
    Byte *world=PTR(base,0x3359b98);
    if (!world || world[0xa0]!=1 || base[0x339b42b] || base[0x33502e0] ||
        base[0x2a431f3] || base[0x2a43205] || !base[0x2a431f2]) return 0;
    Byte *ai=PTR(minister,8);
    if (!ai || PTR(ai,0)!=base+0x25bf310 || !ai[0x378] || !ai[0x379]) return 0;
    uint32_t id=U32(ai,0x3a0), slot=id&0xffffff;
    Byte *db=PTR(base,0x335a1e8);
    if (!db || id==UINT32_MAX || slot>=U32(db,32) || !PTR(db,24)) return 0;
    Byte *c=PTR(PTR(db,24),16u*slot+8);
    if (!c || c==PTR(base,0x3358118) || PTR(c,0)!=base+0x258c188 ||
        PTR(c,0x18)!=base+0x258c168 || U32(c,0x20)!=id ||
        U32(c,0x361c)) return 0;
    if(weekly&&m_base&&m_skip(weekly,id,db,c,ai,minister))return 1;
    /* Only the inline ordinary country type. No heap string or array walks. */
    Byte *type=PTR(c,0x2f28);
    if (!type || U64(type,0x30)!=7 || U64(type,0x38)!=15 ||
        U64(type,0x20)!=UINT64_C(0x00746c7561666564)) return 0;
    uint32_t flags=U32(type,0xc4);
    if (!(flags&1) || !(flags&(weekly?8u:0x20080u))) return 0;
    uint32_t now=U32(world,0xc0), human=U32(c,0x18a0);
    if (now<FIRST_HOUR || now>INT32_MAX || (now-FIRST_HOUR)%HOURS ||
        human<FIRST_HOUR || human>now || now-human<YEAR*HOURS) return 0;
    uint32_t day=(now-FIRST_HOUR)/HOURS;
    return wait159(weekly,id,human,day,world,db,minister,ai,c);

}

typedef void (*Order)(Byte *,uint32_t);
typedef void (*Decision)(Byte *);
EXPORT void orders153(Byte *minister,uint32_t mode){
    if (!on168(1) || mode!=0 || !postpone(minister,0))
        ((Order)(base+0xccced0))(minister,mode);
}
EXPORT void decisions153(Byte *minister){
    if (!on168(2) || !postpone(minister,1))
        ((Decision)(base+0xce46d0))(minister);
}
