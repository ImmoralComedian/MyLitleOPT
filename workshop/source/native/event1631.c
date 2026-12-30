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

/* Sole consumer: the abort-trigger call on an already validated open event.
   No cached evaluation, object writes, or deadlines. Every due test is native. */
#include <stdint.h>
typedef unsigned char B;
typedef B (*AbortCheck)(B *,B *);
#define EXP __declspec(dllexport)
static struct { B *base;AbortCheck original; } ev;
static inline B *p(B *x,unsigned off){return *(B**)(x+off);}
static inline uint32_t u(B *x,unsigned off){return *(uint32_t*)(x+off);}
int native_entry(void *module,unsigned reason,void *unused){return 1;}
EXP unsigned configure1631(B *base){
    if(!base||(ev.base&&ev.base!=base))return 0;
    if(ev.base==base)return 1;
    ev.original=(AbortCheck)(base+0x9fe410);
    ev.base=base;
    return 1;
}
static inline int defer1631(B *event,B *context,B *base){
    if(!base||!event||!context||base[0x339b42b]||base[0x33502e0]||base[0x2a431f3]||
       base[0x2a43205]||base[0x2a43207]||!base[0x2a431f2])return 0;
    B *world=p(base,0x3359b98),*app=p(base,0x335a3d8);
    if(!world||!app||app[0x180]||world[0xa0]!=1)return 0;
    unsigned phase=u(world,8),hours=u(world,0xc0);
    if(phase>9||hours<43800000u||hours>INT32_MAX||(hours-43800000u)%24u)return 0;
    if(phase==0&&((hours-43800000u)/24u)%30u==0)return 0;
    B *entry=context-16,*def=p(entry,8);
    if(!def||p(def,0)!=event||(int32_t)u(entry,0x180)<0)return 0;
    uint32_t id=u(entry,0x184),slot=id&0xffffff;
    B *countries=p(base,0x335a1e8);
    if(id==UINT32_MAX||!countries||!p(countries,0x18)||u(countries,32)>0x1000000||
       slot>=u(countries,32))return 0;
    B *country=p(p(countries,0x18),16*slot+8);
    if(!country||country==p(base,0x3358118)||p(country,0)!=base+0x258c188||
        p(country,0x18)!=base+0x258c168||p(base,0x258c170)!=base+0x1c9600||
        u(country,0x20)!=id)return 0;
    unsigned players=u(country,0x361c);
    if(players>0)return players==1&&phase!=0;
    /* An explicit, valid country with no human controllers. No other queue
       (including event selection, options or execution) uses this adapter. */
    return 1;
}
EXP B abort1631(B *event,B *context){
    if(on168(10)&&defer1631(event,context,ev.base))return 0;
    return ev.original(event,context);
}
