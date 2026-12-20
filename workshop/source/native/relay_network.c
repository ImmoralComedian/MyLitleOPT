/* One capital-reachability traversal per read-only span of the monthly pass.
   Unknown virtual methods or uncached permissions always use the original. */
#include <stdint.h>
typedef unsigned char B;
#define API __declspec(dllexport)
#define P(p,o) (*(B **)((B *)(p)+(o)))
#define U(p,o) (*(uint32_t *)((B *)(p)+(o)))
#define I(p,o) (*(int32_t *)((B *)(p)+(o)))
#define FN(r,t) ((t)(image+(r)))
enum {LIMIT=4096,THREADS=16,BYPASSES=64,LINKS=4096};
static B *image;
static unsigned (*thread_id)(void);
typedef struct {unsigned owner,depth,ready,n;B *country,*start;B seen[LIMIT];uint32_t ids[LIMIT];B *queue[LIMIT];} Frame;
static Frame frames[THREADS];
int native_entry(void *m,unsigned r,void *v){return 1;}
API unsigned configure(B *base,unsigned (*tid)(void)){
    if(!base||!tid||(image&&image!=base))return 0;image=base;thread_id=tid;return 1;
}
#ifdef MLO_RELAY_FIXTURE
static unsigned metrics[2];
#define TICK(i) (metrics[i]++)
API unsigned fixture_metric(unsigned i){return i<2?metrics[i]:0;}
#else
#define TICK(i) ((void)0)
#endif
static int enabled(void){return (*(uint64_t *)(image+0x3350420)&0x100000ull)!=0;}
static Frame *current(void){
    unsigned id=thread_id();
    for(unsigned k=0;k<THREADS;k++)if(__atomic_load_n(&frames[k].owner,__ATOMIC_ACQUIRE)==id)return &frames[k];
    return 0;
}
static void begin_span(void){
    if(!enabled())return;
    Frame *f=current();
    if(f){f->depth++;f->ready=0;return;}
    unsigned id=thread_id();
    for(unsigned k=0;k<THREADS;k++){
        unsigned empty=0;
        if(__atomic_compare_exchange_n(&frames[k].owner,&empty,id,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED)){
            f=&frames[k];f->depth=1;f->ready=0;f->country=0;f->start=0;return;
        }
    }
}
static void end_span(void){
    Frame *f=current();if(!f)return;f->ready=0;f->country=0;f->start=0;
    if(--f->depth==0)__atomic_store_n(&f->owner,0,__ATOMIC_RELEASE);
}
static void invalidate(void){Frame *f=current();if(f)f->ready=0;}
API B *open_pass(B *planet){B *p=FN(0xdeb860,B *(*)(B *))(planet);begin_span();return p;}
API void close_pass(B *manager){end_span();FN(0xbe4d10,void (*)(B *))(manager);}
API void changed(uint64_t unused,B *system){
    Frame *f=current();if(f){f->ready=0;f->depth++;}
    FN(0xbe4bf0,void (*)(uint64_t,B *))(unused,system);
    if(f){f->depth--;f->ready=0;}
}
static int pure(B *object,unsigned offset){return object&&P(object,offset)&&P(P(object,offset),8)==image+0x1c9600;}
static B *resolve(unsigned db_rva,uint32_t id){
    B *db=P(image,db_rva);unsigned k=id&0xffffff;
    if(!db||k>=U(db,0x20)||!P(db,0x18))return 0;
    B *p=P(P(db,0x18),(uint64_t)k*16+8);
    return p&&U(p,8)==id&&pure(p,0)?p:0;
}
static B *bypass(B *country,uint32_t id){
    B *b=resolve(0x335a228,id);unsigned k=id&0xffffff;
    if(!b||k>=U(country,0x1dc)||!P(country,0x1d0)||I(b,0x4c)<0||I(b,0x4c)>LINKS)return 0;
    if(U(b,0x4c)&&!P(b,0x40))return 0;
    for(unsigned j=1;j<U(b,0x4c);j++)if(U(P(b,0x40),(j-1)*4)>U(P(b,0x40),j*4))return 0;
    return b;
}
static int allowed(B *country,B *b){return P(country,0x1d0)[U(b,8)&0xffffff]!=0;}
static int valid_list(B *s){return I(s,0x67c)>=0&&I(s,0x67c)<=BYPASSES&&(!U(s,0x67c)||P(s,0x670));}
static int contains(B *s,uint32_t id){
    if(!valid_list(s))return 0;
    for(unsigned k=0;k<U(s,0x67c);k++)if(U(P(s,0x670),k*4)==id)return 1;
    return 0;
}
/* A normal hyperlane cannot carry relay connectivity. A forbidden neighbour
   with an allowed relay has order-sensitive native behavior: fall back. */
static int ordinary_safe(B *country,B *s,B *relay,unsigned n){
    int count=I(s,0x65c);if(count<0||count>LINKS||(count&&!P(s,0x650)))return 0;
    for(int j=0;j<count;j++){
        B *to=resolve(0x335a398,U(P(s,0x650),(uint64_t)j*32+8));
        if(!to)return 0;if(to==s)continue;
        unsigned k=U(to,8)&0xffffff;
        if(k>=n||k>=U(country,0x20c)||!P(country,0x200)||!valid_list(to))return 0;
        B flags=P(country,0x200)[k*2];
        if((flags&4)||((flags&1)&&!(flags&16))){
            for(unsigned b=0;b<U(to,0x67c);b++){
                B *v=bypass(country,U(P(to,0x670),b*4));
                if(!v||(P(v,0x50)==relay&&allowed(country,v)))return 0;
            }
        }
    }
    return 1;
}
static int build(Frame *f,B *country,B *start){
    B *world=P(image,0x3359b98),*types=P(image,0x3357890),*db=P(image,0x335a398);
    if(!world||!types||!db)return 0;
    unsigned n=U(db,0x24)+1u,first=U(start,8)&0xffffff;
    if(!n||n>LIMIT||first>=n||!P(types,0x90))return 0;
    B *relay=P(types,0x90);
    for(unsigned i=0;i<n;i++)f->seen[i]=0;
    unsigned head=0,tail=1;f->queue[0]=start;f->seen[first]=1;f->ids[first]=U(start,8);
    while(head<tail){
        B *s=f->queue[head++];
        if(!valid_list(s)||!ordinary_safe(country,s,relay,n))return 0;
        for(unsigned j=0;j<U(s,0x67c);j++){
            B *b=bypass(country,U(P(s,0x670),j*4));if(!b)return 0;
            /* Validate every concatenated candidate even for a non-relay source:
               the native loop resolves those IDs before testing their type. */
            for(unsigned e=0;e<U(b,0x4c);e++){
                B *dest=bypass(country,U(P(b,0x40),e*4));if(!dest)return 0;
                B *to=resolve(0x335a398,U(dest,0x78));if(!to)return 0;
                unsigned k=U(to,8)&0xffffff;
                if(k>=n||!contains(to,U(dest,8)))return 0;
                if(P(b,0x50)!=relay||P(dest,0x50)!=relay||!allowed(country,b)||!allowed(country,dest))continue;
                if(!f->seen[k]){f->seen[k]=1;f->ids[k]=U(to,8);f->queue[tail++]=to;}
            }
        }
    }
    f->n=n;f->country=country;f->start=start;f->ready=1;TICK(0);return 1;
}
static B original(B *country,B *start,B *target){
    invalidate();TICK(1);B value=FN(0xc3f230,B (*)(B *,B *,B *))(country,start,target);
    /* An unsupported graph stays native for the rest of this span. Repeating
       a failed preflight per target would add work to an unchanged network. */
    Frame *f=current();if(f)f->ready=2;return value;
}
API B connected(B *country,B *start,B *target){
    Frame *f=current();
    if(!enabled()||!f||f->depth!=1||f->ready==2||!pure(country,0x18)||!pure(start,0)||!pure(target,0))return original(country,start,target);
    if(start==target)return 1;
    if(resolve(0x335a398,U(start,8))!=start||resolve(0x335a398,U(target,8))!=target)return original(country,start,target);
    if((!f->ready||f->country!=country||f->start!=start)&&!build(f,country,start))return original(country,start,target);
    unsigned k=U(target,8)&0xffffff;
    if(k>=f->n)return original(country,start,target);
    return f->seen[k]&&f->ids[k]==U(target,8);
}
#ifdef MLO_RELAY_FIXTURE
API void fixture_begin(void){begin_span();}
API void fixture_end(void){end_span();}
API void fixture_invalidate(void){invalidate();}
#endif
