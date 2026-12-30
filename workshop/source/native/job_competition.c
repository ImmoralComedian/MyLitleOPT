/* Incremental numeric constraints only. Actual assignment, movement and
 * modifier side effects remain in the original later phases. */
#include <stdint.h>
#include <stddef.h>
#define API __declspec(dllexport)
typedef unsigned char B;
#define PTR(p,o) (*(B **)((B *)(p)+(o)))
#define U32(p,o) (*(uint32_t *)((B *)(p)+(o)))
#define I32(p,o) (*(int32_t *)((B *)(p)+(o)))
#define I64(p,o) (*(int64_t *)((B *)(p)+(o)))
enum {GROUPS=512,JOBS=512,PAIRS=2048};
static B *image;
int native_entry(void *m,unsigned reason,void *reserved){return 1;}
API unsigned configure(B *base){if(!base || (image && image!=base))return 0;image=base;return 1;}
#ifdef MLO_COMPETITION_FIXTURE
static uint32_t metrics[4];
#define HIT(n) (++metrics[n])
API uint32_t fixture_metric(unsigned n){return n<4?metrics[n]:0;}
#else
#define HIT(n) ((void)0)
#endif
typedef struct {int g,j,active,assignedJob,assigned;int64_t free;} Current;
typedef struct {
    int g,j,active,assignedJob,assigned,next,amount;
    int64_t contribution,free,ratio;
} Row;
typedef struct {int used,people,rank;int64_t sum,ratio,basis;int oldPeople;} Group;
typedef struct {
    int prepared,enabled,rank,head,dirty,input,oldInput,result;
    int64_t free,oldFree;uint32_t assigned;
} Job;
typedef struct {
    uint32_t busy;uint64_t identity;int valid,gcount,jcount,rcount;
    Group groups[GROUPS];Job jobs[JOBS];Row rows[PAIRS];Current now[PAIRS];
} Cache;
static Cache caches[32];

static B *resolve(unsigned dbAt,unsigned fallback,uint32_t id){
    B *db=PTR(image,dbAt);uint32_t i=id&0xffffff;
    if(db && i<U32(db,0x20)){
        B *p=PTR(PTR(db,0x18),(uintptr_t)i*16+8);
        if(p && U32(p,0x10)==id)return p;
    }
    return PTR(image,fallback);
}
static int valid_method(B *method){
    if(method==image+0x1c9600)return 1;
    uintptr_t r=(uintptr_t)method-(uintptr_t)image;
    if(r<0x1000 || r>0x23fc2e0-3)return -1;
    if(method[2]==0xc3 && (((method[0]==0x32 || method[0]==0x33)&&method[1]==0xc0) ||
                         (method[0]==0xb0 && method[1]==0)))return 0;
    return -1;
}
static int decode_job(Job *j,B *entry){
    if(j->prepared)return 1;
    B *p=resolve(0x335a238,0x33588b0,U32(entry,0)),*def=PTR(p,0x18);
    int valid=valid_method(PTR(PTR(def,0),8));
    if(valid<0)return 0;
    j->enabled=valid && (U32(def,0x960)&1);j->prepared=1;
    if(j->enabled){
        j->free=(int64_t)((uint64_t)I64(p,0x110)-(uint64_t)I64(p,0xf8));
        j->rank=I32(PTR(def,0xb80),0x9b8);
    }
    return 1;
}
static int overlap(B *a,uintptr_t an,B *b,uintptr_t bn){
    return an && bn && (uintptr_t)a<(uintptr_t)b+bn && (uintptr_t)b<(uintptr_t)a+an;
}
static int shape(B *w){
    int g=I32(w,0x74),j=I32(w,0x8c),r=I32(w,0x5c);
    if(g<0 || g>GROUPS || j<0 || j>JOBS || r<0 || r>PAIRS*2 || (r&1))return 0;
    if(I32(w,0xdc)<0 || I32(w,0xf4)<0 || I32(w,0x10c)<0)return 0;
    if(I32(w,0xd8)<g || I32(w,0xf0)<g || I32(w,0x108)<j)return 0;
    B *p[6]={PTR(w,0x50),PTR(w,0x68),PTR(w,0x80),PTR(w,0xd0),PTR(w,0xe8),PTR(w,0x100)};
    uintptr_t n[6]={(uintptr_t)r*24,(uintptr_t)g*8,(uintptr_t)j*8,(uintptr_t)g*8,(uintptr_t)g*8,(uintptr_t)j*4};
    for(int a=0;a<6;a++){
        if(n[a] && (!p[a] || (uintptr_t)p[a]>UINTPTR_MAX-n[a] || overlap(p[a],n[a],w,0x118)))return 0;
        for(int b=0;b<a;b++)if(overlap(p[a],n[a],p[b],n[b]))return 0;
    }
    return 1;
}
/* Collect only numerical dependencies. Unknown virtual methods are never run
 * here: the original routine receives the completely unchanged workspace. */
static int collect(Cache *c,B *w,uint64_t identity,int *rebuild){
    /* A valid cache retains the last complete numerical frame. Reading
       dependencies is mandatory even on a hit. Scratch changes are discarded
       on every admission failure. A different topology forces a full rebuild. */
    unsigned change=0;
    int g=I32(w,0x74),j=I32(w,0x8c),n=I32(w,0x5c)/2;
    *rebuild=!c->valid || c->identity!=identity || c->gcount!=g || c->jcount!=j || c->rcount!=n;
    for(int k=0;k<g;k++)c->groups[k].used=0;
    for(int k=0;k<j;k++){
        Job *job=&c->jobs[k];job->prepared=0;job->enabled=0;job->free=0;
        job->input=I32(PTR(w,0x80),(intptr_t)k*8+4);job->dirty=*rebuild;
    }
    for(int k=0;k<n;k++){
        B *row=PTR(w,0x50)+(intptr_t)k*48;Current *a=&c->now[k];
        int gi=I32(row,12),ji=I32(row,16),assigned=I32(row,32);
        if(assigned<1)assigned=0;
        int target=assigned?I32(row,40):0;
        if(gi<0 || gi>=g || ji<0 || ji>=j || target<0 || target>=j)return 0;
        int active=I64(row,0)>=0 && !(row[22]&3);
        Job *job=&c->jobs[ji];
        if(active&&!job->prepared){
            int prior=job->rank;
            if(!decode_job(job,PTR(w,0x80)+(intptr_t)ji*8))return 0;
            change|=(unsigned)(prior!=job->rank);
        }
        active=active && job->enabled;
        if(active)c->groups[gi].used=1;
        int64_t free=active?job->free:0;
        *rebuild|=(gi!=a->g)|(ji!=a->j)|(target!=a->assignedJob);
        change|=(unsigned)((assigned!=a->assigned)|(active!=a->active)|(free!=a->free));
        *a=(Current){gi,ji,active,target,assigned,free};
    }
    for(int k=0;k<g;k++){
        Group *a=&c->groups[k];
        int people=0,rank=0;
        if(a->used){
            B *p=resolve(0x335a1d0,0x3358888,U32(PTR(w,0x68),(intptr_t)k*8));
            people=I32(p,0x3d0);rank=I32(PTR(p,0x1a0),0x9b8);
        }
        change|=(unsigned)((a->people!=people)|(a->rank!=rank));
        a->people=people;a->rank=rank;
    }
    c->gcount=g;c->jcount=j;c->rcount=n;c->identity=identity;
    return (*rebuild||change)?1:2;
}
static void rebuild_links(Cache *c){
    for(int g=0;g<c->gcount;g++)c->groups[g].sum=0;
    for(int j=0;j<c->jcount;j++){c->jobs[j].head=-1;c->jobs[j].assigned=0;c->jobs[j].dirty=1;}
    for(int k=c->rcount-1;k>=0;k--){
        Current *a=&c->now[k];Row *r=&c->rows[k];
        r->contribution=0;r->assigned=0;r->g=a->g;r->j=a->j;r->assignedJob=a->assignedJob;
        r->next=c->jobs[a->j].head;c->jobs[a->j].head=k;
    }
}
static void update_sums(Cache *c){
    for(int k=0;k<c->rcount;k++){
        Current *a=&c->now[k];Row *r=&c->rows[k];Group *g=&c->groups[a->g];
        int64_t v=a->active && c->jobs[a->j].rank==g->rank?a->free:0;
        /* Most changing frames affect a few pairs. Preserve arithmetic
           order while avoiding writes to unaffected jobs and groups. */
        if(v!=r->contribution){
            g->sum=(int64_t)((uint64_t)g->sum+(uint64_t)v-(uint64_t)r->contribution);r->contribution=v;
        }
        if(a->assigned!=r->assigned){
            c->jobs[a->assignedJob].assigned+=(uint32_t)a->assigned-(uint32_t)r->assigned;
            r->assigned=a->assigned;
        }
    }
}
static int64_t ratio(int people,int64_t sum){
    if(sum<=0)return 100000;
    int64_t v=(int64_t)people*100000,result;
    if((uint64_t)v+0x53e2d6238da3<0xa7c5ac471b47)
        result=(int64_t)((uint64_t)(int64_t)people*10000000000ULL)/sum;
    else if(sum<10000000000LL){
        int64_t t=(v/100000)*100000;
        result=(int64_t)((uint64_t)(((v%100000)*100000)/sum)+
                        (uint64_t)(((t%sum)*100000)/sum)+(uint64_t)(t/sum)*100000);
    }else result=v/(sum/100000);
    return result>100000?100000:result;
}
static void update_ratios(Cache *c,int rebuild){
    for(int i=0;i<c->gcount;i++){
        Group *g=&c->groups[i];
        if(rebuild || g->basis!=g->sum || g->oldPeople!=g->people){
            HIT(0);g->ratio=ratio(g->people,g->sum);g->basis=g->sum;g->oldPeople=g->people;
        }
    }
}
static int64_t fixed(int64_t a,int64_t b){
    if((uint64_t)a+0xb504f333<0x16a09e667 && (uint64_t)b+0xb504f333<0x16a09e667)
        return (int64_t)((uint64_t)a*(uint64_t)b)/100000;
    int64_t hi=a>b?a:b,lo=a>b?b:a;
    int64_t rem=(int64_t)((uint64_t)(hi%100000)*(uint64_t)lo);
    return (int64_t)((uint64_t)(rem/100000)+(uint64_t)(hi/100000)*(uint64_t)lo);
}
static int ceiling(int64_t v){
    int64_t q=v/100000;
    if(v%100000 && v>0)q++;
    return (int32_t)((int64_t)((uint64_t)q*100000)/100000);
}
static void update_rows(Cache *c,int rebuild){
    for(int k=0;k<c->rcount;k++){
        Current *a=&c->now[k];Row *r=&c->rows[k];Job *j=&c->jobs[a->j];
        int64_t fraction=c->groups[a->g].ratio;
        if(rebuild || a->active!=r->active || (a->active && (a->free!=r->free || fraction!=r->ratio))){
            int amount=0;
            if(a->active){HIT(1);amount=ceiling(fixed(a->free,fraction));}
            if(rebuild || a->active!=r->active || amount!=r->amount)j->dirty=1;
            r->amount=amount;r->active=a->active;r->free=a->free;r->ratio=fraction;
        }
    }
}
static void update_jobs(Cache *c){
    for(int k=0;k<c->jcount;k++){
        Job *j=&c->jobs[k];
        if(j->dirty || j->input!=j->oldInput || j->free!=j->oldFree){
            HIT(2);int value=j->input,maximum=ceiling(j->free);
            for(int n=j->head;n>=0;n=c->rows[n].next){
                Row *r=&c->rows[n];if(!r->active)continue;
                if(value==INT32_MAX)value=r->amount;
                else{value=(int32_t)((uint32_t)value+(uint32_t)r->amount);if(maximum<value)value=maximum;}
            }
            j->result=value;j->oldInput=j->input;j->oldFree=j->free;
        }
    }
}
static void commit(Cache *c,B *w){
    for(int i=0;i<c->gcount;i++){
        I64(PTR(w,0xd0),(intptr_t)i*8)=c->groups[i].sum;
        I64(PTR(w,0xe8),(intptr_t)i*8)=c->groups[i].ratio;
    }
    for(int i=0;i<c->jcount;i++){
        Job *j=&c->jobs[i];int value=j->result,assigned=(int32_t)j->assigned;
        if(value!=INT32_MAX && value<assigned)value=assigned;
        I32(PTR(w,0x100),(intptr_t)i*4)=assigned;I32(PTR(w,0x80),(intptr_t)i*8+4)=value;
    }
    I32(w,0xdc)=c->gcount;I32(w,0xf4)=c->gcount;I32(w,0x10c)=c->jcount;
}
API void competition(B *workspace){
#ifdef MLO_COMPETITION_FIXTURE
    for(int i=0;i<4;i++)metrics[i]=0;
#endif
    /* Empty or single-pair work is cheaper in the native routine. Invalid
     * negative/odd lengths already delegate there through shape(). */
    if(I32(workspace,0x5c)<=2){
        ((void (*)(B *))(image+0xc46e40))(workspace);return;
    }
    if(!shape(workspace)){
        HIT(3);((void (*)(B *))(image+0xc46e40))(workspace);return;
    }
    uint32_t group=I32(workspace,0x74)?U32(PTR(workspace,0x68),0):0;
    uint32_t job=I32(workspace,0x8c)?U32(PTR(workspace,0x80),0):0;
    uint64_t identity=((uint64_t)group<<32)|job;
    uint32_t slot=group*2654435761u^job*2246822519u;
    slot=(slot^(slot>>16))*0x7feb352du;
    Cache *c=&caches[(slot^(slot>>15))&31];unsigned expected=0;
    if(!__atomic_compare_exchange_n(&c->busy,&expected,1,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED)){
        HIT(3);((void (*)(B *))(image+0xc46e40))(workspace);return;
    }
    int rebuild=0;
    int work=collect(c,workspace,identity,&rebuild);
    if(!work){
        c->valid=0;__atomic_store_n(&c->busy,0,__ATOMIC_RELEASE);
        HIT(3);((void (*)(B *))(image+0xc46e40))(workspace);return;
    }
    if(rebuild)rebuild_links(c);
    if(work!=2){
        update_sums(c);update_ratios(c,rebuild);update_rows(c,rebuild);
    }
    /* Always handle changed job inputs and publish to the current workspace. */
    update_jobs(c);commit(c,workspace);c->valid=1;
    __atomic_store_n(&c->busy,0,__ATOMIC_RELEASE);
}
