/* Stellaris4.6: render clip mode is byte0xb8; render flags moved to0xb9..0xbb. */
#include <stdint.h>
#include <stddef.h>
#include <emmintrin.h>
typedef unsigned char Byte;
typedef void *(*Device)(void);
typedef void *(*Context)(void *);
typedef void (*State)(void *,void *);
typedef void *(*Insert)(void *,int32_t,void *,void **);
typedef Byte (*Special)(void *);
typedef uint16_t (*Color)(void *);
typedef float (*Alpha)(void *);
typedef void (*Draw)(void *,void *,void *,float *,float,uint16_t,void *);
typedef void (*UpdateInput)(void *,void *);
typedef void (*Notify)(void *);
typedef struct {
    uint32_t version,size;
    Device *device; Context *context; State *state,*scissor; Insert insert;
} Bindings;
static Bindings binding;
static unsigned configured;
static void *ptr(const void *p,size_t n){return *(void *const *)((const Byte *)p+n);}
static int32_t integer(const void *p,size_t n){return *(const int32_t *)((const Byte *)p+n);}
static void *method(const void *p,size_t n){return ptr(ptr(p,0),n);}
int native_entry(void *module,unsigned reason,void *reserved){
    (void)module;(void)reason;(void)reserved;return 1;
}
__declspec(dllexport) unsigned configure(const Bindings *value){
    if(configured||!value||value->version!=1||value->size!=sizeof(Bindings)||
       !value->device||!value->context||!value->state||!value->scissor||!value->insert)return 0;
    binding=*value;configured=1;return 1;
}
static int clipped_rect(Byte *gui,const Byte *node,int32_t out[4]){
    if(integer(node,0xa8)>=integer(node,0xb0)||integer(node,0xac)>=integer(node,0xb4))return 0;
    __m128i rect=_mm_loadu_si128((const __m128i *)(node+0xa8));
    __m128i limits=_mm_set_epi32(*(const int16_t *)(gui+0x2c),*(const int16_t *)(gui+0x28),0,0);
    __m128i select=_mm_xor_si128(_mm_cmpgt_epi32(rect,limits),_mm_set_epi32(-1,-1,0,0));
    rect=_mm_or_si128(_mm_and_si128(rect,select),_mm_andnot_si128(select,limits));
    _mm_storeu_si128((__m128i *)out,rect);
    return out[0]<out[2]&&out[1]<out[3];
}
__declspec(dllexport) void draw_list(Byte *gui,void *list){
    void *device=(*binding.device)();
    void *context=(*binding.context)(device);
    int32_t count=integer(list,0x14);
    for(int64_t i=0;i<count;++i){
        Byte *node=((Byte **)ptr(list,8))[i];
        Byte clipped=node[0xbb];
        Byte special=((Special)method(node,0x138))(node)==1;
        int32_t rect[4];
        if(clipped){
            if(!clipped_rect(gui,node,rect))continue;
            (*binding.scissor)(context,rect);
        }
        if(clipped||special)(*binding.state)(context,ptr(gui,0xb8));
        _Alignas(16) float matrix[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
        *(uint64_t *)(matrix+12)=*(const uint64_t *)(node+0x68);
        /* Original retains this vtable across Color, which may change node->vt. */
        void *vtable=ptr(node,0);
        uint16_t color=((Color)ptr(vtable,0xc0))(node);
        float alpha=((Alpha)method(node,0xa0))(node);
        ((Draw)ptr(vtable,0x58))(node,gui,context,matrix,alpha,color,0);
        if(clipped||special)(*binding.state)(context,ptr(gui,0xa0));
    }
}
__declspec(dllexport) void *hit_list(Byte *gui){
    int64_t i=(int32_t)((uint32_t)integer(gui,0x374)-1);
    Byte *list=gui+0x338;
    *(int32_t *)(list+0x14)=0;
    for(;i>=0;--i){
        Byte *node=((Byte **)ptr(gui,0x368))[i];
        Byte *handler=ptr(node,0x98);
        if(!handler||!handler[9]||!handler[0x15]||handler[8])continue;
        int32_t count=integer(list,0x14);
        if(count>=0&&count<integer(list,0x10)){
            void **row=(void **)((Byte *)ptr(list,8)+(int64_t)count*16);
            row[1]=node;row[0]=handler;
            *(int32_t *)(list+0x14)=count+1;
        }else{
            /* Preserve the game's allocator, growth policy, cleanup and ownership. */
            binding.insert(list,count,handler,(void **)&node);
        }
    }
    return list;
}

typedef struct {
    uint32_t version,size;
    void *empty_input,*false_predicate,*window_input;
} InputLeaves94;
static InputLeaves94 input94;
static unsigned input94_configured;
__declspec(dllexport) unsigned input_configure94(const InputLeaves94 *v){
    if(input94_configured||!v||v->version!=1||v->size!=sizeof(*v)||
       !v->empty_input||!v->false_predicate||!v->window_input)return 0;
    input94=*v;input94_configured=1;return 1;
}
static int input_work94(Byte *h,void *update){
    if(update==input94.empty_input)return 0;
    if(update==input94.window_input){
        /* Exact native no-work branch. Re-read current dependencies every time.
           A linked/animated/hover-moving window always retains its callback. */
        Byte *definition=ptr(h,0xae0);
        if((!definition[0x606]||!integer(h,0xbc8))&&!ptr(h,0x898))return 0;
    }
    return 1;
}

static unsigned input_active115(const Byte *handler){
    uint16_t flags=*(const uint16_t *)(handler+8);
    return (flags&255u)==0 && flags>=256u;
}
static Byte **input_next115(Byte **current,Byte **end){
    while((uintptr_t)end-(uintptr_t)current>=8*sizeof(void *)){
        __builtin_prefetch(current[4],0,3);
        if(input_active115(current[0]))return current+0;
        __builtin_prefetch(current[5],0,3);
        if(input_active115(current[1]))return current+1;
        __builtin_prefetch(current[6],0,3);
        if(input_active115(current[2]))return current+2;
        __builtin_prefetch(current[7],0,3);
        if(input_active115(current[3]))return current+3;
        current+=4;
    }
    while(current!=end){if(input_active115(*current))break;++current;}
    return current;
}

static int input135_begin(Byte *,void *,Byte *);
static void input135_end(void);
static void input_handlers_native(Byte *manager,void *device,Byte *selected){
    if(manager[0x1f0]||manager[0x238])return;
    Byte **current=ptr(manager,0x168);
    Byte **end=(Byte **)((uintptr_t)current+(int64_t)integer(manager,0x174)*8);
    if(current==end)return;
    while(current!=end){
        current=input_next115(current,end);
        if(current==end)break;
        Byte *handler=*current;
            void *update=method(handler,0x38);
            if(input_work94(handler,update))((UpdateInput)update)(handler,device);
            handler[0x11]=handler[0x10];handler[0x10]=0;
            void *status=method(handler,0xd0);
            if(status!=input94.false_predicate&&((Special)status)(handler)){
                Byte request=handler[0xb];handler[0xb]=0;
                if(request)selected=handler;
            }
        ++current;
    }
    if(!selected||selected[8])return;
    Byte *focused=ptr(manager,0x1f8);
    if(focused){
        if(focused[0xc])return;
        ((Notify)method(focused,0xc8))(focused);
    }
    ((Notify)method(selected,0xc0))(selected);
    *(void **)(manager+0x1f8)=selected;
}

__declspec(dllexport) void input_handlers(Byte *manager,void *device,Byte *selected){
    int action=input135_begin(manager,device,selected);
    if(!action)return;
    input_handlers_native(manager,device,selected);
    if(action==2)input135_end();
}

/* Exact4.6.0 visual cadence. Native frame service and input always execute.
   Retained values are identities, dimensions and times; no retained object graph.
   No allocation, timer, telemetry, thread or lock across an engine call. */
#include <stdint.h>
typedef struct {
    uint64_t app,world,frame,geometry,now;
    uint32_t eligible,force;
} VisualSample;
typedef struct {
    uint64_t app,world,frame,geometry,last;
    uint32_t valid,admitted;
} VisualBudget;
static int visual_admit(VisualBudget *state,const VisualSample *sample,uint64_t period){
    int reset=!state->valid || state->app!=sample->app || state->world!=sample->world ||
        state->geometry!=sample->geometry || sample->frame<state->frame || sample->now<state->last;
    int admit;
    if(!sample->eligible || !period){state->valid=0;return 1;}
    if(reset || sample->force)admit=1;
    else if(sample->frame==state->frame)return state->admitted!=0;
    else admit=sample->now-state->last>=period;
    state->app=sample->app;state->world=sample->world;state->geometry=sample->geometry;
    state->frame=sample->frame;state->valid=1;state->admitted=admit;
    if(admit)state->last=sample->now;
    return admit;
}

typedef int (*VisualClock)(int64_t *);
typedef uint32_t (*VisualThread)(void);
typedef void (*VisualFrame)(void *,unsigned char);
typedef void (*VisualMap)(void *);
typedef uint64_t (*VisualDue)(void *,double);
typedef struct {
    uint32_t version,size;
    void **app,**idler,**world,**platform;
    VisualClock clock;VisualThread thread;
    VisualFrame frame,render;VisualMap map;
    uint64_t frequency;
    uint32_t hz,map_enabled;
    VisualDue due;
} VisualBindings;
static VisualBindings visual;
static VisualBudget visual_budget;
static uint64_t visual_force_until,visual_map_identity,visual_graphics_identity;
static uint64_t visual_last_clock;
static uint32_t visual_configured,visual_owner;
static uint64_t visual_period;
static int visual_active(void *app,void *world,void *platform);
static void overlay_input120(void *app);
static void input_frame135(void *app);
static void overlay_map120(void *map);

__declspec(dllexport) unsigned visual_configure(const VisualBindings *value){
    if(visual_configured || !value || value->version!=1 || value->size!=sizeof(*value) ||
       !value->app || !value->idler || !value->world || !value->platform ||
       !value->clock || !value->thread || !value->frame || !value->render || !value->map ||
       value->frequency<1000 || value->frequency>1000000000000ull ||
       (value->hz!=0 && value->hz!=15 && value->hz!=30) || value->map_enabled>1 || !value->due)return 0;
    visual=*value;visual_period=value->hz?(value->frequency+value->hz-1)/value->hz:0;
    visual_configured=1;return 1;
}
static int visual_is_owner(void){
    return visual.thread()==__atomic_load_n(&visual_owner,__ATOMIC_RELAXED);
}
__declspec(dllexport) void visual_frame(void *app,unsigned char tick){
    if(app==*visual.app && app==*visual.idler){
        uint32_t expected=0,tid=visual.thread();
        __atomic_compare_exchange_n(&visual_owner,&expected,tid,0,__ATOMIC_RELAXED,__ATOMIC_RELAXED);
        if(tid==__atomic_load_n(&visual_owner,__ATOMIC_RELAXED) && visual_period){
            /* Map callbacks can be absent throughout a menu or world teardown.
               Invalidate here as well, even if the next world reuses its address. */
            if(!visual_active(app,*visual.world,*visual.platform)){
                visual_budget.valid=0;visual_force_until=0;
            }
            int64_t now;
            if(visual.clock(&now) && now>=0){
                if(ptr(app,0x128))visual_force_until=(uint64_t)now+visual.frequency/10;
            }else{visual_budget.valid=0;}
        }
    }
    if(visual_is_owner()){overlay_input120(app);input_frame135(app);}
    visual.frame(app,tick);
}
static int visual_active(void *app,void *world,void *platform){
    return visual_period && app && app==*visual.app && app==*visual.idler && world &&
        platform && ptr(app,0x140)==platform && ((Byte *)world)[0xa0] &&
        integer(app,0x590)==4 && !((Byte *)app)[0x594] && !((Byte *)app)[0xaf0] &&
        !((Byte *)app)[0xaf1] && !((Byte *)app)[0xaf2];
}
/* Standalone oracle fixtures only. Production does not redirect service/render. */
__declspec(dllexport) uint64_t visual_service_due(void *app,double slack){
    return visual.due(app,slack);
}
static int visual_allowed(void *app){
    if(!visual_is_owner())return 1;
    void *world=*visual.world,*platform=*visual.platform;
    if(!visual_active(app,world,platform)){
        visual_budget.valid=0;return 1;
    }
    void *graphics=ptr(app,0xe8),*gui=ptr(app,0xf0);
    if(!graphics || !gui){visual_budget.valid=0;return 1;}
    if(visual_graphics_identity!=(uintptr_t)graphics){
        visual_graphics_identity=(uintptr_t)graphics;visual_budget.valid=0;
    }
    int64_t now;
    if(!visual.clock(&now) || now<0){visual_budget.valid=0;return 1;}
    if((uint64_t)now<visual_last_clock){visual_force_until=0;visual_budget.valid=0;}
    visual_last_clock=(uint64_t)now;
    VisualSample sample={.app=(uintptr_t)app,.world=(uintptr_t)world,
        .frame=*(uint64_t *)((Byte *)platform+0x420),
        .geometry=(uint64_t)*(uint32_t *)((Byte *)gui+0x28) |
                   ((uint64_t)*(uint32_t *)((Byte *)gui+0x2c)<<32),
        .now=(uint64_t)now,.eligible=1,
        .force=(uint64_t)now<visual_force_until || ((Byte *)graphics)[0x91] || ((Byte *)app)[0x1d0]};
    return visual_admit(&visual_budget,&sample,visual_period);
}
__declspec(dllexport) void visual_map(void *map){
    if(!visual.map_enabled || !visual_is_owner()){visual.map(map);return;}
    if(visual_map_identity!=(uintptr_t)map){
        visual_map_identity=(uintptr_t)map;visual_budget.valid=0;
    }
    if(visual_allowed(*visual.app))overlay_map120(map);
}
__declspec(dllexport) void visual_render(void *app,unsigned char intermediate){
    visual.render(app,intermediate);
}

/* Map120: discard bulk presentation rows only during an admitted fastest,
   unpaused galaxy-map update. World/GUI objects are never retained. The native
   map update joins its workers before the scoped flag is cleared. */
typedef void (*OverlayUpdate120)(void *,void *);
typedef void (*OverlayClear120)(void *);
static struct {
    void *star_vtable,*box_vtable,*list_vtable;
    OverlayUpdate120 prepare,resources,fleets;
    OverlayClear120 clear,hide;
} overlay120;
static unsigned overlay120_configured,overlay120_scope;
static uint64_t overlay120_force_until;

__declspec(dllexport) unsigned overlay_configure120(void *const *values,unsigned count){
    if(overlay120_configured||!values||count!=8)return 0;
    for(unsigned i=0;i<8;i++)if(!values[i])return 0;
    overlay120.star_vtable=values[0];overlay120.box_vtable=values[1];overlay120.list_vtable=values[2];
    overlay120.prepare=(OverlayUpdate120)values[3];overlay120.resources=(OverlayUpdate120)values[4];
    overlay120.fleets=(OverlayUpdate120)values[5];overlay120.clear=(OverlayClear120)values[6];
    overlay120.hide=(OverlayClear120)values[7];overlay120_configured=1;return 1;
}
static int overlay_shape120(Byte *star,Byte *context,unsigned offset){
    if(!star||context!=star+0x800||ptr(star,0)!=overlay120.star_vtable)return 0;
    Byte *box=ptr(star,offset);
    return box&&ptr(box,0)==overlay120.box_vtable&&ptr(box,0x108)==overlay120.list_vtable;
}
static int overlay_skip120(Byte *star,Byte *context,unsigned offset){
    return __atomic_load_n(&overlay120_scope,__ATOMIC_ACQUIRE)&&
        overlay_shape120(star,context,offset)&&!context[0x22];
}
static void overlay_clear120(Byte *star,unsigned offset){
    Byte *box=ptr(star,offset);
    /* Audited native list getter returns box+0x118; count is +0x18.
       Clear invokes the game's destructors, removing row input handlers too. */
    if(integer(box,0x130)>0)overlay120.clear(box);
    if(box[9])overlay120.hide(box);
}
__declspec(dllexport) void overlay_prepare120(Byte *star,Byte *context){
    if(overlay_skip120(star,context,0x7c0))return;
    overlay120.prepare(star,context);
}
__declspec(dllexport) void overlay_resources120(Byte *star,Byte *context){
    if(overlay_skip120(star,context,0x7c0)){overlay_clear120(star,0x7c0);return;}
    /* Native preparation resets dirty before comparing values. After rows were
       discarded, equal values still need rebuilding when the box reappears. */
    if(overlay_shape120(star,context,0x7c0)&&!((Byte *)ptr(star,0x7c0))[9]&&
       context[0x20]&&(!context[0x21]||context[0x22]))star[0x93c]=1;
    overlay120.resources(star,context);
}
__declspec(dllexport) void overlay_fleets120(Byte *star,Byte *context){
    if(overlay_skip120(star,context,0x7b8)){overlay_clear120(star,0x7b8);return;}
    overlay120.fleets(star,context);
}
static void overlay_input120(void *app){
    if(!overlay120_configured)return;
    if(!visual_active(app,*visual.world,*visual.platform)){overlay120_force_until=0;return;}
    int64_t now;
    if(visual.clock(&now)&&now>=0&&ptr(app,0x128))
        overlay120_force_until=(uint64_t)now+visual.frequency*2;
}
static void overlay_map120(void *map){
    void *app=*visual.app;unsigned active=0;
    if(overlay120_configured&&visual_is_owner()&&visual_active(app,*visual.world,*visual.platform)&&
       integer(app,0x48c)==-1){
        int64_t now;
        if(visual.clock(&now)&&now>=0){
            if((uint64_t)now<visual_last_clock)overlay120_force_until=0;
            active=(uint64_t)now>=overlay120_force_until;
        }
    }
    unsigned previous=__atomic_exchange_n(&overlay120_scope,active,__ATOMIC_ACQ_REL);
    visual.map(map);
    __atomic_store_n(&overlay120_scope,previous,__ATOMIC_RELEASE);
}

/* Idle presentation budget. Identities are compared, never dereferenced later. */
#include <stdint.h>
#include <stddef.h>

typedef struct {
    uint64_t identity[18];
    uint64_t now,cursor;
    unsigned eligible,activity,held,selected,focused,readable;
} InputSample135;
typedef struct {
    uint64_t identity[18];
    uint64_t last,seen,cursor,grace;
    unsigned valid;
} InputBudget135;

enum { INPUT135_PASS, INPUT135_SKIP, INPUT135_INACTIVE, INPUT135_READ_FAIL,
       INPUT135_ACTIVITY, INPUT135_HELD, INPUT135_FOCUS, INPUT135_CHANGED,
       INPUT135_CLOCK, INPUT135_REASONS };

static unsigned input_reason135(InputBudget135 *b,const InputSample135 *s,
                                uint64_t period,uint64_t grace) {
    if(!period || !s->eligible){b->valid=0;return INPUT135_INACTIVE;}
    if(!s->readable){b->valid=0;return INPUT135_READ_FAIL;}
    unsigned reset=!b->valid,changed=reset;
    unsigned rewind=b->valid && s->now<b->seen;
    for(unsigned i=0;i<18;i++)changed|=b->identity[i]!=s->identity[i];
    unsigned motion=b->valid && b->cursor!=s->cursor;
    if(reset || rewind)b->grace=0;
    unsigned reason=INPUT135_PASS;
    if(rewind)reason=INPUT135_CLOCK;
    else if(s->held)reason=INPUT135_HELD;
    else if(s->selected || s->focused)reason=INPUT135_FOCUS;
    else if(s->activity || motion || s->now<b->grace)reason=INPUT135_ACTIVITY;
    else if(changed)reason=INPUT135_CHANGED;
    else if(s->now-b->last<period)reason=INPUT135_SKIP;
    if(s->held || s->selected || s->focused || s->activity || motion)
        b->grace=UINT64_MAX-s->now<grace ? UINT64_MAX : s->now+grace;
    if(reason!=INPUT135_SKIP)b->last=s->now;
    for(unsigned i=0;i<18;i++)b->identity[i]=s->identity[i];
    b->seen=s->now;b->cursor=s->cursor;b->valid=1;
    return reason;
}

/* Only the passive bulk input pass is budgeted. Event dispatch, platform
 * services, render/present, camera and the simulation remain native. */
typedef int (*InputKeys135)(Byte *);
typedef int (*InputCursor135)(void *);
typedef struct {
    uint32_t version,size,hz,mode;
    InputKeys135 keys;
    InputCursor135 cursor;
    void **gui;
    void *mouse_vtable;
} InputBindings135;
static InputBindings135 input135;
static InputBudget135 input_budget135;
static unsigned input_configured135,input_busy135;
static uint64_t input_force_until135;
static unsigned input_control135,input_seen_control135;
__declspec(dllexport) uint64_t input_stats135[16];
static int input135_run(unsigned reason){input_stats135[reason]++;input_stats135[12]++;return 2;}
static int input_pending135(void *app){
    /* The native per-frame tick is type1 with a null key, not type5.
     * Require its exact initialized signature; all other events force the
     * full pass. Native event dispatch itself is never skipped here. */
    int32_t count=integer(app,0x138);
    if(count<0 || count>64)return 1;
    void *event=ptr(app,0x128);
    for(int32_t i=0;i<count;i++){
        if(!event)return 1;
        if(integer(event,0xd8)!=1 || integer(event,0)!=0 ||
           integer(event,4)!=0 || integer(event,8)!=0 ||
           integer(event,0x5c)!=5)return 1;
        event=ptr(event,0xe8);
    }
    return event!=NULL;
}
static void input_frame135(void *app){
    if(!input_configured135)return;
    unsigned control=__atomic_load_n(&input_control135,__ATOMIC_ACQUIRE);
    if(!(control&255u) || !(control>>8))return;
    if(!visual_active(app,*visual.world,*visual.platform)){
        input_budget135.valid=0;input_force_until135=0;return;
    }
    if(input_pending135(app)){
        int64_t now;
        if(visual.clock(&now) && now>=0)input_force_until135=(uint64_t)now+visual.frequency/10;
        input_budget135.valid=0;
    }
}

__declspec(dllexport) unsigned input_configure135(const InputBindings135 *v){
    if(input_configured135 || !v || v->version!=1 || v->size!=sizeof(*v) ||
       (v->hz!=0 && v->hz!=15 && v->hz!=30) || v->mode>2 ||
       !v->keys || !v->cursor || !v->gui || !v->mouse_vtable)return 0;
    input135=*v;input_configured135=1;
    __atomic_store_n(&input_control135,v->mode|(v->hz<<8),__ATOMIC_RELEASE);return 1;
}
__declspec(dllexport) unsigned input_mode135(unsigned mode,unsigned hz){
    if(!input_configured135 || mode>2 || (hz!=0 && hz!=15 && hz!=30))return 0;
    __atomic_store_n(&input_control135,mode|(hz<<8),__ATOMIC_RELEASE);return 1;
}
static int input135_begin(Byte *manager,void *device,Byte *selected){
    if(!input_configured135 ||
       !visual_configured || !visual_is_owner() || input_busy135)return 1;
    unsigned control=__atomic_load_n(&input_control135,__ATOMIC_ACQUIRE);
    unsigned mode=control&255u,hz=control>>8;
    if(control!=input_seen_control135){
        input_seen_control135=control;input_budget135.valid=0;input_force_until135=0;
    }
    input_stats135[13]=control;
    if(!mode || !hz)return 1;
    input_busy135=1;
    input_stats135[10]++;
    InputSample135 s={0};
    void *app=*visual.app,*world=*visual.world,*platform=*visual.platform;
    s.eligible=visual_active(app,world,platform) && ptr(app,0xf0)==manager &&
               device && device==ptr(app,0xf8) && ptr(device,0)==input135.mouse_vtable &&
               integer(device,0x168)==0 &&
               !manager[0x1f0] && !manager[0x238];
    if(!s.eligible){input_budget135.valid=0;input_force_until135=0;return input135_run(INPUT135_INACTIVE);}
    int64_t time=0;
    if(!visual.clock(&time) || time<0){input_budget135.valid=0;input_force_until135=0;return input135_run(INPUT135_READ_FAIL);}
    s.now=(uint64_t)time;
    if(input_budget135.valid && s.now<input_budget135.seen)input_force_until135=0;
    unsigned mouse_held=((Byte *)device)[0x134] || ((Byte *)device)[0x135] || ((Byte *)device)[0x136];
    void *focused=ptr(manager,0x1f8);
    unsigned focus=selected || (focused && method(focused,0xd0)!=input94.false_predicate);
    unsigned activity=input_pending135(app) ||
        ((Byte *)app)[0x1d0]!=0 || ((Byte *)device)[0x199] || integer(device,0x124)!=0 ||
        integer(device,0x11c)!=0 || integer(device,0x120)!=0;
    if(mouse_held || focus || activity){
        input_budget135.valid=0;input_force_until135=s.now+visual.frequency/10;
        return input135_run(mouse_held?INPUT135_HELD:focus?INPUT135_FOCUS:INPUT135_ACTIVITY);
    }
    if(s.now<input_force_until135)return input135_run(INPUT135_ACTIVITY);
    uint64_t period=(visual.frequency+hz-1)/hz;
    if(input_budget135.valid && s.now>=input_budget135.seen && s.now-input_budget135.last>=period){
        /* Already due: nothing will be skipped. Older identities can only
         * force an additional pass on a following, faster frame. */
        input_budget135.last=s.now;input_budget135.seen=s.now;return input135_run(INPUT135_PASS);
    }
    if(s.eligible){
        void *gui=*input135.gui;
        Byte keys[256];
        s.readable=gui && input135.keys(keys);
        if(s.readable){
            /* The verified device owns Stellaris pointer coordinates. Windows
             * desktop coordinates may move because a different app warps its
             * cursor while this game is in the background. Native deltas,
             * buttons, event dispatch and focus guards remain authoritative. */
            s.cursor=*(const uint64_t *)((const Byte *)device+0x128);
            for(unsigned i=0;i<256;i+=16)
                s.held|=_mm_movemask_epi8(_mm_loadu_si128((const __m128i *)(keys+i)))!=0;
            s.held|=((Byte *)device)[0x134] || ((Byte *)device)[0x135] || ((Byte *)device)[0x136];
            s.activity=input_pending135(app) ||
                       ((Byte *)app)[0x1d0]!=0 || ((Byte *)device)[0x199] ||
                       integer(device,0x124)!=0 || integer(device,0x11c)!=0 || integer(device,0x120)!=0;
            s.selected=selected!=NULL;
            s.focused=focused && (method(focused,0xd0)!=input94.false_predicate);
            const uint64_t ids[18]={
                (uintptr_t)app,(uintptr_t)world,(uintptr_t)manager,(uintptr_t)device,
                (uintptr_t)ptr(manager,0x168),(uint32_t)integer(manager,0x174),
                (uintptr_t)focused,(uintptr_t)ptr(app,0x200),
                (uintptr_t)gui,(uintptr_t)ptr(app,0xe8),
                (uint32_t)integer(world,0xc4),
                *(const uint64_t *)((const Byte *)gui+0x28),
                *(const uint64_t *)((const Byte *)gui+0x7c),
                *(const uint64_t *)((const Byte *)gui+0x84),
                *(const uint64_t *)((const Byte *)gui+0x2f0),
                *(const uint64_t *)((const Byte *)gui+0x300),
                (uint32_t)integer(app,0x17c),(uintptr_t)ptr(app,0x170)};
            for(unsigned i=0;i<18;i++)s.identity[i]=ids[i];
        }
    }
    unsigned reason=input_reason135(&input_budget135,&s,period,visual.frequency/10);
    input_stats135[reason]++;
    if(reason==INPUT135_SKIP && mode==1){
        input_stats135[11]++;input_busy135=0;return 0;
    }
    input_stats135[12]++;
    return 2;
}
static void input135_end(void){input_busy135=0;}
