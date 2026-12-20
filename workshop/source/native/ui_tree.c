/* Stellaris4.6: render clip mode is byte0xb8; render flags moved to0xb9..0xbb. */
/* Own GUI tree walk. Game objects, virtual methods and output lists retain ownership.
 * Only translation reaches the recursive call; no 4x4 matrix needs to be copied.
 * No cached visibility, changed callback ordering, worker, allocator or telemetry.
 */
#include <stdint.h>
#include <stdatomic.h>
#include <stddef.h>
#include <emmintrin.h>

typedef unsigned char Byte;
typedef void (*Append)(void *, void **);
typedef Byte (*Predicate)(void *);
typedef void (*Prepare)(void *);
typedef float (*Hit)(void *, uint64_t, const void *, void *, const void *, Byte);
typedef struct {
    uint32_t version, size;
    Append append;
    const void *matrix;
    const void *point;
    uint32_t *counter;
} Bindings;
typedef struct { float x, y; } Translation;
typedef struct { int32_t left, top, right, bottom; } Clip;
/* Two address banks are predictive hints only: retained addresses are NEVER
 * dereferenced for data or decisions. Every actual node/link/callback stays live.
 * Single nonblocking lease protects bank publication; nested/concurrent walks
 * use the unchanged traversal. No queue, worker, wait or external allocation. */
#define TRACE_CAPACITY 65536u
#define TRACE_AHEAD 16u
#define ANCHOR_COUNT 4096u
#define ANCHOR_STRIDE 16u
typedef struct {
    void **before,**building;
    uint32_t previous,count,matched,offset,realigned;
    const uint32_t *anchors;
} Trace;
static uint32_t anchor_key(const void *node){
    return (uint32_t)(((uint64_t)(uintptr_t)node*UINT64_C(0x9e3779b97f4a7c15))>>52);
}
typedef struct {
    void *banks[2][TRACE_CAPACITY];
    uint32_t counts[2],active,cooldown;
    void *gui,*head;
    uint32_t anchors[ANCHOR_COUNT];
} History;
static History histories[4];
static uint32_t next_history,history_misses,history_used;
static History *history_for(void *gui,void *head){
    for(uint32_t i=0;i<4;i++)if(histories[i].gui==gui && histories[i].head==head)return &histories[i];
    /* Infrequent roots must not evict every useful history on every walk.
     * Admission controls hints only; every miss still performs the full walk. */
    if(history_used==4 && (++history_misses&63))return NULL;
    History *history=&histories[history_used<4?history_used++:(next_history++&3)];
    history->gui=gui;history->head=head;history->cooldown=0;
    history->counts[0]=history->counts[1]=0;history->active=0;
    return history;
}
static int useful_trace(const Trace *trace){
    if(trace->count<4096)return 0;
    if(trace->previous){
        if(trace->matched*4<(trace->count-TRACE_AHEAD)*3)return 0;
        /* Only performance admission is reused, never GUI state or output.
         * The complete preceding capture was eligible; the current prefix
         * matches. The final16positions cannot authorize a semantic shortcut. */
        if(trace->previous==trace->count && trace->matched>=trace->count-TRACE_AHEAD)return 1;
    }
    uint32_t distant=0,pages=0;
    uint64_t seen[64]={0};
    for(uint32_t i=0;i<trace->count;i++){
        uintptr_t address=(uintptr_t)trace->building[i];
        if(i){
            uintptr_t previous=(uintptr_t)trace->building[i-1];
            distant+=(address>previous?address-previous:previous-address)>=4096;
        }
        if(trace->count<8192){
            uint32_t bucket=(uint32_t)(((uint64_t)(address>>12)*UINT64_C(0x9e3779b97f4a7c15))>>52);
            uint64_t mask=UINT64_C(1)<<(bucket&63);
            if(!(seen[bucket>>6]&mask)){seen[bucket>>6]|=mask;pages++;}
        }
    }
    /* Bitmap collisions only UNDERestimate distinct pages. Small randomly
     * ordered arrays need not have a large memory footprint; keep native. */
    return distant*4>=trace->count-1 && (trace->count>=8192 || pages>=1024);
}
static atomic_uint trace_held;
typedef struct { Byte *gui; void *draw, *hits, *listeners; Trace *trace; } Outputs;
static __attribute__((noinline)) uint32_t realign_hint(Trace *trace,uint32_t i,void *node){
    /* Unsigned offset also represents negative displacement modulo 2^32.
     * Unchanged order needs no additional per-node cursor store. */
    uint32_t position=i+trace->offset;
    trace->realigned=1;
    if(position>=trace->previous)return UINT32_MAX;
    if(trace->before[position]!=node){
        /* Insertions leave the cursor in place. Small deletions and sparse
         * identity anchors recover alignment without a new full preparation.
         * Stored addresses are compared/prefetched only, never dereferenced. */
        uint32_t found=trace->previous;
        for(uint32_t step=1;step<=8 && position+step<trace->previous;step++){
            if(trace->before[position+step]==node){found=position+step;break;}
        }
        if(found==trace->previous){
            found=trace->anchors[anchor_key(node)];
            if(found>=trace->previous || trace->before[found]!=node){
                --trace->offset; /* Leave the old cursor at this insertion. */
                return UINT32_MAX;
            }
        }
        position=found;
        trace->offset=position-i;
    }
    return position;
}
static int buffered_hint(Trace *trace,void *node){
    if(!trace || trace->count>=TRACE_CAPACITY)return 0;
    uint32_t i=trace->count++;
    trace->building[i]=node;
    if(i+TRACE_AHEAD>=trace->previous)return 0;
    uint32_t position=i;
    /* Keep unchanged-order traversal as short as the original predictor.
     * Recovery is a cold helper; it does not enlarge the hot recursive loop. */
    if(trace->before[i]!=node){
        position=realign_hint(trace,i,node);
        if(position>=trace->previous || position+TRACE_AHEAD>=trace->previous)return 0;
    }
    trace->matched++;
    uintptr_t future=(uintptr_t)trace->before[position+TRACE_AHEAD];
    __builtin_prefetch((const void *)future,0,3);
    __builtin_prefetch((const void *)(future+64),0,3);
    __builtin_prefetch((const void *)(future+128),0,3);
    return 1;
}
static Bindings bindings;
static uint32_t configured;

int native_entry(void *module, unsigned int reason, void *reserved) {
    (void)module; (void)reason; (void)reserved;
    return 1;
}

__declspec(dllexport) uint32_t configure(const Bindings *value) {
    if (configured || !value || value->version != 1 || value->size != sizeof(Bindings) ||
        !value->append || !value->matrix || !value->point || !value->counter) return 0;
    bindings = *value;
    configured = 1;
    return 1;
}

static void *ptr(const void *p, size_t offset) { return *(void *const *)((const Byte *)p + offset); }
static int32_t integer(const void *p, size_t offset) { return *(const int32_t *)((const Byte *)p + offset); }
static uint32_t natural(const void *p, size_t offset) { return *(const uint32_t *)((const Byte *)p + offset); }
static float scalar(const void *p, size_t offset) { return *(const float *)((const Byte *)p + offset); }
static void *method(const void *node, size_t offset) { return ptr(ptr(node, 0), offset); }

typedef struct {
    uint32_t version,size;
    void *visible,*children,*yes,*no,*empty,*text;
} TreeLeaves94;
static TreeLeaves94 tree94;
static unsigned tree94_configured;
__declspec(dllexport) unsigned tree_configure94(const TreeLeaves94 *v){
    if(tree94_configured||!v||v->version!=1||v->size!=sizeof(*v)||!v->visible||
       !v->children||!v->yes||!v->no||!v->empty||!v->text)return 0;
    tree94=*v;tree94_configured=1;return 1;
}
static Byte visible94(void *node){
    void *fn=method(node,0x78);
    return fn==tree94.visible?((Byte *)node)[0xb9]:((Predicate)fn)(node);
}
static Byte children94(void *node){
    void *fn=method(node,0x2b8);
    return fn==tree94.children?((Byte *)node)[0x108]:((Predicate)fn)(node);
}
static Byte drawable94(void *node){
    void *fn=method(node,0x60);
    if(fn==tree94.yes)return 1;
    if(fn==tree94.no)return 0;
    if(fn==tree94.text)return ptr(node,0x178)!=0;
    return ((Predicate)fn)(node);
}
static void prepare94(void *node){
    void *fn=method(node,0x48);
    if(fn!=tree94.empty)((Prepare)fn)(node);
}

static int32_t lower(int32_t a, int32_t b) { return a < b ? a : b; }
static int32_t upper(int32_t a, int32_t b) { return a > b ? a : b; }

static void append_node(void *list, void **node) {
    int32_t count = integer(list, 0x14);
    if (count >= 0 && count < integer(list, 0x10)) {
        ((void **)ptr(list, 8))[count] = *node;
        *(int32_t *)((Byte *)list + 0x14) = count + 1;
    } else {
        /* Keep original growth, allocator, cleanup and callback side effects. */
        bindings.append(list, node);
    }
}

static Clip intersect(Clip a, const Clip *b) {
    a.left = upper(a.left, b->left);
    a.top = upper(a.top, b->top);
    a.right = lower(a.right, b->right);
    a.bottom = lower(a.bottom, b->bottom);
    return a;
}

static int mouse_outside(const Byte *gui, const Clip *clip) {
    /* Preserve each axis' exact operation order; calculate both together.
       Upper lanes have a nonzero divisor, so they do not add FP exceptions. */
    __m128 mouse = _mm_castsi128_ps(_mm_loadl_epi64((const __m128i *)(gui + 0x350)));
    __m128 value = _mm_cvtepi32_ps(_mm_cvttps_epi32(mouse));
    __m128 scale = _mm_castsi128_ps(_mm_loadl_epi64((const __m128i *)(gui + 0x84)));
    __m128 size = _mm_cvtepi32_ps(_mm_set_epi32(1, 1, integer(gui, 0x2c), integer(gui, 0x28)));
    __m128 viewport = _mm_set_ps(0, 0, (float)(uint64_t)natural(gui, 0x2f0),
                                      (float)(uint64_t)natural(gui, 0x2f4));
    __m128 origin = _mm_set_ps(0, 0, (float)(uint64_t)natural(gui, 0x304),
                                    (float)(uint64_t)natural(gui, 0x300));
    value = _mm_mul_ps(value, scale);
    value = _mm_div_ps(value, size);
    value = _mm_mul_ps(value, viewport);
    value = _mm_add_ps(value, origin);
    int32_t point[2];
    _mm_storel_epi64((__m128i *)point, _mm_cvttps_epi32(value));
    int32_t x = point[0], y = point[1];
    /* The original lower/right edges are deliberately asymmetric. */
    return x < clip->left || x >= clip->right || y < clip->top || y > clip->bottom;
}

static int hit_test(const Outputs *out, void *node) {
    int outside = 0;
    if (((Byte *)node)[0xbb]) outside = mouse_outside(out->gui, (const Clip *)((Byte *)node + 0xa8));
    if (((Byte *)node)[0x56]) return 1;
    if (outside) return 0;
    float local_point[3];
    local_point[0] = scalar(bindings.point, 0);
    local_point[1] = scalar(bindings.point, 4);
    local_point[2] = scalar(bindings.point, 8);
    return ((Hit)method(node, 0x90))(node, *(const uint64_t *)(out->gui + 0x350),
                                   bindings.matrix, local_point, bindings.point, 0) != 0.0f;
}

static void visit_native(const Outputs *,const Translation *,void *,const Clip *);
static void visit_buffer(const Outputs *,const Translation *,void *,const Clip *);
static __attribute__((always_inline)) inline void visit_body(
    const Outputs *out,const Translation *parent,void *head,const Clip *clip,int buffered){
    void *node=head;
    while(node){
        if(!buffered || !buffered_hint(out->trace,node)){
            __builtin_prefetch(ptr(node,0x78),0,3);
            __builtin_prefetch(ptr(node,0x80),0,3);
        }
        Byte visible = visible94(node);
        Byte descend = ptr(node, 0x80) && children94(node);
        if (visible || descend) {
            Translation location = {parent->x + scalar(node, 0x60), parent->y + scalar(node, 0x64)};
            *(Translation *)((Byte *)node + 0x68) = location;
            if (visible) {
                ++*bindings.counter; /* Preserve the existing engine bookkeeping. */
                if (clip && ((const Byte *)head)[0xb8] != 2) {
                    Clip current = *clip;
                    if (((const Byte *)node)[0xb8] == 1) current = intersect(*(Clip *)((Byte *)node + 0xa8), clip);
                    ((Byte *)node)[0xbb] = 1;
                    *(Clip *)((Byte *)node + 0xa8) = current;
                }
                if (drawable94(node)) {
                    prepare94(node);
                    append_node(out->draw, &node);
                }
                if (out->listeners && ptr(node, 0x98)) append_node(out->listeners, &node);
                if (out->hits && ptr(node, 0x98) && hit_test(out, node)) append_node(out->hits, &node);
            }
            if (descend) {
                int32_t mode = ((const Byte *)node)[0xb8];
                const Clip *child_clip = clip;
                Clip local_clip;
                if (mode == 2) child_clip = NULL;
                else if (mode == 1) {
                    local_clip = *(Clip *)((Byte *)node + 0xa8);
                    if (clip) local_clip = intersect(local_clip, clip);
                    child_clip = &local_clip;
                }
                if(buffered)visit_buffer(out,&location,ptr(node,0x80),child_clip);
                else visit_native(out,&location,ptr(node,0x80),child_clip);
            }
        }
        node = ptr(node, 0x78);
    }
}

static void visit_native(const Outputs *out,const Translation *parent,void *head,const Clip *clip){
    visit_body(out,parent,head,clip,0);
}
static void visit_buffer(const Outputs *out,const Translation *parent,void *head,const Clip *clip){
    visit_body(out,parent,head,clip,1);
}

__declspec(dllexport) void walk(void *gui,const void *matrix,void *head,const Clip *clip,
                                void *draw,void *hits,void *listeners){
    if(!head)return;
    Outputs plain={(Byte *)gui,draw,hits,listeners,0};
    unsigned expected=0;
    if(!atomic_compare_exchange_strong_explicit(&trace_held,&expected,1,memory_order_acquire,memory_order_relaxed)){
        visit_native(&plain,(const Translation *)((const Byte *)matrix+0x30),head,clip);
        return;
    }
    History *history=history_for(gui,head);
    if(!history || history->cooldown){
        if(history)--history->cooldown;
        /* The lock stays nonblocking across callbacks. Nested walks use native. */
        visit_native(&plain,(const Translation *)((const Byte *)matrix+0x30),head,clip);
    }else{
        uint32_t back=history->active^1;
        Trace trace={.before=history->banks[history->active],.building=history->banks[back],
            .previous=history->counts[history->active],.anchors=history->anchors};
        Outputs out={(Byte *)gui,draw,hits,listeners,&trace};
        visit_buffer(&out,(const Translation *)((const Byte *)matrix+0x30),head,clip);
        history->counts[back]=trace.count;
        history->active=back;
        if(!useful_trace(&trace)){
            history->cooldown=63;
            history->counts[back]=0;
        }else if(trace.previous!=trace.count || trace.realigned){
            /* Stale anchor indices are harmless: both the bound and the exact
             * current bank address are checked before using an index. */
            for(uint32_t i=0;i<trace.count;i+=ANCHOR_STRIDE)
                history->anchors[anchor_key(trace.building[i])]=i;
        }
    }
    atomic_store_explicit(&trace_held,0,memory_order_release);
}
