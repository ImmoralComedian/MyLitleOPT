/* 159. Annual country AI order selection and planetary decision review. */
#include <stdint.h>
typedef unsigned char Byte;
#define EXPORT __declspec(dllexport)
#define PTR(p,n) (*(Byte **)((p)+(n)))
#define U32(p,n) (*(uint32_t *)((p)+(n)))
#define U64(p,n) (*(uint64_t *)((p)+(n)))
static Byte *base;
int native_entry(void *module,unsigned reason,void *reserved){return 1;}
EXPORT unsigned configure(Byte *image){
    if (!image || (base && image!=base)) return 0;
    base=image;
    return 1;
}

enum { FIRST_HOUR=43800000, HOURS=24, YEAR=360 };
/* 159. One issue per 360 elapsed days for each admitted channel.
 * Store identity tokens only. Never dereference a remembered game address.
 * Each physical channel has its own cooldown even if a command re-enters.
 * Out-of-range and colliding users retain native behavior. */
enum { N159=4096, SPACING159=360 };
typedef struct {
    uintptr_t world,db,minister,ai,country;
    uint32_t id,stamp,seen,human,used,lock;
} Calendar159;
_Static_assert(sizeof(Calendar159)==64,"calendar stride");
static _Alignas(64) Calendar159 calendar159[2][N159];
static int wait159(unsigned weekly,uint32_t id,uint32_t human,uint32_t day,
                   Byte *world,Byte *db,Byte *minister,Byte *ai,Byte *country){
    uint32_t i=id&0xffffff;
    if(i>=N159||weekly>1)return 0;
    Calendar159 *s=&calendar159[weekly][i];
    if(__atomic_exchange_n(&s->lock,1,__ATOMIC_ACQUIRE))return 0;
    int same=s->used&&s->world==(uintptr_t)world&&s->db==(uintptr_t)db&&
        s->minister==(uintptr_t)minister&&s->ai==(uintptr_t)ai&&s->country==(uintptr_t)country&&
        s->id==id&&s->human==human&&day>=s->seen;
    if(!same){
        /* Distribute first visits, otherwise every empire spikes on the
         * first day and again 360 days later. None waits more than a year. */
        uint32_t hash=id*UINT32_C(2654435769);
        if(weekly)hash=(hash<<13)|(hash>>19);
        s->id=id;s->human=human;s->stamp=day+(uint32_t)(((uint64_t)hash*346)>>32);s->used=1;
        s->minister=(uintptr_t)minister;s->world=(uintptr_t)world;s->ai=(uintptr_t)ai;
        s->country=(uintptr_t)country;s->db=(uintptr_t)db;
    }
    int skip=day<s->stamp;
    if(!skip)s->stamp=day+SPACING159;
    s->seen=day;
    __atomic_store_n(&s->lock,0,__ATOMIC_RELEASE);
    return skip;
}

static int postpone(Byte *minister, unsigned weekly){
    /* Both callers already use this minister, its AI and its live country.
     * Restrict to the exact identity getters. Do not invoke unknown getters. */
    if (!minister || PTR(minister,0)!=base+0x25c0d60) return 0;
    Byte *app=PTR(base,0x335a3d8);
    if (!app || app[0x180]) return 0;
    Byte *world=PTR(base,0x3359b98);
    if (!world || world[0xa0]!=1 || base[0x339b42b] || base[0x33502e0] ||
        base[0x2a431f3] || base[0x2a43205] || !base[0x2a431f2]) return 0;
    Byte *ai=PTR(minister,8);
    if (!ai || PTR(ai,0)!=base+0x25bf310 || !ai[0x378] || !ai[0x379]) return 0;
    uint32_t id=U32(ai,0x3a0), slot=id&0xffffff;
    Byte *db=PTR(base,0x335a1e8);
    if (!db || id==UINT32_MAX || slot>=U32(db,32) || !PTR(db,24)) return 0;
    Byte *c=PTR(PTR(db,24),16u*slot+8);
    if (!c || c==PTR(base,0x3358118) || PTR(c,0)!=base+0x258c188 ||
        PTR(c,0x18)!=base+0x258c168 || U32(c,0x20)!=id ||
        U32(c,0x361c)) return 0;
    /* Only the inline ordinary country type. No heap string or array walks. */
    Byte *type=PTR(c,0x2f28);
    if (!type || U64(type,0x30)!=7 || U64(type,0x38)!=15 ||
        U64(type,0x20)!=UINT64_C(0x00746c7561666564)) return 0;
    uint32_t flags=U32(type,0xc4);
    if (!(flags&1) || !(flags&(weekly?8u:0x20080u))) return 0;
    uint32_t now=U32(world,0xc0), human=U32(c,0x18a0);
    if (now<FIRST_HOUR || now>INT32_MAX || (now-FIRST_HOUR)%HOURS ||
        human<FIRST_HOUR || human>now || now-human<YEAR*HOURS) return 0;
    uint32_t day=(now-FIRST_HOUR)/HOURS;
    return wait159(weekly,id,human,day,world,db,minister,ai,c);

}

typedef void (*Order)(Byte *,uint32_t);
typedef void (*Decision)(Byte *);
EXPORT void orders153(Byte *minister,uint32_t mode){
    if (mode!=0 || !postpone(minister,0))
        ((Order)(base+0xccced0))(minister,mode);
}
EXPORT void decisions153(Byte *minister){
    if (!postpone(minister,1))
        ((Decision)(base+0xce46d0))(minister);
}
