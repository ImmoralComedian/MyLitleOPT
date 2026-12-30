/* One ordered route walk. Context survives only a span without callbacks. */
typedef unsigned char U8;
typedef unsigned int U32;
typedef int I32;
typedef unsigned long long U64;
static U8 *game;
#define PTR(p,o) (*(U8 **)((U8 *)(p)+(o)))
#define U32AT(p,o) (*(U32 *)((U8 *)(p)+(o)))
#define I32AT(p,o) (*(I32 *)((U8 *)(p)+(o)))
int native_entry(void *module,U32 reason,void *reserved){return 1;}
__declspec(dllexport) U32 configure(U8 *base){if(!base||game)return 0;game=base;return 1;}

static U8 *resolve(U32 global,U32 fallback,U32 id,U32 member){
    U8 *db=PTR(game,global);U32 index=id&0xffffff;
    if(db&&index<U32AT(db,0x20)){
        U8 *value=PTR(PTR(db,0x18),(U64)index*16+8);
        if(value&&U32AT(value,member)==id)return value;
    }
    return PTR(game,fallback);
}

/* Check exactly the getter calls that the original category scan would visit.
   Known getter 2a0370 only resolves an ID: no writes, allocation or callbacks.
   Unknown methods are never skipped. Stop at the same first non-civilian flag. */
static int pure_category(U8 *fleet){
    if(U32AT(fleet,0x1268)&8192)return 5;
    I32 count=I32AT(fleet,0x32c);
    if(count<0)return -1;
    U8 *ids=PTR(fleet,0x320);
    for(I32 i=0;i<count;i++){
        U8 *ship=resolve(0x335a1c8,0x33587a8,U32AT(ids,(U64)i*4),0x18);
        if(PTR(PTR(ship,0x518),0x10)!=game+0x2a0370)return -1;
        U8 *design=resolve(0x3359b10,0x3359b08,U32AT(ship,0xa48),0x10);
        I32 variant=I32AT(ship,0xa44);
        if(variant<0||variant>=I32AT(design,0x2c))variant=0;
        U8 *kind=PTR(PTR(design,0x20),(U64)variant*0x110+8);
        if(!(U32AT(kind,0x100)&(1u<<26)))return 3+(fleet[0x1280]==7);
    }
    return 5;
}

/* Recognize only complete, side-effect-free constant-false leaves inside the
   pinned executable's .text. Any trampoline, longer method or foreign module
   keeps the original call and its ordering. No result is retained across calls. */
static int constant_false(U8 *method){
    U64 offset=(U64)method-(U64)game;
    if(offset<0x1000 || offset>0x23fc2e0-3)return 0;
    return method[2]==0xc3 &&
        (((method[0]==0x32 || method[0]==0x33)&&method[1]==0xc0) ||
         (method[0]==0xb0 && method[1]==0));
}
/* Use the engine's country-level getter. The table is embedded in a country,
   not in an independent module. Never compute the offset of that table here.
   The standard and sentinel scope predicates are pure. All other methods go
   through the normal permission check exactly once, in the engine's order. */
static int no_expulsion(U8 *country,U8 *owner){
    U8 *scope=PTR(country,0x2f50);
    if(!scope || !PTR(scope,0))return 0;
    U8 *valid=PTR(PTR(scope,0),0x88);
    if(valid!=game+0x1c9600){
        if(!constant_false(valid))return 0;
        scope=PTR(game,0x3358458);if(!scope)return 0;
    }
    U8 *status=PTR(game,0x3358ac8);
    if(!game[0x2a43204] && !game[0x2a43219] && PTR(game,0x335a298)){
        if(!PTR(scope,0x10))return 0;
        U8 *entry=((U8 *(*)(U8 *,U8 *))(game+0x7d59c0))(country,owner);
        if(!entry)return 0;
        status=resolve(0x335a298,0x3358ac8,U32AT(entry,0x30),0x10);
    }
    return status && PTR(status,8) && constant_false(PTR(PTR(status,8),8));
}
static int open_owner(U8 *country,U8 *owner,int category){
    if(PTR(PTR(owner,0x18),8)!=game+0x1c9600)return 0;
    if((U32AT(country,0x1f88)&32) && category!=5){
        U8 *kind=PTR(owner,0x2f28);
        if(!kind || (U32AT(kind,0x80)&(1u<<24)))return 0;
    }
    return no_expulsion(country,owner);
}
/* M052. Complete owner IDs, including their generation, for this pure
   prefix only. The caller clears the mask after every native permission
   check, even when that check allowed access. No pointers leave this call. */
typedef struct {U32 used,ids[32];} RouteOwners;
static int preauthorized(U8 *country,U8 *system,int category,RouteOwners *owners){
    if(PTR(PTR(system,0),8)!=game+0x1c9600)return 0;
    U32 index=U32AT(system,8)&0xffffff;
    if((I32)index<I32AT(country,0x20c)&&
       (PTR(country,0x200)[(U64)index*2]&16))return 1;
    U32 id=U32AT(system,0x1598),slot=(id^(id>>5)^(id>>16))&31;
    U32 bit=1u<<slot;
    if((owners->used&bit)&&owners->ids[slot]==id)return 1;
    U8 *owner=resolve(0x335a1e8,0x3358118,id,0x20);
    /* Both earlier pure exits (own territory and constant-false sentinel)
       are independent of the current system after the two checks above.
       A fallback for a mismatched generation never authorizes other IDs. */
    if(owner!=country&&!constant_false(PTR(PTR(owner,0x18),8))){
        if(!open_owner(country,owner,category))return 0;
        if(U32AT(owner,0x20)!=id)return 1;
    }
    owners->ids[slot]=id;owners->used|=bit;
    return 1;
}

__declspec(dllexport) U8 validate_route(U8 *route,U8 *fleet){
    I32 count=I32AT(route,0x1c);
    U8 *previous=PTR(game,0x3359b80),*country=0;
    RouteOwners owners;owners.used=0;
    int category=-1;
    for(I32 i=0;i<count;i++){
        U8 *points=PTR(route,0x10);
        U32 system_id=U32AT(points,(U64)i*0x30+0x20);
        U8 *system=resolve(0x335a398,0x3359b80,system_id,8);
        if(system==previous)continue;
        if(!country){
            country=resolve(0x335a1e8,0x3358118,U32AT(fleet,0x448),0x20);
            category=PTR(PTR(country,0x18),8)==game+0x1c9600?pure_category(fleet):-1;
        }
        if(category>=0&&preauthorized(country,system,category,&owners)){
            previous=system;
            /* A proven pure step cannot replace the vector. Consume only
               consecutive identical full IDs inside the live element count. */
            if(i+1<count&&U32AT(points,(U64)(i+1)*0x30+0x20)==system_id){
                ++i;
                while(count-i>4){
                    const U8 *p=points+(U64)(i+1)*0x30+0x20;
                    if(U32AT(p,0)!=system_id||U32AT(p,0x30)!=system_id||
                       U32AT(p,0x60)!=system_id||U32AT(p,0x90)!=system_id)break;
                    i+=4;
                }
                while(i+1<count&&U32AT(points,(U64)(i+1)*0x30+0x20)==system_id)++i;
            }
            continue;
        }
        /* Never restart a prefix: retain the original order and denial point.
           The original query handles unknown country/getter implementations.
           With pure context, enter its permission suffix directly. */
        U8 allowed=category<0?
            ((U8 (*)(U8 *,U8 *,U8,void *))(game+0xda1740))(fleet,system,1,0):
            ((U8 (*)(U8 *,I32,U8 *,void *))(game+0x7ef700))(country,category,system,0);
        if(!allowed)return 0;
        /* Even an allowed foreign node may run arbitrary conditions/methods.
           Do not carry owner, category or access assumptions across it. */
        country=0;
        category=-1;
        owners.used=0;
        previous=system;
    }
    return 1;
}

/* Owned direct reset. Aggressive danger routing uses two guarded inline
 * patches in the adapter and needs no shared cache or worker wrapper. */
#include <stdint.h>
#include <immintrin.h>
typedef unsigned char MByte;
#define M_API __declspec(dllexport)
static void m_reset_position(MByte *p){
 _mm_storeu_si128((__m128i *)p,_mm_setzero_si128());
 *(uint64_t *)(p+0x10)=0;*(uint32_t *)(p+0x18)=UINT32_MAX;*(uint16_t *)(p+0x1c)=0;
}
M_API void movement_reset(MByte *p){
 *(uint32_t *)p=UINT32_MAX;p[4]=0;p[8]=0;
 m_reset_position(p+0x20);m_reset_position(p+0x50);
 *(uint32_t *)(p+0x78)=10;*(uint32_t *)(p+0x7c)=UINT32_MAX;
 m_reset_position(p+0x88);m_reset_position(p+0xb0);m_reset_position(p+0xd8);p[0xf8]=0;
}

/* Scheduled, bounded AI sublight segments. Engine jobs retain their existing
   joins: fleet producers finish before ship readers start. This is not a new
   background worker and never reads the live world from an unsynchronised task. */
/* Owned bounded fixed-point flight planner. No game code or assets. */
#include <stdint.h>
#include <immintrin.h>
#define F137_HORIZON 10
typedef struct { int64_t x,y,z; uint32_t system; uint16_t flags,pad; } F137Position;
static int f137_coordinate(int64_t v){return v>=-1000000000LL&&v<=1000000000LL;}
static uint64_t f137_sqrt(uint64_t n){
 uint64_t r=(uint64_t)_mm_cvtsd_f64(_mm_sqrt_sd(_mm_setzero_pd(),_mm_set_sd((double)n)));
 while(r*r>n)--r;
 while((r+1)*(r+1)<=n)++r;
 return r;
}
/* Fixed-point operations round toward zero at both scale conversions. A direct
   normalization with floating point would change the original arrival tick. */
static int f137_step(const F137Position *from,const F137Position *to,int64_t step,F137Position *out){
 if(!from||!to||!out||step<1||step>1000000000LL||
    !f137_coordinate(from->x)||!f137_coordinate(from->y)||!f137_coordinate(from->z)||
    !f137_coordinate(to->x)||!f137_coordinate(to->y)||!f137_coordinate(to->z))return 0;
 int64_t dx=to->x-from->x,dy=to->y-from->y,dz=to->z-from->z;
 if(!f137_coordinate(dx)||!f137_coordinate(dy)||!f137_coordinate(dz))return 0;
 uint64_t distance=f137_sqrt((uint64_t)(dx*dx)+(uint64_t)(dy*dy));
 if((!dx&&!dy)||(uint64_t)step>=distance){*out=*to;return 1;}
 *out=*from;out->flags=0;out->pad=0;
 out->x+=(dx*step/100000)*100000/(int64_t)distance;
 out->y+=(dy*step/100000)*100000/(int64_t)distance;
 out->z+=(dz*step/100000)*100000/(int64_t)distance;
 return 1;
}
static int f137_same(const F137Position *a,const F137Position *b){
 return a->x==b->x&&a->y==b->y&&a->z==b->z&&a->system==b->system&&a->flags==b->flags;
}
/* Compute one exact future tick. Native code owns arrival. */
static int point148(const F137Position *from,const F137Position *to,int64_t step,F137Position *next){
 if(!f137_step(from,to,step,next)||f137_same(from,next))return 0;
 /* Exclude the entire square containing the native arrival circle. */
 int64_t dx=to->x-next->x,dy=to->y-next->y;
 return dx< -100000||dx>100000||dy< -100000||dy>100000;
}

#define F137_SLOTS 32768
#define FAPI __declspec(dllexport)
typedef unsigned char FB;
typedef struct {
 uint32_t version,size;FB *base;
 void (*phase)(void *,void *,uintptr_t,uintptr_t);
 void (*move)(FB *);void (*ship)(FB *);int64_t *(*speed)(FB *,int64_t *);
} F137Bindings;
typedef struct {
 uintptr_t world,db,shipdb,route,ships,order,owner,controller;
 uint32_t id,day,shipcount,pathcount,flags;
 uint64_t composition;
 /* The native route vector has a 48-byte stride. Copy only its first
    live element; a one-element vector may end at an unreadable page. */
 unsigned char target[96],prepared[144],waypoint[48],arrival[32];
} F137Key;
/* Two banks per ID. The owner prepares exactly one full future step.
 * There is no queue or retained reference to live inputs for arithmetic.
 * When another tick uses it, issue the next one on that fleet's current
 * worker. The reference mode limits each bank to ten points. A failed guard forces
 * native admission. Ship workers read only the phase displacement. */
typedef struct {
 F137Key key;F137Position start,point;int64_t step,vx,vy,vz;
} F137Bank;

typedef struct {
 uint32_t busy;uint8_t active,index,valid,pad;uint64_t used_serial,fast_serial;
 FB *fleet;int64_t dx,dy,dz;uint32_t system,reserved;
} F137Slot;
typedef struct {uint64_t phases,calls,eligible,plans,prepared,hits,compared,mismatches,
 invalidated,native_calls,ship_calls,ship_skips,collision;} F137Stats;
typedef struct {
 uint64_t serial;uint32_t id,day,reason,oldpath,newpath,oldstate,newstate,key_changes;
 F137Position before,expected,actual,target;
} F137Mismatch;
static F137Mismatch fm[64];
static F137Bindings fb;/* 148.1. Ship readers only require the compact serial and displacement
 * records. The engine's existing phase barriers still own publication. */
static _Alignas(64) F137Slot fs[F137_SLOTS];
_Static_assert(sizeof(F137Slot)==64 && F137_HORIZON<=255,"slot stride");
static _Alignas(64) F137Bank f145_banks[F137_SLOTS][2];
static F137Stats ft;
static uint32_t fready,fmode,factive,fdisabled,fdiagnostics=1;static uint64_t fserial;
#define FP(p,o) (*(FB **)((FB *)(p)+(o)))
#define FU(p,o) (*(uint32_t *)((FB *)(p)+(o)))
#define FI(p,o) (*(int32_t *)((FB *)(p)+(o)))
#define FQ(p,o) (*(int64_t *)((FB *)(p)+(o)))
/* Detailed per-object counters are for acceptance runs only. Rare safety
   faults and the phase count remain visible even with quiet diagnostics. */
static void fi(uint64_t *v){if(__atomic_load_n(&fdiagnostics,__ATOMIC_RELAXED))__atomic_fetch_add(v,1,__ATOMIC_RELAXED);}
static __attribute__((always_inline)) inline void fc(void *dst,const void *src,unsigned n){__builtin_memcpy(dst,src,n);}
static __attribute__((always_inline)) inline int fe(const void *a,const void *b,unsigned n){
 const FB *x=a,*y=b;
 /* SSE2 is a baseline x64 feature. All compares stay inside the supplied
    bytes, including the final live 48-byte waypoint. */
 for(;n>=64;n-=64,x+=64,y+=64){
  __m128i different=_mm_setzero_si128();
  for(unsigned j=0;j<64;j+=16){
   __m128i left=_mm_loadu_si128((const __m128i *)(x+j)),right=_mm_loadu_si128((const __m128i *)(y+j));
   different=_mm_or_si128(different,_mm_xor_si128(left,right));
  }
  if(_mm_movemask_epi8(_mm_cmpeq_epi8(different,_mm_setzero_si128()))!=65535)return 0;
 }
 for(;n>=16;n-=16,x+=16,y+=16){
  __m128i l=_mm_loadu_si128((const __m128i *)x),r=_mm_loadu_si128((const __m128i *)y);
  if(_mm_movemask_epi8(_mm_cmpeq_epi8(l,r))!=65535)return 0;
 }
 for(unsigned i=0;i<n;i++)if(x[i]!=y[i])return 0;
 return 1;
}
static FB *fr(uint32_t global,uint32_t id,uint32_t offset){
 FB *db=FP(fb.base,global);uint32_t index=id&0xffffff;
 if(!db||index>=FU(db,0x20)||!FP(db,0x18))return 0;
 FB *p=FP(FP(db,0x18),(uint64_t)index*16+8);
 return p&&FU(p,offset)==id?p:0;
}
static F137Position fp(FB *position){
 F137Position p={FQ(position,8),FQ(position,16),FQ(position,24),FU(position,32),*(uint16_t *)(position+36),0};return p;
}
static void fw(FB *position,const F137Position *p){
 FQ(position,8)=p->x;FQ(position,16)=p->y;FQ(position,24)=p->z;FU(position,32)=p->system;*(uint16_t *)(position+36)=p->flags;
}
static int fai(FB *c){return c&&FP(c,0x18)&&FP(FP(c,0x18),8)==fb.base+0x1c9600&&!FU(c,0x361c);}
static inline int safe_pair148(FB *f,FB **owner,FB **controller){
 uint32_t flags=FU(f,0x1268);
 if(!(flags&512)||(flags&((1u<<5)|(1u<<21)))||FI(f,0x32c)<=0||
    FI(f,0x1340)!=0||FI(f,0x1348)!=0||FI(f,0x134c)!=0)return 0;
 /* +810 carries a ship roster even outside battle. A nonempty roster
    alone is NOT combat; retain the stricter zero combat-state requirement. */
 FB *combat=FP(f,0x810);if(!combat||FI(f,0x7b4)!=0)return 0;
 /* Only within this one callback-free check. The identifiers include
  * the generation and must both resolve to AI control. */
 uint32_t first=FU(f,0x448),second=FU(f,0x44c);
 *owner=fr(0x335a1e8,first,0x20);
 if(!fai(*owner))return 0;
 if(first==second){*controller=*owner;return 1;}
 *controller=fr(0x335a1e8,second,0x20);
 return fai(*controller);
}
static inline int fsafe(FB *f){
 FB *owner,*controller;return safe_pair148(f,&owner,&controller);
}
/* Native phase0 moves first, then performs the daily ship/stat updates.
   Only the opt-in lab build may retain an identical displacement after
   phase zero. A new complete live key check is mandatory before any subsequent hit. */
/* Every test of the original key still runs. When a ready plan is
 * available, compare the live ranges directly within the same engine job.
 * Return 2 only on an exact match, with no second snapshot on the stack.
 * Return 1 after materializing a new complete key, or 0 on refusal. */
static int inspect148(FB *m,F137Key *key,const F137Key *match){
 FB *w=FP(fb.base,0x3359b98),*f=FP(m,8),*owner,*controller;
 if(!__atomic_load_n(&factive,__ATOMIC_ACQUIRE)||__atomic_load_n(&fdisabled,__ATOMIC_ACQUIRE)||!w||FU(w,8)<1||FU(w,8)>9||w[0xa0]!=1||fb.base[0x339b42b]||fb.base[0x2a43207]||
    !f||m!=f+0x510||fr(0x3357ba0,FU(f,0x30),0x30)!=f||!safe_pair148(f,&owner,&controller)||
    FI(m,0x180)!=3||FI(m,0x10c)<=0||FI(m,0x10c)>65536||!FP(m,0x100))return 0;
 FB *waypoint=FP(m,0x100);
 if(FU(waypoint,0x20)!=FU(m,0x98)||FU(m,0x98)==UINT32_MAX||!fr(0x335a398,FU(m,0x98),8))return 0;
 F137Key k={0};
 k.world=(uintptr_t)w;k.db=(uintptr_t)FP(fb.base,0x3357ba0);k.shipdb=(uintptr_t)FP(fb.base,0x335a1c8);
 k.route=(uintptr_t)waypoint;k.ships=(uintptr_t)FP(f,0x320);k.order=(uintptr_t)FP(f,0x2c8);
 k.owner=(uintptr_t)owner;k.controller=(uintptr_t)controller;
 k.id=FU(f,0x30);k.day=FU(w,0xc0)/24;k.shipcount=FU(f,0x32c);k.pathcount=FU(m,0x10c);k.flags=FU(f,0x1268);
 if(!k.ships||k.shipcount>4096)return 0;
 /* IDs are contiguous; reading this small vector avoids repeated random ship
    lookups. The signature is an extra invalidation hint, not a lifetime key. */
 k.composition=1469598103934665603ULL;
 for(uint32_t i=0;i<k.shipcount;i++)k.composition=(k.composition^FU((FB *)k.ships,i*4))*1099511628211ULL;
 if(match&&k.world==match->world&&k.db==match->db&&k.shipdb==match->shipdb&&
    k.route==match->route&&k.ships==match->ships&&k.order==match->order&&
    k.owner==match->owner&&k.controller==match->controller&&k.id==match->id&&
    k.day==match->day&&k.shipcount==match->shipcount&&k.pathcount==match->pathcount&&
    k.flags==match->flags&&k.composition==match->composition&&
    fe(m+0x10,match->target,sizeof(k.target))&&fe(m+0x1c8,match->prepared,sizeof(k.prepared))&&
    fe(waypoint,match->waypoint,sizeof(k.waypoint))&&fe(m+0x160,match->arrival,sizeof(k.arrival)))return 2;
 fc(k.target,m+0x10,sizeof(k.target));fc(k.prepared,m+0x1c8,sizeof(k.prepared));
 fc(k.waypoint,waypoint,sizeof(k.waypoint));fc(k.arrival,m+0x160,sizeof(k.arrival));
 *key=k;return 1;
}
static int fkey(FB *m,F137Key *key){return inspect148(m,key,0);}
FAPI uint32_t flight137_configure(const F137Bindings *b){
 if(fready||!b||b->version!=1||b->size!=sizeof(*b)||!b->base||!b->phase||!b->move||!b->ship||!b->speed)return 0;
 fb=*b;fready=1;return 1;
}
FAPI uint32_t flight137_mode(uint32_t mode){
 if(!fready||__atomic_load_n(&factive,__ATOMIC_ACQUIRE)||mode>1)return 0;
 for(uint32_t i=0;i<F137_SLOTS;i++){fs[i].valid=0;fs[i].fast_serial=0;}
 fmode=mode;if(!mode)__atomic_store_n(&fdiagnostics,1,__ATOMIC_RELEASE);return 1;
}
FAPI uint32_t flight137_diagnostics(uint32_t enable){
 if(!fready||__atomic_load_n(&factive,__ATOMIC_ACQUIRE)||enable>1||(!enable&&!fmode))return 0;
 __atomic_store_n(&fdiagnostics,enable,__ATOMIC_RELEASE);return 1;
}
FAPI void flight137_phase(void *a,void *b,uintptr_t c,uintptr_t d){
 if(__atomic_exchange_n(&factive,1,__ATOMIC_ACQ_REL)){
  __atomic_store_n(&fdisabled,1,__ATOMIC_RELEASE);__atomic_fetch_add(&ft.collision,1,__ATOMIC_RELAXED);fb.phase(a,b,c,d);return;
 }
 ++fserial;__atomic_fetch_add(&ft.phases,1,__ATOMIC_RELAXED);fb.phase(a,b,c,d);__atomic_store_n(&factive,0,__ATOMIC_RELEASE);
}
/* Only the current fleet job accesses the bank, under the slot lock.
 * Readers after the engine join see only the completed displacement.
 * The horizon index is also the exhausted marker for a short path. */
static inline void advance148(F137Slot *s,F137Bank *b,const F137Position *at){
 ++s->index;
 if(s->index>=F137_HORIZON)return;
 F137Position target=fp(b->key.waypoint),point;
 if(!point148(at,&target,b->step,&point)){s->index=F137_HORIZON;return;}
 b->start=*at;b->point=point;
}
/* A displacement on a validated AI leg. Never skip native arrival.
 * The bounds leave each multiplication, addition and dot product within i64.
 * A missed job, a changed order or a teleport cancels the entire leg. */
#define MAX159 180u
static int cruise159(F137Bank *b,const F137Position *p,F137Position *out){
    F137Position t=fp(b->key.waypoint);
    int64_t x=t.x-p->x,y=t.y-p->y,z=t.z-p->z;
    int64_t dx=b->vx,dy=b->vy,dz=b->vz;
    if(t.system!=p->system||!f137_coordinate(dx)||!f137_coordinate(dy)||!f137_coordinate(dz)||
       !f137_coordinate(x)||!f137_coordinate(y)||!f137_coordinate(z)||(!dx&&!dy))return 0;
    if(x*dx+y*dy<=dx*dx+dy*dy)return 0;
    /* Stop if fixed-point rounding could drift outside the arrival guard. */
    int64_t cross=x*dy-y*dx;
    int64_t span=__builtin_llabs(dx)>__builtin_llabs(dy)?__builtin_llabs(dx):__builtin_llabs(dy);
    if(__builtin_llabs(cross)>span*50000LL)return 0;
    if(__builtin_llabs(x-dx)<=100000&&__builtin_llabs(y-dy)<=100000)return 0;
    if(!f137_coordinate(p->x+dx)||!f137_coordinate(p->y+dy)||!f137_coordinate(p->z+dz))return 0;
    *out=*p;out->x+=dx;out->y+=dy;out->z+=dz;out->flags=0;out->pad=0;
    return 1;
}
static inline void advance159(F137Slot *s,F137Bank *b,const F137Position *at){
    if(!fmode){advance148(s,b,at);return;}
    if(++s->index>=MAX159||!cruise159(b,at,&b->point)){s->valid=0;return;}
    b->start=*at;
}
/* Phase zero stays fully native. An uninterrupted, validated transition can
 * carry the displacement through it. The native position anchors the next leg. */
static void boundary159(FB *m,FB *f,F137Slot *s,F137Bank *b){
    uint32_t id=FU(f,0x30);
    FB *w=FP(fb.base,0x3359b98);
    F137Position before=fp(m+0x78);
    int eligible=s->valid&&s->fleet==f&&s->used_serial+1==fserial&&s->reserved==9&&
        s->index<MAX159&&w&&(uintptr_t)w==b->key.world&&FU(w,0xc0)/24==b->key.day+1&&
        f137_same(&before,&b->start)&&fsafe(f)&&id==b->key.id;
    s->valid=0;
    fi(&ft.native_calls);fb.move(m);
    if(!eligible||__atomic_load_n(&fdisabled,__ATOMIC_ACQUIRE)||FP(fb.base,0x3359b98)!=w||
       fr(0x3357ba0,id,0x30)!=f||m!=f+0x510||FU(w,8)!=0)return;
    F137Position after=fp(m+0x78);
    if(!f137_same(&after,&b->point))return;
    b->key.day++;
    s->reserved=0;s->used_serial=fserial;s->valid=1;
    advance159(s,b,&after);
}

static __attribute__((noinline)) void moving148(FB *m,FB *f,uint32_t slot,F137Slot *s){
 F137Key key;
 F137Bank *bank=f145_banks[slot]+s->active;
 FB *w=FP(fb.base,0x3359b98);
 uint32_t phase=w?FU(w,8):UINT32_MAX;
 if(fmode&&phase==0&&s->valid&&__atomic_load_n(&factive,__ATOMIC_ACQUIRE)&&
    !__atomic_load_n(&fdisabled,__ATOMIC_ACQUIRE)&&w[0xa0]==1&&!fb.base[0x339b42b]&&!fb.base[0x2a43207]){
    boundary159(m,f,s,bank);return;
 }
 if(fmode&&s->valid&&(s->reserved+1!=phase||s->fleet!=f))s->valid=0;
 F137Position before;
 int status=0;
 if(s->used_serial!=fserial){
  /* Never reuse a plan across a missed engine phase. */
  if(s->valid&&s->used_serial+1!=fserial)s->valid=0;
  before=fp(m+0x78);
  const F137Key *match=fmode&&s->valid&&s->index<MAX159&&
    f137_same(&before,&bank->start)?&bank->key:0;
  status=inspect148(m,&key,match);
 }
 if(!status){
  s->valid=0;fi(&ft.native_calls);fb.move(m);goto done;
 }
 s->used_serial=fserial;s->reserved=phase;fi(&ft.eligible);
 if(status==2||(!fmode&&s->valid&&s->index<F137_HORIZON&&fe(&key,&bank->key,sizeof(key))&&
    f137_same(&before,&bank->start))){
  F137Position expected=bank->point;
  if(fmode){
   fw(m+0x78,&expected);FU(m,0xe8)++;s->dx=expected.x-before.x;s->dy=expected.y-before.y;
   s->dz=expected.z-before.z;s->system=before.system;s->fleet=f;s->fast_serial=fserial;
   advance159(s,bank,&expected);fi(&ft.hits);goto done;
  }
  fb.move(m);fi(&ft.native_calls);fi(&ft.compared);
  F137Position actual=fp(m+0x78);F137Key after;
  int key_ok=fkey(m,&after);
  uint32_t why=(!f137_same(&actual,&expected)?1u:0u)|(!key_ok?2u:0u)|
               (key_ok&&!fe(&key,&after,sizeof(key))?4u:0u);
  if(why){
   uint64_t at=__atomic_fetch_add(&ft.mismatches,1,__ATOMIC_RELAXED);
   if(at<64){
    F137Mismatch record={0};record.serial=fserial;record.id=key.id;record.day=key.day;
    record.reason=why;record.oldpath=key.pathcount;record.newpath=FU(m,0x10c);
    record.oldstate=3;record.newstate=FU(m,0x180);
    if(key_ok)record.key_changes=(!fe(key.target,after.target,96)?1u:0u)|
       (!fe(key.prepared,after.prepared,144)?2u:0u)|(!fe(key.waypoint,after.waypoint,sizeof(key.waypoint))?4u:0u)|
       (!fe(key.arrival,after.arrival,32)?8u:0u)|(!fe(&key,&after,96)?16u:0u);
    record.before=before;record.expected=expected;record.actual=actual;
    record.target=fp((FB *)key.waypoint);fm[at]=record;
   }
   s->valid=0;goto done;
  }
  advance148(s,bank,&expected);goto done;
 }
 if(s->valid)fi(&ft.invalidated);s->valid=0;
 int64_t speed=0;fb.speed(f,&speed);int64_t step=speed/10;
 /* The speed callback is a reentry boundary. The arithmetic only
  * consumes copied waypoint bytes. If the callback changed the vector,
  * leave the entire move to the native implementation. */
 if(!__atomic_load_n(&factive,__ATOMIC_ACQUIRE)||__atomic_load_n(&fdisabled,__ATOMIC_ACQUIRE)||
    (uintptr_t)FP(fb.base,0x3359b98)!=key.world||(uintptr_t)FP(m,0x100)!=key.route||
    FU(m,0x10c)!=key.pathcount||!fe(FP(m,0x100),key.waypoint,sizeof(key.waypoint))){
  fb.move(m);fi(&ft.native_calls);goto done;
 }
 F137Position target=fp(key.waypoint),predicted;
 int predictable=f137_step(&before,&target,step,&predicted);
 fb.move(m);fi(&ft.native_calls);
 F137Position afterpos=fp(m+0x78);F137Key afterkey;
 if(!predictable||!f137_same(&predicted,&afterpos)||!fkey(m,&afterkey)||!fe(&key,&afterkey,sizeof(key)))goto done;
 uint32_t next=s->active^1;F137Bank *nextbank=f145_banks[slot]+next;
 nextbank->key=afterkey;nextbank->start=afterpos;
 nextbank->step=step;
 if(point148(&afterpos,&target,step,&nextbank->point)){
  nextbank->vx=nextbank->point.x-afterpos.x;
  nextbank->vy=nextbank->point.y-afterpos.y;
  nextbank->vz=nextbank->point.z-afterpos.z;
  if(fmode&&!cruise159(nextbank,&afterpos,&nextbank->point))goto done;
  s->index=0;s->fleet=f;__atomic_store_n(&s->active,next,__ATOMIC_RELEASE);s->valid=1;
  fi(&ft.plans);
  if(__atomic_load_n(&fdiagnostics,__ATOMIC_RELAXED)){
   F137Position at=nextbank->point,p;uint32_t count=1;
   while(count<F137_HORIZON&&point148(&at,&target,step,&p)){at=p;count++;}
   __atomic_fetch_add(&ft.prepared,count,__ATOMIC_RELAXED);
  }
 }
done:return;
}
FAPI void flight137_move(FB *m){
 fi(&ft.calls);FB *f=FP(m,8);uint32_t slot=f?FU(f,0x30)&0xffffff:F137_SLOTS;
 if(slot>=F137_SLOTS){fi(&ft.native_calls);fb.move(m);return;}
 F137Slot *s=fs+slot;
 if(__atomic_exchange_n(&s->busy,1,__ATOMIC_ACQ_REL)){
  __atomic_store_n(&fdisabled,1,__ATOMIC_RELEASE);__atomic_fetch_add(&ft.collision,1,__ATOMIC_RELAXED);fb.move(m);return;
 }
 s->fast_serial=0;
 if(FI(m,0x180)!=3){
  s->valid=0;fi(&ft.native_calls);fb.move(m);
  __atomic_store_n(&s->busy,0,__ATOMIC_RELEASE);return;
 }
 moving148(m,f,slot,s);
 __atomic_store_n(&s->busy,0,__ATOMIC_RELEASE);
}
/* A cheap translation keeps each physical ship queryable by the native engine.
   It intentionally removes independent turning/acceleration during scheduled
   AI cruising. Actual combat and every native boundary use the original path.
   Ships are not deleted, hidden, saved as pointers, or moved between systems. */
/* Known live-ship predicate, including its nontrivial native implementation.
   An unfamiliar virtual method still returns to the original ship update. */
static int fship_alive(FB *ship){
 FB *vt=FP(ship,0x20);if(!vt)return 0;
 FB *gate=FP(vt,0x70);
 if(gate==fb.base+0x1c9600)return 1;
 if(gate!=fb.base+0xdc9b50||FQ(ship,0xb00)<=0||!FP(ship,0x40))return 0;
 return FP(FP(ship,0x40),0x308)==fb.base+0xdd1bc0&&!(FU(ship,0x510)&8u);
}
FAPI void flight137_ship(FB *ship){
 fi(&ft.ship_calls);uint32_t id=FU(ship,0xa58),slot=id&0xffffff;
 if(!__atomic_load_n(&factive,__ATOMIC_ACQUIRE)||__atomic_load_n(&fdisabled,__ATOMIC_ACQUIRE)||!fmode||slot>=F137_SLOTS)goto native;
 F137Slot *s=fs+slot;if(s->fast_serial!=fserial)goto native;
 FB *f=fr(0x3357ba0,id,0x30);
 if(!f||s->fleet!=f||!fsafe(f))goto native;
 F137Position actual=fp(ship+0xaa8),target=fp(ship+0xa80);
 if(target.system!=s->system)goto native;
 int64_t dx=s->dx,dy=s->dy,dz=s->dz;
 if(!f137_coordinate(actual.x)||!f137_coordinate(actual.y)||!f137_coordinate(actual.z)||
    !f137_coordinate(target.x)||!f137_coordinate(target.y)||!f137_coordinate(target.z))goto native;
 target.x+=dx;target.y+=dy;target.z+=dz;fw(ship+0xa80,&target);
 /* A protected/unknown ship still needs the freshly translated target before
    native integration; otherwise a fleet-only hit could strand that ship. */
 if(actual.system!=s->system||(FU(ship,0x510)&((1u<<5)|(1u<<8)))||
    !fship_alive(ship))goto native;
 actual.x+=dx;actual.y+=dy;actual.z+=dz;fw(ship+0x12c8,&actual);
 FQ(ship,0x12f0)=FQ(ship,0xad0);FQ(ship,0x12f8)=FQ(ship,0xae8);
 FQ(ship,0x1300)=FQ(ship,0xad8);FQ(ship,0x1308)=FQ(ship,0xae0);FU(ship,0x1310)=FU(ship,0xaf0);ship[0x1320]=1;
 fi(&ft.ship_skips);return;
native:fb.ship(ship);
}
FAPI const F137Stats *flight137_stats(void){return &ft;}
FAPI const F137Mismatch *flight137_mismatch_log(void){return fm;}
FAPI uint64_t flight137_storage(void){return sizeof(fs)+sizeof(f145_banks);}
