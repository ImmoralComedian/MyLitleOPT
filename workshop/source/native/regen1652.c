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

/* 165.2. Read only the current registry, including full ID generation. */
#include <stdint.h>
#include <stdatomic.h>
typedef unsigned char B;
typedef void (*Unit165)(B *);
typedef void (*Pair165)(B *,B *);
typedef int (*Cut165)(B *,int,int);
typedef int (*Part165)(B *);
#define EXP __declspec(dllexport)
static inline B *p(B *x,unsigned off){return *(B**)(x+off);}
static inline uint32_t u(B *x,unsigned off){return *(uint32_t*)(x+off);}
static inline void set165(B *x,unsigned off,uint32_t y){*(uint32_t*)(x+off)=y;}
static B *base165;
int native_entry(void *module,unsigned reason,void *unused){return 1;}
EXP unsigned configure165(B *base){
    if(!base||(base165&&base165!=base))return 0;
    base165=base;
    return 1;
}
static inline B *resolve165(B *base,unsigned at,uint32_t id,unsigned offset) {
    B *reg=p(base,at);
    unsigned slot=id&0xffffff;
    if(id==UINT32_MAX||!reg||!p(reg,24)||u(reg,32)>0x1000000||slot>=u(reg,32))return 0;
    B *obj=p(p(reg,24),16*slot+8);
    return obj&&u(obj,offset)==id?obj:0;
}
static inline B *daily165(B *base){
    if(!base||base[0x339b42b]||base[0x33502e0]||base[0x2a431f3]||base[0x2a43205]||
       base[0x2a43207]||!base[0x2a431f2])return 0;
    B *world=p(base,0x3359b98),*app=p(base,0x335a3d8);
    if(!world||!app||app[0x180]||world[0xa0]!=1||u(world,8)!=0)return 0;
    unsigned h=u(world,0xc0);
    return (h<43800000u||h>INT32_MAX||(h-43800000u)%24u)?0:world;
}
static inline int nonhuman165(B *c,B *base){
    return c&&c!=p(base,0x3358118)&&p(c,0)==base+0x258c188&&p(c,24)==base+0x258c168&&
        p(base,0x258c170)==base+0x1c9600&&!u(c,0x361c);
}
#ifdef MLO165_TEST
static Unit165 mockRates;
#define TARGET165(type,at,test) test
#else
#define TARGET165(type,at,test) ((type)(base165+(at)))
#endif

/* Cache admission stamps, not game pointers or repair amounts. All values
   stay in the ship. Only the original procedure can write the three rates. */
#define CAP1652 65536u
typedef struct {
    _Atomic unsigned locked;
    unsigned ship,fleet,owner,control,day,revision;
    uint64_t epoch,world,countries,ships;
} RateStamp;
static RateStamp rate1652[CAP1652];
static _Atomic uint64_t epoch1652=1;
EXP void reset1652(void *ignored){
    uint64_t e=atomic_load_explicit(&epoch1652,memory_order_acquire);
    while(e&&!atomic_compare_exchange_weak_explicit(&epoch1652,&e,e+1,memory_order_acq_rel,memory_order_acquire)){}
}
static inline int64_t value1652(B *x,unsigned off){return *(int64_t*)(x+off);}
static inline int full1652(B *s){
    /* Exact full values including layers with no capacity. Higher effective
       limits, negative rates, unusual fields or a recovery delay stay native. */
    return !(u(s,0x510)&0x120u)&&value1652(s,0xb00)>0&&value1652(s,0xb00)==value1652(s,0xfb8)&&
        value1652(s,0xb08)>=0&&value1652(s,0xb08)==value1652(s,0xfc0)&&
        value1652(s,0xb10)>=0&&value1652(s,0xb10)==value1652(s,0xfc8)&&
        (uint64_t)value1652(s,0xfd0)<=100000u&&(uint64_t)value1652(s,0xfd8)<=100000u&&
        value1652(s,0x1028)>=0&&value1652(s,0x1030)>=0&&value1652(s,0x1038)>=0&&
        u(s,0xb1c)==0;
}
static inline B *eligible1652(B *s,B *b,unsigned id){
    if(!full1652(s)||!p(s,0x40)||!p(s,0x518)||p(p(s,0x40),0x90)!=b+0x1cadc0||
        p(p(s,0x518),0x10)!=b+0x2a0370||resolve165(b,0x335a1c8,id,0x18)!=s||s==p(b,0x33587a8))return 0;
    B *f=resolve165(b,0x3357ba0,u(s,0xa58),0x30);
    if(!f||f==p(b,0x3358130)||p(f,0)!=b+0x25c43e8||p(f,24)!=b+0x25c4290||
       p(f,0x810)!=f||p(b,0x25c42b0)!=b+0x1c9600||(int32_t)u(f,0x32c)<=0||u(f,0x7b4)||
       u(f,0x448)!=u(f,0x44c)||u(f,0x134c))return 0;
    B *sys=resolve165(b,0x335a398,u(f,0x5a8),8);
    if(!sys||sys==p(b,0x3359b80))return 0;
    B *c=resolve165(b,0x335a1e8,u(f,0x448),0x20);
    if(!c||c==p(b,0x3358118)||p(c,0)!=b+0x258c188||p(c,24)!=b+0x258c168||
       p(b,0x258c170)!=b+0x1c9600)return 0;
    return c;
}
EXP void rates1652(B *ship){
    B *b=base165;
    unsigned id=u(ship,0x18),slot=id&0xffffff;
    if(!on168(19)||slot>=CAP1652)goto stock;
    RateStamp *s=&rate1652[slot];
    unsigned expected=0;
    if(!atomic_compare_exchange_strong_explicit(&s->locked,&expected,1,memory_order_acquire,memory_order_relaxed))goto stock;
    uint64_t epoch=atomic_load_explicit(&epoch1652,memory_order_acquire);
    B *world=daily165(b),*c=world&&epoch?eligible1652(ship,b,id):0;
    if(!c){
        s->epoch=0;
        atomic_store_explicit(&s->locked,0,memory_order_release);
        goto stock;
    }
    unsigned day=(u(world,0xc0)-43800000u)/24u,owner=u(c,0x20),control=u(c,0x361c);
    unsigned fleet=u(ship,0xa58),period=control?30u:360u;
    uint64_t countries=(uintptr_t)p(b,0x335a1e8),ships=(uintptr_t)p(b,0x335a1c8);
    unsigned rev=(unsigned)(read168()>>32);
    int reuse=s->revision==rev&&s->epoch==epoch&&s->world==(uintptr_t)world&&s->countries==countries&&s->ships==ships&&
        s->ship==id&&s->fleet==fleet&&s->owner==owner&&s->control==control&&s->day+1u==day&&
        day%period!=id%period;
    if(!reuse){
        s->epoch=0;
        TARGET165(Unit165,0xdd8ee0,mockRates)(ship);
        /* No dereference of an engine object after calling the engine. A
           concurrent world reset leaves this entry in an obsolete epoch. */
        s->ship=id;s->fleet=fleet;s->owner=owner;s->control=control;
        s->world=(uintptr_t)world;s->countries=countries;s->ships=ships;s->epoch=epoch;
    }
    s->revision=rev;s->day=day;
    atomic_store_explicit(&s->locked,0,memory_order_release);
    return;
stock:
    TARGET165(Unit165,0xdd8ee0,mockRates)(ship);
}
