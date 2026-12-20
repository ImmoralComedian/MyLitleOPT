/* Exact-build, read-only relay budget query. The memo exists on this call's
   stack only. Unknown script shapes and scopes execute the original entry. */
#include <stdint.h>
typedef unsigned char B;
#define API __declspec(dllexport)
#define P(p,o) (*(B **)((B *)(p)+(o)))
#define U(p,o) (*(uint32_t *)((B *)(p)+(o)))
#define Q(p,o) (*(uint64_t *)((B *)(p)+(o)))
#define FN(r,t) ((t)(image+(r)))
enum {LIMIT=4096,MEMO=128};
static B *image;
int native_entry(void *m,unsigned r,void *v){return 1;}
API unsigned configure(B *base){if(!base||(image&&image!=base))return 0;image=base;return 1;}
#ifdef MLO_BUDGET_FIXTURE
static unsigned metrics[4];
#define TICK(i) (metrics[i]++)
API unsigned fixture_metric(unsigned i){return i<4?metrics[i]:0;}
#else
#define TICK(i) ((void)0)
#endif
typedef struct {B *normal,*restored,*capital;} Shape;
typedef struct {B *system;int present;} Cell;
static int clean(B *p){return p&&P(p,0)&&!p[8]&&!P(p,0x30);}
static int typed(B *p,unsigned vt){return clean(p)&&P(p,0)==image+vt;}
static int group(B *p,unsigned body,unsigned count){
    if(!clean(p)||U(p,0x8c)!=count||(count&&!P(p,0x80)))return 0;
    B *vt=P(p,0);
    return P(vt,8)==image+0x1d9240&&P(vt,16)==image+0x3dc8a0&&P(vt,24)==image+body
        &&P(vt,0x70)==image+0x16e390&&P(vt,0x98)==image+0x16e4b0&&P(vt,0xb8)==image+0x3dcfe0;
}
static B *child(B *p,unsigned n){return P(P(p,0x80),n*8);}
static int children(B *p,unsigned vt,unsigned n){return typed(p,vt)&&U(p,0x8c)==n&&P(p,0x80);}
static int types(B *p,B **a,B **b){
    /* Scripted definitions can wrap their single OR in ordinary AND nodes. */
    for(unsigned k=0;k<3&&group(p,0x3de720,1);k++)p=child(p,0);
    if(!group(p,0x1afbe50,2))return 0;
    B *x=child(p,0),*y=child(p,1);
    if(!typed(x,0x2759380)||!typed(y,0x2759380))return 0;
    *a=P(x,0x78);*b=P(y,0x78);return *a&&*b;
}
static int scripted(B *p,unsigned value,B **a,B **b){
    return typed(p,0x2767ae8)&&p[0xe8]==1&&p[0xe0]==value&&types(P(p,0xd0),a,b);
}
static int shape(B *root,Shape *s){
    if(!group(root,0x3de720,2)||!typed(child(root,0),0x2750d10))return 0;
    B *branch=child(root,1),*limit=branch?branch+0xc0:0;
    if(!children(branch,0x2765190,1)||!group(limit,0x3de720,1))return 0;
    B *nomad=child(limit,0),*owned=child(branch,0);
    if(!typed(nomad,0x273d6e8)||nomad[0x220]!=0||!children(owned,0x26db7d8,2))return 0;
    B *options=child(owned,1),*a,*b;
    if(!scripted(child(owned,0),0,&s->normal,&s->restored)||!group(options,0x1afbe50,2))return 0;
    s->capital=child(options,0);B *near=child(options,1);
    if(!typed(s->capital,0x275e660)||s->capital[0x220]!=1||!children(near,0x26db6d8,1))return 0;
    return scripted(child(near,0),1,&a,&b)&&((a==s->normal&&b==s->restored)||(a==s->restored&&b==s->normal));
}
static int named(B *entry){
    static const char name[]="rare_crystals_expenditure_hyper_relays";
    if(Q(entry,0x30)!=sizeof(name)-1||Q(entry,0x38)<=15)return 0;
    B *p=P(entry,0x20);if(!p)return 0;
    for(unsigned i=0;i<sizeof(name)-1;i++)if(p[i]!=(B)name[i])return 0;
    return 1;
}
static B original(B *entry,B *ctx){TICK(2);return FN(0xc4c230,B (*)(B *,B *))(entry,ctx);}
static int pure(B *p,unsigned at){return p&&P(p,at)&&P(P(p,at),8)==image+0x1c9600;}
static B *resolve(unsigned at,unsigned id,unsigned offset){
    B *db=P(image,at);unsigned index=id&0xffffff;
    if(!db||index>=U(db,0x20)||!P(db,0x18))return 0;
    B *p=P(P(db,0x18),(uint64_t)index*16+8);return p&&U(p,offset)==id?p:0;
}
static B *system(unsigned id){B *s=resolve(0x335a398,id,8);return pure(s,0)?s:0;}
static int list(B *p,unsigned data,unsigned size){return U(p,size)<=LIMIT&&(!U(p,size)||P(p,data));}
static int present(B *s,Shape *shape,Cell *memo){
    Cell *cell=&memo[U(s,8)&(MEMO-1)];
    if(cell->system==s){TICK(1);return cell->present;}
    if(!list(s,0x5d0,0x5dc))return -1;
    int found=0;TICK(0);
    for(unsigned j=0;j<U(s,0x5dc);j++){
        B *m=resolve(0x335a1f0,U(P(s,0x5d0),j*4),8);if(!m)return -1;
        B *type=P(m,0x178);
        if(type==shape->normal||type==shape->restored){found=1;break;}
    }
    cell->system=s;cell->present=found;return found;
}
static int query(B *country,Shape *shape){
    Cell memo[MEMO];for(unsigned i=0;i<MEMO;i++)memo[i].system=0;
    B ctx[0x30];for(unsigned i=0;i<sizeof(ctx);i++)ctx[i]=0;Q(ctx,8)=0x80;
    for(unsigned i=0;i<U(country,0x337c);i++){
        B *s=system(U(P(country,0x3370),i*4));if(!s)return -1;
        int value=present(s,shape,memo);if(value<0)return -1;if(value)continue;
        P(ctx,0x1c)=s;U(ctx,0x10)=U(s,8);
        if(FN(0x1b116e0,B (*)(B *,B *))(shape->capital,ctx))return 1;
        if(!list(s,0x650,0x65c))return -1;
        for(unsigned j=0;j<U(s,0x65c);j++){
            B *to=system(U(P(s,0x650),(uint64_t)j*32+8));if(!to)return -1;
            value=present(to,shape,memo);if(value<0)return -1;if(value)return 1;
        }
    }
    return 0;
}
API B potential(B *entry,B *ctx){
    if(entry[0x71])return original(entry,ctx);
    if(!(Q(image,0x3350420)&0x100000ull)||image[0x339b42b]||!named(entry)||Q(ctx,8)!=4)return original(entry,ctx);
    B *root=entry+0x88;
    if(!group(root,0x3de720,2)||!typed(child(root,0),0x2750d10))return original(entry,ctx);
    B *country=FN(0x4275b0,B *(*)(B *))(ctx);
    if(!pure(country,0x18))return original(entry,ctx);
    /* Preserve the cheap technology rejection before inspecting the full tree. */
    if(!FN(0x1b0e8f0,B (*)(B *,B *))(child(root,0),ctx))return 0;
    Shape s;
    if((U(country,0x2f30)&0x800)||!shape(root,&s)||!list(country,0x3370,0x337c))return original(entry,ctx);
    int value=query(country,&s);if(value<0)return original(entry,ctx);TICK(3);return (B)value;
}
#ifdef MLO_BUDGET_FIXTURE
API unsigned fixture_contract(B *entry){Shape s;return named(entry)&&shape(entry+0x88,&s);}
#endif
