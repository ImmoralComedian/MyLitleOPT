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

/* MyLitleOPT 163. No retained object references. Each invocation belongs to
   the current engine range job or its ordered main-thread follow-up. */
#include <stdint.h>
typedef unsigned char Byte;
#define API __declspec(dllexport)
static inline Byte *ptr(const Byte *p){return *(Byte *const *)p;}
static inline int32_t i32(const Byte *p){return *(const int32_t *)p;}
static inline int64_t i64(const Byte *p){return *(const int64_t *)p;}
int native_entry(void *module,unsigned reason,void *unused){return 1;}

typedef void (*PrepareFn163)(Byte *);
static struct {Byte *base;PrepareFn163 prepare;} fixed163;
static inline Byte *fp150_get(Byte *registry,uint32_t id,unsigned idoff) {
    if(!registry||id==UINT32_MAX)return 0;
    uint32_t slot=id&0xffffffu;
    if(slot>=(uint32_t)i32(registry+0x20))return 0;
    Byte *data=ptr(registry+0x18);
    if(!data)return 0;
    Byte *object=ptr(data+(uintptr_t)slot*16+8);
    return object&&(uint32_t)i32(object+idoff)==id?object:0;
}


static inline int running163(Byte *base,int not_zero) {
    Byte *world=ptr(base+0x3359b98),*app=ptr(base+0x335a3d8);
    if(!world||!app||app[0x180]||world[0xa0]!=1||base[0x339b42b]||
       base[0x33502e0]||base[0x2a431f3]||base[0x2a43205]||base[0x2a43207]||
       !base[0x2a431f2])return 0;
    uint32_t step=(uint32_t)i32(world+8);
    return step<10&&(!not_zero||step!=0);
}
static inline int station163(Byte *f) {
    unsigned kind=f[0x1280];
    return kind<11 && ((0x6e0u>>kind)&1u) &&
           !((uint32_t)i32(f+0x1268)&(512u|32u|(1u<<21))) &&
           i32(f+0x690)==2 && !i32(f+0x61c) && i32(f+0x32c)>0 &&
           !i32(f+0x1340)&&!i32(f+0x1348)&&!i32(f+0x134c);
}
static inline int idle163(Byte *f, Byte *base){
    return ptr(f+0x2c8)!=0 && ptr(f+0x2c8)==ptr(base+0x3358200) &&
           !i32(f+0x2e4) && !i32(f+0x1224) && !i32(f+0x123c) &&
           !i32(f+0x7b4)&&!i32(f+0x8ec)&&!i32(f+0x904)&&!f[0x908];
}
static inline int ai163(Byte *c,Byte *base) {
    return c&&c!=ptr(base+0x3358118)&&ptr(c)==base+0x258c188&&
           ptr(c+0x18)==base+0x258c168&&!i32(c+0x361c);
}
/* Called only on a mixed owner vector. Never read remote scratch fields
   +8ec/+904/+908, which another worker could be preparing right now. */
static int daily163(Byte *f,Byte *sys,Byte *ids,uint32_t n,Byte *fleets,Byte *owner,Byte *base){
    if(!on168(9)||!station163(f)||!running163(base,1)||!idle163(f,base)||!ai163(owner,base))return 0;
    int32_t own=i32(f+0x448);
    if(own!=i32(f+0x44c)||i32(sys+0x1598)!=own||ptr(f)!=base+0x25c43e8)return 0;
    Byte *type=ptr(owner+0x2f28);
    if(!type||i64(type+0x30)!=7||i64(type+0x38)!=15||
       (uint64_t)i64(type+0x20)!=UINT64_C(0x00746c7561666564)||!(type[0xc4]&1))return 0;
    Byte *countries=ptr(base+0x335a1e8);
    int seen=0;
    for(uint32_t j=0;j<n;++j) {
        uint32_t id=(uint32_t)i32(ids+4*j);
        Byte *other=fp150_get(fleets,id,0x30);
        if(!other||other==ptr(base+0x3358130)||ptr(other)!=base+0x25c43e8||
           ptr(other+0x18)!=base+0x25c4290||i32(other+0x7b4)||
           i32(other+0x5a8)!=i32(sys+8))return 0;
        if(other==f)++seen;
        int32_t other_owner=i32(other+0x448);
        if(other_owner!=i32(other+0x44c))return 0;
        if(other_owner!=own&&!ai163(fp150_get(countries,(uint32_t)other_owner,0x20),base))return 0;
    }
    return seen==1;
}
static inline int empty163(Byte *context,Byte *base) {
    Byte *source=ptr(context+0x78);
    if(!source||source+0x798!=context)return 0;
    uint32_t state=(uint32_t)i32(source+0x690);
    if(state!=2&&state!=3)return 0;
    uint32_t flags=(uint32_t)i32(source+0x1268);
    if(!(flags&1024u)||(flags&(1u<<21)))return 0;
    int32_t ships=i32(source+0x32c);
    if(ships<0||(ships&&i32(source+0x134c)>0))return 0;
    if(source[0x1280]==12||!ptr(source+0x2c8))return 0;
    /* Both special modes can reach work even for equal owners. */
    if(base[0x2a431a0]||i32(source+0x1310)==2)return 0;
    Byte *gate=base+0x25c4290,*pos=base+0x25c42c8;
    if(ptr(source+0x18)!=gate||ptr(source+0x38)!=pos||
       ptr(gate+0x20)!=base+0x1c9600||ptr(pos+8)!=base+0xd9acd0)return 0;
    Byte *fleets=ptr(base+0x3357ba0);
    uint32_t sid=(uint32_t)i32(source+0x30);
    if(fp150_get(fleets,sid,0x30)!=source||source==ptr(base+0x3358130))return 0;
    uint32_t oid=(uint32_t)i32(source+0x448);
    Byte *country=fp150_get(ptr(base+0x335a1e8),oid,0x20);
    if(!country||country==ptr(base+0x3358118))return 0;
    /* d91960 reads the country and may call its validation method. Refuse
     * anything except the constant true leaf on that path. */
    if((flags&2048u)&&source[0x1280]!=10) {
        Byte *v=ptr(country+0x18);
        if(!v||ptr(v+8)!=base+0x1c9600||!ptr(country+0x2f28))return 0;
    }
    /* d9acd0 returns (fleet+0x38)+0x550. 3e1d40 resolves the full ID. */
    uint32_t sysid=(uint32_t)i32(source+0x5a8);
    Byte *sys=fp150_get(ptr(base+0x335a398),sysid,8);
    if(!sys||sys==ptr(base+0x3359b80))return 0;
    uint32_t n=(uint32_t)i32(sys+0x1274);
    Byte *ids=ptr(sys+0x1268);
    if(!n||n>256||!ids||i32(sys+0x1270)<(int32_t)n)return 0;
    Byte *data=ptr(fleets+0x18);
    uint32_t cap=(uint32_t)i32(fleets+0x20);
    if(!data||cap>0x1000000u)return 0;
    for(uint32_t j=0;j<n;j++){
        uint32_t id=(uint32_t)i32(ids+4*j),slot=id&0xffffffu;
        if(slot>=cap||id==UINT32_MAX)return 0;
        Byte *t=ptr(data+(uintptr_t)slot*16+8);
        if(!t||(uint32_t)i32(t+0x30)!=id||ptr(t+0x18)!=gate)return 0;
        if((uint32_t)i32(t+0x448)!=oid)
            return daily163(source,sys,ids,n,fleets,country,base);
    }
    return 1;
}


API unsigned configure163(Byte *base) {
    if(!base||(fixed163.base&&fixed163.base!=base))return 0;
    if(fixed163.base==base)return 1;
    fixed163.prepare=(PrepareFn163)(base+0xe96010);
    fixed163.base=base;
    return 1;
}
API void prepare163(Byte *ctx) {
    if(!empty163(ctx,fixed163.base)){fixed163.prepare(ctx);return;}
    *(uint32_t *)(ctx+0x154)=0;
    *(uint32_t *)(ctx+0x16c)=0;
    ctx[0x170]=0;
}
