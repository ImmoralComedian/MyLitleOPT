#define M_CHANNEL 147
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

/* One capital-reachability traversal per read-only span of the monthly pass.
   Unknown virtual methods or uncached permissions always use the original. */
#include <stdint.h>
typedef unsigned char B;
#define API __declspec(dllexport)
#define P(p,o) (*(B **)((B *)(p)+(o)))
#define U(p,o) (*(uint32_t *)((B *)(p)+(o)))
#define I(p,o) (*(int32_t *)((B *)(p)+(o)))
#define FN(r,t) ((t)(image+(r)))
enum {LIMIT=4096,THREADS=16,BYPASSES=64,LINKS=4096};
static B *image;
static unsigned (*thread_id)(void);
typedef struct {uint32_t stamp,id,system;} RelayRef180;
typedef struct {unsigned owner,depth,ready,n;B *country,*start;B seen[LIMIT];uint32_t ids[LIMIT];B *queue[LIMIT];uint16_t parent173[LIMIT];MQ bits173[LIMIT/64];uint32_t span180;RelayRef180 exits[LIMIT];} Frame;
static Frame frames[THREADS];
int native_entry(void *m,unsigned r,void *v){return 1;}
API unsigned configure(B *base,unsigned (*tid)(void)){
    if(!base||!tid||(image&&image!=base))return 0;image=base;thread_id=tid;return 1;
}
#ifdef MLO_RELAY_FIXTURE
static unsigned metrics[2];
#define TICK(i) (metrics[i]++)
API unsigned fixture_metric(unsigned i){return i<2?metrics[i]:0;}
#else
#define TICK(i) ((void)0)
#endif
static int enabled(void){return (*(uint64_t *)(image+0x3350420)&0x100000ull)!=0;}
static Frame *current(void){
    unsigned id=thread_id();
    for(unsigned k=0;k<THREADS;k++)if(__atomic_load_n(&frames[k].owner,__ATOMIC_ACQUIRE)==id)return &frames[k];
    return 0;
}
static void begin_span(void){
    if(!enabled())return;
    Frame *f=current();
    if(f){f->depth++;f->ready=0;return;}
    unsigned id=thread_id();
    for(unsigned k=0;k<THREADS;k++){
        unsigned empty=0;
        if(__atomic_compare_exchange_n(&frames[k].owner,&empty,id,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED)){
            f=&frames[k];f->depth=1;f->ready=0;f->country=0;f->start=0;return;
        }
    }
}
static void end_span(void){
    Frame *f=current();if(!f)return;f->ready=0;f->country=0;f->start=0;
    if(--f->depth==0)__atomic_store_n(&f->owner,0,__ATOMIC_RELEASE);
}
static void invalidate(void){Frame *f=current();if(f)f->ready=0;}
API B *open_pass(B *planet){B *p=FN(0xdeb860,B *(*)(B *))(planet);begin_span();return p;}
API void close_pass(B *manager){end_span();FN(0xbe4d10,void (*)(B *))(manager);}
API void changed(uint64_t unused,B *system){
    Frame *f=current();if(f){f->ready=0;f->depth++;}
    FN(0xbe4bf0,void (*)(uint64_t,B *))(unused,system);
    if(f){f->depth--;f->ready=0;}
}
static int pure(B *object,unsigned offset){return object&&P(object,offset)&&P(P(object,offset),8)==image+0x1c9600;}
static B *resolve(unsigned db_rva,uint32_t id){
    B *db=P(image,db_rva);unsigned k=id&0xffffff;
    if(!db||k>=U(db,0x20)||!P(db,0x18))return 0;
    B *p=P(P(db,0x18),(uint64_t)k*16+8);
    return p&&U(p,8)==id&&pure(p,0)?p:0;
}
static B *bypass(B *country,uint32_t id){
    B *b=resolve(0x335a228,id);unsigned k=id&0xffffff;
    if(!b||k>=U(country,0x1dc)||!P(country,0x1d0)||I(b,0x4c)<0||I(b,0x4c)>LINKS)return 0;
    if(U(b,0x4c)&&!P(b,0x40))return 0;
    for(unsigned j=1;j<U(b,0x4c);j++)if(U(P(b,0x40),(j-1)*4)>U(P(b,0x40),j*4))return 0;
    return b;
}
static int allowed(B *country,B *b){return P(country,0x1d0)[U(b,8)&0xffffff]!=0;}
static int valid_list(B *s){return I(s,0x67c)>=0&&I(s,0x67c)<=BYPASSES&&(!U(s,0x67c)||P(s,0x670));}
static int contains(B *s,uint32_t id){
    if(!valid_list(s))return 0;
    for(unsigned k=0;k<U(s,0x67c);k++)if(U(P(s,0x670),k*4)==id)return 1;
    return 0;
}
/* A normal hyperlane cannot carry relay connectivity. A forbidden neighbour
   with an allowed relay has order-sensitive native behavior: fall back. */
static int ordinary_safe(B *country,B *s,B *relay,unsigned n){
    int count=I(s,0x65c);if(count<0||count>LINKS||(count&&!P(s,0x650)))return 0;
    for(int j=0;j<count;j++){
        B *to=resolve(0x335a398,U(P(s,0x650),(uint64_t)j*32+8));
        if(!to)return 0;if(to==s)continue;
        unsigned k=U(to,8)&0xffffff;
        if(k>=n||k>=U(country,0x20c)||!P(country,0x200)||!valid_list(to))return 0;
        B flags=P(country,0x200)[k*2];
        if((flags&4)||((flags&1)&&!(flags&16))){
            for(unsigned b=0;b<U(to,0x67c);b++){
                B *v=bypass(country,U(P(to,0x670),b*4));
                if(!v||(P(v,0x50)==relay&&allowed(country,v)))return 0;
            }
        }
    }
    return 1;
}
/* Copy only verified relay edges of the discovery tree. Workers rebuild
   reachability by full generation, retaining neither systems nor rights.
   This cache is local to the capital network query, never normal path access. */
#define M_CAP 256
typedef struct {
    MU owner,start,count,ids[1024];uint16_t parent[1024];
    MQ mask[LIMIT/64];MByte generation[LIMIT];
} MRow;
static int m_prepare(MRow *r,MU day){
    (void)day;
    for(MU i=0;i<LIMIT/64;i++)r->mask[i]=0;
    for(MU i=0;i<r->count;i++){
        MU id=r->ids[i],s=id&0xffffff;
        if(s>=LIMIT||(!i&&id!=r->start)||(i&&r->parent[i]>=i))return 0;
        if(i){
            MU p=r->ids[r->parent[i]]&0xffffff;
            if(!(r->mask[p/64]&(UINT64_C(1)<<(p&63))))return 0;
        }
        r->mask[s/64]|=UINT64_C(1)<<(s&63);r->generation[s]=(MByte)(id>>24);
    }
    return r->count!=0;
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

static MU m_netkey(MU id,MU start){return m_hash(((MQ)id<<32)|start);}
static void m_netput(Frame *f,B *country,B *start,MU count){
    MNow n;if(!m_now(&n)||count>1024||!count||m_ai(U(country,0x20))!=country)return;
    MU id=U(country,0x20),root=U(start,8);
    MCell *c=m_offer(&n,m_netkey(id,root));if(!c)return;
    MRow *r=&c->row;r->owner=id;r->start=root;r->count=count;
    for(MU i=0;i<count;i++){r->ids[i]=U(f->queue[i],8);r->parent[i]=i?f->parent173[i]:0;}
    m_send(c);
}
static int m_netget(Frame *f,B *country,B *start){
    MNow n;if(!m_now(&n)||m_ai(U(country,0x20))!=country)return 0;
    MU id=U(country,0x20),root=U(start,8);
    MCell *c=m_read(&n,m_netkey(id,root));if(!c)return 0;
    const MRow *r=&c->row;
    if(r->owner!=id||r->start!=root){m_drop(c);return 0;}
    for(MU i=0;i<LIMIT/64;i++){
        MQ bits=f->bits173[i]=r->mask[i];
        while(bits){
            MU s=64*i+__builtin_ctzll(bits);bits&=bits-1;
            f->ids[s]=s+((MU)r->generation[s]<<24);
        }
    }
    f->country=country;f->start=start;f->n=LIMIT;f->ready=3;m_hit(c);return 1;
}

/* Indexed endpoints are valid for one callback-free build only. A record
   stores full generated IDs, never pointers or reusable permissions. Multiple
   references to the same exit need not validate and re-scan its whole list.
   A collision costs another exact resolution. */
static inline int relay_edge180(Frame *f,uint32_t id,B *country,B *relay,unsigned n,
                                int from_allowed,unsigned *tail,unsigned parent){
    RelayRef180 *hint=&f->exits[id&(LIMIT-1)];
    B *to=0;uint32_t sid;
    if(hint->stamp==f->span180&&hint->id==id){
        sid=hint->system;
        if(!from_allowed||sid==UINT32_MAX)return 1;
    }else{
        B *dest=bypass(country,id);if(!dest)return 0;
        sid=U(dest,0x78);to=resolve(0x335a398,sid);
        if(!to||(sid&0xffffff)>=n||!contains(to,id))return 0;
        if(P(dest,0x50)!=relay||!allowed(country,dest))sid=UINT32_MAX;
        *hint=(RelayRef180){f->span180,id,sid};
        if(!from_allowed||sid==UINT32_MAX)return 1;
    }
    unsigned at=sid&0xffffff;
    if(!f->seen[at]){
        if(!to){to=resolve(0x335a398,sid);if(!to)return 0;}
        f->seen[at]=1;f->ids[at]=sid;
        if(m_base&&*tail<1024)f->parent173[*tail]=(uint16_t)parent;
        f->queue[(*tail)++]=to;
    }
    return 1;
}

static int build(Frame *f,B *country,B *start){
    if(m_base&&m_netget(f,country,start))return 1;
    B *world=P(image,0x3359b98),*types=P(image,0x3357890),*db=P(image,0x335a398);
    if(!world||!types||!db)return 0;
    unsigned n=U(db,0x24)+1u,first=U(start,8)&0xffffff;
    if(!n||n>LIMIT||first>=n||!P(types,0x90))return 0;
    B *relay=P(types,0x90);
    if(!(++f->span180)){
        for(unsigned j=0;j<LIMIT;j++)f->exits[j].stamp=0;
        f->span180=1;
    }
    for(unsigned i=0;i<n;i++)f->seen[i]=0;
    unsigned head=0,tail=1;f->queue[0]=start;f->seen[first]=1;f->ids[first]=U(start,8);
    while(head<tail){
        B *s=f->queue[head++];
        if(!valid_list(s)||!ordinary_safe(country,s,relay,n))return 0;
        for(unsigned j=0;j<U(s,0x67c);j++){
            B *b=bypass(country,U(P(s,0x670),j*4));if(!b)return 0;
            /* Validate every concatenated candidate even for a non-relay source:
               the native loop resolves those IDs before testing their type. */
            int from_allowed=P(b,0x50)==relay&&allowed(country,b);
            for(unsigned e=0;e<U(b,0x4c);e++)
                if(!relay_edge180(f,U(P(b,0x40),e*4),country,relay,n,from_allowed,&tail,head-1))return 0;
        }
    }
    f->n=n;f->country=country;f->start=start;f->ready=1;TICK(0);if(m_base)m_netput(f,country,start,tail);return 1;
}
static B original(B *country,B *start,B *target){
    invalidate();TICK(1);B value=FN(0xc3f230,B (*)(B *,B *,B *))(country,start,target);
    /* An unsupported graph stays native for the rest of this span. Repeating
       a failed preflight per target would add work to an unchanged network. */
    Frame *f=current();if(f)f->ready=2;return value;
}
API B connected(B *country,B *start,B *target){
    Frame *f=current();
    if(!enabled()||!f||f->depth!=1||f->ready==2||!pure(country,0x18)||!pure(start,0)||!pure(target,0))return original(country,start,target);
    if(start==target)return 1;
    if(resolve(0x335a398,U(start,8))!=start||resolve(0x335a398,U(target,8))!=target)return original(country,start,target);
    if((!f->ready||f->country!=country||f->start!=start)&&!build(f,country,start))return original(country,start,target);
    unsigned k=U(target,8)&0xffffff;
    if(k>=f->n)return original(country,start,target);
    if(f->ready==3)return (f->bits173[k/64]&(UINT64_C(1)<<(k%64)))&&f->ids[k]==U(target,8);
    return f->seen[k]&&f->ids[k]==U(target,8);
}
#ifdef MLO_RELAY_FIXTURE
API void fixture_begin(void){begin_span();}
API void fixture_end(void){end_span();}
API void fixture_invalidate(void){invalidate();}
#endif
