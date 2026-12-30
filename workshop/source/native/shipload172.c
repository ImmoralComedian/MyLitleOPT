#define M_CHANNEL 153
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

/* Engine queue, not a second pool. Each worker claims its next range by atomic
   fetch-add when done. Only reduce the descriptor's grain for this invocation.
   No job carries borrowed pointers beyond the synchronous Run(), no reordering
   of ship IDs, no reallocation of per-ship seeds. Cost inputs are hints only.
   Also informed by the fleet work weights in tom63001's TMT. */
typedef void (*Dispatch)(B *,B *);
enum { SHIPS=0x2a357f8, FLEETS=0x3357ba0, ENGAGED=0x3747140 };
static uint64_t passes[5];
EXPORT uint64_t snapshot172(U i){return i<5 ? __atomic_load_n(passes+i,__ATOMIC_RELAXED):0;}
static inline U cap172(U a,U b){return a<b?a:b;}
static inline U combat172(B *map,U id){
    U mask=WORD(map,0x14),extra=map[0x18];
    B *slots=PTR(map,8);
    if(!slots || mask>0xffffff || (mask&(mask+1)))return 0;
    U h=2166136261u;
    for(U k=0;k<32;k+=8)h=(h^(B)(id>>k))*16777619u;
    U at=h&mask;
    /* The first bucket is always in range after the mask validation.
       Keep the same bounded probe and tombstone rules on displacement. */
    B *slot=slots+192ull*at;
    if(!slot[4]||slot[4]==255)return 0;
    if(WORD(slot,8)!=id){
        for(U d=2;d<=32 && ++at<=mask+extra;++d){
            slot=slots+192ull*at;
            if(slot[4]<d || slot[4]==255)return 0;
            if(WORD(slot,8)==id)goto found180;
        }
        return 0;
    }
found180:
    {
        U a=WORD(slot,0x24),b=WORD(slot,0x3c),c=WORD(slot,0x54),
          d=WORD(slot,0x6c),e=WORD(slot,0x84);
        /* When all five counts are within the per-list cap their sum is
           at most 316. Keep the overall cap even for this short path. */
        if(a<=64&&(b|c|d|e)<64)return 12+cap172(a+b+c+d+e,128);
        return 12+cap172(cap172(a,64)+cap172(b,64)+cap172(c,64)+cap172(d,64)+cap172(e,64),128);
    }
}
/* Size the next six daily queues from the final day of a block. Six
   divides a game month, so no work estimate can cross another block.
   Reuse affects grain only. Combat and repair still run normally. */
#define M_CAP 128
typedef struct { MU costs[32],grain; } MRow;
static int m_prepare(MRow *r,MU day){
    (void)day;
    MU sum=0,peak=0,worst=0,block=0;
    for(MU i=0;i<32;i++){
        MU weight=r->costs[i];sum+=weight;block+=weight;
        if(peak<weight)peak=weight;
        if((i&3)==3){if(worst<block)worst=block;block=0;}
    }
    if(!sum)return 0;
    r->grain=peak*8>sum||peak>=112||worst*3>sum?8:
             peak*16>sum||peak>=48||worst*5>sum?16:
             peak>=16||peak*24>sum?32:UINT32_MAX;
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

/* Only a busy queue can amortize submission. Count calls on the
   observation day, never ship updates. A collision can only lose a hint. */
static MQ m_recent;
static inline int m_frequent(MQ tag){
    MQ current=MLOAD(m_recent),base=(tag<<3);
    MU hits=(current&~UINT64_C(7))==base?(MU)(current&7):0;
    if(hits>=4)return 0;
    MQ next=base+hits+1;
    return __atomic_compare_exchange_n(&m_recent,&current,next,0,__ATOMIC_RELAXED,__ATOMIC_RELAXED)&&hits==3;
}
static inline MU m_hint_day(MNow *n){
    return m_now(n)&&(n->month=n->day/6,1);
}
static MU m_hint_read(const MNow *n,MU before){
    MCell *c=m_read(n,0);if(!c)return 0;
    MU result=cap172(before,c->row.grain);
    m_hit(c);return result;
}
static void m_hint_next(const MNow *n,const MU *weights){
    MCell *c=m_offer(n,0);if(!c)return;
    for(MU i=0;i<32;i++)c->row.costs[i]=weights[i];
    m_send(c);
}

static U grain172(B *desc,B *context){
    U n=WORD(desc,16),tasks=WORD(desc,20),before=WORD(desc,24);
    if(n<768 || n>0x1000000 || tasks<2 || tasks>256 || before<=8 ||
       WORD(desc,12)!=0 || WORD(desc,28)!=1 || before!=n/tasks/3 ||
       PTR(context,0)!=image+SHIPS || PTR(context,16)!=image+ENGAGED ||
       !PTR(context,8) || WORD(image,SHIPS+20)!=n)return before;
    B **ships=FIELD(B**,image,SHIPS+8), *registry=PTR(image,FLEETS);
    if(!ships || !registry || !PTR(registry,0x18) || WORD(registry,0x20)>0x1000000)return before;
    U peak=0,sum=0,weights[32];MNow now;
    int pending=m_base&&m_hint_day(&now);
    MQ tag=pending?now.epoch*UINT64_C(0x9e3779b97f4a7c15)+now.day:0;
    if(pending&&(now.day%6!=5||!m_frequent(tag))){
        MU ready=m_hint_read(&now,before);
        if(ready)return ready;
        pending=0;
    }
    /* 180: same 32 samples and full generation checks. Adjacent ships in
       one fleet have the same head count and engagement list. Reuse just
       those two scalar observations inside this dispatch. In particular
       this needs no month worker, day source or cross-world pointer.
       Once peak>=112, the serial estimator must choose size 8. Keep
       checking each remaining object but skip the unused scoring work.
       A pending six-day forecast always gets all 32 original weights. */
    B *entries=PTR(registry,0x18);
    U stop=pending?UINT32_MAX:112;
    U limit=WORD(registry,0x20),last=0,baseCost=0,battle=0;
    for(U k=0;k<32;k++){
        B *ship=ships[((2*k+1)*n)>>6];
        if(!ship)return before;
        U id=WORD(ship,0xa58),index=id&0xffffff;
        if(index>=limit)return before;
        B *fleet=PTR(entries,16ull*index+8);
        if(!fleet || WORD(fleet,0x30)!=id)return before;
        U count=WORD(fleet,0x32c),sections=WORD(ship,0xa7c),weapons=0;
        B **parts=FIELD(B**,ship,0xa70);
        if(!count || count>n || sections>128 || (sections && !parts))return before;
        if(peak>=stop){
            for(U j=0;j<cap172(sections,8);j++)if(!parts[j])return before;
            continue;
        }
        for(U j=0;j<cap172(sections,8);j++){
            B *part=parts[j];
            if(!part)return before;
            weapons+=cap172(WORD(part,0x64),32)+2*cap172(WORD(part,0x7c),16);
        }
        if(!k || id!=last){
            last=id;battle=combat172(image+ENGAGED,id);
            baseCost=4+cap172(count,128)/8+battle;
        }
        U cost=baseCost+cap172(weapons,64)*(battle?3:1);
        if(pending)weights[k]=cost;sum+=cost;
        if(peak<cost)peak=cost;
    }
    /* Spend more queue operations only when the estimated tail warrants it. */
    if(pending){
        m_hint_next(&now,weights);
        MU prepared=m_hint_read(&now,before);
        if(prepared)return prepared;
    }
    if(peak*8>sum || peak>=112)return cap172(before,8);
    if(peak*16>sum || peak>=48)return cap172(before,16);
    if(peak>=16 || peak*24>sum)return cap172(before,32);
    return before;
}
EXPORT void invoke172(B *desc,B *context){
    U before=WORD(desc,24),grain=grain172(desc,context);
    __atomic_fetch_add(passes+(grain==before?0:grain==8?1:grain==16?2:3),1,__ATOMIC_RELAXED);
    if(before==grain){((Dispatch)saved)(desc,context);return;}
    WORD(desc,24)=grain;
    ((Dispatch)saved)(desc,context);
    WORD(desc,24)=before;
    __atomic_fetch_add(passes+4,WORD(desc,16),__ATOMIC_RELAXED);
}
