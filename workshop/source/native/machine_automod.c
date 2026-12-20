/* 145. Local exact arithmetic. No shared memo, lock or retained inputs.
 * Competition, original callbacks, traits and commit remain ordered. */
#include <stdint.h>
#include <stddef.h>
typedef unsigned char B;
#define API __declspec(dllexport)
#define P(p,o) (*(B **)((B *)(p)+(o)))
#define D(p,o) (*(uint32_t *)((B *)(p)+(o)))
#define I(p,o) (*(int32_t *)((B *)(p)+(o)))
#define Q(p,o) (*(int64_t *)((B *)(p)+(o)))
#define FN(r,t) ((t)(image+(r)))
static B *image;
int native_entry(void *m,unsigned reason,void *reserved){return 1;}
API unsigned configure(B *base){if(!base || (image && image!=base))return 0;image=base;return 1;}
#ifdef MLO_ASSIGNMENT_FIXTURE
static unsigned calculations;
API unsigned fixture_metric(void){return calculations;}
#define CALCULATED() (++calculations)
#else
#define CALCULATED() ((void)0)
#endif
typedef struct {int64_t factor,current,limit,capacity;int32_t requested;unsigned limited,special;} Inputs;
typedef struct {int32_t accepted;unsigned special;int64_t next,delta;} Decision;
static int64_t add64(int64_t a,int64_t b){return (int64_t)((uint64_t)a+(uint64_t)b);}
static int64_t sub64(int64_t a,int64_t b){return (int64_t)((uint64_t)a-(uint64_t)b);}
static int64_t fixed(int64_t a,int64_t b){
    if((uint64_t)a+0xb504f333<0x16a09e667 && (uint64_t)b+0xb504f333<0x16a09e667)
        return (int64_t)((uint64_t)a*(uint64_t)b)/100000;
    int64_t hi=a>b?a:b,lo=a>b?b:a;
    return add64((int64_t)((uint64_t)(hi%100000)*(uint64_t)lo)/100000,
                 (int64_t)((uint64_t)(hi/100000)*(uint64_t)lo));
}
static int64_t divide(int64_t n,int64_t d){
    if((uint64_t)n+0x53e2d6238da3<0xa7c5ac471b47)return (int64_t)((uint64_t)n*100000)/d;
    if(d<10000000000ll){
        int64_t rounded=(n/100000)*100000;
        return add64(add64(((n%100000)*100000)/d,((rounded%d)*100000)/d),
                     (int64_t)((uint64_t)(rounded/d)*100000));
    }
    return n/(d/100000);
}
static Decision calculate(const Inputs *in){
    CALCULATED();
    Decision d={0,0,in->current,0};int32_t count=in->requested;
    int64_t limit=in->limited?in->limit:0xffffffffffffll;
    if(in->limited){
        if(in->special){
            int64_t value=limit<in->capacity?limit:in->capacity,whole=value/100000;
            if(value!=whole*100000 && value<0)whole--;
            d.special=1;d.next=(int64_t)(int32_t)whole*100000;d.delta=d.next;return d;
        }
        int64_t free=sub64(in->capacity,in->current);if(free<1)return d;
        int64_t amount=divide(free,in->factor);if(amount<100000)amount=100000;
        int64_t whole=amount/100000;if(amount!=whole*100000)whole++;
        if((int32_t)whole<count)count=(int32_t)whole;
    }
    if(count<1)return d;
    int64_t next=add64(in->current,fixed((int64_t)count*100000,in->factor));
    d.accepted=count;d.next=next<limit?next:limit;d.delta=sub64(d.next,in->current);return d;
}
static Decision decision(const Inputs *in){return calculate(in);}
static B *resolve(unsigned at,unsigned fallback,uint32_t id,unsigned member){
    B *db=P(image,at);uint32_t i=id&0xffffff;
    if(db && id!=UINT32_MAX && i<D(db,0x20) && P(db,0x18)){B *p=P(P(db,0x18),(uintptr_t)i*16+8);if(p && D(p,member)==id)return p;}
    return P(image,fallback);
}
static B *scope_group(B *ctx){
    B *direct=P(ctx,0x1c);
    return direct?direct:resolve(0x335a1d0,0x3358888,D(ctx,0x10),0x10);
}
/* Population triggers have a known scope. Read fresh IDs and preserve owner
   callbacks; do not retain context or assume the world's dirty flag is a version. */
API B *scope_species(B *ctx){
    if(*(uint64_t *)(ctx+8)!=32)return FN(0x42b780,B *(*)(B *))(ctx);
    if(!P(image,0x335a1e0))return P(image,0x33580a8);
    return resolve(0x335a1e0,0x33580a8,D(scope_group(ctx),0x198),0x10);
}
API B *scope_country(B *ctx){
    if(*(uint64_t *)(ctx+8)!=32)return FN(0x42afe0,B *(*)(B *))(ctx);
    B *colony=P(image,0x3359b88);
    if(P(image,0x335a388))colony=resolve(0x335a388,0x3359b88,D(scope_group(ctx),0x1a8),0x10);
    B *owner=FN(0xdeb860,B *(*)(uint64_t))(*(uint64_t *)(colony+0x10f8));
    uint32_t id;
    ((uint32_t *(*)(B *,uint32_t *))P(P(owner,0),0x58))(owner,&id);
    return resolve(0x335a1e8,0x3358118,id,0x20);
}
static unsigned trait_allowed(B *cache,B *owner,B *species,B *trait){
    B *rows=P(cache,8);
    for(int i=0;i<I(cache,0x14);i++){
        B *r=rows+(intptr_t)i*32;
        if(P(r,0)==owner && P(r,8)==species && P(r,16)==trait)return r[24];
    }
    B allowed=FN(0x556b70,B (*)(B *,B *,B *))(trait,owner,species);
    FN(0xc49410,void (*)(B *,int,B *,B *,B *,B *))(cache,I(cache,0x14),owner,species,trait,&allowed);
    return allowed;
}

/* Job automodding is a shared mechanic, also used by biological DLC traits.
 * Existing trait eligibility remains authoritative; no DLC ownership is changed. */
static unsigned trait_pass_due(void){
    B *w=P(image,0x3359b98);
    if(!w || w[0xa0]!=1 || image[0x339b42b])return 1;
    return D(w,0xc4)%3600==0;
}

static void apply_traits(B *def,B *group,B *owner,B *cache,int32_t count){
    if(!trait_pass_due())return;
    if(!I(def,0x95c))return;
    B *species=resolve(0x335a1e0,0x33580a8,D(group,0x198),0x10);
    if(!(species[0x53c]&1) || !species[0x1d0])return;
    B **it=(B **)P(def,0x950),**end=it+I(def,0x95c);
    for(;it!=end;it++){
        B *trait=*it;if(!trait_allowed(cache,owner,species,trait))continue;
        FN(0x74b2d0,void (*)(B *,B *,int32_t,int32_t))(group,trait,0,count);
        if(I(group,0x20)!=-1){
            __atomic_store_n(group+0x120,1,__ATOMIC_SEQ_CST);
            FN(0x2d2d30,void (*)(B *,uint32_t))(group+0x18,UINT32_MAX);
            FN(0x2d3fc0,void (*)(B *,uint32_t,uint32_t))(P(image,0x3359b78),D(group,0x20),D(P(group,0x18),8));
        }
    }
}
/* Snapshot only IDs already used by the colony traversal. There is no
 * contract here for a job database ID or a country field on a job. */
typedef struct { B *world; uint32_t cid,gid; unsigned active; } Pair;
static __attribute__((always_inline)) inline int same_slot(unsigned r,uint32_t id,const B *expected){
    B *db=P(image,r);
    unsigned i=id&0xffffff;
    if(!db||id==UINT32_MAX||i>=D(db,0x20))return 0;
    B *slots=P(db,0x18);
    return slots && P(slots,(uintptr_t)i*16+8)==expected && D(expected,0x10)==id;
}
static __attribute__((always_inline)) inline int current_pair(const Pair *p,B *colony,B *group){
    if(P(image,0x3359b98)!=p->world)return 0;
    if(!p->active)return 1;
    return p->world[0xa0]==1 && !image[0x339b42b] &&
           same_slot(0x335a388,p->cid,colony) && same_slot(0x335a1d0,p->gid,group) &&
           D(group,0x1a8)==p->cid;
}
API uint32_t assign_group(B *colony,B *group,B *job,uint32_t requested,B special,B *cache){
    /* A scope may return a read-only placeholder. It cannot accept work. */
    if(!group||!job||!colony||group==P(image,0x3358888)||job==P(image,0x33588b0)||colony==P(image,0x3359b88))return 0;
    Pair p={P(image,0x3359b98),0,0,0};
    if(p.world && p.world[0xa0]==1 && !image[0x339b42b]){
        p.active=1;p.cid=D(colony,0x10);p.gid=D(group,0x10);
        if(!current_pair(&p,colony,group))return 0;
    }
    int64_t bonus;
    FN(0x91b2c0,int64_t *(*)(B *,int64_t *,B *))(job,&bonus,group);
    int64_t factor=add64(bonus,100000);if(factor<1)return 0;
    if(!current_pair(&p,colony,group))return 0;
    B *def=P(job,0x18);
    if(!def)return 0;
    B *object=FN(0xdeb860,B *(*)(uint64_t))(*(uint64_t *)(colony+0x10f8));
    B *objectVt=object?P(object,0):NULL;
    B *ownerMethod=objectVt?P(objectVt,0x58):NULL;
    if(!ownerMethod)return 0;
    uint32_t ownerId=UINT32_MAX;
    uint32_t *resolved=((uint32_t *(*)(B *,uint32_t *))ownerMethod)(object,&ownerId);
    if(!resolved)return 0;
    ownerId=*resolved;
    B *owner=resolve(0x335a1e8,0x3358118,ownerId,0x20);
    if(!owner || owner==P(image,0x3358118) || P(job,0x18)!=def)return 0;
    B *defVt=P(def,0);
    B *validMethod=defVt?P(defVt,8):NULL;
    if(!validMethod)return 0;
    unsigned valid=((B (*)(B *))validMethod)(def);
    if(P(job,0x18)!=def || !current_pair(&p,colony,group))return 0;
    Inputs in={factor,Q(job,0xf8),0,0,(int32_t)requested,valid && (D(def,0x960)&1),0};
    if(in.limited){in.limit=Q(job,0x100);in.capacity=Q(job,0x110);in.special=special!=0;}
    Decision d=decision(&in);
    if(d.special){
        D(job,0x158)=D(group,0x10);Q(job,0xf8)=d.next;
        FN(0x91b3f0,int64_t *(*)(B *,int64_t *,B *,int64_t,B *))(job,&bonus,group,d.next,0);
        int64_t minimum=sub64(0,Q(job,0xf8));Q(job,0x108)=bonus<minimum?minimum:bonus;return 0;
    }
    if(d.accepted<1)return 0;
    FN(0x91c1c0,void (*)(B *,uint32_t,int32_t))(job,D(group,0x10),d.accepted);
    Q(job,0xf8)=d.next;
    /* A committed count must not be replayed as an unassigned group. */
    if(!current_pair(&p,colony,group))return (uint32_t)d.accepted;
    FN(0x91b3f0,int64_t *(*)(B *,int64_t *,B *,int64_t,B *))(job,&bonus,group,d.delta,0);
    bonus=add64(Q(job,0x108),bonus);
    int64_t minimum=sub64(0,Q(job,0xf8));Q(job,0x108)=bonus<minimum?minimum:bonus;
    if(trait_pass_due() && current_pair(&p,colony,group) && P(job,0x18)==def &&
       owner && owner!=P(image,0x3358118) && resolve(0x335a1e8,0x3358118,ownerId,0x20)==owner)
        apply_traits(def,group,owner,cache,d.accepted);
    return (uint32_t)d.accepted;
}

/* Called after the original clear -> assignment -> trait prune sequence.
 * Every assigned trait reaches its target immediately on the common decade day.
 * Monthly adaptation capacity is deliberately not consulted. */
API void commit_assignment(B *matrix){
    FN(0xc47b80,void (*)(B *))(matrix);
    if(!trait_pass_due())return;
    B *w=P(image,0x3359b98);
    if(!w || w[0xa0]!=1 || image[0x339b42b])return;
    B *colonies=P(matrix,8);
    uint32_t nc=D(matrix,0x14);
    if(!colonies||nc>65536)return;
    for(uint32_t n=0;n<nc;n++){
        uint32_t cid=D(colonies,(intptr_t)n*12);
        B *colony=resolve(0x335a388,0x3359b88,cid,0x10);
        if(!colony||colony==P(image,0x3359b88))continue;
        uint32_t *ids=(uint32_t *)P(colony,0x20);
        uint32_t ng=D(colony,0x2c);
        if(!ids||ng>65536)continue;
        for(uint32_t k=0;k<ng;k++){
            B *group=resolve(0x335a1d0,0x3358888,ids[k],0x10);
            if(!group||group==P(image,0x3358888)||D(group,0x1a8)!=D(colony,0x10))continue;
            B *rows=P(group,0x520);unsigned changed=0;
            if(!rows||I(group,0x52c)>65536)continue;
            for(int i=0;i<I(group,0x52c);i++){
                B *row=rows+(intptr_t)i*16;
                if(I(row,8)!=I(row,12)){I(row,8)=I(row,12);changed=1;}
            }
            if(changed){
                FN(0x753e30,void (*)(B *))(group);
                /* Stop only this extra pass. Never replay the original commit. */
                if(P(image,0x3359b98)!=w || w[0xa0]!=1 || image[0x339b42b] ||
                   P(matrix,8)!=colonies || D(matrix,0x14)!=nc ||
                   D(colonies,(intptr_t)n*12)!=cid ||
                   resolve(0x335a388,0x3359b88,cid,0x10)!=colony ||
                   (uint32_t *)P(colony,0x20)!=ids || D(colony,0x2c)!=ng)return;
            }
        }
    }
}
