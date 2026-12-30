/* Immutable after private preflight, before workers. */
static unsigned omit169,chosen169;
__declspec(dllexport) unsigned choices169(unsigned mask) {
    if(chosen169||mask>=8u)return 0;
    omit169=mask;chosen169=1;return 1;
}
#define OFF66 (omit169 & 1u)
#define OFF67 (omit169 & 2u)
#define OFF68 (omit169 & 4u)
#include <stdint.h>
#include <stddef.h>
#include <emmintrin.h>
typedef unsigned char Byte;
typedef int32_t (*MapKey)(const Byte *,uint32_t);
typedef struct {
    uint32_t version,size;
    MapKey map_key;
    const Byte **definitions;
    const int32_t *category_a,*category_b;
} Bindings;
static Bindings binding;
static unsigned configured;
int native_entry(void *module,unsigned reason,void *reserved){
    (void)module;(void)reason;(void)reserved;return 1;
}
__declspec(dllexport) unsigned configure(const Bindings *value){
    if(configured||!value||value->version!=1||value->size!=sizeof(Bindings)||
       !value->map_key||!value->definitions||!value->category_a||!value->category_b)return 0;
    binding=*value;configured=1;return 1;
}
static uint64_t clamp_value(uint64_t value,int32_t key){
    const Byte *definition=*binding.definitions+(ptrdiff_t)key*0xb0;
    if(*(const uint32_t *)(definition+0xa8)&32){
        if((int64_t)value<0)return 0;
        if(value>100000)return 100000;
    }
    return value;
}
static void gather(const Byte *mod,const int32_t keys[6],uint64_t values[6]){
    const int32_t *ids=*(const int32_t *const *)(mod+0x10);
    const Byte *amounts=*(const Byte *const *)(mod+0x38);
    int32_t count=*(const int32_t *)(mod+0x1c);
    __m128i first=_mm_loadu_si128((const __m128i *)keys);
    __m128i last=_mm_set_epi32(0,0,keys[5],keys[4]);
    unsigned pending=63;
    for(int32_t i=0;i<count;++i){
        int32_t key=ids[i];
        __m128i current=_mm_set1_epi32(key);
        unsigned matches=(unsigned)_mm_movemask_ps(_mm_castsi128_ps(_mm_cmpeq_epi32(first,current)));
        matches|=(unsigned)_mm_movemask_ps(_mm_castsi128_ps(_mm_cmpeq_epi32(last,current)))<<4;
        matches&=pending;
        if(!matches)continue;
        uint64_t value=clamp_value(*(const uint64_t *)(amounts+(ptrdiff_t)i*16),key);
        pending&=~matches;
        do{
            unsigned bit=(unsigned)__builtin_ctz(matches);
            values[bit]=value;matches&=matches-1;
        }while(matches);
        if(!pending)break;
    }
}
__declspec(dllexport) uint64_t *damage_snapshot(Byte *ship,uint64_t *out){
    typedef Byte *(*Getter)(Byte *);
    const Byte *design=((Getter)(*(void ***)(ship+0x518))[2])(ship+0x518);
    int32_t variant=*(const int32_t *)(ship+0xa44);
    const Byte *entry=*(const Byte *const *)(design+0x20);
    if(variant>=0&&variant<*(const int32_t *)(design+0x2c))entry+=(ptrdiff_t)variant*0x110;
    const Byte *type=*(const Byte *const *)(entry+8);
    /* Keep the original virtual calls and externally observable write order. */
    for(unsigned i=0;i<5;++i)out[i]=0;
    out[0]=*(const uint64_t *)(ship+0xb08);
    out[1]=*(const uint64_t *)(ship+0xb10);
    out[2]=*(const uint64_t *)(type+0x6a8);
    const Byte *mod=((Getter)(*(void ***)(ship+0x40))[18])(ship+0x40);
    if(*(const int32_t *)(mod+0x1c)<=0)return out;
    unsigned category=ship[0x980];
    int32_t keys[6]={47,binding.map_key(type,47),binding.category_a[category],
                    57,binding.map_key(type,57),binding.category_b[category]};
    uint64_t values[6]={0,0,0,0,0,0};
    gather(mod,keys,values);
    out[4]=values[0]+values[1]+values[2];
    out[3]=values[3]+values[4]+values[5];
    return out;
}

/* Experimental AI-only statistical battles; appended to combat_snapshot.c.
   Private summaries never own engine objects. All casualties use native APIs. */
#include <stdatomic.h>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#define B125_API __declspec(dllexport)
#define B125_FLEETS 65536u
#define B125_SHIPS 262144u
#define B125_ARMIES 4096u
#define B125_SCALE INT64_C(100000)
static Byte *b125base;
#ifndef B125_NATIVE
#define B125_NATIVE(rva) (b125base+(rva))
#endif
static void (*b125parallel)(uintptr_t,uintptr_t);
static void (*b125range)(Byte *,const int32_t *);
static void (*b125fire)(Byte *);
static unsigned char (*b125ground)(Byte *);
static void (*b125side)(Byte *,Byte *,unsigned char);
static Byte *b125p(const Byte *p,unsigned o){return *(Byte *const *)(p+o);}
static uint32_t b125u(const Byte *p,unsigned o){return *(const uint32_t *)(p+o);}
static int64_t b125q(const Byte *p,unsigned o){return *(const int64_t *)(p+o);}
static Byte *b125resolve(unsigned registry,uint32_t id,unsigned offset){
    Byte *r=b125p(b125base,registry);uint32_t slot=id&0xffffffu;
    if(!r||slot>=b125u(r,0x20))return 0;
    Byte *p=b125p(b125p(r,0x18),(uintptr_t)slot*16+8);
    return p&&b125u(p,offset)==id?p:0;
}
static Byte *b125country(uint32_t id){return b125resolve(0x335a1e8,id,0x20);}
static Byte *b125fleet(uint32_t id){return b125resolve(0x3357ba0,id,0x30);}
static Byte *b125ship(uint32_t id){return b125resolve(0x335a1c8,id,0x18);}
static Byte *b125army(uint32_t id){return b125resolve(0x335a1d8,id,0x10);}
static int b125ai(Byte *p){return p&&p[0x361c]==0;}
static int b125live(void){Byte *w=b125p(b125base,0x3359b98);return w&&w[0xa0]==1;}
static int64_t b125add(int64_t a,int64_t b){return b>INT64_MAX-a?INT64_MAX:a+b;}
static int64_t b125mul(int64_t a,int64_t b){
    if(a<=0||b<=0)return 0;
    __int128 x=(__int128)a*b/B125_SCALE;
    return x>INT64_MAX?INT64_MAX:(int64_t)x;
}
/* Constant-firepower approximation. Values are nonnegative fixed-point units.
   No simulation of future ticks, floating point, allocation or retained debt. */
typedef struct {int64_t loss[2],numerator,denominator;} B126Outcome;
static int64_t b126ratio(int64_t a,int64_t n,int64_t d){
    if(a<=0||n<=0||d<=0)return 0;
    __int128 v=(__int128)a*n/d;
    return v>INT64_MAX?INT64_MAX:(int64_t)v;
}
static int b126outcome(int64_t h0,int64_t h1,int64_t d0,int64_t d1,B126Outcome *out){
    if(h0<=0||h1<=0||d0<0||d1<0||(!d0&&!d1))return 0;
    if((__int128)h0*d0>=(__int128)h1*d1){
        out->loss[1]=h1;out->loss[0]=b126ratio(d1,h1,d0);
        out->numerator=h1;out->denominator=d0;
    }else{
        out->loss[0]=h0;out->loss[1]=b126ratio(d0,h0,d1);
        out->numerator=h0;out->denominator=d1;
    }
    return 1;
}

static int64_t b125mean(int64_t a,int64_t b){return a/2+b/2+(a%2+b%2)/2;}
typedef struct {
    uint32_t id,owner,parent,rank,epoch,bad,first,count,source,color,odd,reject;
    int64_t damage,health,loss;
} B125Fleet;
typedef struct {int64_t health[2],damage[2],loss[2];uint32_t source[2],fast;} B126Group;
static B126Group b126groups[B125_FLEETS];
static B125Fleet b125fleets[B125_FLEETS];
static uint32_t b125active[B125_FLEETS],b125ships[B125_SHIPS];
static unsigned b125count,b125epoch;
static _Atomic unsigned b125published;
static Byte *b125world,*b125registry;
static int32_t b125lastday;
static unsigned b125dayvalid;
static uint32_t b125root(uint32_t i){
    if(b125fleets[i].parent!=i){
        uint32_t p=b125fleets[i].parent,root=b125root(p);
        b125fleets[i].color^=b125fleets[p].color;b125fleets[i].parent=root;
    }
    return b125fleets[i].parent;
}
static void b125join(uint32_t a,uint32_t b){
    uint32_t ra=b125root(a),rb=b125root(b),color=b125fleets[a].color^b125fleets[b].color^1;
    if(ra==rb){if(color)b125fleets[ra].odd=1;return;}
    if(b125fleets[ra].rank<b125fleets[rb].rank){uint32_t t=ra;ra=rb;rb=t;}
    b125fleets[rb].parent=ra;b125fleets[rb].color=color;
    b125fleets[ra].bad|=b125fleets[rb].bad;b125fleets[ra].odd|=b125fleets[rb].odd;
    if(b125fleets[ra].rank==b125fleets[rb].rank)b125fleets[ra].rank++;
}
static B125Fleet *b125row(uint32_t id){
    uint32_t i=id&0xffffffu;if(i>=B125_FLEETS)return 0;
    B125Fleet *r=&b125fleets[i];return r->epoch==b125epoch&&r->id==id?r:0;
}
static int b125target(Byte *ship){
    if(!ship||b125q(ship,0xb00)<=0||(b125u(ship,0x510)&0x128))return 0;
    return ((unsigned char (*)(Byte *))b125p(b125p(ship,0x20),0x70))(ship+0x20)!=0;
}
/* Exact-build fleet categories from the already guarded fleet and station
 * owners. Unknown kinds opt the complete engagement out in split mode. */
static unsigned char layout169[B125_FLEETS];
static unsigned encounter169(unsigned kind,unsigned flags){
    if(kind>10)return 4;
    if((flags&512u)||((0x6e0u>>kind)&1u))return 2;
    return kind<5?1:4;
}
static int accept169(unsigned types,unsigned noMobile,unsigned noStation){
    if(!types||(types&4))return 0;
    return (types&2)?!noStation:!noMobile;
}

static int b125prepare(int refresh){
    b125count=0;if(!b125live())return 0;
    unsigned n=b125u(b125base,0x2a3583c);Byte *list=b125p(b125base,0x2a35830);
    if(n>B125_FLEETS||(!list&&n))return 0;
    if(++b125epoch==0){for(unsigned i=0;i<B125_FLEETS;i++)b125fleets[i].epoch=0;b125epoch=1;}
    for(unsigned j=0;j<n;j++){
        uint32_t id=b125u(list,j*4);Byte *f=b125fleet(id);
        if(!f||!b125u(f,0x7b4))continue;
        unsigned i=id&0xffffffu;if(i>=B125_FLEETS)return 0;
        B125Fleet *r=&b125fleets[i];if(r->epoch==b125epoch)continue;
        unsigned rejected=!refresh&&r->id==id?r->reject:0;
        *r=(B125Fleet){.id=id,.owner=b125u(f,0x448),.parent=i,.epoch=b125epoch,.source=UINT32_MAX,.reject=rejected};
        r->bad=rejected||!b125ai(b125country(r->owner))||b125u(f,0x32c)>B125_SHIPS||b125u(f,0x7b4)>B125_FLEETS;
        b126groups[i]=(B126Group){0};
        b125active[b125count++]=i;
    }
    for(unsigned j=0;j<b125count;j++){
        unsigned i=b125active[j];B125Fleet *r=&b125fleets[i];Byte *f=b125fleet(r->id);
        unsigned n=b125u(f,0x7b4);Byte *edges=b125p(f,0x7a8);
        if(n>B125_FLEETS||(!edges&&n)){b125fleets[b125root(i)].bad=1;continue;}
        for(unsigned k=0;k<n;k++){
            uint32_t id=b125u(edges,k*16+8);B125Fleet *e=b125row(id);
            if(!e){b125fleets[b125root(i)].bad=1;continue;}
            b125join(i,id&0xffffffu);
        }
    }
    for(unsigned j=0;j<b125count;j++){unsigned i=b125active[j];b125fleets[i].parent=b125root(i);}
    if(!!OFF66!=!!OFF67){
        for(unsigned j=0;j<b125count;j++){
            B125Fleet *r=&b125fleets[b125active[j]];
            Byte *f=b125fleet(r->id);
            if(!f){b125fleets[r->parent].bad=1;continue;}
            unsigned flags=b125u(f,0x1268),kind=f[0x1280];
            layout169[r->parent]|=encounter169(kind,flags);
        }
        for(unsigned j=0;j<b125count;j++){
            unsigned i=b125active[j];B125Fleet *r=&b125fleets[i];
            if(r->parent==i&&!accept169(layout169[i],OFF66,OFF67))r->bad=1;
            layout169[i]=0;
        }
    }
    return 1;
}
static int b125stat(Byte *ship){
    unsigned e=atomic_load_explicit(&b125published,memory_order_acquire);
    if(!e||!ship)return 0;
    B125Fleet *r=b125row(b125u(ship,0xa58));
    return r&&r->epoch==e&&!b125fleets[r->parent].bad&&b125ai(b125country(r->owner));
}
static int b125summary(void){
    unsigned used=0;
    for(unsigned j=0;j<b125count;j++){
        B125Fleet *r=&b125fleets[b125active[j]];if(b125fleets[r->parent].bad)continue;
        Byte *f=b125fleet(r->id);unsigned n=b125u(f,0x32c);Byte *ids=b125p(f,0x320);
        if(n>B125_SHIPS-used||(!ids&&n)){b125fleets[r->parent].bad=1;continue;}
        r->first=used;
        for(unsigned k=0;k<n;k++){
            uint32_t id=b125u(ids,k*4);Byte *s=b125ship(id);
            if(!s||b125u(s,0xa58)!=r->id){b125fleets[r->parent].bad=1;break;}
            if(!b125target(s))continue;
            int64_t d=0;
            ((int64_t *(*)(Byte *,int64_t *,void *,unsigned char))B125_NATIVE(0xdc4630))(s,&d,0,1);
            if(d<0||d>INT64_C(1000000000000000)){b125fleets[r->parent].bad=1;break;}
            int64_t hp=b125add(b125q(s,0xb00),b125q(s,0xb08)>0?b125q(s,0xb08):0);
            hp=b125add(hp,b125q(s,0xb10)>0?b125q(s,0xb10):0);
            if(hp>INT64_MAX-r->health){b125fleets[r->parent].bad=1;break;}
            r->health+=hp;r->damage=b125add(r->damage,d);b125ships[used++]=id;r->count++;
            if(r->source==UINT32_MAX&&d>0)r->source=id;
        }
    }
    return 1;
}
static void b125hit(B125Fleet *from,B125Fleet *to,int64_t budget){
    Byte *country=b125country(from->owner);if(!b125ai(country))return;
    Byte *source=b125ship(from->source);
    if(!source)source=b125p(b125base,0x33587a8);
    Byte *context[2]={source,country};
    for(unsigned k=0;k<to->count&&budget>0;k++){
        Byte *target_fleet=b125fleet(to->id);
        if(!target_fleet||b125u(target_fleet,0x448)!=to->owner||!b125ai(b125country(to->owner)))return;
        Byte *s=b125ship(b125ships[to->first+k]);
        if(!s||b125u(s,0xa58)!=to->id||!b125target(s))continue;
        int64_t hp=b125add(b125q(s,0xb00),b125q(s,0xb08)>0?b125q(s,0xb08):0);
        hp=b125add(hp,b125q(s,0xb10)>0?b125q(s,0xb10):0);
        int64_t amount=budget<hp?budget:hp;if(amount<=0)continue;
        int64_t packet[10]={amount,0,B125_SCALE,B125_SCALE,B125_SCALE,0,0,0,0,0};
        uint64_t out[7]={0};
        ((void *(*)(Byte *,void *,const void *,const void *))B125_NATIVE(0xdc8730))(s+0x20,out,packet,context);
        budget-=amount;
        /* Native damage may run events; resolve the next object by full ID. */
        country=b125country(from->owner);if(!b125ai(country))return;
        source=b125ship(from->source);context[0]=source?source:b125p(b125base,0x33587a8);context[1]=country;
    }
}
/* Called after the joined target jobs, on the simulation thread. Outcomes for
   BOTH sides are captured before native damage callbacks mutate any objects. */
static void b126spaceplan(void){
    for(unsigned j=0;j<b125count;j++){
        B125Fleet *r=&b125fleets[b125active[j]],*root=&b125fleets[r->parent];
        if(root->bad)continue;
        B126Group *g=&b126groups[r->parent];unsigned side=r->color;
        if(r->health>INT64_MAX-g->health[side])root->odd=1;
        g->health[side]=b125add(g->health[side],r->health);
        g->damage[side]=b125add(g->damage[side],r->damage);
        if(r->damage>0)g->source[side]=b125active[j];
    }
    for(unsigned j=0;j<b125count;j++){
        unsigned i=b125active[j];B125Fleet *r=&b125fleets[i];
        if(r->parent!=i||r->bad||r->odd)continue;
        B126Group *g=&b126groups[i];B126Outcome result;
        if(!b126outcome(g->health[0],g->health[1],g->damage[0],g->damage[1],&result))continue;
        g->fast=1;g->loss[0]=result.loss[0];g->loss[1]=result.loss[1];
    }
    /* Sequential allocation retires more objects than distributing scratches.
       The original damage routine still decides disengagement and disablement. */
    for(unsigned j=0;j<b125count;j++){
        B125Fleet *r=&b125fleets[b125active[j]];B126Group *g=&b126groups[r->parent];
        if(!g->fast)continue;
        r->loss=r->health<g->loss[r->color]?r->health:g->loss[r->color];
        g->loss[r->color]-=r->loss;
    }
}
static void b126spaceapply(void){
    for(unsigned j=0;j<b125count;j++){
        B125Fleet *r=&b125fleets[b125active[j]];B126Group *g=&b126groups[r->parent];
        if(g->fast&&r->loss>0)b125hit(&b125fleets[g->source[1-r->color]],r,r->loss);
    }
}

static void b125apply(void){
    b126spaceplan();b126spaceapply();
    for(unsigned j=0;j<b125count;j++){
        B125Fleet *r=&b125fleets[b125active[j]];
        if(b126groups[r->parent].fast||b125fleets[r->parent].bad||r->damage<=0||!b125ai(b125country(r->owner)))continue;
        Byte *f=b125fleet(r->id);if(!f)continue;
        unsigned n=b125u(f,0x7b4);Byte *edges=b125p(f,0x7a8);
        if(!n||n>B125_FLEETS||!edges)continue;
        /* Capture IDs first: damage can remove a fleet and mutate these contacts. */
        uint32_t targets[B125_FLEETS];unsigned count=0;
        for(unsigned k=0;k<n;k++){
            uint32_t id=b125u(edges,k*16+8);B125Fleet *to=b125row(id);
            if(to&&!b125fleets[to->parent].bad&&to->count)targets[count++]=id;
        }
        if(!count)continue;
        int64_t each=r->damage/count,extra=r->damage%count;
        for(unsigned k=0;k<count;k++)b125hit(r,b125row(targets[k]),each+(k<(unsigned)extra));
    }
}
B125_API void battle125_parallel(uintptr_t a,uintptr_t b){
    atomic_store_explicit(&b125published,0,memory_order_release);
    Byte *w=b125p(b125base,0x3359b98),*registry=b125p(b125base,0x3357ba0);
    int32_t day=w?(int32_t)b125u(w,0xc0):0;
    int due=!b125dayvalid||w!=b125world||registry!=b125registry||day!=b125lastday;
    int ok=!(OFF66&&OFF67)&&b125prepare(due);
    if(ok){
        if(due){
            b125summary();
            for(unsigned j=0;j<b125count;j++){
                B125Fleet *r=&b125fleets[b125active[j]];
                if(b125fleets[r->parent].bad)r->reject=1;
            }
        }
        atomic_store_explicit(&b125published,b125epoch,memory_order_release);
    }
    b125parallel(a,b); /* The native parallel target jobs join before return. */
    if(ok&&due){
        b125lastday=day;b125world=w;b125registry=registry;b125dayvalid=1;
        b125apply();
    }
}
B125_API void battle125_range(Byte *ctx,const int32_t *range){
    if(!atomic_load_explicit(&b125published,memory_order_acquire)){b125range(ctx,range);return;}
    int32_t at=range[0],end=range[1];Byte *v=b125p(ctx,0),*list=b125p(v,8);
    if(at<0||end<at||(uint32_t)end>b125u(v,0x14)){b125range(ctx,range);return;}
    while(at<end){
        while(at<end&&b125stat(b125p(list,(uintptr_t)at*8)))at++;
        int32_t first=at;
        while(at<end&&!b125stat(b125p(list,(uintptr_t)at*8)))at++;
        if(first<at){int32_t piece[2]={first,at};b125range(ctx,piece);}
    }
}
B125_API void battle125_fire(Byte *ship){if(!b125stat(ship))b125fire(ship);}

/* Ground fronts are private to the synchronous outer battle call. */
typedef struct {uint32_t ids[B125_ARMIES],n;int64_t damage,morale,mechanical_damage,mechanical_morale,collateral;uint32_t country;} B125Front;
typedef struct B125Ground {struct B125Ground *previous;Byte *battle,*planet;B125Front front[2];unsigned valid,instant;} B125Ground;
static B125Ground *b125current;
static _Atomic uintptr_t b125ground_thread;
static Byte *b125planetcountry(Byte *planet,unsigned slot){
    Byte *impl=((Byte *(*)(Byte *))B125_NATIVE(0xdeb860))(b125p(planet,0x10f8));
    if(!impl)return 0;uint32_t id=UINT32_MAX;
    ((uint32_t *(*)(Byte *,uint32_t *))b125p(b125p(impl,0),slot))(impl,&id);
    return b125country(id);
}
static int b125groundai(Byte *battle,Byte *planet){
    /* Protect both the planet's owner and its current controller. */
    if(!b125ai(b125planetcountry(planet,0x58))||!b125ai(b125planetcountry(planet,0x60))
       ||!b125ai(b125country(b125u(battle,0x50))))return 0;
    for(unsigned side=0;side<2;side++){
        Byte *vec=battle+0x20+side*0x18;unsigned n=b125u(vec,0x14);Byte *ids=b125p(vec,8);
        if(n>B125_ARMIES||(!ids&&n))return 0;
        for(unsigned k=0;k<n;k++){
            Byte *army=b125army(b125u(ids,k*4));
            if(!army||!b125ai(b125country(b125u(army,0x16c))))return 0;
        }
    }
    return 1;
}
static int64_t b125armymean(Byte *army,Byte *country,unsigned lo,unsigned hi,int64_t factor){
    int64_t a=0,b=0;Byte *type=b125p(army,0x138);
    ((void *(*)(Byte *,int64_t *,Byte *,Byte *))B125_NATIVE(lo))(type,&a,country,army+0x380);
    ((void *(*)(Byte *,int64_t *,Byte *,Byte *))B125_NATIVE(hi))(type,&b,country,army+0x380);
    if(a<0||b<a)return -1;return b125mul(b125mean(a,b),factor);
}
static int b125front(B125Ground *g,unsigned side,unsigned width){
    B125Front *front=&g->front[side];Byte *vec=g->battle+0x20+side*0x18;
    unsigned n=b125u(vec,0x14);Byte *ids=b125p(vec,8);front->country=UINT32_MAX;
    for(unsigned reserve=0;reserve<2;reserve++)for(unsigned k=0;k<n&&front->n<width;k++){
        uint32_t id=b125u(ids,k*4);Byte *army=b125army(id);
        if(!army||army[0x2c0]!=reserve||b125q(army,0x140)<=0||!army[0x2c1])continue;
        if(!((unsigned char (*)(Byte *,Byte *,unsigned char))B125_NATIVE(0x70a940))(g->battle,army,side==0))continue;
        Byte *c=b125country(b125u(army,0x16c));if(!b125ai(c))return 0;
        int64_t factor=0,collateral=0;
        ((void *(*)(Byte *,int64_t *,void *))B125_NATIVE(0x8f05a0))(army,&factor,0);
        int64_t damage=b125armymean(army,c,0x468810,0x468a50,factor);
        int64_t morale=b125armymean(army,c,0x4694f0,0x4695f0,factor);
        if(damage<0||morale<0||damage>INT64_C(1000000000000000)||morale>INT64_C(1000000000000000))return 0;
        ((void *(*)(Byte *,int64_t *,unsigned char))B125_NATIVE(0x8f0020))(army,&collateral,side==0);
        front->damage=b125add(front->damage,damage);front->morale=b125add(front->morale,morale);
        int64_t versus=0;
        ((void *(*)(Byte *,int64_t *,unsigned))B125_NATIVE(0x2d4bc0))(c+0x3670,&versus,0x237);
        versus=versus>INT64_MAX-B125_SCALE?INT64_MAX:versus+B125_SCALE;
        front->mechanical_damage=b125add(front->mechanical_damage,b125mul(damage,versus));
        front->mechanical_morale=b125add(front->mechanical_morale,b125mul(morale,versus));
        if(collateral>0)front->collateral=b125add(front->collateral,collateral);
        front->ids[front->n++]=id;if(front->country==UINT32_MAX)front->country=b125u(army,0x16c);
    }
    return 1;
}
static void b125groundcleanup(Byte *battle,Byte *vec,unsigned char selector){
    unsigned k=0;
    while(k<b125u(vec,0x14)){
        uint32_t id=b125u(b125p(vec,8),k*4);Byte *army=b125army(id);int remove=!army;
        if(army){
            remove=!((unsigned char (*)(Byte *,Byte *,unsigned char))B125_NATIVE(0x70a940))(battle,army,selector)
                   ||b125q(army,0x140)<=0||!army[0x2c1];
            if(remove)((void (*)(Byte *,Byte *))B125_NATIVE(0x8f58b0))(army,b125p(b125base,0x3358bd0));
        }
        if(!remove){k++;continue;}
        unsigned n=b125u(vec,0x14);Byte *ids=b125p(vec,8);
        if(k>=n||!ids)break;
        if(b125u(ids,k*4)!=id)continue;
        *(uint32_t *)(ids+k*4)=b125u(ids,(n-1)*4);
        ((int (*)(Byte *,unsigned,unsigned))B125_NATIVE(0x2a07f0))(vec,n-1,n);
    }
}
typedef struct {uint32_t id,owner;int64_t health;} B126Army;
typedef struct {B126Army armies[B125_ARMIES];unsigned n;int64_t health,mechanical;} B126ArmySide;
/* Only the verified ground owner thread may use this scratch space. It is not
   a cache and is never read by saving, workers, or a later battle. */
static B126ArmySide b126armies[2];
static int b126armysnapshot(B125Ground *g,unsigned side){
    B126ArmySide *out=&b126armies[side];*out=(B126ArmySide){0};
    Byte *vec=g->battle+0x20+side*0x18,*ids=b125p(vec,8);unsigned n=b125u(vec,0x14);
    for(unsigned k=0;k<n;k++){
        uint32_t id=b125u(ids,k*4);Byte *a=b125army(id);
        if(!a||b125q(a,0x140)<=0||!a[0x2c1])continue;
        if(!((unsigned char (*)(Byte *,Byte *,unsigned char))B125_NATIVE(0x70a940))(g->battle,a,side==0))continue;
        uint32_t owner=b125u(a,0x16c);if(!b125ai(b125country(owner)))return 0;
        int64_t hp=b125q(a,0x140);if(hp>INT64_MAX-out->health)return 0;
        out->health+=hp;out->armies[out->n++]=(B126Army){id,owner,hp};
        Byte *species=((Byte *(*)(Byte *))B125_NATIVE(0x8f5670))(a);
        if(((unsigned char (*)(Byte *,Byte *))B125_NATIVE(0x640980))(b125p(b125base,0x3357a00),species))out->mechanical+=hp;
    }
    return out->n!=0;
}
static int64_t b126against(int64_t organic,int64_t mechanical,B126ArmySide *to){
    int64_t a=b126ratio(organic,to->health-to->mechanical,to->health);
    return b125add(a,b126ratio(mechanical,to->mechanical,to->health));
}
static void b126armyexperience(B125Front *front,const B126Outcome *result){
    /* Only surviving active-front armies gain experience. Very long estimated
       battles cap collateral/experience at ten years, not the actual losses. */
    int64_t days=result->numerator/result->denominator+(result->numerator%result->denominator!=0);
    if(days>3600)days=3600;if(days<1)days=1;
    for(unsigned k=0;k<front->n;k++){
        Byte *a=b125army(front->ids[k]);if(!a||b125q(a,0x140)<=0||!b125ai(b125country(b125u(a,0x16c))))continue;
        ((void (*)(Byte *))B125_NATIVE(0x2d26e0))(a+0x330);
        int64_t bonus=0;
        ((void *(*)(Byte *,int64_t *,unsigned))B125_NATIVE(0x2d4bc0))(a+0x380,&bonus,0x81);
        int64_t mult=bonus>INT64_MAX-B125_SCALE?INT64_MAX:bonus+B125_SCALE;
        int64_t minimum=b125q(b125p(b125base,0x2a42d50),0x5950);if(mult<minimum)mult=minimum;
        int64_t xp=b126ratio(b125mul(b125q(b125base,0x3397f60),mult),days,1);
        int64_t stored=b125q(a,0x150);if(stored>=0)*(int64_t *)(a+0x150)=b125add(stored,xp);
    }
}
static int b126groundinstant(B125Ground *g){
    if(g->previous||!b126armysnapshot(g,0)||!b126armysnapshot(g,1))return 0;
    int64_t damage[2],morale[2];
    for(unsigned side=0;side<2;side++){
        B125Front *f=&g->front[side];B126ArmySide *to=&b126armies[1-side];
        damage[side]=b126against(f->damage,f->mechanical_damage,to);
        morale[side]=b126against(f->morale,f->mechanical_morale,to);
    }
    B126Outcome result;
    if(!b126outcome(b126armies[0].health,b126armies[1].health,damage[0],damage[1],&result))return 0;
    for(unsigned side=0;side<2;side++){
        B126ArmySide *to=&b126armies[side];int64_t remaining=result.loss[side];
        int64_t total_morale=b126ratio(morale[1-side],result.numerator,result.denominator);
        for(unsigned k=0;k<to->n;k++){
            /* Owner/controller checks are constant-time; do not rescan all
               armies for each casualty (that would turn this into O(n^2)). */
            if(!b125ai(b125planetcountry(g->planet,0x58))||!b125ai(b125planetcountry(g->planet,0x60)))return 1;
            B126Army *row=&to->armies[k];Byte *a=b125army(row->id);
            int64_t loss=remaining<row->health?remaining:row->health;remaining-=loss;
            if(!a||b125u(a,0x16c)!=row->owner||!b125ai(b125country(row->owner)))continue;
            if(loss>0)((void (*)(Byte *,int64_t,unsigned char))B125_NATIVE(0x8edd60))(a,loss,1);
            a=b125army(row->id);
            if(a&&b125u(a,0x16c)==row->owner&&b125q(a,0x140)>0){
                int64_t out=0,amount=b126ratio(total_morale,row->health,to->health);
                ((void *(*)(Byte *,int64_t *,int64_t))B125_NATIVE(0x8f09c0))(a,&out,amount);
            }
        }
    }
    for(unsigned side=0;side<2;side++){
        B125Front *f=&g->front[side];b126armyexperience(f,&result);
        int64_t days=result.numerator/result.denominator+(result.numerator%result.denominator!=0);
        if(days>3600)days=3600;if(days<1)days=1;
        int64_t collateral=b126ratio(f->collateral,days,1);
        Byte *impl=((Byte *(*)(Byte *))B125_NATIVE(0xdeb860))(b125p(g->planet,0x10f8));
        Byte *country=b125country(f->country);
        if(impl&&b125ai(country)&&collateral>0)((void (*)(Byte *,Byte *,int64_t))b125p(b125p(impl,0),0x260))(impl,country,collateral);
    }
    return 1;
}

B125_API void battle125_side(Byte *battle,Byte *vec,unsigned char selector){
    if(atomic_load_explicit(&b125ground_thread,memory_order_acquire)!=(uintptr_t)NtCurrentTeb()){
        b125side(battle,vec,selector);return;
    }
    B125Ground *g=b125current;
    if(!g||!g->valid||g->battle!=battle||selector>1||vec!=battle+(selector?0x20:0x38)){
        b125side(battle,vec,selector);return;
    }
    if(!b125groundai(battle,g->planet)){g->valid=0;b125side(battle,vec,selector);return;}
    if(g->instant){b125groundcleanup(battle,vec,selector);return;}
    unsigned side=selector?0:1;B125Front *from=&g->front[side],*to=&g->front[1-side];
    if(to->n)for(unsigned k=0;k<to->n;k++){
        Byte *army=b125army(to->ids[k]);if(!army||!b125ai(b125country(b125u(army,0x16c)))||b125q(army,0x140)<=0)continue;
        Byte *species=((Byte *(*)(Byte *))B125_NATIVE(0x8f5670))(army);
        int mechanical=((unsigned char (*)(Byte *,Byte *))B125_NATIVE(0x640980))(b125p(b125base,0x3357a00),species);
        int64_t total=mechanical?from->mechanical_damage:from->damage;
        int64_t total_morale=mechanical?from->mechanical_morale:from->morale;
        int64_t damage=total/to->n+(k<(unsigned)(total%to->n));
        int64_t morale=total_morale/to->n+(k<(unsigned)(total_morale%to->n)),out=0;
        ((void (*)(Byte *,int64_t,unsigned char))B125_NATIVE(0x8edd60))(army,damage,1);
        army=b125army(to->ids[k]);if(army)((void *(*)(Byte *,int64_t *,int64_t))B125_NATIVE(0x8f09c0))(army,&out,morale);
    }
    if(to->n)for(unsigned k=0;k<from->n;k++){
        Byte *army=b125army(from->ids[k]);if(!army||b125q(army,0x140)<=0)continue;
        ((void (*)(Byte *))B125_NATIVE(0x2d26e0))(army+0x330);
        int64_t bonus=0;
        ((void *(*)(Byte *,int64_t *,unsigned))B125_NATIVE(0x2d4bc0))(army+0x380,&bonus,0x81);
        int64_t mult=bonus>INT64_MAX-B125_SCALE?INT64_MAX:bonus+B125_SCALE;
        int64_t minimum=b125q(b125p(b125base,0x2a42d50),0x5950);if(mult<minimum)mult=minimum;
        int64_t xp=b125mul(b125q(b125base,0x3397f60),mult);
        int64_t stored=b125q(army,0x150);if(stored>=0)*(int64_t *)(army+0x150)=b125add(stored,xp);
    }
    if(to->n&&from->collateral>0){
        Byte *impl=((Byte *(*)(Byte *))B125_NATIVE(0xdeb860))(b125p(g->planet,0x10f8));
        Byte *c=b125country(from->country);
        if(impl&&b125ai(c))((void (*)(Byte *,Byte *,int64_t))b125p(b125p(impl,0),0x260))(impl,c,from->collateral);
    }
    b125groundcleanup(battle,vec,selector);
}
B125_API unsigned char battle125_ground(Byte *battle){
    if(OFF68||!b125live())return b125ground(battle);
    Byte *planet=b125resolve(0x335a388,b125u(battle,0x18),0x10);
    if(!planet||!b125groundai(battle,planet))return b125ground(battle);
    int width=((int (*)(Byte *,void *))B125_NATIVE(0xef7670))(planet,0);
    if(width<=0||width>B125_ARMIES)return b125ground(battle);
    uintptr_t thread=(uintptr_t)NtCurrentTeb(),owner=0;
    if(!atomic_compare_exchange_strong_explicit(&b125ground_thread,&owner,thread,memory_order_acq_rel,memory_order_acquire)&&owner!=thread)return b125ground(battle);
    B125Ground g={.previous=b125current,.battle=battle,.planet=planet};
    if(b125front(&g,0,width)&&b125front(&g,1,width))g.valid=1;
    b125current=&g;
    if(g.valid)g.instant=b126groundinstant(&g);
    unsigned char result=b125ground(battle);b125current=g.previous;
    if(!g.previous)atomic_store_explicit(&b125ground_thread,0,memory_order_release);
    return result;
}
B125_API unsigned battle125_configure(Byte *base,void *const *originals,unsigned count){
    if(b125base||!base||!originals||count!=5)return 0;
    for(unsigned i=0;i<count;i++)if(!originals[i])return 0;
    b125base=base;b125parallel=originals[0];b125range=originals[1];b125fire=originals[2];
    b125ground=originals[3];b125side=originals[4];return 1;
}
