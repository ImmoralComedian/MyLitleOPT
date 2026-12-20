/* Cosmic Storms: annual route plan, daily coordinates, exact local search reductions.
 * Only daily manager hooks share state; geometric/search helpers are reentrant.
 * No telemetry, workers, heap ownership, or changes to the game's save layout. */
#include <stdint.h>
#include <stddef.h>

typedef unsigned char Byte;
#define EXPORT __declspec(dllexport)
#define U32(p,o) (*(uint32_t *)((Byte *)(p)+(o)))
#define I32(p,o) (*(int32_t *)((Byte *)(p)+(o)))
#define I64(p,o) (*(int64_t *)((Byte *)(p)+(o)))
#define PTR(p,o) (*(Byte **)((Byte *)(p)+(o)))
#define FN(r,t) ((t)(image+(r)))
#define LIMIT 256
#define YEAR 360
static Byte *image;
typedef void (*Unary)(Byte *);
typedef Byte *(*Position)(Byte *);
typedef struct {Byte *object;uint32_t id;int64_t expected,delta;} Collision;
static Collision collisions[LIMIT];
static unsigned collision_count;
static Byte *clock_world;
static uint32_t clock_day;
static unsigned clock_due;
static unsigned enabled(void) {return (*(const uint64_t *)(image+0x3350420)&0x04000000ull)!=0;}

EXPORT unsigned configure(Byte *base) {
    if(image && image!=base) return 0;
    image=base;return 1;
}

static Byte *resolve(uint32_t id,size_t database,size_t id_offset) {
    Byte *db=PTR(image,database);uint32_t index=id&0xffffff;
    if(!db || index>=U32(db,0x20)) return 0;
    Byte *entries=PTR(db,0x18);
    if(!entries) return 0;
    Byte *object=PTR(entries,(uintptr_t)index*16+8);
    return object && U32(object,id_offset)==id ? object : 0;
}

static Byte *system(uint32_t id) {
    Byte *found=resolve(id,0x335a398,8);
    return found ? found : PTR(image,0x3359b80);
}

static Byte *position(Byte *object) {
    Byte *view=object+0x28;
    return ((Position)PTR(PTR(view,0),8))(view);
}

/* A route segment is planned once; daily movement uses integer carry steps.
 * The native area/country searches keep their existing annual schedule. */
typedef struct {
    Byte *object,*world,*route;
    uint64_t epoch;
    uint32_t id;
    int index,count,elapsed;
    int64_t target[3],value[3],step[3],remainder[3],error[3];
} Motion;
static Motion motions[LIMIT];
static uint64_t motion_epoch=1;

static void reset_motion(void) {
    if(++motion_epoch==0) {
        for(unsigned i=0;i<LIMIT;i++) motions[i].epoch=0;
        motion_epoch=1;
    }
}

static Motion *prepare_motion(Byte *storm) {
    int index=I32(storm,0x2c),count=I32(storm,0x358),elapsed=I32(storm,0x3c0);
    Byte *route=PTR(storm,0x348);
    uint32_t id=U32(storm,0x20);
    Motion *m=motions+(id&(LIMIT-1));
    if(m->epoch==motion_epoch && m->object==storm && m->world==clock_world &&
       m->id==id && m->route==route && m->index==index && m->count==count &&
       m->elapsed==elapsed && I32(storm,0x3c4)==YEAR) {
        unsigned same=1;
        for(unsigned j=0;j<3;j++)
            if(m->target[j]!=I64(storm,0x2b8+j*8) ||
               m->value[j]!=I64(storm,0x198+j*8)) same=0;
        if(same) return m;
    }
    m->epoch=0;
    if(!route || index<0 || count<2 || count>4096 || index>=count-1 ||
       elapsed<0 || elapsed>=YEAR || I32(storm,0x3c4)!=YEAR) return 0;
    int next=FN(0xec7570,int (*)(Byte *))(storm);
    if(next<=index || next>=count) return 0;
    Byte *from=0,*to=0,*node=route;
    for(int i=0;i<=next;i++) {
        if(!node) return 0;
        if(i==index) from=resolve(U32(node,0),0x335a398,8);
        if(i==next) to=resolve(U32(node,0),0x335a398,8);
        node=PTR(node,0x10);
    }
    if(!from || !to) return 0;
    Byte *a=position(from),*b=position(to);
    if(!a || !b || U32(a,0x20)!=U32(b,0x20) || U32(a,0x20)!=U32(storm,0x1b0) ||
       a[0x24] || a[0x25] || b[0x24] || b[0x25] || storm[0x1b4] || storm[0x1b5] ||
       I64(a,0x18)!=I64(b,0x18)) return 0;
    for(unsigned j=0;j<3;j++) {
        int64_t start=I64(a,8+j*8),end=I64(b,8+j*8);
        if(start < -1000000000 || start > 1000000000 ||
           end < -1000000000 || end > 1000000000 || end!=I64(storm,0x2b8+j*8)) return 0;
        int64_t delta=end-start;
        m->target[j]=end;m->step[j]=delta/YEAR;m->remainder[j]=delta%YEAR;
        m->value[j]=start+m->step[j]*elapsed+m->remainder[j]*elapsed/YEAR;
        m->error[j]=m->remainder[j]*elapsed%YEAR;
    }
    m->object=storm;m->world=clock_world;m->route=route;m->id=id;
    m->index=index;m->count=count;m->elapsed=elapsed;m->epoch=motion_epoch;
    return m;
}

static void advance_motion(Byte *storm,Motion *m) {
    for(unsigned j=0;j<3;j++) {
        m->value[j]+=m->step[j];m->error[j]+=m->remainder[j];
        if(m->error[j]>=YEAR) {m->value[j]++;m->error[j]-=YEAR;}
        else if(m->error[j]<=-YEAR) {m->value[j]--;m->error[j]+=YEAR;}
        I64(storm,0x198+j*8)=m->value[j];
    }
    m->elapsed++;
}

EXPORT void step_duration(Byte *storm) {
    if(!enabled()) {FN(0xec7290,Unary)(storm);return;}
    I32(storm,0x3c4)=FN(0xec7570,int (*)(Byte *))(storm)<0 ? 0 : YEAR;
}

EXPORT int64_t *route_duration(Byte *storm,int64_t *out) {
    if(!enabled()) return FN(0xec6610,int64_t *(*)(Byte *,int64_t *))(storm,out);
    int count=I32(storm,0x358);
    if(count<2) return FN(0xec6610,int64_t *(*)(Byte *,int64_t *))(storm,out);
    *out=(int64_t)(count-1)*YEAR*100000;return out;
}

/* Convert an older saved segment proportionally, once; reuse native save fields. */
static void normalize_clock(Byte *storm) {
    int index=I32(storm,0x2c),count=I32(storm,0x358);
    if(index<0 || index>=count-1) return;
    int old=I32(storm,0x3c4);int64_t elapsed=I32(storm,0x3c0);
    if(old!=YEAR) elapsed=old>0 && elapsed>0 ? elapsed*YEAR/old : 0;
    if(elapsed<0) elapsed=0;
    if(elapsed>=YEAR) elapsed=YEAR-1;
    I32(storm,0x3c0)=(int32_t)elapsed;I32(storm,0x3c4)=YEAR;
    int64_t age=(int64_t)index*YEAR+elapsed;
    I32(storm,0x30)=age<INT32_MAX ? (int32_t)age : INT32_MAX-1;
}

static unsigned needs_step(Byte *storm) {
    if(!storm[0x3c] || !storm[0x2f8]) return 0;
    normalize_clock(storm);
    return I32(storm,0x3c0)>=YEAR-1 || I32(storm,0x2c)<0 ||
           I32(storm,0x2c)>=I32(storm,0x358)-1;
}

static unsigned movement_due(Byte *world) {
    Byte *container=PTR(world,0x750);
    if(!container) return 0;
    Byte *manager=container+0xcf0;int count=I32(manager,0x4c);
    if(count<0 || count>LIMIT) return 1;
    uint32_t *ids=(uint32_t *)PTR(manager,0x40);
    for(int i=0;i<count;i++) {
        Byte *storm=resolve(ids[i],0x335a338,0x20);
        if(storm && needs_step(storm)) return 1;
    }
    return 0;
}

/* A first update, a reload/time discontinuity, and debug mode use a full pass. */
static unsigned frame(void) {
    if(!enabled()) {clock_world=0;collision_count=0;return 2;}
    Byte *world=PTR(image,0x3359b98);
    if(!world || world[0xa0]!=1 || image[0x339b42b]) {
        clock_world=0;collision_count=0;return 2;
    }
    uint32_t day=U32(world,0xc4);
    if(world==clock_world && day==clock_day) return clock_due;
    unsigned reset=world!=clock_world || day-clock_day!=1;
    if(reset) {collision_count=0;reset_motion();}
    clock_due=reset || day%YEAR==0 || movement_due(world);
    clock_world=world;clock_day=day;
    return clock_due;
}

EXPORT void influence_manager(Byte *manager) {
    if(frame()) FN(0xf65070,Unary)(manager);
}

/* The untouched daily body is entered only at an actual annual path boundary. */
EXPORT void storm_day(Byte *storm) {
    if(frame()==2 || needs_step(storm)) {FN(0xec8790,Unary)(storm);return;}
    if(storm[0x3c] && storm[0x2f8]) {
        Motion *motion=prepare_motion(storm);
        if(!motion) {FN(0xec8790,Unary)(storm);return;}
        I32(storm,0x30)++;I32(storm,0x3c0)++;
        advance_motion(storm,motion);
    } else if(frame()) FN(0xec8790,Unary)(storm);
}

/* Reuse the last sampled collision loss daily, preserving its time scale.
 * Object identity and expected value protect against deletion/reuse/overrides. */
static void apply_collision_losses(Byte *manager) {
    for(unsigned i=0;i<collision_count;i++) {
        Collision *c=collisions+i;
        if(resolve(c->id,0x335a338,0x20)!=c->object) continue;
        if(I64(c->object,0x3d0)!=c->expected) continue;
        if(c->expected<=0 && c->object[0x3c] && c->object[0x2f8]) {
            FN(0xf42a70,void (*)(Byte *,uint32_t))(manager,c->id);continue;
        }
        if(c->delta<0 && c->expected<INT64_MIN-c->delta) continue;
        c->expected+=c->delta;I64(c->object,0x3d0)=c->expected;
    }
}

EXPORT void daily_manager(Byte *manager) {
    unsigned mode=frame();
    if(mode==2) {FN(0xf42cb0,Unary)(manager);return;}
    int count=I32(manager,0x4c);
    if(mode || count<0 || count>LIMIT) {
        FN(0xf42cb0,Unary)(manager);return;
    }
    uint32_t ids[LIMIT];uint32_t *source=(uint32_t *)PTR(manager,0x40);
    for(int i=0;i<count;i++) ids[i]=source[i];
    for(int i=count;i-->0;) {
        Byte *storm=resolve(ids[i],0x335a338,0x20);
        if(storm) storm_day(storm);
    }
    apply_collision_losses(manager);
}

EXPORT void overlap_update(Byte *manager) {
    if(!enabled()) {clock_world=0;collision_count=0;FN(0xf43010,Unary)(manager);return;}
    int count=I32(manager,0x4c);collision_count=0;
    if(count<0 || count>LIMIT || frame()==2) {
        FN(0xf43010,Unary)(manager);return;
    }
    uint32_t *ids=(uint32_t *)PTR(manager,0x40);
    for(int i=0;i<count;i++) {
        Byte *storm=resolve(ids[i],0x335a338,0x20);
        if(!storm) continue;
        Collision *c=collisions+collision_count++;
        c->object=storm;c->id=ids[i];c->expected=I64(storm,0x3d0);c->delta=0;
    }
    FN(0xf43010,Unary)(manager);
    for(unsigned i=0;i<collision_count;i++) {
        Collision *c=collisions+i;int64_t before=c->expected,after=I64(c->object,0x3d0);
        if(before>=-1000000000000LL && before<=1000000000000LL &&
           after>=-1000000000000LL && after<=before) c->delta=after-before;
        c->expected=after;
    }
}

typedef struct {uint32_t id,used;} IdSlot;
static int seen(IdSlot *slots,Byte *area,uint32_t id) {
    unsigned at=(id*2654435761U)&255;
    for(unsigned n=0;n<256;n++,at=(at+1)&255) {
        if(!slots[at].used) {slots[at].used=1;slots[at].id=id;return 0;}
        if(slots[at].id==id) return 1;
    }
    uint32_t *ids=(uint32_t *)PTR(area,0x130);
    for(int i=0;i<I32(area,0x13c);i++) if(ids[i]==id) return 1;
    return 0;
}

EXPORT void radius_query(Byte *area,Byte *center,int64_t radius) {
    if(!enabled()) {FN(0x768650,void (*)(Byte *,Byte *,int64_t))(area,center,radius);return;}
    if(I32(area,0x13c)!=0 || radius<0) {
        FN(0x768650,void (*)(Byte *,Byte *,int64_t))(area,center,radius);return;
    }
    for(unsigned o=0;o<24;o+=8) I64(area,0x148+o)=I64(center,8+o);
    U32(area,0x160)=U32(center,0x20);area[0x164]=center[0x24];area[0x165]=center[0x25];
    I64(area,0x168)=radius;
    int64_t input[2]={radius,0},limit;
    FN(0x3aa8f0,int64_t *(*)(int64_t *,int64_t *))(input,&limit);
    Byte *world=PTR(image,0x3359b98);uint32_t *ids=(uint32_t *)PTR(world,0x380);
    int count=I32(world,0x38c);IdSlot slots[256];
    for(unsigned i=0;i<256;i++) slots[i].used=0;
    int64_t cx=I64(center,8),cy=I64(center,0x10);
    for(int i=0;i<count;i++) {
        Byte *star=system(ids[i]),*p=position(star);
        /* Unsigned subtraction retains the native wrap semantics at extremes. */
        int64_t delta[2]={(int64_t)((uint64_t)I64(p,8)-(uint64_t)cx),
                          (int64_t)((uint64_t)I64(p,0x10)-(uint64_t)cy)};
        int64_t distance;
        if(radius<=1000000000 && delta[0]>=-1000000000 && delta[0]<=1000000000 &&
           delta[1]>=-1000000000 && delta[1]<=1000000000) {
            if(delta[0]>=radius || delta[0]<=-radius || delta[1]>=radius || delta[1]<=-radius) continue;
            distance=delta[0]*delta[0]/100000+delta[1]*delta[1]/100000;
        } else FN(0x3aa8f0,int64_t *(*)(int64_t *,int64_t *))(delta,&distance);
        uint32_t id=U32(star,8);
        if(distance<limit && !seen(slots,area,id))
            FN(0x33d110,void (*)(Byte *,uint32_t *))(area+0x128,&id);
    }
}

static unsigned valid(Byte *view) {
    return ((unsigned char (*)(Byte *))PTR(PTR(view,0),8))(view);
}

static uint16_t distance_to(Byte *country,Byte *a,Byte *b,unsigned char mode) {
    if(!U32(image,0x2a7dadc) || !valid(a) || !valid(b)) return 65535;
    if(a==b) return 0;
    if(valid(country+0x18)) {
        uint64_t scratch[2];
        Byte *found=FN(mode?0x83cf00:0x83cc10,Byte *(*)(Byte *,void *,Byte *,Byte *))(country,scratch,a,b);
        uint16_t value=*(uint16_t *)(found+8);
        if(value!=65535) return value;
    }
    return FN(0xb4fc00,uint16_t (*)(void *,Byte *,Byte *))(0,a,b);
}

/* Only the storm caller's <= warning-range predicate consumes this result. */
EXPORT uint32_t warning_distance(Byte *data,Byte *target,uintptr_t unused,unsigned char mode) {
    if(!enabled()) return FN(0xbbb8c0,uint32_t (*)(Byte *,Byte *,uintptr_t,unsigned char))(data,target,unused,mode);
    (void)unused;Byte *country=PTR(data,0);uint32_t best=INT32_MAX;
    int32_t threshold=I32(image,0x335a944);
    for(unsigned group=0;group<2;group++) {
        unsigned offset=group?0x58:0x28;
        uint32_t *ids=(uint32_t *)PTR(data,offset);int count=I32(data,offset+12);
        for(int i=0;i<count;i++) {
            uint32_t value=distance_to(country,system(ids[i]),target,mode);
            if(value<best) best=value;
            if((int32_t)best<=threshold) return best;
        }
    }
    return best;
}

EXPORT void forecast(Byte *storm) {
    if(!enabled()) {FN(0xec9b60,Unary)(storm);return;}
    if(!storm[0x3d8] || !storm[0x3d9]) FN(0xec9b60,Unary)(storm);
}

static uint64_t root(uint64_t value) {
    if(value<2) return value;
    uint64_t at=value/2,next=(at+value/at)/2;
    while(next<at) {at=next;next=(at+value/at)/2;}
    return at;
}

static int bounded(int64_t x) {return x>=-1000000000 && x<=1000000000;}
static uint64_t squared(int64_t x,int64_t y) {return (uint64_t)(x*x)+(uint64_t)(y*y);}
static int in_path(Byte *path,uint32_t id) {
    for(Byte *n=PTR(path,8);n;n=PTR(n,0x10)) if(U32(n,0)==id) return 1;
    return 0;
}

EXPORT Byte *path_next(int64_t *direction,Byte *current,Byte *path) {
    typedef Byte *(*Original)(int64_t *,Byte *,Byte *);
    if(!enabled()) return FN(0xf7f320,Original)(direction,current,path);
    Byte *p=position(current);int64_t width=I64(image,0x3396e70);
    int64_t tx=(int64_t)((uint64_t)I64(p,8)+(uint64_t)direction[0]);
    int64_t ty=(int64_t)((uint64_t)I64(p,0x10)+(uint64_t)direction[1]);
    if((p[0x25] && I64(p,0x18)==0) || width<0 || width>18000000 ||
       !bounded(tx) || !bounded(ty) || !bounded(direction[0]) || !bounded(direction[1]))
        return FN(0xf7f320,Original)(direction,current,path);
    int64_t angle;
    FN(0x1d0fd00,int64_t *(*)(int64_t *,int64_t *,int64_t *))(&angle,direction+1,direction);
    int64_t half=width/2,arc=(half*314200/100000)*100000/18000000;
    Byte area[0x170];FN(0x768e60,Byte *(*)(Byte *))(area);
    p=position(current);
    FN(0x768980,void (*)(Byte *,Byte *,int64_t,int64_t))(area,p,angle-157100-arc,angle-157100+arc);
    Byte *best=PTR(image,0x3359b80);
    if(I32(area,0x13c)) {
        p=position(current);
        int64_t dx=(int64_t)((uint64_t)tx-(uint64_t)I64(p,8));
        int64_t dy=(int64_t)((uint64_t)ty-(uint64_t)I64(p,0x10));
        if(!bounded(dx) || !bounded(dy)) goto fallback;
        uint64_t bound=root(squared(dx,dy));best=current;
        uint32_t *ids=(uint32_t *)PTR(area,0x130);int count=I32(area,0x13c);
        for(int i=0;i<count;i++) {
            uint32_t id=ids[i];if(in_path(path,id)) continue;
            p=position(system(id));dx=(int64_t)((uint64_t)I64(p,8)-(uint64_t)tx);
            dy=(int64_t)((uint64_t)I64(p,0x10)-(uint64_t)ty);
            if(!bounded(dx) || !bounded(dy)) goto fallback;
            uint64_t value=squared(dx,dy);
            /* floor(sqrt(value)) < bound iff value < bound*bound. */
            if(value<bound*bound) {bound=root(value);best=system(id);}
        }
    }
    FN(0x768130,Unary)(area);return best;
fallback:
    FN(0x768130,Unary)(area);return FN(0xf7f320,Original)(direction,current,path);
}

int native_entry(void *module,unsigned reason,void *reserved) {
    (void)module;(void)reason;(void)reserved;return 1;
}
