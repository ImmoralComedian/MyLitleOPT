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
    if(defer1631(event,context,ev.base))return 0;
    return ev.original(event,context);
}
