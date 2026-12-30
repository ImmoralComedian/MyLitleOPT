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

/* Offline predicate for ONE outer fleet record. No saved state or engine imports.
   The caller still owns the original record and always destroys it. */
#include <stdint.h>
#include <stddef.h>

typedef struct {
    uintptr_t type, storage;
    uint32_t capacity, count;
} Vec154;
typedef struct {
    Vec154 v[7];
    uint16_t flags;
    uint8_t padding[6];
} Frame154;
typedef struct {
    uint32_t hash;
    uint8_t distance, unused[3];
    uint32_t id, unused2;
    Frame154 frame;
} Row154;
typedef struct {
    uintptr_t reserved;
    Row154 *rows;
    int32_t used, mask;
    uint8_t limit, padding[3];
    float load;
} Table154;
_Static_assert(sizeof(Vec154)==24 && offsetof(Frame154,flags)==168 && sizeof(Frame154)==176, "frame");
_Static_assert(offsetof(Row154,distance)==4 && offsetof(Row154,id)==8 &&
    offsetof(Row154,frame)==16 && sizeof(Row154)==192, "row");
_Static_assert(offsetof(Table154,rows)==8 && offsetof(Table154,used)==16 &&
    offsetof(Table154,mask)==20 && offsetof(Table154,limit)==24 && sizeof(Table154)==32, "header");

static inline int empty154(const Frame154 *in,const uintptr_t types[7]) {
    if(in->flags)return 0;
    uintptr_t any=0;
    for(unsigned i=0;i<7;i++) {
        const Vec154 *v=in->v+i;
        any|=(v->type^types[i])|v->storage|v->capacity|v->count;
    }
    return !any;
}

static uint32_t hashid(uint32_t id){
    uint32_t h=0x811c9dc5;
    for(unsigned i=0;i<4;i++){h=(h^(id&255u))*0x1000193;id>>=8;}
    return h;
}

/* Logical outer call. This header contains no launcher, detour or game offsets.
   Use only after reserve, with a live single-writer table. Never for rehash.
   The first argument is passed through untouched. The caller tests inserted,
   never reads row on that path, and always destroys its local input. */
typedef struct { Row154 *row; uint8_t inserted; } Result154;
typedef Result154 *(*Insert154)(uintptr_t,Result154 *,uint32_t,const uint32_t *,Frame154 *);
typedef struct { Insert154 normal; const Table154 *table; uintptr_t types[7]; } Config154;
_Static_assert(offsetof(Result154,inserted)==8 && sizeof(Result154)==16,"outer result");

static inline int absent154(const Table154 *t,const Frame154 *in,const uintptr_t types[7],
                            uint32_t hash,uint32_t id){
    /* All trusted extents and storage ownership come from the caller.
       Do not treat header arithmetic as proof of pointer validity. */
    if(!t || !in || !types || !t->rows || in->flags || in->v[0].storage ||
       t->mask<1 || t->mask>0xffffff || (t->mask&(t->mask+1)) ||
       (uint32_t)t->used>(uint32_t)t->mask || !t->limit || t->limit>=128 ||
       !(t->load>0 && t->load<=1)) return 0;
    const Row154 *home=t->rows+(hash&t->mask);
    if(t->rows[(unsigned)t->mask+1+t->limit].distance!=255 ||
       (!t->used && home->distance))return 0;
    if(!empty154(in,types))return 0;
    /* Decline a long chain instead of repeating a full engine lookup. */
    for(unsigned d=1;d<=4 && d<=t->limit;d++,home++){
        if(home->distance<d)return 1;
        if(home->distance>t->limit || home->id==id)return 0;
    }
    return 0;
}

static inline Result154 *outer154(const Config154 *cfg,uintptr_t opaque,Result154 *result,
                                   uint32_t hash,const uint32_t *id,Frame154 *in){
    if(result && id && hash==hashid(*id) && absent154(cfg->table,in,cfg->types,hash,*id)){
        result->row=0;
        result->inserted=1;
        return result;
    }
    return cfg->normal(opaque,result,hash,id,in);
}

static Config154 config;
static __attribute__((noinline)) Result154 *slowproof(uintptr_t opaque,Result154 *result,
                               uint32_t hash,const uint32_t *id,Frame154 *in){
    return outer154(&config,opaque,result,hash,id,in);
}
static __attribute__((noinline)) Result154 *candidate(uintptr_t opaque,Result154 *result,
                               uint32_t hash,const uint32_t *id,Frame154 *in){
    if(in && (in->flags || (in->v[0].storage|in->v[1].storage|in->v[2].storage|in->v[3].storage|in->v[4].storage|in->v[5].storage|in->v[6].storage)))
        return config.normal(opaque,result,hash,id,in);
    return slowproof(opaque,result,hash,id,in);
}

/* This binding uses exclusively the outer publisher. Preserve the stock
 * insertion for duplicates, rehash, uncertain state and all nonempty input.
 * The original first argument is opaque, not an address of the table.
 * Config is initialized before simulation and then read-only. */
#define EXPORT __declspec(dllexport)
typedef unsigned char Byte;
static Byte *image154;
int native_entry(void *module,unsigned reason,void *reserved){return 1;}
#define READ_POINTER(p,o) (*(Byte *const *)((p)+(o)))
EXPORT unsigned configure(Byte *base){
    if(!base)return 0;
    if(image154)return base==image154;
    uintptr_t first=(uintptr_t)(base+0x24e8370),sixth=(uintptr_t)(base+0x2537f10),last=(uintptr_t)(base+0x2537ef0);
    if(READ_POINTER(base,0x24e8380)!=base+0x16b5d0 ||
       READ_POINTER(base,0x2537f20)!=base+0x16b5d0 ||
       READ_POINTER(base,0x2537f00)!=base+0x16b5d0)return 0;
    config.normal=(Insert154)(base+0x364800);
    config.table=(const Table154 *)(base+0x3747140);
    for(unsigned i=0;i<7;i++)config.types[i]=i<5 ? first : (i==5?sixth:last);
    image154=base;
    return 1;
}
EXPORT Result154 *publish154(uintptr_t opaque,Result154 *result,uint32_t hash,
                             const uint32_t *id,Frame154 *in){
    if(!on168(3))return config.normal(opaque,result,hash,id,in);
    Byte *base=image154;
    Byte *app=READ_POINTER(base,0x335a3d8);
    Byte *world=READ_POINTER(base,0x3359b98);
    const Table154 *table=config.table;
    if(!app || app[0x180] || !world || world[0xa0]!=1 ||
       *(uint32_t *)(world+8)>=10 || base[0x339b42b] || base[0x33502e0] ||
       base[0x2a431f3] || base[0x2a43205] || !base[0x2a431f2] ||
       (const Byte *)table->rows==base+0x3747200 ||
       table->limit<3 || table->limit>26 ||
       (1u<<(table->limit-2))!=(uint32_t)table->mask+1u)
        return config.normal(opaque,result,hash,id,in);
    return candidate(opaque,result,hash,id,in);
}
