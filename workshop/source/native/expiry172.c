#define M_CHANNEL 150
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

/* MyLitleOPT 172.0 · Windows x64 only, game digest and byte guards in the adapter.
   Algorithmic references: Yidhar / stellaris-perf (MIT), see source/CREDITS172.md.
   Lifetimes: initialized before resume, never detached mid-game. No game state
   is retained between calls. Bench counters compile out of the shipped DLL. */
#include <emmintrin.h>
#include <stdint.h>
typedef unsigned char B;
typedef uint32_t U;
#define EXPORT __declspec(dllexport)
#define FIELD(t,p,o) (*(t *)((B *)(p)+(o)))
#define PTR(p,o) FIELD(B*,p,o)
#define WORD(p,o) FIELD(U,p,o)
#define LEN(p,o) FIELD(int32_t,p,o)
static B *image;
static void *saved;
int native_entry(void *module,U reason,void *reserved){return 1;}
EXPORT U bind172(B *base,void *original){
    if (!base || !original || saved) return 0;
    saved=original; image=base; return 1;
}
#if defined(BENCH172)
static uint64_t counts172[8];
#define COUNT(i) __atomic_fetch_add(counts172+(i),1,__ATOMIC_RELAXED)
EXPORT uint64_t count172(U i){return i<8 ? counts172[i] : 0;}
#else
#define COUNT(i) ((void)0)
#endif

/* Nothing to decrement only when every duration is negative.
   Zero still needs the game's decrement, one requires all three removals. */
typedef void (*Tick)(B *);
static inline __m128i timers172(const int32_t *d){
    return _mm_loadu_si128((const __m128i *)d);
}
static __attribute__((noinline)) int middle172(const int32_t *days,U n){
    /* Each high bit must be set in all four vectors. Overlapping the
       final block is harmless; no timer is decremented by this probe. */
    for(U i=4;i<n-4;i+=16){
        U j=i<=n-16?i:n-16;
        __m128i lo=_mm_and_si128(timers172(days+j),timers172(days+j+4));
        __m128i hi=_mm_and_si128(timers172(days+j+8),timers172(days+j+12));
        if(_mm_movemask_ps(_mm_castsi128_ps(_mm_and_si128(lo,hi)))!=15)return 0;
    }
    return 1;
}
static inline int permanent172(const int32_t *d,U n){
    if(n<=3)return (d[0]&d[n>>1]&d[n-1])<0;
    __m128i ends=_mm_and_si128(timers172(d),timers172(d+n-4));
    if(_mm_movemask_ps(_mm_castsi128_ps(ends))!=15)return 0;
    if(n<=8)return 1;
    if(n<=16){
        __m128i mid=_mm_and_si128(timers172(d+4),timers172(d+n-8));
        return _mm_movemask_ps(_mm_castsi128_ps(mid))==15;
    }
    return middle172(d,n);
}
EXPORT void invoke172(B *list){
    int32_t n=LEN(list,0x1c);
    if(!n)return;
    const int32_t *d=FIELD(int32_t*,list,0x40);
    if(n>0 && n==LEN(list,0x4c) && n==LEN(list,0x34) && d && permanent172(d,(U)n)){
        COUNT(1);return;
    }
    COUNT(0);((Tick)saved)(list);
}

/* Forecast dated flags for AI-owned countries and directly owned fleets.
   The game remains the only remover of a record. No saved slot address is
   used: a moving flag is resolved by its ID inside the current list. */
#define M_CAP 2048
enum { MFlags=128 };
typedef struct {
    MU owner,subject,fleet,count,active,wake;
    MU identities[MFlags];uint16_t ids[MFlags],pos[MFlags];int32_t durations[MFlags];
} MRow;
static int m_prepare(MRow *r,MU day){
    if(day%30!=29||r->count>MFlags)return 0;
    MU active=0,mask=0;
    for(MU i=0;i<r->count;i++){
        int32_t d=r->durations[i];if(d<0)continue;
        if(!d)return 0;
        if(d<=30)mask|=1u<<(d-1);
        r->identities[active]=r->identities[i];r->ids[active]=r->ids[i];r->durations[active]=d;r->pos[active++]=(uint16_t)i;
    }
    r->active=active;r->wake=mask;return 1;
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

static int m_flag_shape(B *v){
    MU n=WORD(v,0x1c);
    return n&&n<=MFlags&&n==WORD(v,0x34)&&n==WORD(v,0x4c)&&
       PTR(v,0x10)&&PTR(v,0x28)&&PTR(v,0x40);
}
static void m_tick(B *v,MU fleet){
    MNow n;
    if(!v||!WORD(v,0x1c))return;
    if(!m_flag_shape(v)||!m_now(&n)){invoke172(v);return;}
    B *obj=v-(fleet?0x498:0x1ec8);
    MU id=WORD(obj,fleet?0x30:0x20),owner=fleet?WORD(obj,0x448):id;
    B *empire=m_ai(owner);
    if(!empire||(fleet?(m_resolve(0x3357ba0,id,0x30)!=obj||WORD(obj,0x44c)!=owner):empire!=obj)){
        invoke172(v);return;
    }
    MU hash=m_hash(((MQ)owner<<32)|id)^(fleet?0xc928U:0),d=n.day%30;
    MCell *c=m_read(&n,hash);
    int native=1;
    if(c){
        const MRow *r=&c->row;
        if(r->owner==owner&&r->subject==id&&r->fleet==fleet){
            native=(r->wake>>d)&1;
            const uint16_t *ids=FIELD(uint16_t*,v,0x10);
            const MU *identity=FIELD(MU*,v,0x28);
            int32_t *dur=FIELD(int32_t*,v,0x40);MU length=WORD(v,0x1c);
            for(MU j=0;j<r->active;j++){
                if((MU)r->durations[j]<=d)continue;
                MU k=r->pos[j];
                if(k>=length||ids[k]!=r->ids[j]||identity[k]!=r->identities[j]){
                    k=0;while(k<length&&(ids[k]!=r->ids[j]||identity[k]!=r->identities[j]))++k;
                    if(k==length)continue; /* Never resurrect a removed flag. */
                }
                /* On a due date the engine does the final decrement
                   and removes entries in its own, unmodified order. */
                dur[k]=r->durations[j]-(int32_t)d-(native?0:1);
            }
            m_hit(c);
        }else m_drop(c);
    }
    if(native)invoke172(v);
    if(d==29&&n.epoch==MLOAD(*m_epoch)&&m_ai(owner)==empire&&
       (!fleet||(m_resolve(0x3357ba0,id,0x30)==obj&&WORD(obj,0x448)==owner&&WORD(obj,0x44c)==owner))&&m_flag_shape(v)){
        /* The existing vector check is enough for all-permanent lists. */
        if(permanent172(FIELD(int32_t*,v,0x40),WORD(v,0x1c)))return;
        c=m_offer(&n,hash);if(!c)return;
        MRow *r=&c->row;r->count=WORD(v,0x1c);r->owner=owner;r->subject=id;r->fleet=fleet;
        for(MU i=0;i<r->count;i++){
            r->identities[i]=FIELD(MU*,v,0x28)[i];
            r->ids[i]=FIELD(uint16_t*,v,0x10)[i];
            r->durations[i]=FIELD(int32_t*,v,0x40)[i];
        }
        m_send(c);
    }
}
MX void month173_empire(B *list){m_tick(list,0);}
MX void month173_fleet(B *list){m_tick(list,1);}
