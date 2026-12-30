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

/* Restricted scalar projection, no global state or pointers stored between calls.
   Modifiers are arrays of 16-byte entries; the source's independent key
   vector is NOT what the copy constructor walks. */
#ifndef PROJECTION156_H
#define PROJECTION156_H
#include <stdint.h>
#include <emmintrin.h>
typedef struct {int64_t amount; int32_t key; uint32_t extra;} ModRow156;
typedef struct {const ModRow156 *row; uint32_t count;} Span156;
typedef struct {uint32_t x[4],n;} Query156;
typedef struct {const unsigned char *defs; const void *plain,*vector,*mod;} Rules156;
typedef struct {int64_t add,percent;} Terms156;
_Static_assert(sizeof(ModRow156)==16,"unexpected row stride");
#define READ156(t,b,p) (*(const t *)((const unsigned char *)(b)+(p)))
#define REF156(b,p) (*(const unsigned char *const *)((const unsigned char *)(b)+(p)))
static inline int64_t plus156(int64_t a,int64_t b){return (int64_t)((uint64_t)a+(uint64_t)b);}
static inline int64_t product156(int64_t a,int64_t b){
    if((uint64_t)a+0xb504f333u<=UINT64_C(0x16a09e666)&&
       (uint64_t)b+0xb504f333u<=UINT64_C(0x16a09e666))
        return (int64_t)((uint64_t)a*(uint64_t)b)/100000;
    int64_t high=a>b?a:b,low=a>b?b:a;
    int64_t rem=(int64_t)((uint64_t)(high%100000)*(uint64_t)low);
    return plus156((int64_t)((uint64_t)(high/100000)*(uint64_t)low),rem/100000);
}
static inline int64_t combine156(Terms156 job,Terms156 local,int64_t scale){
    int64_t direct=product156(job.add,scale);
    int64_t cross=product156(local.add,job.percent);
    int64_t local_part=product156(direct,plus156(local.percent,100000));
    int64_t self=product156(direct,job.percent);
    return plus156(plus156(cross,local_part),self);
}
static inline int span156(const Rules156 *r,const unsigned char *src,Span156 *s){
    if(!src||REF156(src,0)!=r->mod||REF156(src,0xa0)!=r->plain||
       READ156(uint32_t,src,0x9c)!=0)return 0;
    uint32_t n=READ156(uint32_t,src,0x44);
    if(n>4096||n!=READ156(uint32_t,src,0x1c)||n>READ156(uint32_t,src,0x18)||
       n>READ156(uint32_t,src,0x40))return 0;
    const unsigned char *v=REF156(src,0x38);
    if(n&&(!v||((uintptr_t)v&7)||!REF156(src,0x10)))return 0;
    s->row=(const ModRow156 *)v;s->count=n;return 1;
}
static inline int keys156(const Rules156 *r,const unsigned char *a,const unsigned char *b,Query156 *q){
    if(!a||!b||REF156(a,0)!=r->vector||REF156(b,0)!=r->vector)return 0;
    uint32_t n=READ156(uint32_t,a,0x14);
    if((n!=1&&n!=2)||n!=READ156(uint32_t,b,0x14)||n>READ156(uint32_t,a,0x10)||
       n>READ156(uint32_t,b,0x10)||!REF156(a,8)||!REF156(b,8))return 0;
    uint32_t u=READ156(uint32_t,REF156(a,8),0),v=READ156(uint32_t,REF156(b,8),0);
    if(v!=u+1u)return 0;
    q->x[0]=u;q->x[1]=v;q->n=n*2;
    if(n==1){q->x[2]=q->x[3]=0;return u==0x9b||u==0x8c||u==0xfc;}
    q->x[2]=READ156(uint32_t,REF156(a,8),4);q->x[3]=READ156(uint32_t,REF156(b,8),4);
    return (u==0x8f&&q->x[2]==0x91&&q->x[3]==0x92)||
           (u==0x96&&q->x[2]==0x99&&q->x[3]==0x9a);
}
/* Source rows are copied in order. A type rejected by the catalog is
   absent in both the first and the second copy. Duplicate keys therefore
   retain the earliest matching row or never match at all. */
static inline int64_t read156(const Rules156 *r,uint32_t k,int64_t x){
    const unsigned char *entry=r->defs+(uintptr_t)k*0xb0u;
    if(!READ156(uint32_t,entry,0x9c))return 0;
    if(READ156(uint32_t,entry,0xa8)&32u)return x<0?0:(x>100000?100000:x);
    return x;
}
static inline Terms156 direct156(const Rules156 *r,Span156 s,const Query156 *q){
    int64_t part[2]={0};
    for(uint32_t j=0;j<q->n;j++)for(uint32_t i=0;i<s.count;i++){
        if((uint32_t)s.row[i].key==q->x[j]){
            part[j&1]=plus156(part[j&1],read156(r,q->x[j],s.row[i].amount));
            break;
        }
    }
    return (Terms156){part[0],part[1]};
}
/* Four comparisons per entry; lanes represent different requested keys.
   No access to unselected catalog rows, even for an unrecognized source ID. */
static inline Terms156 fused156(const Rules156 *r,Span156 s,const Query156 *q){
    uint32_t needed=(1u<<q->n)-1;
    int64_t part[2]={0};
    __m128i seek=_mm_loadu_si128((const __m128i *)(const void *)q->x);
    for(uint32_t i=0;i<s.count;i++){
        __m128i here=_mm_set1_epi32(s.row[i].key);
        uint32_t hit=(uint32_t)_mm_movemask_ps(_mm_castsi128_ps(_mm_cmpeq_epi32(seek,here)))&needed;
        if(!hit)continue;
        unsigned lane=(unsigned)__builtin_ctz(hit);
        part[lane&1]=plus156(part[lane&1],read156(r,q->x[lane],s.row[i].amount));
        needed^=hit;
        if(!needed)break;
    }
    return (Terms156){part[0],part[1]};
}
static inline int try156(const Rules156 *r,int64_t *dst,const unsigned char *job,
                  const unsigned char *colony,const unsigned char *a,const unsigned char *b,int64_t scale,int fused){
    Span156 j,c;Query156 q;
    if(!r||!r->defs||!r->plain||!r->vector||!r->mod||!dst||!colony||
       !keys156(r,a,b,&q)||!span156(r,job,&j)||!span156(r,colony+0x170,&c))return 0;
    Terms156 one=fused?fused156(r,j,&q):direct156(r,j,&q);
    Terms156 two=fused?fused156(r,c,&q):direct156(r,c,&q);
    *dst=combine156(one,two,scale);
    return 1;
}
#endif

/* Exact-build, per-call evaluation. No shared writable data after configure.
   Only read the application's current values. Retain the original path for
   nested modifiers, active observers, loads and unfamiliar layouts. */
#define EXPORT __declspec(dllexport)
typedef unsigned char Byte;
typedef int64_t *(*Original156)(int64_t *,const Byte *,const Byte *,const Byte *,const Byte *,int64_t);
static Byte *image156;
static Original156 normal156;
int native_entry(void *module,unsigned reason,void *reserved){return 1;}
EXPORT unsigned configure(Byte *base){
    if(!base)return 0;
    if(image156)return base==image156;
    if(REF156(base,0x24e8370)!=base+0x1643a0||
       REF156(base,0x2534200)!=base+0x2a08b0||
       REF156(base,0x2a357b0)!=base+0x2534430||
       REF156(base,0x2534430)!=base+0x1726a0)return 0;
    normal156=(Original156)(base+0xc5fe30);
    image156=base;
    return 1;
}
static inline int layout156(const Byte *base,const Byte *p){
    return REF156(p,8)==base+0x25343c8&&REF156(p,0x30)==base+0x25343e8&&
           REF156(p,0x88)==base+0x2534408&&READ156(Byte,p,0xb0)==1;
}
static inline int project_plain156(const Byte *base,int64_t *out,const Byte *j,const Byte *col,
                                 const Byte *a,const Byte *b,int64_t scale){
    if(!out||!j||!col||!a||!b||
       (((uintptr_t)out|(uintptr_t)j|(uintptr_t)col|(uintptr_t)a|(uintptr_t)b)&7))return 0;
    const Byte *m=col+0x170;
    if(READ156(uint32_t,m,0x9c)||READ156(uint32_t,j,0x9c))return 0;
    const Byte *app=REF156(base,0x335a3d8),*world=REF156(base,0x3359b98);
    const Byte *manager=REF156(base,0x335a428);
    if(!app||app[0x180]||!world||world[0xa0]!=1||READ156(uint32_t,world,8)>=10||
       base[0x339b42b]||base[0x33502e0]||base[0x2a431f3]||base[0x2a43205]||!base[0x2a431f2]||
       (manager&&READ156(uint32_t,manager,0x14)))return 0;
    const Byte *catalog=REF156(base,0x2a42d50);
    uint32_t cap=READ156(uint32_t,base,0x2a42d58),n=READ156(uint32_t,base,0x2a42d5c);
    if(!catalog||((uintptr_t)catalog&7)||n<=0xfd||n>cap||cap>1048576||
       !layout156(base,j)||!layout156(base,m)||
       (((uintptr_t)REF156(a,8)|(uintptr_t)REF156(b,8))&3))return 0;
    Rules156 r={catalog,base+0x2a357b0,base+0x24e8370,base+0x2534200};
    Query156 q;Span156 sj,sc;
    if(!keys156(&r,a,b,&q)||!span156(&r,j,&sj)||!span156(&r,m,&sc))return 0;
    Terms156 one=sj.count<12?direct156(&r,sj,&q):fused156(&r,sj,&q);
    Terms156 two=sc.count<12?direct156(&r,sc,&q):fused156(&r,sc,&q);
    *out=combine156(one,two,scale);
    return 1;
}
EXPORT int64_t *project156(int64_t *out,const Byte *j,const Byte *col,
                            const Byte *a,const Byte *b,int64_t scale){
    if(on168(4)&&project_plain156(image156,out,j,col,a,b,scale))return out;
    return normal156(out,j,col,a,b,scale);
}
