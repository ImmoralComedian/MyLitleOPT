/* Exact 4.6.0 map work. All reuse ends within one native update. */
#include <stdint.h>
typedef unsigned char B;
typedef B (*Availability)(void *,uint32_t);
typedef int (*Classify)(void *,void *);
typedef struct {uint32_t version,size;B *base;} Bindings;
static B *base;
static void *ptr(const void *p,unsigned o){return *(void *const *)((const B *)p+o);}
static int32_t i32(const void *p,unsigned o){return *(const int32_t *)((const B *)p+o);}
static uint32_t u32(const void *p,unsigned o){return *(const uint32_t *)((const B *)p+o);}
static void *method(const void *p,unsigned o){return ptr(ptr(p,0),o);}
static void *global(unsigned rva){return ptr(base,rva);}
__declspec(dllexport) unsigned configure(const Bindings *b){
    if(base||!b||b->version!=1||b->size!=sizeof(*b)||!b->base)return 0;
    base=b->base;return 1;
}
int native_entry(void *m,unsigned r,void *v){(void)m;(void)r;(void)v;return 1;}
static int constant(void *object,unsigned slot){
    void *fn=method(object,slot);
    if(fn==base+0x1c9600)return 1;
    if(fn==base+0x16e4b0||fn==base+0x16e390)return 0;
    return -1;
}
static B *resolve(unsigned registry,unsigned fallback,uint32_t id,unsigned id_offset){
    B *r=global(registry);uint32_t index=id&0xffffff;
    if(r&&index<u32(r,0x20)){
        B *object=ptr(ptr(r,0x18),8+(uint64_t)index*16);
        if(object&&u32(object,id_offset)==id)return object;
    }
    return global(fallback);
}
static B *country(uint32_t id){return resolve(0x335a1e8,0x3358118,id,0x20);}
static int simple_availability(void *resource,uint32_t id){
    B *c=country(id);int valid=constant(c+0x18,8);
    if(valid<=0)return valid==0?1:-1;
    B *manager=ptr(c,0x2f40);valid=constant(manager,0x88);
    if(valid<0)return -1;
    if(!valid)manager=global(0x3358d38);
    valid=constant(manager,0x88);
    if(valid<=0)return valid==0?1:-1;
    B *child=ptr(manager,0x20);valid=constant(child,8);
    if(valid<=0)return valid==0?1:-1;
    int index=i32(resource,0x8);
    if(index<i32(child,0x94)){
        B *entry=(B *)ptr(child,0x88)+(int64_t)index*0x38;
        if(entry&&(entry[0x30]&3)==1)return 0;
    }
    return 1;
}
static int empty_rule(void *resource){
    B *rule=(B *)resource+0x1a8;
    /* Immutable native vtable slots are validated once by the loader. A
       derived/custom vtable takes the native path before reading its layout. */
    return ptr(rule,0)==base+0x2534830&&i32(rule,0x8c)<=0;
}
__attribute__((noinline)) static B empty_availability(void *resource,uint32_t id){
    int result=simple_availability(resource,id);
    if(result>=0)return (B)result;
    return ((Availability)(base+0x9b8190))(resource,id);
}
__declspec(dllexport) B resource_available(void *resource,uint32_t id){
    if(empty_rule(resource)&&!base[0x339b42b])return empty_availability(resource,id);
    return ((Availability)(base+0x9b8190))(resource,id);
}
static int federation_pure(B *c){
    B *parent=country(u32(c,0x2af0));int valid=constant(parent+0x18,8);
    if(valid<0)return 0;
    if(valid)c=parent;
    B *f=resolve(0x335a218,0x3358ac0,u32(c,0x20b8),8);
    return constant(f,8)>=0;
}
static int relationship_pure(B *owner,B *viewer){
    if(u32(owner,0x20)==u32(viewer,0x20))return 1;
    int v=constant(viewer+0x18,8),o=constant(owner+0x18,8);
    if(v<0||o<0)return 0;
    if(v){
        uint32_t index=u32(viewer,0x20)&0xffffff;
        if(index>=u32(owner,0x224))return 0;
        if(((B *)ptr(owner,0x218))[index]&2)return 1;
    }
    if(!v||!o)return 1;
    uint32_t index=u32(viewer,0x20)&0xffffff;
    if((int32_t)index>=i32(owner,0x2cac))return 0;
    if(((uint32_t *)ptr(owner,0x2ca0))[index]&(1u<<17))return 1;
    uint32_t op=u32(owner,0x2af0),vp=u32(viewer,0x2af0);
    if(op==u32(viewer,0x20)||vp==u32(owner,0x20))return 1;
    B *a=country(op),*b=country(vp);
    int av=constant(a+0x18,8),bv=constant(b+0x18,8);
    if(av<0||bv<0)return 0;
    if(av&&op==vp)return 1;
    return federation_pure(owner)&&federation_pure(viewer)&&
        (!av||federation_pure(a))&&(!bv||federation_pure(b));
}
static int classifications_pure(B *fleet,B *viewer){
    B *owner=country(u32(fleet,0x448));
    /* Kind10 can call arbitrary ship-class virtual methods. */
    if(fleet[0x1280]==10)return 0;
    if(viewer!=owner&&(int32_t)(u32(owner,0x20)&0xffffff)>=i32(viewer,0x2cac))return 0;
    return relationship_pure(owner,viewer);
}
__declspec(dllexport) B *update_group(B *fleet,B *viewer){
    int reuse=classifications_pure(fleet,viewer);
    Classify relation=(Classify)(base+0xda3e10),category=(Classify)(base+0xda3ed0);
    int rel=relation(fleet,viewer),cat=category(fleet,viewer);
    *(int32_t *)(base+0x339ab8c)=rel;
    int32_t index=(int32_t)((uint32_t)cat+(uint32_t)rel*u32(base,0x339ab88));
    B *group=(B *)ptr(global(0x339ab80),8)+(int64_t)index*0x120;
    B mixed=(B)(((u32(fleet,0x1268)>>13)&1)*2);
    if(group[0x11]!=3&&mixed!=group[0x11])mixed=1;
    int style=reuse?rel:relation(fleet,viewer);
    if(i32(fleet,0x690)==4)style+=4;
    if(fleet[0x20])style+=8;
    *(int32_t *)group=style+1;
    if(fleet[0x1280]==12){
        style=reuse?rel:relation(fleet,viewer);
        if(fleet[0x20])style+=4;
    }else{
        int kind=reuse?cat:category(fleet,viewer);
        style=(reuse?rel:relation(fleet,viewer))+kind*4;
        if(fleet[0x20])style+=0x44;
    }
    *(int32_t *)(group+4)=style+1;
    group[0x10]=fleet[0x1280];
    *(int32_t *)(group+0xc)=reuse?rel:relation(fleet,viewer);
    group[0x11]=mixed;
    return group;
}

/* Stellaris 4.6.0. Hints contain row numbers, never objects, owners or answers.
   Multiple workers may evict the same slot. Every answer is proved against
   the caller's current table while the engine owns its normal read phase. */
#include <stdint.h>
#include <emmintrin.h>

typedef struct {
    uint64_t payload;
    int32_t kind;
    uint32_t id;
} SurveyRow;
_Static_assert(sizeof(SurveyRow) == 16, "Survey record stride");

enum { SURVEY_BUCKETS = 64, SURVEY_SLOTS = 16384, SYSTEM_SLOTS = 1024 };
static uint16_t survey_positions[SURVEY_BUCKETS][SURVEY_SLOTS];
static uint16_t system_positions[SURVEY_BUCKETS][SYSTEM_SLOTS];

static inline unsigned survey_bucket(const void *rows) {
    uintptr_t x = (uintptr_t)rows;
    return ((x >> 5) ^ (x >> 12) ^ (x >> 20)) & (SURVEY_BUCKETS-1);
}

static inline int survey_order(const SurveyRow *row, int32_t kind, uint32_t id) {
    if (row->kind != kind) return row->kind < kind ? -1 : 1;
    return (row->id > id) - (row->id < id);
}

/* The continuation for an empty or negative engine count stays in Stellaris. */
__declspec(dllexport) unsigned survey_lookup(const SurveyRow *rows, uint32_t count,
                                            int32_t kind, uint32_t id) {
    if (!count) return 0;
    uint32_t lo=0, hi=count;
    uint16_t *slot=0;
    uint32_t guess=0;
    if (count >= 16 && count < UINT16_MAX) {
        uint32_t hash = id ^ (id >> 19) ^ ((uint32_t)kind * 40503u);
        slot = &survey_positions[survey_bucket(rows)][hash & (SURVEY_SLOTS-1)];
        guess = __atomic_load_n(slot, __ATOMIC_RELAXED);
        if (guess <= count) {
            if (guess == count) {
                if (survey_order(rows+count-1,kind,id) < 0) return 0;
            } else {
                int cmp = survey_order(rows+guess,kind,id);
                if (!cmp) return 1;
                if (cmp > 0) {
                    if (!guess || survey_order(rows+guess-1,kind,id) < 0) return 0;
                    hi=guess;
                } else {
                    lo=guess+1;
                }
            }
        }
    }
    while (lo < hi) {
        uint32_t mid=lo+(hi-lo)/2;
        int cmp=survey_order(rows+mid,kind,id);
        if (!cmp) {
            if (slot && mid != guess) __atomic_store_n(slot,(uint16_t)mid,__ATOMIC_RELAXED);
            return 1;
        }
        if (cmp < 0) lo=mid+1;
        else hi=mid;
    }
    if (slot && lo != guess) __atomic_store_n(slot,(uint16_t)lo,__ATOMIC_RELAXED);
    return 0;
}

/* The system vector need not be sorted. Only a current exact positive hit
   can avoid scanning. Both loops terminate before the end of the vector. */
__declspec(dllexport) unsigned survey_system(const uint32_t *ids, int32_t count, uint32_t id) {
    if (count<=0) return 0;
    uint32_t n=(uint32_t)count, i=0;
    uint16_t *slot=0;
    if (n>=16 && n<UINT16_MAX) {
        slot=&system_positions[survey_bucket(ids)][(id ^ (id>>20)) & (SYSTEM_SLOTS-1)];
        uint32_t hint=__atomic_load_n(slot,__ATOMIC_RELAXED);
        if (hint<n && ids[hint]==id) return 1;
    }
    __m128i key=_mm_set1_epi32((int32_t)id);
    for (; i+16<=n; i+=16) {
        __m128i a=_mm_cmpeq_epi32(_mm_loadu_si128((const __m128i *)(ids+i)),key);
        __m128i b=_mm_cmpeq_epi32(_mm_loadu_si128((const __m128i *)(ids+i+4)),key);
        __m128i c=_mm_cmpeq_epi32(_mm_loadu_si128((const __m128i *)(ids+i+8)),key);
        __m128i d=_mm_cmpeq_epi32(_mm_loadu_si128((const __m128i *)(ids+i+12)),key);
        if (_mm_movemask_epi8(_mm_or_si128(_mm_or_si128(a,b),_mm_or_si128(c,d)))) break;
    }
    for (; i+4<=n; i+=4) {
        __m128i matches=_mm_cmpeq_epi32(_mm_loadu_si128((const __m128i *)(ids+i)),key);
        unsigned mask=(unsigned)_mm_movemask_epi8(matches);
        if (mask) {
            i+=(unsigned)__builtin_ctz(mask)/4;
            if (slot) __atomic_store_n(slot,(uint16_t)i,__ATOMIC_RELAXED);
            return 1;
        }
    }
    for (; i<n; ++i) if (ids[i]==id) {
        if (slot) __atomic_store_n(slot,(uint16_t)i,__ATOMIC_RELAXED);
        return 1;
    }
    return 0;
}
