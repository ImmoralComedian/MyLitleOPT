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

/* 164. Only the daily evasion call. No ownership or date survives the call. */
#include <stdint.h>
typedef unsigned char B;
typedef void (*Evasion)(B *);
#define EXP __declspec(dllexport)
static struct { B *base; Evasion original; } ev;
static inline B *p(B *x,unsigned off){return *(B**)(x+off);}
static inline uint32_t u(B *x,unsigned off){return *(uint32_t*)(x+off);}
int native_entry(void *module,unsigned reason,void *unused){return 1;}
EXP unsigned configure164(B *base){
    if(!base||(ev.base&&ev.base!=base))return 0;
    if(ev.base==base)return 1;
    ev.original=(Evasion)(base+0xd80ba0);
    ev.base=base;
    return 1;
}
static inline B *resolve164(B *base,unsigned at,uint32_t id,unsigned offset) {
    B *reg=p(base,at);
    unsigned slot=id&0xffffff;
    if(id==UINT32_MAX||!reg||!p(reg,24)||u(reg,32)>0x1000000||slot>=u(reg,32))return 0;
    B *obj=p(p(reg,24),16*slot+8);
    return obj&&u(obj,offset)==id?obj:0;
}
static inline int defer164(B *f,B *base){
    if(!base||!f||p(f,0)!=base+0x25c43e8||p(f,24)!=base+0x25c4290)return 0;
    uint32_t flags=u(f,0x1268);
    if(!(flags&512u)||(flags&(32u|(1u<<21)))||u(f,0x7b4)||(int32_t)u(f,0x32c)<=0||
       f==p(base,0x3358130)||p(f,0x810)!=f||!p(f,0x2c8)||p(f,0x38)!=base+0x25c42c8)return 0;
    if(base[0x339b42b]||base[0x33502e0]||base[0x2a431f3]||base[0x2a43205]||
       base[0x2a43207]||!base[0x2a431f2])return 0;
    B *world=p(base,0x3359b98),*app=p(base,0x335a3d8);
    if(!world||!app||app[0x180]||world[0xa0]!=1||u(world,8)!=0)return 0;
    unsigned hours=u(world,0xc0);
    if(hours<43800000u||hours>INT32_MAX||(hours-43800000u)%24u)return 0;
    uint32_t id=u(f,0x30),who=u(f,0x448);
    if(((hours-43800000u)/24u)%30u==id%30u||who!=u(f,0x44c))return 0;
    if(p(base,0x25c42b0)!=base+0x1c9600||p(base,0x25c42d0)!=base+0xd9acd0||
       p(base,0x258c170)!=base+0x1c9600||resolve164(base,0x3357ba0,id,0x30)!=f)return 0;
    B *sys=resolve164(base,0x335a398,u(f,0x5a8),8);
    if(!sys||sys==p(base,0x3359b80))return 0;
    B *country=resolve164(base,0x335a1e8,who,0x20);
    return country&&country!=p(base,0x3358118)&&p(country,0)==base+0x258c188&&
           p(country,24)==base+0x258c168&&!u(country,0x361c);
}
EXP void evade164(B *fleet){
    if(!on168(11)||!defer164(fleet,ev.base))ev.original(fleet);
}
