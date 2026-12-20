/* Exact periodic aura callers only. Native rates and explicit effects stay intact. */
#include <stdint.h>
#include <stddef.h>
typedef unsigned char Byte;
#define EXPORT __declspec(dllexport)
#define U32(p,o) (*(const uint32_t *)((const Byte *)(p)+(o)))
#define PTR(p,o) (*(Byte *const *)((const Byte *)(p)+(o)))
#define FN(r,t) ((t)(image+(r)))
static Byte *image;
typedef void (*Apply)(Byte *,int64_t);

EXPORT unsigned configure(Byte *base) {
    if(image && image!=base) return 0;
    image=base;
    return 1;
}

/* The game's calendar has 360 days per year. Inactive/debug uses native calls. */
static unsigned period(void) {
    if(!(*(const uint64_t *)(image+0x3350420)&0x40000000ull)) return 1;
    Byte *world=PTR(image,0x3359b98);
    if(!world || world[0xa0]!=1 || image[0x339b42b]) return 1;
    return U32(world,0xc4)%180 ? 0 : 6;
}

EXPORT void daily_prepare(Byte *context,Byte *data) {
    if(period()) FN(0xf466b0,void (*)(Byte *,Byte *))(context,data);
}

EXPORT void monthly_update(Byte *manager) {
    if(period()) FN(0xf45c70,void (*)(Byte *))(manager);
}

static int64_t scale_daily(int64_t delta,int64_t current) {
    int64_t scaled=delta>INT64_MAX/180 ? INT64_MAX :
        delta<INT64_MIN/180 ? INT64_MIN : delta*180;
    /* Also keep the original function's current + delta inside signed range. */
    if(current>0 && scaled>INT64_MAX-current) return INT64_MAX-current;
    if(current<0 && scaled<INT64_MIN-current) return INT64_MIN-current;
    return scaled;
}

EXPORT void daily_apply(Byte *aura,int64_t delta) {
    unsigned mode=period();
    if(!mode) return;
    if(mode==6) delta=scale_daily(delta,*(const int64_t *)(aura+0x40));
    FN(0x95c580,Apply)(aura,delta);
}

static Byte *find_aura(uint32_t id) {
    Byte *db=PTR(image,0x335a348);
    uint32_t index=id&0xffffff;
    if(!db || index>=U32(db,0x20)) return 0;
    Byte *entries=PTR(db,0x18);
    if(!entries) return 0;
    Byte *aura=PTR(entries,(uintptr_t)index*16+8);
    return aura && U32(aura,0x10)==id ? aura : 0;
}

EXPORT void monthly_apply(Byte *aura,int64_t delta) {
    unsigned count=period();
    if(!count) return;
    if(count==1) {FN(0x95c580,Apply)(aura,delta);return;}
    uint32_t id=U32(aura,0x10);
    for(unsigned i=0;i<count;i++) {
        FN(0x95c580,Apply)(aura,delta);
        /* Callbacks can remove or replace the object: resolve before dereferencing. */
        if(i+1<count && (find_aura(id)!=aura || aura[0x71])) break;
    }
}

int native_entry(void *module,unsigned reason,void *reserved) {
    (void)module;(void)reason;(void)reserved;return 1;
}
