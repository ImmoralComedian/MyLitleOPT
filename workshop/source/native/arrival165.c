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

/* Only the daily automatic planet-destination branch reaches the arrival
   action. Preserve separate "follow fleet" modes and invalidation/cleanup.
   Use the same weekly slot as the AI order schedule, across month boundaries. */
static inline int later165(B *f,B *base){
    B *w=daily165(base);
    if(!w||!f||u(f,0x1310)!=1||u(f,0x7b4))return 0;
    uint32_t flags=u(f,0x1268),id=u(f,0x30),owner=u(f,0x448);
    if((u(w,0xc0)-43800000u)/24u%7u==id%7u||owner!=u(f,0x44c)||!(flags&512u)||
       (flags&(32u|(1u<<21)))||(int32_t)u(f,0x32c)<=0||u(f,0x134c)||!p(f,0x2c8))return 0;
    if(p(f,0)!=base+0x25c43e8||p(f,24)!=base+0x25c4290||p(f,0x38)!=base+0x25c42c8||
       p(f,0x810)!=f||p(base,0x25c42b0)!=base+0x1c9600||p(base,0x25c42d0)!=base+0xd9acd0||
       f==p(base,0x3358130)||resolve165(base,0x3357ba0,id,0x30)!=f)return 0;
    B *system=resolve165(base,0x335a398,u(f,0x5a8),8);
    if(!system||system==p(base,0x3359b80))return 0;
    B *planet=resolve165(base,0x335a360,u(f,0x1304),0x18);
    return planet&&planet!=p(base,0x3357ec0)&&nonhuman165(resolve165(base,0x335a1e8,owner,0x20),base);
}
EXP void arrival165(B *f){
    /* d819eb is reached only after the native target and location checks.
       Preserve the original immediate no-op for a latched arrival. */
    if(f&&(u(f,0x1300)&8u))return;
    if(!later165(f,base165))TARGET165(Unit165,0xd81ed0,mockArrival)(f);
}
