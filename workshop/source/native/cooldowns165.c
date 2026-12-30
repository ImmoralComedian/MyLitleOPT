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

/* At db8821 RCX points at ship+1050. RDI remains the world pointer in
   the parent. The two expiry bits are independent of all other ship flags.
   Use 32-bit modular subtraction before signed division just like the engine. */
static inline int32_t linear165(uint32_t hours){return (int32_t)(hours-43800000u)/24;}
static inline unsigned active165(uint32_t start,uint32_t duration,int32_t now){
    return (int32_t)((uint32_t)linear165(start)+duration)>now;
}
static inline uint32_t flags165(uint32_t old,uint32_t a,uint32_t b,uint32_t d1,uint32_t d2,uint32_t h){
    int32_t now=linear165(h);
    return (old&~0x6000u)|(active165(a,d1,now)<<13)|(active165(b,d2,now)<<14);
}
static inline uint32_t nativeDate165(B *d){
    uint32_t y=(uint32_t)TARGET165(Part165,0xa688f0,mockYear)(d);
    return y*360u+(uint32_t)TARGET165(Part165,0xa68870,mockOrdinal)(d);
}
EXP void cooldowns165(B *dates,B *capturedWorld){
    B *base=base165,*ship=dates-0x1050,*world=daily165(base);
    if(!on168(16)||!world||world!=capturedWorld){
        /* Reproduce the first inline comparison with its original calendar
           helpers. The second comparison is its unmodified native function. */
        B *w=capturedWorld;
        uint32_t start=nativeDate165(dates),duration=u(base,0x335ac50);
        uint32_t now=nativeDate165(w+0xc0);
        unsigned flag=(int32_t)(start+duration)>(int32_t)now;
        set165(ship,0x510,(u(ship,0x510)&~0x2000u)|(flag<<13));
        TARGET165(Unit165,0xdbc470,mockPhase)(ship);
        return;
    }
    uint32_t old=u(ship,0x510);
    uint32_t v=flags165(old,u(dates,0),u(dates,4),u(base,0x335ac50),u(base,0x335ac58),u(world,0xc0));
    if(v!=old)set165(ship,0x510,v);
}
