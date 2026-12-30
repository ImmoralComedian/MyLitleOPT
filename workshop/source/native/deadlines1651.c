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

/* 165.1. Read only the current registry, including full ID generation. */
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
static Pair165 mockOffers,mockVotes;
#define TARGET165(type,at,test) test
#else
#define TARGET165(type,at,test) ((type)(base165+(at)))
#endif

/* Both original handlers manage ownership of queue entries. Never splice
   queues or store objects. Admit an intact queue only when every party is AI.
   The small daily admission reads IDs, never evaluates diplomatic validity. */
static inline int vector1651(B *x,unsigned off,unsigned n,unsigned limit){
    return n&&n<=limit&&n<=u(x,off+8)&&u(x,off+8)<=0x1000000&&p(x,off)!=0;
}
static inline B *ai1651(B *base,uint32_t id){
    B *c=resolve165(base,0x335a1e8,id,0x20);
    return nonhuman165(c,base)?c:0;
}
static int federation1651(B *base,B *c){
    uint32_t id=u(c,0x20b8);
    if(id==UINT32_MAX)return 1;
    B *fed=resolve165(base,0x335a218,id,8);
    if(!fed||fed==p(base,0x3358ac0))return 0;
    unsigned n=u(fed,0xa4);
    if(!vector1651(fed,0x98,n,256))return 0;
    unsigned seen=0;
    for(unsigned i=0;i<n;++i){
        B *member=ai1651(base,u(p(fed,0x98),4*i));
        if(!member||u(member,0x20b8)!=id)return 0;
        seen+=member==c;
    }
    return seen==1;
}
static inline int party1651(B *base,B *owner,uint32_t id){
    B *c=ai1651(base,id);
    if(!c)return 0;
    return c==owner||u(c,0x20b8)==u(owner,0x20b8)||federation1651(base,c);
}
static int defer1651(B *c,B *date,int votes){
    B *b=base165,*w=daily165(b);
    if(!w||!c||date!=w+0xc0||!b[0x335a3a0])return 0;
    unsigned off=votes?0x1e00:0x1dd0;
    unsigned n=u(c,off+12);
    if(!n)return 1; /* No records, no consequences, diagnostics still preserved. */
    unsigned id=u(c,0x20);
    if(((u(date,0)-43800000u)/24u)%7u==id%7u||ai1651(b,id)!=c||
        !vector1651(c,off,n,128)||!federation1651(b,c))return 0;
    B *data=p(c,off);
    for(unsigned i=0;i<n;++i){
        B *record=data+(votes?48:16)*i,*action=p(record,8);
        if(!action||!p(action,0))return 0;
        unsigned actor=u(action,0x20),recipient=u(action,0x24);
        if(!party1651(b,c,actor)||!party1651(b,c,recipient))return 0;
        if(!votes){
            if(actor==recipient||(actor!=id&&recipient!=id))return 0;
            continue;
        }
        unsigned count=u(record,0x2c);
        if(count<2||!vector1651(record,0x20,count,256))return 0;
        B *voters=p(record,0x20);
        for(unsigned j=0;j<count;++j)if(!party1651(b,c,u(voters,16*j+8)))return 0;
    }
    return 1;
}
EXP void proposals1651(B *c,B *date){
    if(!on168(18)||!defer1651(c,date,0))TARGET165(Pair165,0x7c4710,mockOffers)(c,date);
}
EXP void votes1651(B *c,B *date){
    if(!on168(18)||!defer1651(c,date,1))TARGET165(Pair165,0x7c5010,mockVotes)(c,date);
}
