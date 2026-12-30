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

/* 165.0. Read only the current registry, including full ID generation. */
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
static Unit165 mockCountry,mockShip,mockValidate,mockArrival,mockPhase;
static Part165 mockYear,mockOrdinal;
static Pair165 mockSurvey;
static Cut165 mockCut;
#define TARGET165(type,at,test) test
#else
#define TARGET165(type,at,test) ((type)(base165+(at)))
#endif

/* Replace the repeated country -> fleet -> ship walk with a check on
   already resolved ships. Both daily sites are on the main thread.
   Native validation remains exclusively responsible for changing links. */
#define MAX_COUNTRIES165 4096u
typedef struct { uint64_t epoch,world,countries,ships; uint32_t owner,hour; } Stamp165;
static Stamp165 stamps165[MAX_COUNTRIES165];
static _Atomic uint64_t epoch165=1;
static _Atomic unsigned inLeader165;
static _Alignas(64) B leaderView165[0x3170];
EXP void repairLifetime165(void *ignored){
    uint64_t e=atomic_load_explicit(&epoch165,memory_order_acquire);
    while(e&&!atomic_compare_exchange_weak_explicit(&epoch165,&e,e+1,memory_order_acq_rel,memory_order_acquire)){}
}
static inline int vector165(B *obj,unsigned off,unsigned maximum){
    unsigned n=u(obj,off+12),cap=u(obj,off+8);
    return n<=maximum&&n<=cap&&cap<=0x1000000&&(!n||p(obj,off));
}
static inline int deferLinks165(B *country){
    B *base=base165,*w=daily165(base);
    if(!w||!nonhuman165(country,base)||!u(country,0x316c))return 0;
    uint32_t id=u(country,0x20),slot=id&0xffffff;
    uint64_t epoch=atomic_load_explicit(&epoch165,memory_order_acquire);
    if(slot>=MAX_COUNTRIES165||!epoch||resolve165(base,0x335a1e8,id,0x20)!=country||
       !vector165(country,0x3160,1048576)||!vector165(country,0x2b50,65536)||
       !vector165(w,0x338,1048576)||!u(w,0x344)||!p(base,0x3357ba0)||!p(base,0x335a1c8)||
       !p(base,0x335a358)||!p(base,0x335a1d8))return 0;
    unsigned expected=0;
    if(!atomic_compare_exchange_strong_explicit(&inLeader165,&expected,1,memory_order_acquire,memory_order_relaxed))return 0;
    Stamp165 *s=&stamps165[slot];
    *s=(Stamp165){epoch,(uintptr_t)w,(uintptr_t)p(base,0x335a1e8),(uintptr_t)p(base,0x335a1c8),id,u(w,0xc0)};
    /* The pinned routine reads exactly two pointer/count pairs from its input.
       It passes only leader records and location data to the native callbacks.
       Feed the real leader vector and an empty fleet vector. The actual
       country remains completely visible to callbacks at every point. */
    if(u(country,0x2b5c)){
        *(B**)(leaderView165+0x2b50)=p(country,0x2b50);
        set165(leaderView165,0x2b58,u(country,0x2b58));
        set165(leaderView165,0x2b5c,u(country,0x2b5c));
        TARGET165(Unit165,0x7c3a30,mockCountry)(leaderView165);
        *(B**)(leaderView165+0x2b50)=0;
        set165(leaderView165,0x2b58,0);set165(leaderView165,0x2b5c,0);
    }
    atomic_store_explicit(&inLeader165,0,memory_order_release);
    return 1;
}
EXP void country165(B *c){
    if(!on168(15)||!deferLinks165(c))TARGET165(Unit165,0x7c3a30,mockCountry)(c);
}
static inline int scheduled165(B *ship){
    B *b=base165;
    B *fleet=resolve165(b,0x3357ba0,u(ship,0xa58),0x30);
    if(!fleet||fleet==p(b,0x3358130)||p(fleet,0)!=b+0x25c43e8||
       p(fleet,24)!=b+0x25c4290||p(b,0x25c42b0)!=b+0x1c9600)return 0;
    unsigned id=u(fleet,0x448),slot=id&0xffffff;
    if(slot>=MAX_COUNTRIES165)return 0;
    Stamp165 *s=&stamps165[slot];
    B *w=p(b,0x3359b98);
    return w&&s->epoch&&s->owner==id&&s->hour==u(w,0xc0)&&s->world==(uintptr_t)w&&
        s->countries==(uintptr_t)p(b,0x335a1e8)&&s->ships==(uintptr_t)p(b,0x335a1c8)&&
        s->epoch==atomic_load_explicit(&epoch165,memory_order_acquire)&&
        resolve165(b,0x335a1c8,u(ship,0x18),0x18)==ship&&ship!=p(b,0x33587a8);
}
EXP void ship165(B *ship){
    /* dC21b0 has exactly two independent entry conditions. The engine
       has just resolved and validated this ship at 2fc400..2fc44f. */
    if(ship&&(u(ship,0xd58)!=UINT32_MAX||u(ship,0xb28)!=UINT32_MAX)&&scheduled165(ship))
        TARGET165(Unit165,0xdc21b0,mockValidate)(ship);
    TARGET165(Unit165,0xdb8920,mockShip)(ship);
}
